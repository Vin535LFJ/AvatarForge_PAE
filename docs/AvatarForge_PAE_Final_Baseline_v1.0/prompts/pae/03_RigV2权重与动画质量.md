# Prompt F4｜PAE RigV2、Weights、Animation 与 Deformation QA

## 前置条件

F1 静态新脸 Runtime Gate 已通过；本机基线和兼容边界已经确认。

## 目标

把 PAE 从静态人体绘制推进到真正可变形、可动画的角色。先审计，不得把研究代码或声明字段当成生产功能。

## 审计

- RigV2 实际骨架、层级、命名、bind pose 和数据格式；
- 权重生成/存储/归一化/影响骨骼限制；
- CPU/GPU skinning 代码路径和差异；
- LegacyRigV1 的 BoneId 0–21、UBO[22]、64B pack、JNI ABI；
- 当前肩部拉伸和其它关节问题的复现资产/测试；
- CharacterSpec/AvatarForge 接口需要的最少 Rig 信息。

## 交付

- 明确 RigV2 与 LegacyRigV1 的兼容策略；
- 稳定的 bind pose 和骨骼矩阵验证；
- 权重检查器：每顶点权重和、无效骨骼引用、未绑定点、极端权重；
- CPU/GPU parity 数值测试；
- 肩/肘/髋/膝/腕/踝动作姿态集合；
- 简单基础动画播放和循环；
- 固定姿态图、变形量度和设备性能。

## 约束

不随手重写 Renderer 或 Runtime Package；不为了新 Rig 破坏 legacy ABI；不把 20-bone core 设计宣称为已完成。先输出文件白名单、方案、测试标准和回滚计划，等待批准后实现。结束后停止。
