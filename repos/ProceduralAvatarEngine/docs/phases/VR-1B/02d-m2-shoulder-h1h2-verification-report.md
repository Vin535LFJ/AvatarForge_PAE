# M2-SHOULDER-H1H2-VERIFY-01 — 肩胛/锁骨运动分配 + 姿态限位验证报告（负结果）

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `55219a9`
- 授权：RESEARCH_ONLY（WP4 host 白名单；仅改测试姿态输入，未动生产 rig/权重/蒙皮/Android，未引入 DQS）
- 工具：`tools/human-template-poc/host/src/wp4_shoulder_h1h2_main.cpp`（`pae_wp4_shoulder_h1h2`）
- 状态：**VERIFIED（负结果）**——H1/H2 简单形式被证伪；假设不成立
- 证据：`evidence/m2-shoulder-h1h2-01/`（20 图重压缩 + h1h2.csv / h1h2-summary.md / run.log）

## 1. 假设与方法

- **H1**：肩胛胸壁节律——外展 >90° 由 clavicle/shoulder（肩胛）分担部分角度，降低纯盂肱角，应减少腋窝拉伸。
- **H2**：盂肱外展限位 ≤120°，超出由肩胛补偿。
- 方法：同一 base mesh + Full92 rig + Region 权重（**生产 rig 不变**），仅改测试姿态的旋转分配。clavicle/shoulder 用与 upper_arm 外展轴（az）最接近的局部轴（实测均为 axis 2, sign +1）。目标角 90/120/150/180 × 5 配置。腕高（wristY）验证抬臂可比性。

## 2. 实测（target 150°，关键对照）

| 配置 | upper_arm | clavicle | scapula | edgeMax | edgeP99 | areaRatio | 自交 | wristY_L |
|---|---|---|---|---|---|---|---|---|
| **before** | 150 | 0 | 0 | **16.74** | 11.70 | 1.292 | 248 | 0.897 |
| H1_clav10_scap20 | 105 | 15 | 30 | **29.80** | 20.99 | 1.526 | 218 | **0.904** |
| H1_scap30 | 105 | 0 | 45 | 27.00 | 18.66 | 1.473 | 212 | 0.858 |
| H1_scap50 | 75 | 0 | 75 | 32.63 | 22.44 | 1.508 | 66 | 0.801 |
| H2_limit120 | 120 | 0 | 30 | 23.71 | 16.43 | 1.427 | 356 | 0.879 |

其他目标角趋势一致（90/120/180 见 CSV）：H1/H2 的 edgeMax 均**高于** before。

## 3. 结论：H1/H2 简单形式被证伪

- **同等抬臂下拉伸恶化**：H1_clav10_scap20 腕高 0.904 ≈ before 0.897（抬臂可比），但 edgeMax **16.74→29.80**、areaRatio 1.292→1.526。运动分配**没有**减少峰值拉伸，反而显著恶化。
- **H2 同样恶化**：t150 edgeMax 23.71、自交 356（均差于 before）；t180 edgeMax 30.58 vs 17.07。
- **自交可降低但有代价**：H1_scap50 自交 248→66，但 edgeMax 32.63 且腕高 0.801（抬臂不足，非公平对照）。

## 4. 机制解释（与诊断一致）

02c 诊断已证：拉伸是**几何本质**（rigid 24.09× > blend 16.74×），最坏边跨臂/躯干权重边界（va upper_arm/shoulder ↔ vb spine.02=1.00）。
- 旋转 shoulder.L（肩胛）带动腋窝皮肤（0.588 绑 shoulder.L），但最坏边的躯干端 vb 绑 spine.02（不受肩胛旋转影响）。肩胛旋转反而**扭转**腋窝皮肤相对躯干边界，制造更大峰值拉伸。
- 单纯把角度从 upper_arm 移到 clavicle/shoulder **不消除臂/躯干几何间隙**，故不解决拉伸。这与"关节中心偏移单独不足"的负结果一致。

## 5. 方法学局限（如实）

- clavicle/shoulder 用 axis 2 近似外展轴，**未必复现真实肩胛胸壁 3D 上旋**（真实节律含上旋/后倾/外旋复合运动）。简单单轴分配可能方向不精确。
- 部分配置腕高低于 before（H1_scap50），非完全同等抬臂；但 H1_clav10_scap20 腕高可比，其恶化结论有效。
- 权重按 rest 姿态生成，大幅肩胛旋转暴露权重边界问题。

## 6. 修正后的建议

- **H1/H2 简单运动分配不作为肩部修复主路线**（已证伪峰值拉伸改善）。
- 肩部几何拉伸的根本出路转向 **H3 腋窝 corrective/pose-space 松弛** 或 **H4 腋窝结构化拓扑（增加环线/松弛量分散拉伸）**——直接处理皮肤几何，而非仅重分配关节运动。
- 若仍探索运动分配，需**解剖精确的肩胛胸壁复合运动模型**（非单轴），并重新生成权重；成本高，优先级低于 H3/H4。
- 姿态限位（H2）可作为**产品安全策略**（避免极端姿态）保留，但它不改善给定姿态的变形质量。
- B（DQS 肘膝体积）/C（M6 手指）仍独立轮；肩部 H3/H4 单独轮。

## 7. 边界与状态

- 生产路径零 diff；未引入 DQS；未改生产 rig/权重/蒙皮/PAHT v3/Android。
- 负结果保存（不掩盖）；修复假设 H1/H2 标记 **FALSIFIED（简单形式）**。
- `M2_SHOULDER_H1H2_VERIFY = VERIFIED (NEGATIVE)`。`M2_DEFORMATION_QUALITY` 仍 TECHNICAL PARTIAL。下一步由负责人授权 H3/H4（腋窝 corrective/拓扑）Host 研究。