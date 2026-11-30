# M2-AXILLA-SLACK-TOPOLOGY-01 — 腋窝结构化松弛拓扑实验报告（H4，负结果）

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `47284e9`
- 授权：HOST_IMPLEMENTATION（WP4 host 白名单 `wp4_axilla_topology_*`；未动 app/native/Android/JNI/LegacyRigV1/UBO/64B/PAHT v3/生产模板/生产蒙皮/DQS）
- 工具：`tools/human-template-poc/host/src/wp4_axilla_topology_main.cpp`（`pae_wp4_axilla_topology`）
- 状态：**IMPLEMENTED + NEGATIVE RESULT**（相对 baseline 未达验收）；**VISUAL PENDING**（负责人）
- 证据：`evidence/m2-axilla-slack-topology-01/`（6 图重压缩 + axilla-topology.csv / summary / run.log）

## 1. 方法

H4 结构化松弛拓扑（区别于 H3 平滑位移场、M6 统一细分无松弛）：
- 均匀 1-level 4-way 细分（13,380→53,514 顶点，保流形无 T-junction）。
- 腋窝局部 rest 法向松弛：皱褶中心余弦 falloff，内凹褶皱提供额外材料，幅度扫描 0/2/5/8/12 mm。
- 细分网格重生成 Region 权重（小松弛复用权重，已记录近似）。
- 固定测量 Mask（半径 0.075，永不移动）；Before/After 对比原始网格 LBS baseline。
- slack=0 为纯细分对照。

## 2. 实测（固定 Mask，腋窝.L）

| 外展 | baseline edgeMax | 纯细分 edgeMax | subdiv+slack 最佳 | 最佳 slack |
|---|---|---|---|---|
| 90° | 12.75 | 24.53 | 13.69 | 12mm |
| 120° | 15.26 | 29.70 | 16.40 | 12mm |
| 150° | 16.74 | 32.84 | 18.00 | 12mm |

P99（150°）：baseline 11.70 → subdiv+slack 12.22（恶化）。自交（150°）：baseline 248 → subdiv 518–534（细分分辨率效应，与 M6 一致）。

## 3. 验收判定：未通过

| 准则 | 要求 | 实测 | 判定 |
|---|---|---|---|
| edgeMax 相对 baseline ↓≥25% | ≤12.56（150°） | 最佳 18.00 > 16.74 | **FAIL** |
| P99 不恶化 | ≤11.70 | 12.22 | FAIL |
| 自交不增加 | ≤248 | 518+（分辨率效应） | FAIL |

## 4. 机理（关键发现）

1. **纯细分恶化峰值边界边比**：均匀细分把短边界边（va-vb rest 6mm）再分裂，新子边在权重边界处梯度更陡，峰值 edgeMax 反升（16.74→32.84）。这与 M6"统一细分非解"一致并扩展。
2. **slack 单调有效但不敌细分惩罚**：在细分网格上，内凹松弛随幅度单调降低 edgeMax（32.84→18.00），证明松弛确实提供材料、缓解拉伸——**但细分引入的惩罚更大**，净效果仍差于原始网格。
3. **结论**：细分+松弛路线无法超越 baseline。腋窝拉伸的根源是**臂/躯干权重边界**（va upper_arm 0.69 ↔ vb spine.02 1.00 相邻），细分不改变该边界本质。

## 5. 停止规则触发

按任务书：有限 slack 扫描（5 档）后 H4 无法相对 baseline 改善 → **停止细分+松弛调参**，如实报负结果。不返回 H1/H2/H3，不再增泛化诊断。

## 6. 收敛后的方向建议（供负责人决策，非本轮实施）

肩腋窝问题经 H1（运动分配）/H2（限位）/H3（平滑位移场）/H4（细分+松弛）四路实测均不能相对 baseline 改善峰值拉伸。证据共同指向：**臂/躯干权重边界的几何拉伸是当前权重分布 + 固定拓扑下的固有结果**。可能的真正出路（需独立设计/授权）：
- **权重过渡区重构**：在臂/躯干间建立更宽的平滑过渡带（非锐化），分散边界拉伸；需验证不引入折叠。
- **姿态限位作为产品策略**：自然动作限制盂肱外展（真实人体 >90° 由肩胛胸壁复合运动承担，非纯盂肱 150°）；接受极端姿态的固有拉伸。
- **解剖精确肩胛胸壁复合运动 + 重生成权重**（成本高，02d 已证简单单轴分配无效）。
- 肘膝（DQS 体积损失）与手指（M6 指间分离）是**不同性质**问题，不受肩部负结果影响，仍可独立推进。

## 7. 回归（Fail-Closed 编排器）

build 0 警告；WP3 33/33；WP4 30/30（pose-frame 不退化）；HT 65/65；CTest 22/22；生产零 diff；PAHT v3 不变；M6/H3 负结果未覆盖。

## 8. 状态

`M2_AXILLA_SLACK_TOPOLOGY = IMPLEMENTED / NEGATIVE RESULT`。`M2_DEFORMATION_QUALITY` 仍 TECHNICAL PARTIAL。肩部四路（H1–H4）实测均负，问题收敛到权重边界几何本质；下一步方向需负责人决策（权重过渡区重构 / 姿态限位 / 解剖复合运动），或转向肘膝 DQS / 手指 M6 独立问题。