# 01｜PAE 最新代码复核与事实边界

**复核时间：2026-11-30**  
**远端分支：** `poc-sm/shape-model-v2`  
**本次固定基线：** `ad9dcd9d5e18ea177dd5fee24f296cdbab065df2`

> 本文根据远端公开源码、报告、提交记录及资源目录复核。没有在用户的本机 Windows 环境重新编译或运行，也没有修改 PAE 仓库。本机 Agent 必须重新核对 local HEAD、工作区、submodule、远端更新；不能把本文件视为本地状态真相。

## 1. 最新提交是什么

- Branch HEAD：`ad9dcd9d5e18ea177dd5fee24f296cdbab065df2`
- 提交日期：2026-11-30 08:50:43 UTC
- 提交说明：Stage 1 head/face grey clay report、evidence 和 status。
- Parent：`5b60b984e7ed3e4ac0f519ea6df86f1003a57589`
- Parent 新增 Host-only `pae_face_recovery`：MakeHuman CC0 `base.obj` + `asian-male-young` macro Target + `.mhclo` 绑定的双眼 proxy，输出 12 张灰模图、几何指标和 OBJ。

链接：
- [Branch](https://github.com/Vin535LFJ/ProceduralAvatarEngine/tree/poc-sm/shape-model-v2)
- [最新提交](https://github.com/Vin535LFJ/ProceduralAvatarEngine/commit/ad9dcd9d5e18ea177dd5fee24f296cdbab065df2)
- [人脸恢复源文件](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/ad9dcd9d5e18ea177dd5fee24f296cdbab065df2/tools/human-template-poc/host/src/wp7_face_recovery_main.cpp)
- [指标与证据说明](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/ad9dcd9d5e18ea177dd5fee24f296cdbab065df2/docs/phases/VR-1B/evidence/geometry-recovery-stage1/face-recovery-metrics.md)

## 2. 人脸 Stage 1 到底验证了什么

人脸确实比早期椭球叠加/块状脸更可信，原因是它在基础人脸几何上包含真实眼窝、眼睑、鼻梁/鼻翼、嘴唇、耳部轮廓等结构，不是靠颜色贴图伪造五官。灰模图可以检查几何形体本身。

指标报告数据：

| 项目 | 记录 | 状态/解释 |
|---|---:|---|
| MakeHuman 基础网格完整顶点 | 19,158 | Host 输入 |
| body 组顶点 / 四边形 | 13,380 / 13,378 | 基础身体网格 |
| `asian-male-young` Target | 19,150 行 | 实际应用，权重 1.0 |
| `universal-male-young-averagemuscle-averageweight` | 0 行 | 空占位，此版本没有真正应用这组年龄/肌肉/体重参数 |
| 双眼 proxy | 1,064 顶点 / 1,020 面 | 独立的双眼网格，通过 `.mhclo` 绑定定位 |
| 导出 OBJ | 20,222 顶点 / 14,398 面 | Host 结果，不等于完整 Runtime Package |
| 95mm 面部区域 | 2,909 顶点 / 2,856 面 | 平均边长约 4.2mm；身体平均约 9.0mm |
| R1 眼窝属于面部几何 | — | PASS |
| R2 眼睑属于真实几何 | — | PASS |
| R3 眼球遮挡/空间关系 | — | PARTIAL：有隐藏的 socket-closing faces 穿过眼球内部，需处理或接受 |
| R4 局部面部几何分辨率 | — | PASS |
| R5 Morph 只移动顶点、拓扑稳定 | — | PASS |
| R6 灰模不依赖表面颜色伪造结构 | — | PASS |

**严格边界：** 报告将 R1/R2/R4/R5/R6 记为 PASS、R3 为 PARTIAL；摘要中的“4/5 PASS”是核心几何要求口径，R6 为额外检查。负责人对灰模的视觉接受仍是单独的 owner gate，不能让 Agent 自动签署。

### 一项重要参数化事实

`universal-male-young-averagemuscle-averageweight.target` 在当前数据版本中是空文件/零行。当前实际有效的主要变化来自 `asian-male-young.target`。因此不能宣称年龄、肌肉量、体重等 MakeHuman 滑块已经接通。后续 CharacterSpec 必须建立“参数名 → 实际 Target/响应 → 测量”的真实映射，并对无效参数报错或明确标为未实现。

## 3. 已有 Android Runtime 人体模板能力

PAE 在 2026-11-27 已完成 WP1/WP2，并经负责人真机验收；随后 WP2.1 增加了 APK 内资产读取：

- PAE 自有 `.paht` v3 模板，大小约 4,054,264 bytes；
- Host 编译器三次生成逐字节一致；
- Android `nunai_max`、Mali-T860、OpenGL ES 3.2 静态渲染；
- 13,380 vertices / 26,756 triangles；
- 8 个相机预设、线框、法线视图；
- 静态模式报告约 53–56 FPS；
- 模板哈希校验可拒绝损坏数据；
- APK 可通过 AAssetManager 读取内置 `.paht`，不需要 `adb push`；
- Legacy mode-0 / mode-3 回归记录正常。

证据：
- [WP1/WP2 实施与真机验收报告](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/P1-visual-recovery/16-vr1b-wp1-wp2-implementation-report.md)
- [WP2.1 APK 内置模板加载报告](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/P1-visual-recovery/17-vr1b-wp2.1-asset-loading-report.md)

**非常关键：** 上一项 Android 静态渲染所用 `.paht` 与最新 Stage 1 人脸恢复 OBJ 是不同阶段的产物。当前没有证据证明 Stage 1 的新脸已经编译进该 `.paht` 并在 Android 上成功显示。这个缺口应成为下一项最优先工程 Spike。

## 4. Rig、权重和动画尚未通过

- WP1/WP2 设备验证属于静态网格显示，不是动画验收。
- RigV2 / 20-bone core 设计与 Host 研究存在，但生产动画链路未完成。
- 自生成权重的肩外展拉伸问题仍需解决。
- CPU/GPU skinning parity、Bind Pose 恢复、方向正确的肩/肘/髋/膝/腕/踝动作、极限姿态穿插仍需验收。
- LegacyRigV1 的 BoneId 0–21、UBO[22]、64B vertex packing 和旧 JNI ABI 属冻结边界，不能为了新功能静默改写。

## 5. 当前 PAE 渲染能力的准确描述

当前 `native/renderer/RenderThread.cpp` 有 GLES3 skinned shader、纹理采样、UV、Lambert diffuse、Blinn-Phong specular、wrap diffuse 和轻量 SSS-like 暖色近似。它已足以作为当前工程的实时预览和真机验证起点。

但代码不能据此被描述成已经完整支持 glTF 2.0 的 Metallic-Roughness PBR，也不能宣称已经有完整 GGX、IBL、normal/roughness/AO map、实时阴影和电影级皮肤。后续应按视觉差距逐项补全，不要以“PBR 已完成”掩盖真实能力缺口。

皮肤材质报告：
- [2026-11-30 皮肤材质垂直切片](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/VR-1B/09-demo-skin-material-vertical-slice-report.md)
- [2026-11-29 贴图管线报告](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/VR-1B/07-demo-pbr-texture-pipeline-report.md)

报告记录：皮肤 2048² RGBA8 纹理；目标设备约 48–55 FPS / P95 约 21ms；试验过的程序化毛孔 bump 因效果像海绵/灰泥而移除。法线贴图、AO、阴影、头发和服装细节仍有差距。

## 6. MakeHuman 离线资产路线已获得正式 ADR 批准

[ADR-014：Offline Compiled Human Base Topology](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/architecture-decisions/ADR-014-offline-compiled-human-base-topology.md) 状态为 ACCEPTED（2026-11-27）。其边界是：

- 允许官方 MakeHuman CC0 base mesh 和逐文件确认 CC0 的 Target 作为离线编译输入；
- 来源版本、文件哈希、许可必须逐文件登记；
- 通过 PAE 自有编译器离线生成 `.paht`；
- 不复制 MakeHuman/MPFB2 的 AGPL/GPL 软件代码；
- 不把未核验社区资产、`PENDING_CONFIRMATION` 的 `default.mhskel` / `default_weights.mhw` 放进分发模板；
- Runtime 不加载 OBJ/FBX/glTF/DAE 等 DCC 源文件，也不依赖 MakeHuman、Blender、Python 或在线服务；
- Rig/Weights 由 PAE 自己建立，不继承未核准的 MakeHuman Rig/Weights。

这说明“使用外部资产作为研究/离线源”与“自己掌握数据格式和运行时”可以同时成立。用户原意与这个方向一致。

## 7. ShapeModel v2 当前不应成为第二套并行生产器

当前 `docs/project-status.md` 记录时间为 2026-11-24，早于 11-30 人脸恢复提交，属于需要本地 Agent 复核/更新的状态页，不能作为最新实现事实。

其中已记录：
- 五层 CharacterDefinition / ShapeModel 语义契约；
- 部分 AnatomicalLandmarks 只是声明，`placed` 为空；
- `spine-curve` 仍为 `DeclaredOnly`；
- 多个 ProportionProfile 字段还未进入最终生成链；
- 17/17 Host suites 通过，但视觉/负责人 Gate 仍未签署；
- 接缝测量存在口径争议，不应把历史角度数字直接当最终验收。

这些内容可作为 AvatarForge CharacterSpec、AnatomicalLandmark、Region、Parameter Impact 的设计研究输入。不要未经代码证明就把它当成已经上线的完整形态系统，也不要再启动第三条互相竞争的全身几何生产路径。

## 8. 这次联合项目的首要工程缺口

**Stage 1 新人脸 OBJ → PAEHumanTemplate / `.paht` → Android AAssetManager → 既有 GLES renderer** 尚未形成经证据验证的端到端链路。

首个工程 Spike 应只做这条桥接：
1. 先追踪 `pae_face_recovery` 输出 OBJ 与现有 PAHT v3 的字段差异；
2. 明确眼球作为独立 primitive/mesh part 的表示方式；
3. 明确 UV、材质、Morph、provenance 的可用性和丢失项；
4. 决定扩展 PAHT 还是在包清单中引用独立辅助网格，保持旧 v3 向后兼容；
5. 编译、加载并在同一 PAE GLES renderer / Android 真机上显示同一 Stage 1 人脸；
6. 对比 Host clay 与 Android clay，固定相机和比例；
7. 单独处理 R3 部分失败，或准确登记未解决风险。

没有完成这项桥接前，不要宣称 PAE 已经有“Android 写实人脸”。
