#include "BBBMonsterStreamBatch.h"

#include "Serialization/BitReader.h"
#include "Net/Core/Serialization/QuantizedVectorSerialization.h"

namespace
{
    void SerializeDamage(FArchive& Ar, FBBBMonsterDamageTotals& Value)
    {
        Ar << Value.PlayerId;
        Ar.SerializeBits(&Value.bWorldSource, 1);
        Ar << Value.Parts.Torso << Value.Parts.Head << Value.Parts.LeftArm << Value.Parts.RightArm
            << Value.Parts.LeftLeg << Value.Parts.RightLeg;
        Ar.Serialize(Value.Destruction.Regions, sizeof(Value.Destruction.Regions));
        Ar << Value.LastHitTime << Value.LastHitRegion;
        Ar.SerializeBits(&Value.bHasSourcePosition, 1);
        if (Value.bHasSourcePosition)
        {
            Ar << Value.LastSourcePosition;
        }
        Ar << Value.Stagger.ActiveAttackId << Value.Stagger.StartedAt << Value.Stagger.EndsAt << Value.Stagger.ActiveRegion;
        Ar << Value.ShockStartedAt << Value.ShockEndsAt << Value.BurnEndsAt;
        auto& Hit = Value.LastHitResult;
        Ar << Hit.Sequence;
        if (Hit.Sequence != 0)
        {
            Ar << Hit.Time << Hit.Region << Hit.Position << Hit.Direction << Hit.Normal << Hit.Impulse << Hit.Velocity;
        }
    }

    bool SerializeTraversal(FArchive& Ar, FBBBMonsterTraversalFact& Fact)
    {
        Ar.SerializeBits(&Fact.Kind, 2);
        Ar << Fact.Serial;
        if (Fact.Kind != 0)
        {
            Ar << Fact.StartedAt << Fact.Duration;
            const bool bStart = UE::Net::SerializeQuantizedVector<10>(Fact.Start, Ar);
            const bool bEnd = UE::Net::SerializeQuantizedVector<10>(Fact.End, Ar);
            const bool bLedge = UE::Net::SerializeQuantizedVector<10>(Fact.Ledge, Ar);
            return bStart && bEnd && bLedge && Fact.IsValid();
        }
        return !Ar.IsError();
    }
}

bool FBBBMonsterStreamRecord::Serialize(FArchive& Ar, UPackageMap* PackageMap)
{
    uint8 Type = static_cast<uint8>(Kind);
    Ar.SerializeBits(&Type, 3);
    Kind = static_cast<EKind>(Type);
    Ar << Action.NetId;
    // 第一次建立对应关系时带上完整的实例编号 后续能用短编号时就不再重复传 GUID
    if (Kind == EKind::Birth || Action.NetId == 0)
    {
        Ar << Action.InstanceId;
    }
    if (Kind == EKind::Forget)
    {
        return !Ar.IsError() && (Action.NetId != 0 || Action.InstanceId.IsValid());
    }
    if (Kind == EKind::Damage || Kind == EKind::InitialDamage)
    {
        SerializeDamage(Ar, Damage);
        return !Ar.IsError() && Damage.IsValid();
    }
    if (Kind != EKind::Motion && Kind != EKind::Birth)
    {
        return false;
    }
    Ar << Action.Revision << Action.Behavior << Action.ActionId << Action.StateEnteredTime << Action.CrawlStartedAt;
    Ar.Serialize(Action.DismembermentPresets, sizeof(Action.DismembermentPresets));
    const bool bLocation = UE::Net::SerializeQuantizedVector<10>(static_cast<FVector&>(Action.Location), Ar);
    const bool bVelocity = UE::Net::SerializeQuantizedVector<10>(static_cast<FVector&>(Action.Velocity), Ar);
    Action.Rotation.SerializeCompressedShort(Ar);
    const bool bTraversal = SerializeTraversal(Ar, Action.Traversal);
    Ar << Action.Special.Serial;
    Ar.SerializeBits(&Action.Special.Phase, 3);
    if (Action.Special.Phase == 2)
    {
        Ar << Action.Special.RushDistanceCm;
    }
    else if (Ar.IsLoading())
    {
        Action.Special.RushDistanceCm = 0;
    }
    if (Action.Special.Phase != 0)
    {
        Ar << Action.Special.StartedAt << Action.Special.Duration;
        if (!UE::Net::SerializeQuantizedVector<10>(Action.Special.Goal, Ar))
        {
            return false;
        }
    }
    if (Kind == EKind::Birth)
    {
        Ar << Action.BirthSeed;
        Ar << MonsterTypeIndex;
        if (MonsterTypeIndex == MAX_uint8)
        {
            return false;
        }
    }
    return bLocation && bVelocity && bTraversal && !Ar.IsError() && Action.Special.IsValid();
}

