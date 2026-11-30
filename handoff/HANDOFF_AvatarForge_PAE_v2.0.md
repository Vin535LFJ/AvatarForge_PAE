# AvatarForge × ProceduralAvatarEngine 项目交接文档 v2.0（单仓版）

**日期：** 2026-11-30
**用途：** 新会话 / 新 Agent / 新开发者接手项目时的**唯一**上下文入口。本文合并并取代此前三份交接文档（见 §10）。
**事实口径：** 标注「已验证」的项来自本机实测（命令 + 证据见根目录 `01_只读审计报告`、`02_迁移执行记录`、`03_单仓重组与远端迁移记录`）；标注「报告记录」的项来自仓库内报告，本机未重跑；标注「待裁决」的项需负责人拍板。

---

## 0. 一页摘要

1. **仓库形态已变**：`E:\AI-Tools\AvatarForge_PAE_Integrated` 是**唯一 Git 仓库**（monorepo），全新历史，主分支 `master`，远端 `https://github.com/Vin535LFJ/AvatarForge_PAE.git`。`repos\AvatarForge` 与 `repos\ProceduralAvatarEngine` 是仓库内两个文件夹，**不再各自带 `.git`**。旧仓库历史只存在于本地 `backups\` 的 bundle 中。
2. **产品体系不变**：AvatarForge（角色生产/资产治理/编辑与 AI 工作流）+ PAE（几何/变形/Rig/运行时资源/Renderer/Android GLES）。一个产品体系，两个子项目，通过最小、版本化的契约协作。
3. **PAE 已有真机可运行动态人物 Demo**（D1 姿态驱动、D2 外观、PBR 皮肤贴图与材质），整体仍是**风格化原型**；旧 Demo 的脸仍是程序化椭球拼接。
4. **新几何基础**：`East Asian Male 01` 头脸灰模（MakeHuman CC0 基础网格 + PAE 自有 Host 工具）有真实眼窝、眼睑、独立眼球，但 **Host-only**，未进入 PAHT / Android。R3 眼球相交 PARTIAL，负责人正式灰模验收**未签署**。
5. **当前位置**：迁移/单仓化（F0 的目录与 Git 部分）已完成并验证。下一步主线是 **F1：Stage1 人脸 OBJ → PAE Runtime → Android 真机 Spike**（先只读追踪与方案，批准后实施）。两份旧交接对"先做 F1 还是先做 Stage 1B 灰模收敛"建议不一致，见 §7.3，这是当前唯一需要拍板的路线项。
6. **纪律**：默认只读；commit/push、删除、构建、改冻结边界均需负责人明确批准；人工 Gate 不代签；数字/哈希必须实测。

---

## 1. 仓库与目录现状（已验证，2026-11-30）

### 1.1 仓库

| 项 | 值 |
|---|---|
| 根目录 | `E:\AI-Tools\AvatarForge_PAE_Integrated`（`git rev-parse --show-toplevel` 实测） |
| 远端 | `origin = https://github.com/Vin535LFJ/AvatarForge_PAE.git`（唯一 remote） |
| 主分支 | `master` |
| 提交身份（仅本仓 local） | `Vin535LFJ <169535939+Vin535LFJ@users.noreply.github.com>` |
| 历史 | `9f24efe` Initial commit（网页生成）→ `07e9dae` 单仓初始化导入 → `4814e73` pae_round 默认分支 → `1b2b8ea` 03 记录 →（本次）交接文档整合 |
| `core.autocrlf` | 系统级 `true`（Git for Windows 默认），文件按 LF 入库 |
| 根 `.gitignore` | `backups/`、`.qoder-input-files/`、`.workbuddy-ai/`、`.zcode/`、`.vscode/`、`.idea/`、Thumbs.db、.DS_Store |

### 1.2 目录

```text
E:\AI-Tools\AvatarForge_PAE_Integrated\
├─ README.md                          单仓说明
├─ AvatarForge_PAE_Integrated.code-workspace
├─ .gitignore
├─ 00_项目目录统一迁移与PAE分支收敛提示词.md   （授权任务书，部分约定已被单仓决策取代）
├─ 01_只读审计报告_2026-11-30.md
├─ 02_迁移执行记录_2026-11-30.md
├─ 03_单仓重组与远端迁移记录_2026-11-30.md
├─ handoff\HANDOFF_AvatarForge_PAE_v2.0.md   （本文）
├─ docs\AvatarForge_PAE_Final_Baseline_v1.0\  正式路线基线（README / docs×9 / projects×2 / prompts×11 / PACK_MANIFEST 23/23）
├─ repos\AvatarForge\                     角色生产系统（原 0 提交的 Starter Pack，含 .gitignore / AGENTS.md / README / assets / docs）
├─ repos\ProceduralAvatarEngine\          PAE（原 poc-sm/shape-model-v2 @ 5f08828 的工作树快照，含 AGENT.md / AGENTS.md / PAE_AI_WORKFLOW.md）
└─ backups\                               本地备份，不入库
```

