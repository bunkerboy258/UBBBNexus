# EquipInstance Law

- 网格体生成(比如弹夹);特效/音效触发 均属于表现层的内容 装备实例不得拥有他们的语义;(本项目通过自定义cpp动画通知并挂在蒙太奇上实现)
- 按核心运行时机制/状态机在此目录下创建对应的实例代码实现（如 `Rifle` 承载全自动/半自动标准弹匣枪械，`Shotgun` 承载逐发装填枪械，`Minigun` 承载预热转管武器，`Melee` 承载近战武器）；不同核心机制（如近战与枪械、逐发装填与整匣换弹、转管预热与常规射击）不得混用，同机制武器通过 `EBBBEquipmentType` 与配置资产区分，禁止仅为数值、动画或武器题材差异复制整套实例代码

## 物理目录

物理目录固定为以下结构

```text
Instance/
    <装备类型>/
        <装备Actor根>.h / .cpp           唯一运行时根与对外输入入口
        Config/                          本类装备的静态配置
            <配置根>.h
            <领域>/                      子配置文件
        Animation/                       本类装备的动画实例与基本事实
        Input/                           本类装备的专属输入包
            LocalControl/
                <领域>/
                    <输入包>.h
            RemoteMessage/
                <领域>/
                    <输入包>.h
            AuthorityFact/
                <领域>/
                    <输入包>.h
        Network/                         本类装备的 UE 网络桥接组件与协议
        Logic/
            Core/
                Initialization/          本类装备的初始化实现
                Update/                  本类装备的更新主管线
                Shutdown/                本类装备的关闭实现
            RuntimeData/                 唯一运行时黑板
            System/
                XxxSystem/
                    XxxSystem.h / .cpp   系统控制根
                    DomainData/
                        XxxDomainState.h 领域状态持有者 B
                        States/          持久状态 A
                        Definitions/     领域自定义数据 O
                        Context/         栈上临时数据 D
                    Processors/          本系统的具体逻辑
```

## 相关规定

- Config/ 直属只放配置根 子配置按领域放在二级目录下 不写 cpp
- 每种装备必须有 ParseSystem AnimationSystem NetworkSystem 与至少一种业务系统 各系统都使用上述 System/ 内部结构
- 网络组件只负责本类装备的 UE 网络桥接 具体消息与复制字段由本类装备定义
- 遵守数据宪法
- 遵守Actor宪法
- 唯一黑板的 Parse.InputState 继承公共输入状态并声明专属槽位. 实例在构造函数体内绑定公共部分. ParseProcessor 按原有顺序解析两类槽位并统一清空.
