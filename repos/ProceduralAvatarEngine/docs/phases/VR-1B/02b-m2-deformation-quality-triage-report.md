# M2-DEFORMATION-QUALITY-TRIAGE-02 — 全身 22 姿态区域级缺陷归因报告

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `8928d6a`
- 授权：RESEARCH_ONLY（只读 + Host 测量，未改生产代码/Android/PAHT v3/蒙皮默认）
- 工具：`tools/human-template-poc/host/src/wp4_triage_main.cpp`（WP4 host 白名单）
- 状态：**VERIFIED**（22 姿态 × 14 区域真实测量）；修复假设待后续独立实验验证
- 证据：`evidence/m2-triage-02/`（24 图重压缩 + triage.csv / global.csv / region-triage.md / run.log）

## 1. 方法

同一 base mesh（13,380 顶点）+ Full92 rig + Region 权重，对 `poseSuite()` 全部 22 姿态蒙皮，逐姿态计算：
- 全局：翻面、边拉伸 P99/max、体积比、自交对（PAE `detectSelfIntersections`）。
- 逐区域（肩腋窝/肘/腕/髋腹股沟/膝/手指/脚趾 × L/R = 14）：翻面**率**、边拉伸 P99/max、面积比、最小法线点积、**区域级自交定位**（自交样本映射到区域掩码）、权重纯度。

归因阈值（明示）：纯度<0.90→绑定；自交>0 且纯度≥0.90→几何干涉；面积比<0.85 且自交=0→LBS 体积损失（DQS 候选）；边 max>2→关节放置/LBS 拉伸。

## 2. 关键发现（实测）

**权重不是问题**：全局 unbound=0、crossSideMass=0、farBound=0；逐区域纯度 0.989–1.000。排除绑定污染。

| 区域 | 纯度 | 最坏翻面率(姿态) | 最大边拉伸(姿态) | 最小面积比(姿态) | 最大自交(姿态) | 主导因素 |
|---|---|---|---|---|---|---|
| shoulder_axilla L/R | 0.989/0.990 | 0.208 (arms_raised) | **16.74× (arms_raised)** | 1.000 | 124 (arms_raised) | 几何干涉 + 极端拉伸 |
| elbow L/R | 1.000 | 0.601 (arms_raised) | 1.31 (elbow_90) | **0.652 (elbow_120)** | 0 | LBS 体积损失 |
| knee L/R | 1.000 | 0.222 (basic_squat) | 1.02 | **0.608 (basic_squat)** | 0 | LBS 体积损失 |
| fingers L/R | 1.000 | 0.772 (arms_raised) | 3.96 (fist) | 0.941 (fist) | 100/256 (finger_curl/fist) | 几何干涉（指间） |
| wrist L/R | 1.000 | 0.931 (arms_raised) | 4.54 (wrist_extension) | 0.998 | 16 (wrist_flexion) | 几何/LBS 折叠（需细查） |
| toes L/R | 1.000 | 0.582 (basic_squat) | 1.19 | 1.000 | 0 | LBS 折叠 |
| hip_groin L/R | 1.000 | 0.000 | 1.00 | 1.000 | 0/3 (basic_squat) | 基本 OK（R 轻微干涉） |

全局最坏姿态：arms_raised 3124 翻面/248 自交；fist 926/1088；elbow_120 1492/0；basic_squat 1487/184；one_arm_raised 1562/124。

## 3. 三类问题分离（核心结论）

**A. 肩部/腋窝/举臂（最高优先级诊断）**
- arms_raised 腋窝边拉伸 **16.74×** + 自交 124 + 翻面率 0.208。这是大范围姿态质量問題：举臂 150° 时腋窝皮肤被极度拉伸并穿透。
- 归因：几何干涉 + 关节放置/LBS 拉伸（纯度 0.99 排除绑定）。**不能假设 DQS 解决**——16.74× 拉伸是皮肤随关节运动的几何问题，DQS 主要改善体积损失而非这种极端拉伸/穿透。
- 修复假设（待验证）：肩关节中心放置 + 腋窝权重梯度 + 结构化拓扑/碰撞感知姿态限位；验证 edgeMax 与 selfInt 下降。

**B. 肘/膝体积损失（DQS/Corrective 评估对象）**
- elbow_120 面积比 **0.652**（35% 损失）、basic_squat 膝 **0.608**（39% 损失），自交=0。
- 归因：纯 LBS 体积损失（无穿透），正是 DQS 擅长的场景。
- 修复假设：LBS/DQS/Corrective 对照，验证面积比恢复；DQS 不进生产默认。

**C. 手指穿透（M6 几何）**
- fist 自交 1088（指区 100–256/侧）、finger_curl 318；纯度 1.000。
- 归因：正确运动学暴露的真实指间几何干涉（与坐标审计一致）。
- 修复假设：M6 指间分离拓扑 + FingerId 约束权重 + 自然握拳角度 + 关节限位；**非细分**（已证非解）。

## 4. DQS-vs-M6 排序建议

- LBS 体积损失区域（DQS 候选）：**4**（肘 L/R、膝 L/R）。
- 几何干涉区域（M6/拓扑）：**7**（肩 L/R、腕 L/R、指 L/R、髋 R）。
- **建议顺序**：
  1. 肩部/举臂（A）优先深入诊断——影响范围最大（arms_raised 3124 翻面、16.74× 拉伸），且既非纯 DQS 也非纯 M6，需关节放置+权重+拓扑综合。
  2. M6-FINGER-SEPARATION-02（C）——手指几何明确，独立 Host 实验。
  3. M2-DQS-CORRECTIVE-EVALUATION-01（B）——肘膝体积损失，独立 Host 对照。
- **A/B/C 必须分轮**：不在同一轮同时改蒙皮算法与手部拓扑；肩部综合方案需先单独设计。

## 5. 边界与未解决

- 生产路径零 diff；未引入 DQS；未改蒙皮默认/PAHT v3/Android。
- wrist 分类为几何（因区域映射 Hand），但其主问题可能是 LBS 折叠/拉伸，需后续细查（掩码含部分手指）。
- 修复假设均为**待验证**，非已确认；后续实验须固定 Mask/相机/姿态对照。
- 区域自交基于 256 采样上限定位，绝对数可能低估；翻面率/面积比为精确测量。

## 6. 状态

`M2_DEFORMATION_QUALITY_TRIAGE = VERIFIED`（归因完成）。`M2_DEFORMATION_QUALITY` 仍 TECHNICAL PARTIAL。下一步由负责人据本归因授权 A/B/C 独立实验。