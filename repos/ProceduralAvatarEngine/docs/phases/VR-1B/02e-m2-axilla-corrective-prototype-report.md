# PAE-M2-AXILLA-POSE-CORRECTIVE-PROTOTYPE-01 — 腋窝姿态空间 Corrective 原型报告

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `a8d340e`
- 授权：HOST_IMPLEMENTATION（WP4 host 白名单 `wp4_axilla_corrective_*`；未动 app/native/Android/JNI/LegacyRigV1/UBO/64B/PAHT v3/生产蒙皮/wp4_skin.cpp/weights/rig/JointResolver/M6/DQS）
- 工作流：engineering-round + geometry-visual（主）+ rig-skinning（辅）；未新增 Skill
- 工具：`tools/human-template-poc/host/src/wp4_axilla_corrective_main.cpp`（`pae_wp4_axilla_corrective`）
- 状态：**IMPLEMENTED + NEGATIVE RESULT**（原型可运行、有 Before/After 图与数据；H3 平滑松弛场未达验收）；**VISUAL PENDING**（负责人）
- 证据：`evidence/m2-axilla-corrective-01/`（36 图重压缩 + axilla-corrective.csv / axilla-summary.md / run.log）

## 1. 实现（WP-01/02）

`AxillaPoseSpaceCorrective` 独立 post-LBS 实验层（**不修改 LBS 基准**）：
- 固定测量 Mask：shoulder_axilla L/R 半径 0.075（**永不移动**）；扩展邻域 0.105。
- 解剖局部控制场：腋窝皱褶中心（肩关节内下偏移），影响半径 0.065，余弦 falloff（rest 几何定义，姿态无关）。
- 松弛方向：内下（朝躯干中线），L/R 镜像。
- 外展驱动：smoothstep(60°,130°)；bind（0°）激活=0。
- 单一幅度参数确定性扫描：0/5/10/15/20/25/30 mm。
- 同 base mesh/rig/joint/weights/pose/mask/camera 的 Before/After。

## 2. 实测（WP-03，10 项指标）

| 外展 | baseline edgeMax | 最佳 corrective edgeMax | 变化 | P99 | 翻面率 | 自交 | mask外位移 |
|---|---|---|---|---|---|---|---|
| 90° | 12.75 | 12.75（amp0）| 无改善 | 9.02→9.03 微升 | 0.125→0.125 | 126→130 微升 | 0→6.45mm |
| 120° | 15.26 | 15.26 | 无改善 | 10.72→10.76 微升 | 0.167→0.174 | 268→270 | 0→15.48mm |
| 150° | 16.74 | 16.74 | 无改善 | 11.70→11.73 微升 | 0.208→0.222 | 248→250 | 0→16.38mm |
| 180° | 17.07 | 17.07 | 无改善 | 11.88→11.90 | 0.222→0.243 | 1128→1122 | 0→16.38mm |

所有幅度下 edgeMax **不降反微升**；P99 微升；翻面率微升；mask 外位移随幅度增大。Bind recovery ≈ 0（激活=0）。L/R 对称（镜像位移）。

## 3. 验收判定（WP-04）：未通过

| 准则 | 要求 | 实测 | 判定 |
|---|---|---|---|
| edgeMax ↓≥25%（90/120/150） | ≥25% | 0%（微升） | **FAIL** |
| P99 不恶化 | ≤baseline | 微升 | FAIL |
| 翻面率不高于 baseline | ≤ | 微升 | FAIL |
| 自交不增加 | ≤ | 微升/持平 | FAIL |
| 扩展邻域无新拉伸峰 | 无 | expEdgeMax 随 amp 升 | FAIL |
| mask 外顶点不变 | 0 | 达 16mm | FAIL |
| Bind 保持 | ≈0 | ≈0 | PASS |

## 4. 机理（为何失败）

最坏边 va=8315（upper_arm 0.69+shoulder 0.31）↔ vb=8336（spine.02 1.00）位于测量 Mask 边界附近，两点到皱褶中心距离相近（falloff≈0.6）。**平滑位移场让相邻顶点几乎一起移动**，不改变 va-vb 的**相对**位移，故局部边拉伸不变。要降低相对拉伸需位移**梯度**（把臂侧顶点比躯干侧拉回更多），但那会在邻域制造压缩/折叠（扩展邻域指标已显示问题转移）。

**结论**：固定拓扑下，加平滑松弛场无法消除臂/躯干边界的几何拉伸。这与 02c"几何本质（rigid>blend）"、02d"H1/H2 运动分配证伪"一致——问题需要**真正的皮肤松弛空间（拓扑）**，而非位移场或运动重分配。

## 5. 停止规则触发 → H4 规格

按任务书 WP-04：有限幅度搜索（7 档）后 H3 无法同时改善边拉伸/穿透/视觉 → **停止 H3 调参**，输出 H4 结构化腋窝松弛拓扑实施规格。不返回 H1/H2，不再增泛化诊断。

### M2-AXILLA-SLACK-TOPOLOGY-01（H4，后续独立任务规格）

- **目标**：在腋窝区域增加结构化皮肤松弛（额外环线/局部细分+松弛量），使臂/躯干边界在外展时有真实材料覆盖间隙，降低峰值边拉伸与穿透。
- **与 M6 细分负结果的区别**：M6 证明**统一**细分不改善手指穿透（几何干涉与分辨率无关）；H4 是**局部结构化**拓扑改变（增加松弛空间/改变环线走向），不是统一加密。需先验证局部拓扑改变能否提供松弛。
- **方法候选**：(a) 腋窝局部插入环线增加周向松弛；(b) 腋窝皱褶处局部网格重构（改变顶点分布使边界边更短/更多）；(c) 解剖驱动的腋窝松弛瓣。
- **白名单**：`tools/human-template-poc/host/src/wp4_axilla_topology_*`（host）；不动生产模板/PAHT v3/Android。
- **验收**：固定测量 Mask（与本轮一致）edgeMax ↓≥25%、P99 不恶化、翻面率不升、自交不增、扩展邻域无新峰、bind 保持、拓扑闭合/流形。
- **授权**：HOST_IMPLEMENTATION，独立轮；不与 DQS/M6 混改。
- **风险**：局部拓扑改变需重生成权重；可能引入新的非流形/边界；需拓扑质量检查。

## 6. 回归（WP-05，Fail-Closed 编排器）

build 0 警告；WP3 33/33；WP4 30/30（pose-frame 不退化）；Human Template 65/65；CTest 22/22；生产路径零 diff；PAHT v3 哈希不变（d3bcbbe…）；LegacyRigV1 零改动；M6 细分负结果未覆盖。

## 7. 交付清单

1. 可编译 Host 工具 ✓ 2. 可重复 Corrective 参数（幅度扫描+控制场参数）✓ 3. Before/After Clay ✓ 4. Before/After Wireframe ✓ 5. Axilla Closeup ✓ 6. 区域指标 CSV ✓ 7. Build/Test/Run Logs ✓ 8. 技术报告 ✓ 9. 视觉验收对象（待负责人）✓ 10. H4 后续规格 ✓

## 8. 状态

`M2_AXILLA_CORRECTIVE_PROTOTYPE = IMPLEMENTED / NEGATIVE RESULT`。`M2_DEFORMATION_QUALITY` 仍 TECHNICAL PARTIAL。下一步：负责人审查负结果与图，授权 **H4 M2-AXILLA-SLACK-TOPOLOGY-01**（肩部真正出路）；DQS（肘膝）/M6（手指）仍独立后续。