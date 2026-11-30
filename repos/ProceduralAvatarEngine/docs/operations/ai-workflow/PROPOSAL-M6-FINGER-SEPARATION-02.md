# 提案：M6-FINGER-SEPARATION-02（DESIGN_ONLY，待授权）

- 状态：PROPOSED / DESIGN PENDING · 本轮不实施
- 来源：PAE-WORKFLOW-ACCEPTANCE-01 §9 · 证据：M2 坐标审计（fist 自交 130→1088）+ M6 细分负结果（07a）

## 需求规格
- REQ-M6-02：解决握拳/指屈的**指间几何穿透**（真实干涉，非坐标/细分能解）。
- 验收：自然握拳（MCP/PIP/DIP 生理角度）下指间自交显著下降；翻面率下降；权重纯度保持；0 非流形；确定性。
- 非目标：不靠单纯细分加密（已证非解）；不引入 DQS（独立提案）。

## 实验计划（独立 Host WP）
1. 手掌/手指结构化拓扑分析（指节环线、指间间隙）。
2. 指间分离拓扑设计（改变指间相对位置/体积，而非加密）。
3. FingerId 约束权重（传递保留区域+手指身份，避免纯度下降）。
4. 自然握拳角度（MCP/PIP/DIP）+ 关节限位。
5. Before/After 固定 Mask/相机/姿态；逐指自交/翻面率/纯度对照。

## 白名单
`tools/human-template-poc/host/src/wp6_*`（host 研究）；**不动** Android/PAHT v3/生产网格分发。

## 授权
DESIGN_ONLY 起步；实施需 HOST_IMPLEMENTATION 授权。停止条件：超白名单/需改生产模板/需 DQS（转独立提案）。

## 与 DQS 边界
指间穿透是几何问题，DQS 不自动解决；本提案专注几何分离+限位+权重身份。