bool FBBBMonsterStreamBatch::EncodeRecord(FBBBMonsterStreamRecord& Record, FBBBMonsterEncodedRecord& OutEncoded)
{
    OutEncoded.Bytes.Reset();
    OutEncoded.NumBits = 0;
    FBitWriter Writer(ReliableBytes * 8 - HeaderBits);
    Writer.SetAllowOverflow(true);
    if (!Record.Serialize(Writer, nullptr) || Writer.IsError() || Writer.GetNumBits() <= 0)
    {
        return false;
    }
    OutEncoded.NumBits = int32(Writer.GetNumBits());
    const int32 NumBytes = (OutEncoded.NumBits + 7) / 8;
    OutEncoded.Bytes.SetNumUninitialized(NumBytes);
    FMemory::Memcpy(OutEncoded.Bytes.GetData(), Writer.GetData(), NumBytes);
    return true;
}

bool FBBBMonsterStreamBatch::TryAdd(FBBBMonsterStreamRecord Record, int32 BudgetBytes)
{
    if (EncodedCount >= MaxRecords || BudgetBytes > ReliableBytes || BudgetBytes * 8 <= HeaderBits)
    {
        return false;
    }
    if (Wire.GetMaxBits() == 0)
    {
        Wire = FBitWriter(BudgetBytes * 8 - HeaderBits);
        Wire.SetAllowOverflow(true);
    }
    FBitWriterMark Mark(Wire);
    if (!Record.Serialize(Wire, nullptr) || Wire.IsError() || Wire.GetNumBits() + HeaderBits > BudgetBytes * 8)
    {
        Mark.Pop(Wire);
        return false;
    }
    PayloadBits = HeaderBits + int32(Wire.GetNumBits());
    ++EncodedCount;
    Records.Add(MoveTemp(Record));
    return true;
}

bool FBBBMonsterStreamBatch::TryAddEncoded(const FBBBMonsterEncodedRecord& Encoded, int32 BudgetBytes)
{
    if (!Encoded.IsValid() || EncodedCount >= MaxRecords || BudgetBytes > ReliableBytes || BudgetBytes * 8 <= HeaderBits)
    {
        return false;
    }
    const int32 CurrentWireBits = Wire.GetMaxBits() == 0 ? 0 : int32(Wire.GetNumBits());
    // 记录按位写入 比较之前先把字节上限换成位数 还要留出批头的位置
    if (HeaderBits + CurrentWireBits + Encoded.NumBits > BudgetBytes * 8)
    {
        return false;
    }
    if (Wire.GetMaxBits() == 0)
    {
        Wire = FBitWriter(BudgetBytes * 8 - HeaderBits);
        Wire.SetAllowOverflow(true);
    }
    Wire.SerializeBits(const_cast<uint8*>(Encoded.Bytes.GetData()), Encoded.NumBits);
    if (Wire.IsError())
    {
        return false;
    }
    PayloadBits = HeaderBits + int32(Wire.GetNumBits());
    ++EncodedCount;
    return true;
}

bool FBBBMonsterStreamBatch::NetSerialize(FArchive& Ar, UPackageMap* PackageMap, bool& bSuccess)
{
    Ar << Sequence;
    uint8 Count = static_cast<uint8>(EncodedCount);
    Ar.SerializeBits(&Count, 6);
    uint16 BodyBits = static_cast<uint16>(Wire.GetNumBits());
    Ar.SerializeBits(&BodyBits, 15);
    bSuccess = !Ar.IsError() && BodyBits <= ReliableBytes * 8 - HeaderBits && (Count == 0) == (BodyBits == 0);
    if (!bSuccess)
    {
        Ar.SetError();
        return true;
    }
    if (Ar.IsSaving())
    {
        if (BodyBits > 0)
        {
            Ar.SerializeBits(Wire.GetData(), BodyBits);
        }
        bSuccess = !Ar.IsError();
        return true;
    }
    PayloadBits = HeaderBits + BodyBits;
    EncodedCount = Count;
    if (BodyBits == 0)
    {
        Records.Reset();
        return true;
    }

    TArray<uint8> Data;
    Data.SetNumUninitialized((BodyBits + 7) / 8);
    Ar.SerializeBits(Data.GetData(), BodyBits);
    FBitReader Reader;
    Reader.SetData(MoveTemp(Data), BodyBits);
    Records.SetNum(Count);
    for (auto& Record : Records)
    {
        if (!Record.Serialize(Reader, PackageMap))
        {
            bSuccess = false;
            break;
        }
    }
    bSuccess = bSuccess && !Ar.IsError() && !Reader.IsError() && Reader.AtEnd();
    if (!bSuccess)
    {
        Ar.SetError();
    }
    return true;
}
