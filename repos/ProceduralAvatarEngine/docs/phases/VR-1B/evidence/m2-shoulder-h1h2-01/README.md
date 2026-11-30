# M2-SHOULDER-H1H2-VERIFY-01 证据（负结果）

- 生成：2026-11-29 · 基线 HEAD `55219a9` · RESEARCH_ONLY（仅改测试姿态输入）
- 工具：`tools/human-template-poc/host/src/wp4_shoulder_h1h2_main.cpp`（`pae_wp4_shoulder_h1h2`）
- 运行：`pae_wp4_shoulder_h1h2 --data <makehuman>/makehuman/data --repo <assets> --out <out>`，exit 0，4 目标角 × 5 配置。

## 内容

- `data/h1h2.csv`：target × config 全指标（ua/clav/scap 角、腋窝翻面/率、edgeMax/P99、areaRatio、自交、wristY_L）。
- `data/h1h2-summary.md`：逐目标角 Before/After 表。
- `data/run.log`：运行日志。
- `images/`：20 张（t150/t180 × 5 配置 × clay/axilla），无损重压缩（10.86 MB→0.30 MB，像素往返校验）。

## 关键负结果

同等抬臂（H1_clav10_scap20 wristY 0.904 ≈ before 0.897）下 edgeMax 16.74→29.80、areaRatio 1.292→1.526 恶化。H1/H2 简单运动分配证伪峰值拉伸改善；自交可降但有代价。机制：肩胛旋转扭转腋窝皮肤相对躯干边界（vb spine.02=1.00 不受肩胛影响）。