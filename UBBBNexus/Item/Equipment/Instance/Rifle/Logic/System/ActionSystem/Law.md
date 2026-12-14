# Rifle Action System Law

- 系统根只按固定顺序调度本领域处理器
- 系统根在栈上组装本领域的本次 Context 并调度处理器 不跨帧持有 Context
- DomainData 只保存 B DomainData/States 只保存 A
- B 直接私有持有 A 并提供对应 const 读取方法
- 持久状态由显式 friend 处理器通过 RuntimeData 访问
- 装备请求先于身份分支处理. 控制端按动作许可、换弹、主动作的顺序更新. 镜像只处理收到的变化.
- 换弹开始、完成和中断由 ReloadProcessor 维护. 动作层自行记录已处理序号 不依赖动画播放记录.
- 两条路径最后统一清理本轮动作请求 不清理留给下轮解析的输入槽位.
