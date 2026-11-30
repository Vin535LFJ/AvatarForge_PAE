# 11 — 首个 Sprint 建议任务书

## Sprint 目标

以最少的工程工作证明 AvatarForge 能导入复杂角色资产，并建立与 Android 共用的 Desktop GLES 预览路径。这个 Sprint 不追求最终画质，不开发 AI 生成。

## 工作包

| ID | 工作包 | 输入 | 输出 | Stop condition |
|---|---|---|---|---|
| S0-01 | 开发环境/设备盘点 | 当前 PC、Android 设备、工具链 | 环境矩阵 | 无可用 GLES 预览或 NDK 环境时先解决基础环境 |
| S0-02 | glTF reader 选型 | cgltf/fastgltf/候选库 | 特性/许可矩阵 | 无法读取 skin/morph/animation 时不得进入导入实现 |
| S0-03 | Desktop GLES 上下文 Spike | Windows/Linux 环境 | 最小三角形 + PBR sample | 桌面与 Android Shader 语义无法共用时先重新评估 |
| S0-04 | GLB 样板资产选取 | MHR 导出/许可明确的角色/样例 | 两个合规测试 GLB | 资产授权不明则更换 |
| S1-01 | Static GLB import | 一个简单 GLB | mesh/texture/material 可显示 | 坐标、法线、UV、色彩空间未通过则停 |
| S1-02 | Skinned GLB import | 有授权的 rigged GLB | skeleton/weights/pose display | bind pose 不一致则停 |
| S1-03 | Morph/animation import | 有表情和动作样例 | blink/jaw/idle clip 播放 | morph 映射丢失或动作不连续则停 |
| S1-04 | Benchmark capture | 前三项可运行结果 | 固定视角截图和报告 | 无复现截图不得验收 |

## Sprint 交付清单

- 技术选型结论；
- P1 importer/viewer 的最小实现；
- 一个静态 PBR GLB、一个 skinned/morph GLB 的加载证据；
- 至少 5 个固定视角的可复现截图；
- 测试与性能数据；
- license/provenance 表；
- 下一 Sprint 的精确白名单任务。

## 明确不在首个 Sprint 内

- Android 复杂角色性能优化；
- 图像到 3D 模型部署；
- 实时神经渲染；
- 自研人体参数化模型；
- 完整角色编辑器；
- 大规模外部资产采购或下载。
