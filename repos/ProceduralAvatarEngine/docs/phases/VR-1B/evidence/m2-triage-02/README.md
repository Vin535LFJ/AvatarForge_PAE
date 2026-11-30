# M2-DEFORMATION-QUALITY-TRIAGE-02 证据

- 生成：2026-11-29 · 基线 HEAD `8928d6a` · RESEARCH_ONLY
- 工具：`tools/human-template-poc/host/src/wp4_triage_main.cpp`（`pae_wp4_triage`）
- 运行：`pae_wp4_triage --data <makehuman>/makehuman/data --repo <assets> --out <out>`，exit 0，22 姿态 × 14 区域。

## 内容

- `data/triage.csv`：pose × region 全指标（vertices/faces/flipped/flipRate/edgeP99/edgeMax/areaRatio/minNormalDot/selfIntPairs/weightPurity）。
- `data/global.csv`：逐姿态全局（flips/edgeP99/edgeMax/volumeRatio/minNormalDot/selfIntPairs）。
- `data/region-triage.md`：区域汇总 + 主导因素 + 修复假设 + DQS/M6 排序信号。
- `data/run.log`：运行日志（22 姿态全局指标）。
- `images/`：24 张（12 个有缺陷区域 × clay/closeup，最坏翻面姿态），无损重压缩（13 MB→0.27 MB，像素往返校验）。

## 复现

同一 base mesh + Full92 rig + Region 权重；归因阈值见 region-triage.md 头部。区域自交基于 256 采样定位。