### 1.3 子项目内仍生效的规则文件

- PAE：`repos\ProceduralAvatarEngine\AGENT.md`（轮次验收契约，ADR-013，权威）、`AGENTS.md`（Agent 入口）、`PAE_AI_WORKFLOW.md`、`.agents\skills\pae-project-development\SKILL.md`（FROZEN 技能，配套 `scripts\pae_round.ps1` Fail-Closed 编排器）、`.gitignore`、`.gitattributes`（相对路径规则，随文件夹移动后仍生效）。
- AvatarForge：`repos\AvatarForge\AGENTS.md`、`.gitignore`、`README.md`。
- 单仓化连带修正：`pae_round.ps1` 默认 `$Branch` 已改为 `master`（原 `poc-sm/shape-model-v2` 会被 Fail-Closed 检查拒绝）；`$Workspace` 指向 `repos\ProceduralAvatarEngine`，`git -C` 会向上定位根仓库。

### 1.4 本地备份（`backups\`，不入库）

| 文件 | 内容 |
|---|---|
| `PAE-before-migration-20261130.bundle` | 旧 PAE 仓库 `--all`（`ad9dcd9` + 旧远端 `main` / `feature/procedural-character-foundation` / `poc-sm/shape-model-v2` 全部引用），已 verify，可 `git clone <bundle> <dir>` 恢复 |
| `PAE-with-path-update-5f08828-20261130.bundle` | 含路径更新提交 `5f08828` 的最终旧仓状态 |
| `AvatarForge-before-migration-20261130.zip` | AvatarForge 原目录整包（含空 `.git`） |
| `PAE-pre-migration-state-20261130.txt` | 迁移前 HEAD / refs / status / 索引 / 远端快照 |
| `cdrive-retired-root-files\` | C 盘退役目录中 10 个未在仓库内找到同名文件的散文件留底 |
| `_PAE-Repository-Archive\` | 既有只读归档（bundles + SHA256SUMS.txt + retired worktrees） |
| `legacy\` | `pae-snapshot-20261124`、`git-backups`（11-24 早期快照与 bundle） |
| `logs\` | robocopy 日志 |

### 1.5 将被负责人删除的旧资产（删除后本文不再引用其链接）

- 本地：`E:\AI-Tools\ProceduralAvatarEngine-poc-sm`、`E:\AI-Tools\AvatarForge_Starter_Pack`、`C:\Users\Giant\Desktop\GITCODE\Procedural Avatar Engine`（`.git` 为空目录、非仓库；其他代理曾持续向其写入，删前须确认已停）。
- 远端：GitHub `Vin535LFJ/ProceduralAvatarEngine`（旧 PAE 仓）。**旧交接文档中的所有 GitHub 链接在删除后失效**，一律改用 §1.2 的仓内路径。
- 保持原位、不迁入：`E:\AI-Tools\PAE-human-template-poc`（MakeHuman CC0 原始资产 + 隔离实验区；`pae_round.ps1` 的 `$Assets` 以绝对路径引用，**勿移动**）。

### 1.6 构建与设备环境（已验证 / 记忆）

- Gradle 构建需会话级 `JAVA_HOME='D:\Program Files\Java\jdk-17'`（默认 JDK 11 失败；勿改全局）。
- Android SDK `E:\AndroidSdk`（`ANDROID_HOME` 未设），NDK 21/22/25/27；adb `E:\AndroidSdk\platform-tools\adb.exe`。
- PATH 上的 CMake 3.20.0-rc1、Ninja 不在 PATH、Cygwin gcc 易被 CMake 误选；本机无原生 EGL/GLES，Desktop GLES 依赖 ANGLE。
- 真机 `nunai_max`：Android 8.1 / Mali-T860 / GLES 3.2 / 2 GB RAM。设备截图需 `screencap` + pull + 非黑帧轮询（黑帧约 23.5 KB）。
- **迁移后首次构建**：`build-host*\`、`app\.cxx\`、`.gradle\` 缓存含旧绝对路径，CMake/Gradle 需重新 configure（本轮未执行任何构建）。
- GitHub 直连常被重置：push/ls-remote 用单次参数 `-c http.proxy=http://127.0.0.1:10808`，不改全局。

---

## 2. 产品愿景与样板人物（已由负责人明确，不再重复询问）

**愿景**：一套可持续生产 3D 角色的系统——角色定义与语义参数、写实数字人与原创风格化角色、自有资产目录与许可证/版本追踪、多来源导入（自有建模 / 合规外部模型 / 参考图 / AI 生成）、离线几何/模板/Rig/权重/材质处理与 Runtime 编译、PAE 自有运行时资源与加载器、Morph/Rig/Skinning/Animation/Renderer、Android GLES 真机验证、可追溯可回滚的构建发布。

**第一款样板人物**：成年东亚男性；视觉年龄 25–35（目标约 30）；普通自然匀称体型、不以肌肉为目标；阳光俊朗；自然黑色短发；现代日常服装；先把人体/头脸做好再做发型服装；第一阶段只做一个高质量人物。

