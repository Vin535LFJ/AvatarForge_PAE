# Scenario A 工件 — 需求 Intake 实例（真实生成，未编码）

输入："为 PAE 增加一种新的人体参数。"（示例：上臂围 upperArmCircumference）
Skill：pae-project-development · Workflow：new-feature-workflow.md
生命周期：EL-01 → EL-02 → EL-03 → EL-04 → EL-06 → EL-07 → EL-08（**未进入 EL-09 编码**）

## EL-01 Intake
- REQ-ID：REQ-WA-DEMO-A（演示）
- 意图：新增上臂围语义参数，纳入 M1 形态参数化。
- 约束：仅 Host 研究白名单；不动 Android/PAHT v3；单变量。
- 初始授权：DESIGN_ONLY（演示，未获实施授权）。

## EL-02 Analysis（真实读取权威）
- 读 MASTER-PLAN：形态参数化属 M1（WP3-R2 求解器已 IMPLEMENTED）。
- 读 wp3_measure.h：现有 8 项语义测量不含上臂围 → 新参数需扩展测量与 target 映射。
- 读 known-failures：armShape 处于零空间（WP3-R2 可辨识性注记）→ 新参数须纳入目标约束才可辨识。
- HYPOTHESIS：上臂围可由 armShape target + 区域约束权重表达；待实验证实。

## EL-03 Specification
- 验收准则：给定目标上臂围，求解器恢复 rms < 1%；不可达显式标记；0 翻面；确定性。
- 追踪链：REQ-WA-DEMO-A → M1/WP3 → 测量扩展 task。

## EL-04/06/07/08 分解
- Phase：M1（沿用 MASTER-PLAN，不另建路线）。
- WP：WP3-EXT-ARM（输入：base mesh+targets；输出：扩展测量+求解；白名单：tools/human-template-poc/host/src/wp3_*；测试：known-solution/holdout/unreachable；停止：超白名单/需改 PAHT）。
- Task：T1 测量扩展 → T2 target 映射 → T3 求解器纳入约束 → T4 负向测试。每 Task 前置/验证命令/通过准则。

## 结论
工作流正确引导：Intake→规格→阶段归属→WP→Task→验收准则，**未直接编码**。实施需另行授权（本轮 DESIGN_ONLY）。