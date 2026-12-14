# Rifle Animation System Law

- 系统根只按固定顺序调度本领域处理器
- 系统根在栈上组装本领域的本次 Context 并调度处理器 不跨帧持有 Context
- DomainData 只保存 B DomainData/States 只保存 A
- B 直接私有持有 A 并提供对应 const 读取方法
- 持久状态由显式 friend 处理器通过 RuntimeData 访问
- 系统根依次调度姿势、装备表现、换弹动画和快照发布.
- ReloadAnimationProcessor 观察换弹状态和序号 同一动作只触发一次角色与装备蒙太奇. 只写本领域观察记录.