**关于"不依赖外部模型"的正确理解**：不禁止导入 OBJ/GLB/FBX；不要求全部由自有 C++ 几何从零生成；允许分析现有模型、借鉴公开技术、使用许可合规的外部模型/拓扑/贴图/动作/AI 输出作为**离线输入或参考**。核心要求是自有数据管理、资产处理、编译与运行时体系；**Runtime 不依赖 Blender/MakeHuman/MPFB2/Python/在线服务**，DCC 只是可替换的离线工具。

---

## 3. 已确定的架构决策（除非有真实技术/许可证证据或负责人明确改目标，不重新讨论）

1. **两个子项目、一个产品体系**：AvatarForge 负责 CharacterSpec/语义参数/StyleProfile、编辑与预览、Asset Catalog（来源/许可证/哈希/派生关系）、导入编排与离线任务、AI Provider 接入与图片转 3D 评估、编译任务与质量报告；PAE 负责网格/拓扑/几何、人体模板与 Morph、Rig/Weights/Skinning/Animation、Runtime Asset 格式/编译器/验证器/Loader、材质纹理运行时、Renderer/JNI/Android GLES。AvatarForge 不复制 PAE 核心几何或渲染实现；PAE 不承担产品 UI、资产运营和 AI 工作流。
2. **外部资源开放输入，Runtime 受控输出**：所有输入必须检查许可证、来源、坐标系、单位、拓扑、UV、法线、材质、Rig 和质量；合规输入经自有 Offline Asset Pipeline 输出 PAE 自有、版本化的 Runtime 资源。
3. **不重写已有 PAE，不另造第二套 Renderer**：先审计复用 `.paht`、Host 工具、AAssetManager、GLES Renderer、JNI、模板与验证链路；只有代码和测试证明必要缺口且最小扩展不可行时，才提出有证据的架构调整。
4. **写实与风格化共用基础设施，不强制共用拓扑**：共享 CharacterSpec 外层框架、资产治理、离线编译、资源包、测试与 Runtime 能力；基础拓扑、比例、眼面部部件、材质、Rig Profile 可以不同。
5. **参数必须有真实后端映射**：每个参数声明状态（SUPPORTED / EXPERIMENTAL / DECLARED / UNSUPPORTED）、单位、范围、默认值、模板/Morph/材质映射与验证结果；不得静默忽略或 UI 假成功。
6. **垂直切片优先**：每阶段完成一条真实路径（源数据、代码、测试、日志、产物、哈希、运行截图、验收记录）。Host 灰模图、DCC 渲染、AI 图或单张漂亮截图不能代替 PAE Android Runtime 证据。
7. **路线稳定**：负责人不希望因 AI 提议、流行框架或新技术反复推翻架构；变更须走 §6.5 的变更规则。

---

## 4. PAE 技术事实（截至旧仓 `ad9dcd9`，即当前 `repos\ProceduralAvatarEngine` 快照）

证据等级：**代码** = 可在仓内源码直接确认；**报告** = 仓内报告记录，本机未重跑；**未验证** = 只有说法。

### 4.1 静态人体 Runtime（报告）
- 自有 `.paht` v3 静态人体资源格式；模板 13,380 vertices / 26,756 triangles；Android `nunai_max` / Mali-T860 / GLES 3.2 真机；历史报告约 53–56 FPS；APK 内资源经 `AAssetManager` 加载（`app\src\main\assets\human_template\pae-human-base-mh-a8bc2d54.paht` 存在）。
- 边界：指定模板、指定构建、指定设备的静态加载/绘制证据，不代表动画、RigV2、完整写实数字人或全设备完成。

### 4.2 Stage1 新人脸 Host 原型（代码 + 报告）
- 工具 `tools\human-template-poc\host\src\wp7_face_recovery_main.cpp`（`pae_face_recovery`，Host-only，只链接 `pae_ht`，不进 Android 构建）；报告 `docs\phases\VR-1B\10-geometry-recovery-stage1-head-face-report.md`；指标 `…\evidence\geometry-recovery-stage1\face-recovery-metrics.md`；12 张图；输出 `east-asian-male-01-body-eyes.obj`。
- 流程：读 MakeHuman `base.obj` → 应用 `targets/macrodetails/asian-male-young.target`（19,150 行，实际生效）→ `universal-male-young-averagemuscle-averageweight.target` 在此数据版本中为 **0 行占位，无实际贡献** → `eyes/high-poly/high-poly.obj` 作独立眼球 → 按 `high-poly.mhclo` 重心权重把眼球顶点绑定到头部 helper 顶点 → 输出灰模/线框/指标/OBJ。
- 数据：输入 19,158 vertices；body 13,380 / 13,378 quads；眼球 proxy 1,064 / 1,020 faces；OBJ 输出 20,222 / 14,398 faces；两眼中心距约 58.8 mm；面部 95 mm 区域约 2,909 vertices / 2,856 faces（平均边长约 4.2 mm）。
- 几何检查：R1 眼窝 PASS；R2 眼睑真实几何 PASS；**R3 眼球/眼窝遮挡 PARTIAL**（66 个皮肤面跨过眼球表面，19 个交叠较深，另 29 个完全隐藏内衬面）；R4 分辨率 PASS；R5 拓扑稳定 PASS（报告，仅数量级）；R6 非颜色伪造 PASS（by construction）。
- **Owner clay acceptance：PENDING。** 负责人反馈"看起来好像还行"，不是正式 Gate 签署，不得改为 ACCEPTED。
- 边界：**没有进入 `.paht` / Android Runtime 的证据**；与旧静态 `.paht` 人体模板不是同一条已验收链路。

