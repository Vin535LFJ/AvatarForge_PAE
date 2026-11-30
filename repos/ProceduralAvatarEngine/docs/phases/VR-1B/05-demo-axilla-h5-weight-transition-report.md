# PAE Demo 腋窝变形专项 — H5 权重过渡带加宽（部分改善，真机验证）

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `b3030f3`（Demo B 已入库）
- 任务：攻举臂腋窝身体塌陷（负责人裁决）· 状态：**IMPLEMENTED / PARTIAL IMPROVEMENT**（度量改善，极端姿态视觉间隙仍在）
- 设备：nunai_max（Mali-T860，GLES 3.2）

## 1. 根因（沿用 02c 诊断，VERIFIED）

腋窝塌陷 = 臂/躯干**权重边界**（upper_arm/shoulder ↔ spine.02 相邻 ~6mm 边）在大外展下的**几何固有拉伸**。关键判据 **rigid > blend**：纯主导骨刚性蒙皮拉伸 > LBS 混合 → LBS 混合在缓解而非制造问题。拓扑审计确认 PAHT 腋窝拓扑干净（连续四边形流），非拓扑缺陷。

## 2. 已证伪路线（不再试）

肩关节中心偏移（v2.2，测量掩码假象）、H1/H2 单轴肩胛运动分配、H3 平滑 post-LBS 位移场、统一细分（H4）、锐化权重、DQS 治肩（肩部无体积损失，药不对症）。详见 VR-1B/02c–02f + wp4-host-rig-01/04。

## 3. H5 方案（未试方向，与 rigid>blend 证据一致）

**加宽臂/躯干权重过渡带**：对肩腋窝球形邻域（半径 0.20m）内的顶点做 Top-4 权重扩散（每轮向邻居权重均值混合 α=0.5，16 轮），分散边界拉伸。区域限定 → 肘/膝/手权重保持锐利。

- 实现：`HumanTemplateRigAdapter.cpp::diffuseAxillaWeights`，在 `buildDynamicHumanMesh` 权重重映射后调用。**纯加法运行时平滑**；PAHT 资产与其权重零改动，冻结契约（UBO[22]/64B/JNI/mode-3/4）零 diff。
- 衣服权重从最近 body 顶点转移 → 自动继承平滑后的权重。

## 4. 度量结果（宿主确定性 probe）

`evidence/demo-b/host-axilla-h5-diffusion.txt`（90° 外展，左腋窝最坏边拉伸比）：

| 扩散轮数 | 最坏边拉伸 | 左腕顶高 |
|---|---|---|
| baseline | 12.318× | — |
| iter4 | 10.617× | 1.630 |
| iter12 | 9.301× | 1.630 |
| iter24 | 8.277× | 1.630 |

- **12.318× → 8.277×（32.8% 降低）**，单调改善；腕高 1.630 不变（举臂幅度/定义保留）。
- 集成版（16 轮区域限定）无回归：衣服变形 0.256m≈body 0.302m、杂散顶点 0、躯干腰部全覆盖（exposed=0）。

## 5. 真机视觉（诚实结论）

合成举臂 75°：腋窝**仍有可见间隙**。度量改善 33% 但极端姿态的几何固有拉伸未消除——与 02c"硬限制"结论一致。H5 是**部分改善**，非完全修复。bind 姿态外观正常（连续衣发脸）。

## 6. 剩余未试方向（更高成本研究，需独立授权）

- **纯局部腋窝松弛瓣/插环线**（不叠加统一细分）：H4 证明 slack 本身单调有效，失败在统一细分惩罚；不细分的局部拓扑重构未试。
- **解剖精确肩胛胸壁复合运动 + 重生成权重**（非单轴）：02d 只证伪简单单轴形式。
- 姿态限位（产品策略，回避而非修复）。

## 7. 证据

`evidence/demo-b/`：host-axilla-h5-diffusion.txt（H5 扫描）、host-appearance-probe.txt（衣服/腰部确定性验证）、images/appearance-bind.png、appearance-arms-synthetic.png、appearance-video-driven.png。