# PAE Human Generation — STATUS BOARD

Authority: [`PAE-PROCEDURAL-HUMAN-GENERATION-MASTER-PLAN.md`](PAE-PROCEDURAL-HUMAN-GENERATION-MASTER-PLAN.md)
Updated: 2026-11-29 · Branch `poc-sm/shape-model-v2` @ `a8d340e`（本地=远端，ls-remote 实测；前次 `c7acdc3`/`d40e213`）

状态枚举：NOT STARTED / DESIGN / IMPLEMENTED / TECHNICAL PARTIAL / VISUAL BLOCKED / ACCEPTED。
规则：Host 通过 ≠ Android 通过；静态完整人体 ≠ 最终半写实人体；技术指标通过 ≠ 人眼视觉通过。
M2 区分（PAE-WORKFLOW-ACCEPTANCE-01 核对）：`POSE_FRAME_MATH = PASS`（坐标数学 Gate，commits 90fc176/a1739b0）≠ `M2_DEFORMATION_QUALITY = TECHNICAL PARTIAL`（极端姿态未达标）≠ `M2_VISUAL_ACCEPTANCE = NOT ACCEPTED`。数学修复不得写成 M2 整体完成。
治理边界：工作流治理 `PAE Workflow Governance = ACCEPTED / FROZEN`（负责人 2026-11-29 接受并冻结基础建设）；独立于人体里程碑。后续直接用现有工作流，不再扩展 Skill。**主线转向 PAE Human Avatar Demo（负责人 2026-11-29 裁决：交付可运行可观察产品成果优先于局部研究）。** Demo D1 已真机证实：视频→ML Kit 姿态→MotionRuntime→mode-5 PAHT 动态蒙皮→肤色完整人体动态姿态（合成举臂 + 视频驱动均验证）。**Demo B（D2 外观）已真机证实并重做**：mode-5 数字人穿衣有发——衣服改为**采样 PAHT 自身表面的连续 loft/sweep 几何**（上衣躯干+袖、裤子骨盆+裤管），权重从最近 body 顶点转移（空间网格加速，构建 21s→~1s），蓝衣/navy 裤/棕发/暖肤；确定性 probe 证明袖随臂（0.256m≈body 0.302m）、杂散顶点清零、躯干腰部全覆盖（exposed=0）。报告 VR-1B/04 + evidence/demo-b。**腋窝专项 H5（权重过渡带加宽）已实现**：肩腋窝邻域 Top-4 权重扩散，90° 外展最坏边拉伸 12.318×→8.277×（32.8%↓，腕高保留），纯加法运行时平滑、PAHT 资产零改动；但极端举臂腋窝视觉间隙仍在（几何固有拉伸硬限制，部分改善非完全修复），报告 VR-1B/05。H1–H4+肩偏移+DQS治肩均证伪不再试。已知质量项：极端举臂腋窝间隙（H5 部分改善；剩余纯局部松弛瓣/解剖肩胛复合运动未试）、眼睛暗缝（需面部投影）。**Level 2 程序化细化已真机验证**（负责人裁决继续磨程序化、不转专业资产）：衣服连续/头发贴合头皮/眼缩到成人尺寸+眼睑+眉/鼻锚定定位嘴/皮肤 SSS 暖透光；整体读作**风格化原型**。脸触及程序化天花板——眼白贴面无眼窝（PAHT 脸网格平面，需网格级造眼窝或转专业资产），多轮脸迭代不收敛。已校准预期：电影级超出程序化+手机实时边界，DEC-05 目标本为 Level 2 游戏角色（参考图 Layer A 未交付、DEC-05 仍 OPEN）。报告 VR-1B/06 + evidence/demo-level2。**PBR 皮肤贴图管线已真机验证**（外部评审方案可行部分；离线雕刻资产本机不可行——无 Blender/Substance）：stb_image 纹理加载 + 独立 UV VAO（复用已有机制，64B 格式零改动）+ CC0 MakeHuman 皮肤贴图（Toigo bronze，2048²，UV 匹配）+ shader 采样 + SSS；修 sRGB 双重解码 bug（GL_RGBA8 display-ready）。角色从灰 clay → 完整贴图风格化人类，自然肤色+五官，贴图随变形稳固。报告 VR-1B/07 + evidence/demo-pbr。**皮肤材质垂直切片已真机 Before/After**（依据用户已接受视觉参考包 VR-1B/visual-reference）：柔和镜面（rough 0.50/spec 0.10）+ 肤色暖度/饱和 + SSS，皮肤从塑料感→自然柔和光泽（视觉模型确认可接受风格化角色）；程序化毛孔 bump 实验证伪（噪声≠毛孔，已移除，需离线烘焙法线）。fps≈48–55。报告 VR-1B/09 + evidence/demo-skin-material。**脸几何为主导剩余差距**（眼窝/眼睑/结构，需离线专业资产，非椭球）。下一步 PBR：法线贴图/shadow mapping/AO/衣服头发贴图。下一步：D3 人物定制（AppearanceProfile 预设切换）→ D4 真机交付。

## 里程碑总览