### 4.3 D1 动态人体 Demo（报告，真机）
数据流：视频/摄像头 → ML Kit 33 关键点 → MotionRuntime 重定向+平滑 → Mode-5 PAHT 动态蒙皮 → 20 骨映射到 22 槽位 palette → GLES 渲染。真机 `nunai_max`，26,756 tris，`mappedBones=20`、`weighted=13380`，约 47–50 FPS。状态 `IMPLEMENTED + DEVICE VERIFIED`（仅 Demo 闭环）。已知问题：举臂时腋窝内塌，极端姿态由 M2 单独处理。报告 `docs\phases\VR-1B\03-demo-d1-pose-driven-paht-report.md`。

### 4.4 D2 外观 Demo（报告，真机）
旧 PAHT 人体上增加眼睛/眉毛/嘴部几何、贴合头皮的发壳、程序化服装（从身体表面采样 Loft/Sweep，权重从邻近身体顶点转移）。H5 肩腋窝权重扩散：最坏边拉伸约 12.318× → 8.277×（约 −32.8%），腋窝间隙未完全解决。Level 2 外观报告将当前外观定性为 **`STYLIZED PROTOTYPE`**，脸是短板：PAHT 旧脸缺真实眼窝，眼睛始终像贴在脸上，继续调椭球参数无法根治——这是 Stage1 的直接背景。实现 `native\procedural\human_template\HumanAppearanceBuilder.cpp`；报告 `…\04-demo-b-appearance-report.md`、`05-…h5…`、`06-demo-level2-procedural-refinement-report.md`。

### 4.5 PBR 皮肤贴图与材质（报告，真机）
CC0 MakeHuman UV 皮肤贴图 `skin_bronze.png` 2048²；`stb_image` 解码；独立 UV VAO，不改 64B Vertex Packing；处理过 sRGB 双重解码（`GL_SRGB8_ALPHA8` + `pow(2.2)` 致过暗过红，改 `GL_RGBA8`）；皮肤材质加入柔和镜面、暖度、SSS 近似；程序化噪声 bump 毛孔已证伪并移除。真机约 48–55 FPS、39,724 tris、draw_calls=5、2048² 贴图约 22 MB GPU mip。报告 `…\07-demo-pbr-texture-pipeline-report.md`、`09-demo-skin-material-vertical-slice-report.md`。

### 4.6 Rig / Weights / Animation 与里程碑板（报告）
- RigV2 有设计与研究方向（20-bone core）；生产级动画链路无完成证据；自生成权重存在肩部拉伸；CPU/GPU skinning parity、Bind Pose 恢复、极限姿态待验证。
- M0 `ACCEPTED`；M1 `IMPLEMENTED`（Host 测量、Shape Target、WP3-R2 有界 LM 逆求解器）；M2 `TECHNICAL PARTIAL`（H1–H4 肩腋窝修法均证伪，H5 部分改善）；M3 `NOT STARTED`；M4 文档与代码不一致（Mode-5 Demo 已真机运行，主计划仍 `NOT_AUTHORIZED`——须区分 Demo 验证与正式 Gate/授权）；M5–M8 `PLANNED`/`NOT AUTHORIZED`，但 M7 部分 Demo 已实现。

---

## 5. AvatarForge 现状（已验证）

