# Equipment Base Law

- 本目录只定义装备的公共内容 禁止持有具体装备业务

## 物理目录

物理目录固定为以下结构

```text
Base/
    BBBEquipment.h / .cpp
    Config/
    Animation/
    Input/
    Network/
    Logic/
        Core/
            Initialization/
            Update/
            Shutdown/
```

- 具体装备实现遵守各子文件夹的目录约束
- 基类仅绑定实例黑板中公共输入状态的非拥有指针. 不持有额外槽位 不依赖具体装备类型.
