#pragma once

#include "BBBMonsterStreamRecord.h"
#include "Serialization/BitWriter.h"
#include "BBBMonsterStreamBatch.generated.h"

/** 单条已编码的位流缓存 房主编一次后可供全部客机直接按位拷贝 */
struct FBBBMonsterEncodedRecord final
{
    TArray<uint8> Bytes;
    int32 NumBits = 0;

    bool IsValid() const
    {
        return NumBits > 0 && !Bytes.IsEmpty();
    }
};

/** 按实际编码位数装配的独立小怪传输批次 */
USTRUCT()
struct FBBBMonsterStreamBatch final
{
    GENERATED_BODY()

    static constexpr int32 MotionBytes = 1000;
    static constexpr int32 ReliableBytes = 3500;
    static constexpr int32 MaxRecords = 63;
    static constexpr int32 HeaderBits = 32 + 6 + 15;

    TArray<FBBBMonsterStreamRecord> Records;
    uint32 Sequence = 0;
    int32 PayloadBits = HeaderBits;
    int32 EncodedCount = 0;

    static bool EncodeRecord(FBBBMonsterStreamRecord& Record, FBBBMonsterEncodedRecord& OutEncoded);

    bool IsEmpty() const
    {
        return EncodedCount == 0;
    }

    int32 GetRecordCount() const
    {
        return EncodedCount;
    }

    bool TryAdd(FBBBMonsterStreamRecord Record, int32 BudgetBytes);
    bool TryAddEncoded(const FBBBMonsterEncodedRecord& Encoded, int32 BudgetBytes);
    bool NetSerialize(FArchive& Ar, UPackageMap* PackageMap, bool& bSuccess);
    bool Identical(const FBBBMonsterStreamBatch* Other, uint32 PortFlags) const
    {
        return Other ? Sequence == Other->Sequence : Sequence == 0;
    }

private:
    FBitWriter Wire;
};

template<>
struct TStructOpsTypeTraits<FBBBMonsterStreamBatch> : TStructOpsTypeTraitsBase2<FBBBMonsterStreamBatch>
{
    enum { WithNetSerializer = true, WithIdentical = true };
};