| 里程碑 | 状态 | 说明 |
|---|---|---|
| M0 模板基础 | **ACCEPTED** | 真机静态全身 + 损坏拒绝 + 生命周期 + Legacy 回归 |
| M1 形态参数化 | **IMPLEMENTED** | WP3-HOST 测量 + WP3-R2 逆求解器已实现；ANSUR 口径对齐/最终视觉待负责人 |
| M2 骨骼与蒙皮 | **TECHNICAL PARTIAL** | WP4 Host 已实现；极端姿态变形质量未达标 |
| M3 整合实例 | NOT STARTED | 需 M1+M2 通过 + 新授权 |
| M4 Android 动态 | NOT AUTHORIZED | M3 通过后单独授权 |
| M5 动画/IK | NOT AUTHORIZED | M4 稳定后 |
| M6 解剖细化 | PLANNED | |
| M7 材质/头发/服装 | PLANNED | |
| M8 生产验收 | PLANNED | 负责人人眼最终签署 |

## 工作包明细

| WP | 状态 | 代码 | 测试 | 证据 | 未解决 |
|---|---|---|---|---|---|
| WP1 模板编译器 | ACCEPTED | `wp1_compiler_main.cpp` + native human_template | ctest 22/22 | 16 号报告 | — |
| WP2 Android 静态 | ACCEPTED | RenderThread mode-4 | 真机 15 图 | 16 号报告/evidence | — |
| WP2.1 APK 加载 | ACCEPTED | `nativeLoadTemplateAsset` JNI | 真机独立加载 | 17 号报告 | — |
| WP3-HOST-01 测量 | IMPLEMENTED | `wp3_measure/quality/experiment` | 33/33 | 18 号 + evidence | 围度口径已修 |
| WP3-H-R1 修正 | IMPLEMENTED | 锚点/联动/截面 | 33/33 | 19 号 + r1 evidence | 退化绝对阈值（native，白名单外） |
| WP3-R2 求解器 | **IMPLEMENTED** | `wp3_r2.h/.cpp` + `wp3_r2_main.cpp` | known/holdout/unreachable/非加性/确定性 全过 | VR-1B/01a 报告 + evidence/wp3-r2 | armShape 零空间（正则化处理）；ANSUR 口径对齐 |
| WP4-HOST-RIG-01 | **TECHNICAL PARTIAL** | `wp4_rig/skin/weights/poses/quality` | 16/16 | 02 号报告 + 184 图 | 握拳/举臂/深蹲翻面（LBS+网格限制） |
| M2 变形质量改进 | NOT STARTED | — | — | — | DQS/corrective 或 M6 手指细化 |
| Geometry Recovery S1 头/面灰模 | **HOST PRODUCED — OWNER CLAY GATE PENDING** | `wp7_face_recovery_main.cpp` + `ht_render` 平滑着色（可选，默认关） | 几何检查 R1/R2/R4/R5 PASS，R3 PARTIAL（隐藏相交） | VR-1B/10 报告 + evidence/geometry-recovery-stage1（12 图 + OBJ） | 负责人中性灰 Clay 验收未签；面部仅为宏观 target，未做个体化 |
| M3 CharacterInstance | NOT STARTED | — | — | VR-1B/04 计划 | 缓存失效/权重复用规则 |
| M4 Android 动态 | NOT AUTHORIZED | — | — | VR-1B/05 计划 | 设备 palette/UBO 能力 |
| M5 动画/IK | NOT AUTHORIZED | — | — | VR-1B/06 计划 | — |
| M6 解剖 | PLANNED | — | — | VR-1B/07 计划 | — |
| M7 表现 | PLANNED | — | — | VR-1B/08 计划 | Saltline 借鉴范围待研究 |
| M8 验收 | PLANNED | — | — | VR-1B/09 计划 | — |

## 最终状态字段（MASTER-PLAN-01 + WP3-R2 实现后）

```
MASTER_PLAN      = READY_FOR_REVIEW
M1_HOST          = IMPLEMENTED       (WP3-R2 求解器已实现；ANSUR 口径/最终视觉待负责人)
M2_HOST          = TECHNICAL PARTIAL (WP4 已实现；极端姿态质量未达标)
M3_INTEGRATION   = NOT_STARTED
M4_ANDROID       = NOT_AUTHORIZED
M5_ANIMATION     = NOT_AUTHORIZED
M6_ANATOMY       = PLANNED
M7_APPEARANCE    = PLANNED
M8_PRODUCTION    = PLANNED
```

## 代码授权来源

- M1 Host 代码授权：WP3-HOST-01 / WP3-H-R1 任务书白名单（`tools/human-template-poc/host/**` + 对应 docs）。WP3-R2 沿用同一 Host 白名单。
- M2 Host 代码授权：WP4-HOST-RIG-01（`wp4-host-rig-01/01-wp4-host-rig-plan.md` §1 白名单）。
- M3+ 需新授权；M4 Android 必须在 M3 Host 通过后单独授权白名单。**不得把 M1–M8 全部标为已授权实施。**

## 冻结边界（全程）

LegacyRigV1 / BoneId 0–21 / UBO[22] / 64B Vertex Packing / JNI ABI / mode-3 Canonical / mode-4 静态默认行为 / PAHT v3 字段语义。生产路径写入单一权威写入者。