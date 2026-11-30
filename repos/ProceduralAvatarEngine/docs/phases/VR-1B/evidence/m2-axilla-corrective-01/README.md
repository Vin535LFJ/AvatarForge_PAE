# PAE-M2-AXILLA-POSE-CORRECTIVE-PROTOTYPE-01 证据（负结果）

- 生成：2026-11-29 · 基线 HEAD `a8d340e` · HOST_IMPLEMENTATION（WP4 host 白名单）
- 工具：`tools/human-template-poc/host/src/wp4_axilla_corrective_main.cpp`（`pae_wp4_axilla_corrective`）
- 运行：`pae_wp4_axilla_corrective --data <makehuman>/makehuman/data --repo <assets> --out <out>`，exit 0，4 角度 × 7 幅度。

## 内容

- `data/axilla-corrective.csv`：angle × amplitude 全指标（axEdgeMax/P95/P99、flip/flipRate、areaRatio、expanded edgeMax、selfInt、maskOuter 位移、symEdgeMax_R、bindRecovery）。
- `data/axilla-summary.md`：逐角度 baseline vs 幅度扫描表 + 最佳幅度。
- `data/run.log`：运行日志。
- `images/`：36 张（t90/t120/t150 × amp0/15/25 × front-clay/3q-clay/axilla-clay/axilla-wire），无损重压缩（19.5 MB→0.59 MB，像素往返校验）。

## 关键负结果

平滑内下松弛场在所有幅度（0–30mm）下 edgeMax 不降反微升（150° 16.74→16.79），P99/翻面率微升，mask 外位移达 16mm。机理：平滑场让相邻顶点一起移动，不改变最坏边 va-vb 相对拉伸。固定拓扑加平滑松弛场无法消除臂/躯干边界几何拉伸 → 触发停止规则，转 H4 结构化腋窝松弛拓扑。

## 回归

Fail-Closed 编排器 round PASS：build 0 警告、WP3 33/33、WP4 30/30、HT 65/65、CTest 22/22、生产零 diff、PAHT 不变。