- `repos\AvatarForge` 原为 Starter Pack（0 提交、无远端），现已随单仓入库。含 `AGENTS.md`、`README.md`、`THIRD_PARTY_NOTICES_TEMPLATE.md`、`.gitignore`（排除 build/缓存/模型权重/凭据）、`assets\{benchmark-specs,reference-images}`、`docs\`（平铺 00–12 + `prompts\` + `research\` + `PACK_MANIFEST.json`）。
- **尚无源码**（`src\`、`tests\`、`tools\`、`third_party\` 为空目录）。
- 统一架构资料平铺在 `repos\AvatarForge\docs\` 根（00–06 + prompts/00–07）；其 `PACK_MANIFEST` 预期路径为 `docs/pae-avatarforge-unified/`，与实际平铺不一致——使用时以实际文件为准。
- `docs\F0_跨仓库联合只读审计报告_2026-11-30.md`（2026-11-30 19:51 由另一工具写入）提出 Q1–Q4（F1 方案、Stage1 clay 验收、资料包移位、归档/删除候选）待裁决；其中"资料包移位"已由本次迁移解决。
- 已核实：PAE 两处目录均**无 LICENSE** 文件（拷代码法律许可未明，只迁经验）；WP7 Stage1 OBJ **无 UV、无分组、眼球无标记**，经 OBJ 接入运行时有损（见 §6.3）。

---

## 6. 约束、治理与已知问题

### 6.1 冻结兼容边界（未经版本化迁移方案与批准不可改动）
`LegacyRigV1`；`BoneId 0–21`；`UBO[22]`；`64B GPU Vertex Packing`；JNI ABI / 既有函数签名；`MotionRuntime` 既有姿态接口；mode-3 Canonical；mode-4 静态默认；PAHT v3 字段语义。Mode-5 是加法式独立动态路径，不得反向改坏 mode-3 / mode-4。

### 6.2 资产与许可（ADR-014，`docs\architecture-decisions\ADR-014-offline-compiled-human-base-topology.md`，ACCEPTED 2026-11-27）
- 允许：MakeHuman 官方 `base.obj`（固定来源 commit `a8bc2d54ff0ac92e78ff71431b1023eda42bf482`）与逐文件核验 CC0 文件头的 `targets/**/*.target`，**仅作离线编译的人体基础拓扑来源**。
- 不允许：运行时加载 OBJ/FBX/glTF/DAE；运行时依赖 MakeHuman/MPFB2/Blender/Python/在线服务；MakeHuman/MPFB2 的 AGPL/GPL 代码进入 PAE；未核验社区资产默认加入。
- `default.mhskel` / `default_weights.mhw` 许可 `PENDING_CONFIRMATION`，不得进入 APK / 分发模板；Rig/Weights 由 PAE 自建。
- 新增眼球 OBJ、`.mhclo`、纹理等须分别核验来源与许可，不得因 `base.obj` 是 CC0 就推定附属资源可用。负责人偏好 CC0，接受符合条件的 CC-BY；个人研究/非商业不免除许可义务，须保留 provenance、署名与再分发限制记录。
- ADR-011（Shape Model 分层契约：ProportionProfile / AnatomicalLandmarks / AnatomicalRegions / ShapeParameters / JointDeformationRegions）只批准契约结构与冻结边界，不代表人体 Gate 通过。

### 6.3 每轮工程验收契约（`repos\ProceduralAvatarEngine\AGENT.md`，ADR-013，权威）
每轮必须产出三类新产物：**代码**（可运行实现/测试/Diff/commit SHA）、**视觉证据**（本轮新生成图、视角对照、几何测量）、**验收结果**（原始测试日志、失败项、参数影响、未验证项）。只交报告/架构/计划不计工程里程碑；不得旧图旧日志冒充；不得擅自 Gate 标 PASS；纯审计轮是治理里程碑，不得冒充工程进展。工作流技能 `pae-project-development` 为 FROZEN，不再为各阶段新建/扩展 Skill，除非开发暴露工作流缺陷。

### 6.4 Git / 工作区纪律
commit/push 逐次明确授权；禁 force push/改写历史；删目录/分支、合并、迁移、生产路径改动先批准；项目内删除走回收站接口（失败两次即停）；不覆盖未提交本地工作；先只读核查再列白名单；`pae_round.ps1` 的 commit/push 需显式 `-AllowWrite`。

### 6.5 路线变更规则
冻结不等于拒绝修 bug 或技术进步。只有以下情况可提架构变更：真实代码证明当前格式/Runtime 无法表达目标且最小扩展不可行；目标设备实测不满足明确性能/质量目标；许可证/法律/安全/隐私要求变化；目标平台/产品目标由负责人明确改变；新技术经可复现 Spike 证明总成本显著下降且不破坏既有验收成果。提案须含：当前决议、复现证据、≥2 备选、双侧影响、数据迁移/兼容、回滚、测试、成本、负责人批准。

### 6.6 已知问题清单

| # | 问题 | 等级 | 处理 |
|---|---|---|---|
| P1 | Stage1 R3 眼球/皮肤相交 PARTIAL；需区分眼睑接触、隐藏内衬、真正穿插、可见穿出；不得放宽阈值改 PASS | 高 | F1 必答题 |
| P2 | `wp7_face_recovery_main.cpp` `loadEyeProxy()` 把 `boundRows = declared`（`verts 0`），报告"0 binding rows"是统计口径错误，不是未绑定 | 中 | 修统计 + 加测试（绑定行数 = 眼球 OBJ 顶点数） |
| P3 | `pae_face_recovery` 未注册 `add_test()`；R5 只比数量，缺逐索引/逐面不变验证 | 中 | 补 CTest |
| P4 | 面部个体化 Profile 未建立（只有 `asian-male-young` 宏观 target；universal age/muscle/weight 为空） | 中 | Stage 1B / F2 |
| P5 | 状态板滞后：`PAE-HUMAN-GENERATION-STATUS.md` 头部仍是 11-29 `a8d340e`；MASTER-PLAN 头部 11-28 `d40e213`；M4 `NOT_AUTHORIZED` 与 Mode-5 真机 Demo 不一致 | 中 | 区分 `DEMO IMPLEMENTED / DEVICE VERIFIED` 与 `FORMAL GATE` |
| P6 | 视觉质量目标三选一未统一：半写实游戏角色 / 照片级数字人 / 风格化 3D 动漫，成本与资产路线差异大 | 高 | **待负责人裁决**（可分阶段，但须定义首个交付物的验收尺度） |
| P7 | DEC-05 / Canonical Acceptance Sheet 仍有 OPEN 项 | 中 | 确认是否已被后续决策取代 |
| P8 | Stage1 OBJ 无 UV / 无分组 / 眼球无标记，直接经 OBJ 接入运行时有损 | 高 | F1 方案阶段解决 |
| P9 | `tools\silhouette_profile.py:9` 指向 C 盘退役目录 | 低 | 既有问题，待修 |
| P10 | 迁移后构建缓存含旧绝对路径 | 低 | 首次构建重新 configure |
| P11 | 旧 Demo 举臂腋窝内塌、极端姿态变形（M2）未过关 | 中 | F4 |

---

## 7. 路线与当前位置

### 7.1 冻结路线 F0–F8（`docs\AvatarForge_PAE_Final_Baseline_v1.0\docs\05_阶段路线图与验收门.md`）

| 阶段 | 目标 | Gate | 状态 |
|---|---|---|---|
| F0 | 迁移后本机基线核验：路径、Git、备份、规则文件、构建命令、SDK/NDK、设备、文档与代码差异 | G0：事实标 VERIFIED/UNVERIFIED/MISSING，工作区安全 | **目录/Git/备份部分已完成**（01–03 记录）；构建环境与设备复测 NOT RUN |
| F1 | Stage1 新人脸 OBJ → PAE Runtime → Android 真机 Spike | G1：旧 `.paht` v3 回归通过；新资产真机加载绘制；body/eye 无静默丢失；R3 修复或记录 PARTIAL；APK/设备/日志/哈希/截图/性能 | **下一步主线** |
| F2 | Asset Catalog + CharacterSpec + PAE Offline Compiler 契约 | 最小契约、校验、构建、manifest、版本兼容、重复构建证据 | 未开始 |
| F3 | 形态参数与编辑闭环 | 参数真实改变几何/材质；保存/重载/再编辑/再编译/Runtime 可见 | 未开始 |
| F4 | RigV2 / Weights / Animation / 变形 QA | 稳定骨架权重、关键关节形变、CPU/GPU 一致；保护 Legacy 兼容 | 未开始 |
| F5 | 写实数字人完整外观垂直切片 | 面部、眼睛/眼睑、皮肤、头发、服装、材质、灯光、基础表情/动作；Android 视觉验收 | 未开始 |
| F6 | 原创风格化角色 | StyleProfile 与合适拓扑；复用基础设施 | 有限并行 |
| F7 | AI 与图片转 3D | 固定评测集，多模型比较；AI 为可替换离线工具 | 有限并行 |
| F8 | 产品化与规模化 | 队列、可恢复构建、增量、批量、版本迁移、设备覆盖、发布治理 | 未开始 |

F0–F5 为主线；F6/F7 在共享基础设施成熟后再有限并行。阶段按验收门推进，不以日历或 Agent 自评推进。

### 7.2 F1 执行方式（`docs\AvatarForge_PAE_Final_Baseline_v1.0\prompts\pae\01_新人脸OBJ到Android真机Spike.md`）
第一步只读追踪数据链路（OBJ 输出结构与坐标、OBJ reader、body/eye 分组、PAHT v3 schema/writer/loader、`BaseHumanRenderMeshBuilder` 等 mesh build path、AAssetManager 入口、mode-4 draw path、RenderThread 资源生命周期、Renderer 对多 Mesh Part/UV/材质的实际支持、旧 v3/legacy/JNI 风险）；第二步比较 ≥2 种最小方案（尽量用现有 PAHT v3 表达 vs 保持 v3 兼容的最小 Mesh Part/辅助资源扩展），不预设新建大型容器格式；第三步交方案、白名单、测试、固定机位、性能采集、回滚——**停下等批准**。获批后只改白名单、编译一个 Stage1 资产、真机加载、固定机位 Clay/Wireframe/Material、保留旧 v3 与 legacy 回归、记录日志/哈希/设备数据；不顺手重构 RigV2/Renderer/ShapeModel/AvatarForge UI。静态成功仅是 G1 静态 Runtime Gate。

### 7.3 当前唯一待拍板的路线项：F1 vs Stage 1B

- **最终路线基线 v1.0 与负责人本日表态**：下一步做 **F1**（新人脸 OBJ 到 Android 真机端到端验证）。
- **另一份旧交接（PAE_Project_Handoff，面向独立专家）建议**：先做 **VR-1B / Stage 1B 头脸灰模收敛与验收**（输入/许可/provenance 复核、绑定统计修正与自动化测试、严谨解决 R3、具名 `EastAsianMale01` 头脸 Profile、固定视角重出证据、负责人视觉验收），**不提前开始 Android 接入**；其后再 Stage 2 身体 → Stage 3 模板/Rig 整合 → Stage 4 Host 动态 → Stage 5 Android → Stage 6 外观 → Stage 7 验收。
- 两者不互斥：Stage 1B 的 P1–P3（R3、绑定统计、测试缺口）正是 F1 第一步必须回答的问题。**建议**：按基线走 F1，把 Stage 1B 的 P1–P3 作为 F1 方案阶段的前置检查项一并交付；灰模正式验收（Owner clay acceptance）仍是独立人工 Gate，F1 Spike 不替代它。**由负责人确认后执行。** 代理的详细论证、F1 第一步追加交付物、F0 剩余项与带给专家的问题清单见 `下一步建议_供专家讨论_2026-11-30.md`。

### 7.4 其他待负责人决策
- P6 首个交付物的视觉验收尺度（三选一或分阶段）。
- P7 DEC-05 OPEN 项是否已被后续决策取代。
- AvatarForge 首次提交里程碑（当前已随单仓入库，但 `PACK_MANIFEST` 路径口径与实际平铺不一致，是否整理）。
- 旧目录 / 旧远端删除时点（§1.5）。

---

## 8. 新会话启动顺序

1. 读本文 → `README.md` → `docs\AvatarForge_PAE_Final_Baseline_v1.0\README.md` 与 `docs\00_最终路线冻结决议.md`、`05_阶段路线图与验收门.md`、`07_PAE已知事实基线_2026-11-30.md`。
2. 读子项目规则：`repos\ProceduralAvatarEngine\AGENT.md`、`AGENTS.md`、`PAE_AI_WORKFLOW.md`；`repos\AvatarForge\AGENTS.md`。
3. 只读基线核验：`git -C <根> status -sb`、`log -5`、`ls-remote`（走代理）；`git -C repos\ProceduralAvatarEngine status`（向上定位根仓）；确认 `backups\` 两个 bundle 仍在；确认 `E:\AI-Tools\PAE-human-template-poc` 仍在原位。
4. 若任务涉及构建：先重新 configure（缓存含旧路径）；会话级设置 `JAVA_HOME`；不安装新依赖、不改全局配置。
5. 按阶段提示词执行（`docs\…\prompts\common\01_阶段任务通用协议.md`）；默认只读；先出事实、缺口、风险、最小设计、文件白名单与测试计划，等批准再实施。
6. 每轮产出按 AGENT.md 三类产物；人工 Gate 不代签；负结果如实记录。

---

## 9. 新会话启动提示词（可直接复制）

> 你接手 AvatarForge × ProceduralAvatarEngine（PAE）长期项目。先完整阅读 `E:\AI-Tools\AvatarForge_PAE_Integrated\handoff\HANDOFF_AvatarForge_PAE_v2.0.md`，它是当前唯一上下文入口。
>
> 仓库形态：`E:\AI-Tools\AvatarForge_PAE_Integrated` 是唯一 Git 仓库（monorepo，全新历史，主分支 `master`，远端 `Vin535LFJ/AvatarForge_PAE`）；`repos\AvatarForge` 与 `repos\ProceduralAvatarEngine` 是仓库内两个文件夹，不再各自带 `.git`。旧历史只在 `backups\` 的 bundle 里。
>
> 边界：AvatarForge 负责角色生产、CharacterSpec、资产目录/许可证、AI/编辑工作流；PAE 负责几何、Morph、Rig/Weights、Animation、Runtime Asset、Loader、Renderer 和 Android GLES。外部 OBJ/GLB/FBX/贴图/动作/AI 输出允许作为合规离线输入；Runtime 使用 PAE 自有版本化资源，不依赖 Blender/MakeHuman/MPFB2/Python/在线服务。不重写 PAE，不另造 Renderer；先审计复用。写实与风格化共享基础设施但不强制共用拓扑。路线已冻结，不要因新想法反复推翻架构。
>
> 当前位置：目录迁移与单仓化已完成并验证；下一步主线是 F1（Stage1 人脸 OBJ → PAE Runtime → Android 真机 Spike），执行方式见基线 `prompts\pae\01_新人脸OBJ到Android真机Spike.md`——第一步只读追踪数据链路，第二步最小方案，第三步停下等批准。F1 与 Stage 1B 的关系见交接文档 §7.3，若负责人尚未裁决，先问一句再动手。
>
> 开工前必须本机复核：根仓库 `status`/`log`/`ls-remote`、工作区是否干净、`backups\` bundle 是否在位、`E:\AI-Tools\PAE-human-template-poc` 是否在位、构建环境（JAVA_HOME 指向 JDK 17 会话级设置、SDK `E:\AndroidSdk`、真机 `nunai_max`）。
>
> 没有负责人明确批准，禁止写入或删除文件、移动目录、reset/clean/restore、rebase/merge/cherry-pick、更新依赖、构建、提交或推送。用中文，结论直接、证据清楚；每项事实标注 已验证 / 报告记录 / 未验证。

---

## 10. 相对旧交接文档的变更

| 旧文档 | 处置 | 被取代的内容 |
|---|---|---|
| `HANDOFF_AvatarForge_PAE_v1.0.md` | 原件移至 `backups\handoff-originals-20261130\` | "两个独立 Git 仓库 / 总目录不是 Git 仓库"、"迁移未完成、源码位置未确认"、"PAE 分支待清理"、所有旧远端 GitHub 链接、Step A–C（迁移/分支/只读验收已完成） |
| `PAE_Project_Handoff_2026-11-30.md` | 同上 | "仓库 `Vin535LFJ/ProceduralAvatarEngine`、分支 `poc-sm/shape-model-v2`、远端 HEAD `ad9dcd9`"作为工作基线（现为单仓 `master`，快照内容等价于 `ad9dcd9`+路径修正）；"本地同步状态未核验"（已核验）；其余技术事实、问题与 Stage 1B 建议保留在 §4/§6/§7.3 |
| `新会话启动提示词.md` | 同上 | "两个独立 Git 仓库"、F0 迁移后核验指令（已并入 §9） |

---

## 附录｜关键文件（仓内相对路径，均已验证存在）

**根目录**：`README.md`、`00_…提示词.md`、`01_只读审计报告_2026-11-30.md`、`02_迁移执行记录_2026-11-30.md`、`03_单仓重组与远端迁移记录_2026-11-30.md`、`AvatarForge_PAE_Integrated.code-workspace`

**路线基线** `docs\AvatarForge_PAE_Final_Baseline_v1.0\`：`README.md`、`docs\00`–`08`、`projects\AvatarForge_PROJECT_RULES.md`、`projects\PAE_PROJECT_RULES.md`、`prompts\common\00_双仓库本机基线确认_只读.md`、`prompts\common\01_阶段任务通用协议.md`、`prompts\pae\01_新人脸OBJ到Android真机Spike.md`、`prompts\pae\03_RigV2权重与动画质量.md`、`prompts\pae\04_Renderer材质与写实视觉垂直切片.md`、`prompts\avatarforge\01`–`04`、`prompts\integration\01_跨仓库垂直切片集成验收.md`、`prompts\review\01_独立代码审查与复盘.md`、`PACK_MANIFEST.json`

**PAE** `repos\ProceduralAvatarEngine\`：
- 规则：`AGENT.md`、`AGENTS.md`、`PAE_AI_WORKFLOW.md`、`.agents\skills\pae-project-development\SKILL.md`（+ `scripts\pae_round.ps1`、`references\current-project-state.md`）
- 决策：`docs\architecture-decisions\ADR-011-shape-model-contract.md`、`ADR-013-round-acceptance-contract.md`、`ADR-014-offline-compiled-human-base-topology.md`
- 路线/状态：`docs\roadmap\PAE-PROCEDURAL-HUMAN-GENERATION-MASTER-PLAN.md`、`docs\roadmap\PAE-HUMAN-GENERATION-STATUS.md`、`docs\project-status.md`
- Stage1：`docs\phases\VR-1B\10-geometry-recovery-stage1-head-face-report.md`、`docs\phases\VR-1B\evidence\geometry-recovery-stage1\{face-recovery-metrics.md, east-asian-male-01-body-eyes.obj, images\}`、`tools\human-template-poc\host\src\wp7_face_recovery_main.cpp`、`tools\human-template-poc\host\CMakeLists.txt`
- Demo 报告：`docs\phases\VR-1B\03-demo-d1-pose-driven-paht-report.md`、`04-demo-b-appearance-report.md`、`05-demo-axilla-h5-weight-transition-report.md`、`06-demo-level2-procedural-refinement-report.md`、`07-demo-pbr-texture-pipeline-report.md`、`09-demo-skin-material-vertical-slice-report.md`
- 运行时源码：`native\procedural\human_template\HumanAppearanceBuilder.cpp`、`HumanTemplateRigAdapter.cpp`、`native\renderer\RenderThread.cpp`、`app\src\main\assets\human_template\pae-human-base-mh-a8bc2d54.paht`
- 专家文档：`docs\research\human-template-reuse\00-README.md`

**AvatarForge** `repos\AvatarForge\`：`AGENTS.md`、`README.md`、`THIRD_PARTY_NOTICES_TEMPLATE.md`、`docs\00_START_HERE.md`、`docs\00_统一产品定位与架构.md` … `06_本地AI提示词使用指南.md`、`docs\F0_跨仓库联合只读审计报告_2026-11-30.md`、`docs\PACK_MANIFEST.json`、`docs\prompts\`、`assets\`

**交接结束。**
