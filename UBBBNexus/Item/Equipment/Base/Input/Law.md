# Equipment Input Base Law

- 每个装备输入包必须在自身类型中显式实现 Accumulate、IsValid、CanApply、Apply 四个方法. 公共包、由公共包构造的具体包和实例专属包都遵守此规则.
- Accumulate 只合并包内数据. 无字段请求使用空实现 次数累加 离散记录按到达顺序追加. 具体包可以在自己的方法中复用公共包的合并规则.
- 公共包的 IsValid 检查字段格式. 公共包不直接写入实例动作黑板 因此 CanApply 返回 false 并为 Apply 提供带注释的空实现.
- BBBEquipmentInputState.h 定义公共输入状态 槽位与编译期成员指针映射. 每个槽位只有 bActive 和 Data.
- 具体包按公共包目录一一对应 使用 CRTP 继承公共字段 声明为 final. 具体包与专属包自行检查数据和动作许可 并由 Apply 写入对应的黑板状态.
- ParseProcessor 先读取激活的公共槽位 再构造具名的具体包 最后调用 ApplyInput. 无字段请求只读激活标记. 专属包直接解析.
- 公共包只在提交时合并一次. 构造具体包后不重复合并 不再次入槽 不执行两轮解析.
