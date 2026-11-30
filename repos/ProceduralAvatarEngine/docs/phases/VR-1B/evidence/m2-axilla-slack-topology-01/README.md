# M2-AXILLA-SLACK-TOPOLOGY-01 证据（H4，负结果）

- 生成：2026-11-29 · 基线 HEAD `47284e9` · HOST_IMPLEMENTATION（WP4 host 白名单）
- 工具：`tools/human-template-poc/host/src/wp4_axilla_topology_main.cpp`（`pae_wp4_axilla_topology`）
- 运行：`pae_wp4_axilla_topology --data <makehuman>/makehuman/data --repo <assets> --out <out>`，exit 0，3 角度 × 5 slack。

## 内容

- `data/axilla-topology.csv`：angle × variant（baseline/subdiv-only/subdiv+slack）× slack 全指标（axEdgeMax/P99、flipRate、areaRatio、selfInt、verts）。
- `data/axilla-topology-summary.md`：逐角度 baseline vs 细分 vs 细分+松弛表。
- `data/run.log`：运行日志。
- `images/`：6 张（t150 × subdiv-only0/subdiv+slack8 × front-clay/axilla-clay/axilla-wire），无损重压缩（2.79 MB→0.12 MB，像素往返校验）。

## 关键负结果

纯细分恶化峰值边界边比（150° 16.74→32.84）；slack 单调降低细分网格 edgeMax（32.84→18.00@12mm）但不敌细分惩罚，净效果仍差于 baseline（18.00>16.74）。验收（相对 baseline ↓≥25%）未通过。根源：臂/躯干权重边界几何拉伸，细分不改变其本质。

## 回归

Fail-Closed round PASS：build 0 警告、WP3 33/33、WP4 30/30、HT 65/65、CTest 22/22、生产零 diff、PAHT 不变。