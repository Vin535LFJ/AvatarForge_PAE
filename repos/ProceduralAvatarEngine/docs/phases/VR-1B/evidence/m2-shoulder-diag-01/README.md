# M2-SHOULDER-ABDUCTION-DIAG-01 证据

- 生成：2026-11-29 · 基线 HEAD `8195370` · RESEARCH_ONLY
- 工具：`tools/human-template-poc/host/src/wp4_shoulder_diag_main.cpp`（`pae_wp4_shoulder_diag`）
- 运行：`pae_wp4_shoulder_diag --data <makehuman>/makehuman/data --repo <assets> --out <out>`，exit 0，9 姿态。

## 内容

- `data/shoulder-diag.csv`：逐姿态腋窝指标 + 最坏边 blend/rigid 拉伸 + 端点 id/主导骨。
- `data/worst-edge.md`：最坏边端点 rest 坐标 + 权重 + blend/rigid 解释。
- `data/selfint-pairs.md`：逐姿态自交区域对定位。
- `data/axilla-weights.md`：腋窝.L 权重分布。
- `data/joint-geometry.md`：肩峰 vs helper 质心 + 肱骨轴。
- `data/run.log`：运行日志。
- `images/`：18 张（9 姿态 × clay/axilla-closeup），无损重压缩（9.77 MB→0.28 MB，像素往返校验）。

## 关键发现

最坏边 va=8315（upper_arm.L 0.69+shoulder.L 0.31）↔ vb=8336（spine.02 1.00），跨臂/躯干权重边界；rigid（24.09×）> blend（16.74×）证明混合缓解拉伸，拉伸为关节运动几何本质。自交主导 shoulder-girdle × upper-arm。