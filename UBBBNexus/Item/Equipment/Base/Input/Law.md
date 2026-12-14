# Equipment Input Base Law

- 公共包模板定义字段与 Accumulate. 无字段请求只激活槽位 次数累加 离散记录按到达顺序追加.
- BBBEquipmentInputState.h 定义公共输入状态 槽位与编译期成员指针映射. 每个槽位只有 bActive 和 Data.
- 各实例的具体包按公共包目录一一对应 使用 CRTP 继承公共字段 声明为 final 并实现 IsValid CanApply Apply.
- 解析时只为激活的公共槽位构造具体包 立即检查和应用 不重复入槽或合并.
- 实例专属输入包独立实现 Accumulate IsValid CanApply Apply.
