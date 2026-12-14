# Mass Law

本项目的 Mass 设计追求: 实体存自己的数据 处理器批量做事 表现层还原当前结果

## 物理目录

```text
Mass/
    Core/
        BBBMassSubsystem.h / .cpp
        BBBMassProcessingGroups.h

    Network/
        公共网络载体.h / .cpp

    Instance/
        <实例类型>/
            Config/
                BBB<实例>Definition.h / .cpp

            Input/
                LocalControl/
                    <领域>/
                        FBBB<实例><作用>LocalControlPacket.h
                RemoteMessage/
                    <领域>/
                        FBBB<实例><作用>RemoteMessagePacket.h
                AuthorityFact/
                    <领域>/
                        FBBB<实例><作用>AuthorityFactPacket.h

            Fragments/
                <领域>/
                    BBB<实例><数据语义>Fragment.h

            Tags/
                BBB<实例><标记语义>Tag.h

            Traits/
                BBB<实例>Trait.h / .cpp

            Processors/
                <领域>/
                    BBB<实例><处理语义>Processor.h / .cpp

            Network/
                该实例的网络数据与桥接实现

            Presentation/
                该实例的表现桥接实现
```

- 具体实例直属目录固定为上图结构 按实际实现建立对应目录
- 同一领域在 Input Fragments Processors 下使用相同目录名
- 公共实现仅归 Mass/Core 与 Mass/Network 具体实例通过公开输入与查询交互
- 类名与文件名按实例和职责命名 输入包采用 FBBB<实例><作用><来源>Packet
- 配置 Trait Processor 表现 Actor 和表现组件分别采用 UBBB 或 ABBB 前缀 Fragment 与 Tag 采用 FBBB 前缀

## 谁负责什么

| 位置 | 职责 |
| --- | --- |
| Core | 世界级装配 实体创建回收 输入投递与公开查询 |
| Network | 公共网络载体与消息传输 |
| Instance/<实例>/Config | 静态规则 数值与资产引用 |
| Instance/<实例>/Input | 外界递来的输入包及其检查和写入规则 |
| Instance/<实例>/Fragments | 每个实体当前的数据 |
| Instance/<实例>/Tags | 实体分类标记 |
| Instance/<实例>/Traits | 出生时装配数据与配置 |
| Instance/<实例>/Processors | 批量解析输入和执行玩法 |
| Instance/<实例>/Network | 当前实例的同步与接收投递 |
| Instance/<实例>/Presentation | 模型 动画 声音和特效的引擎桥接 |

- Mass 实现统一位于 UBBBNexus/Mass 并遵循网络 玩法 数据与注释宪法
- Mass 实体按数据与批处理组织 表现 Actor 按引擎桥接职责组织
- 公共能力归 Core 与 Network 具体业务归对应实例
- 实例之间通过公开输入与查询交互 同一领域在 Input Fragments Processors 下使用相同目录名
- 一个文件对应一个公开业务类型 类型名直接说明实例和职责
- 类型与文件采用 BBB<实例><职责> 命名 Fragment Processor Trait Definition 和输入包保留各自后缀

## 数据怎么管

- Entity 是一个实例的身份 Fragment 是这个实例的数据 Processor 是处理一批实例的代码
- 同一状态由一个明确来源维护 静态配置共享 可变数据按实例保存
- 数据按读写责任 更新频率和生命周期拆分 常一起使用的数据放一起
- Fragment 直接保存字段 语义合适时优先采用 UE 标准 Fragment
- Processor 通过 Query 声明实际读写范围 Query 取得的地址与视图在当前查询内使用
- Network 负责传递结果 Presentation 负责还原结果 玩法事实由对应业务处理器维护

## 外界怎么影响实体

- 外界通过 SubmitInput 向目标实体递输入包 输入解析处理器检查后写入对应状态
- 输入包采用 final 结构体 一包一头文件 成员为输入数据与 IsValid CanApply Apply
- 输入包只读允许的数据 Apply 只写对应状态 具体行为与引擎调用由处理器执行
- 每个实体每种输入保留一个当前槽位 槽位由 bActive 和输入包组成 同种输入后到覆盖先到
- 需要合并的结果由提交方先整理成当前完整快照 再投递槽位

## 怎么更新与同步

- 玩法更新交给 Mass 调度 每个处理器声明阶段和执行依赖
- 引擎调用按线程要求执行 实体结构变化使用 Mass 安全时机
- 网络接收转成目标实体的输入 当前实例身份和消息新旧顺序在入口校验
- 网络以当前有效结果为还原依据 重复消息合并到同一结果 过期表现按当前状态处理

## 实例规则

- [僵尸 Law](../../UBBBNexus/Mass/Instance/Monster/Law.md)
- [子弹 Law](../../UBBBNexus/Mass/Instance/Projectile/Law.md)
