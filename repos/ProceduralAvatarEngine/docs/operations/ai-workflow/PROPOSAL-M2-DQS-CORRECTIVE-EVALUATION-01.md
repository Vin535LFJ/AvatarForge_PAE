# 提案：M2-DQS-CORRECTIVE-EVALUATION-01（研究，待授权）

- 状态：PROPOSED / NOT AUTHORIZED · 本轮不实施
- 来源：PAE-WORKFLOW-ACCEPTANCE-01 §9 · 证据：M2 极端姿态（肘窝面积比 0.72、膝 0.67、肩外展腋窝拉伸 12.7×）

## 需求规格
- REQ-DQS-01：独立评估 LBS / DQS / Corrective 在**肘膝体积损失与复杂扭转**中的表现。
- 验收：固定网格/权重/姿态/相机下，三种方法的体积保持、翻面、自交、边拉伸对照数据；明确各自适用边界。
- 非目标：不夸大 DQS 为万能；**DQS 不自动解决指间穿透**（几何问题，归 M6）；不与手指拓扑实验混合。

## 实验计划（独立研究 WP）
1. 查 LBS 已有证据（M2/WP4 报告）。
2. 区分体积损失（DQS 擅长）vs 翻面/穿透（几何）。
3. 实现/引入 DQS 蒙皮对照（host），同权重同姿态。
4. Corrective（姿态空间变形）小样评估。
5. 肘/膝/肩扭转对照表 + 图；负结果保存。

## 白名单
`tools/human-template-poc/host/src/wp4_dqs_*`（host 研究）；不动 Android/生产蒙皮默认。

## 授权
研究需 HOST_IMPLEMENTATION 授权；DQS 进生产需另行决策。停止条件：超白名单/需改生产 skinning/与 M6 混淆。

## 与 M6 边界
DQS/Corrective 解决体积损失/扭转；指间穿透归 M6-FINGER-SEPARATION-02。两条独立，不混入本轮治理。