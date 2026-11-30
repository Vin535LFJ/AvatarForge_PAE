# 07 — PAE 经验迁移与隔离清单

## 1. 迁移原则

PAE 是经验来源，不是新项目的父级架构约束。新项目采用“吸收已验证事实、重新设计不适用接口”的方式。不要把旧工程整仓复制到新仓库。

## 2. 值得吸收的经验

| PAE 经验 | 新项目处理方式 | 原因 |
|---|---|---|
| Shape/Measurement 的正向模型与逆求解器思路 | 迁移算法思想和测试用例，重新设计参数接口 | 说明参数与真实几何测量之间应建立可验证映射 |
| Semantic bone ID 与 GPU palette index 分离 | **直接作为新架构原则** | 避免资产源骨骼名称和 GPU 数组索引耦合 |
| Shape 改变后重新解析 joints/验证 weights | **保留为缓存一致性原则** | 避免形态改变后仍使用旧关节和蒙皮缓存 |
| Bind Pose identity、确定性、左右对称和拓扑检查 | 迁移测试思路 | 质量不能只看能否绘制 |
| Android JNI / GL thread command / 资源加载流程 | 作为平台经验参考 | 避免在 UI 线程操作 GL 资源 |
| stb_image / PNG/JPEG 解码与独立 UV Attribute 的验证 | 参考已有实现，检查许可证和代码质量后选择性移植 | PAE 已验证过贴图加载、UV 和纹理跟随变形 |
| Before/After 固定相机、设备性能日志和真实机证据 | **直接保留流程** | 能区分视觉改善与主观感觉 |
| 用户最终视觉 Gate 和独立 Code Review / Retro | **直接保留治理方式** | 技术通过不能代替产品验收 |

## 3. 不应继承为新项目硬约束的内容

| PAE 既有选择/问题 | 新项目策略 |
|---|---|
| Mode 0/3/4/5 多套并行人物几何路径 | 不照搬 preview mode 作为生产架构；只有一个 AvatarPackage 入口 |
| SDF + ellipsoid/胶囊体堆叠作为真人脸主路径 | 保留为 blockout/辅助几何/特定程序化生成器，不作为高保真人脸唯一来源 |
| PAHT v3 既有头部拓扑和 UV | 作为历史样本，不限制新项目的头部拓扑和资产格式 |
| LegacyRigV1、BoneId 0–21、UBO[22]、64B vertex packing、旧 JNI ABI | 新项目从零定义版本化数据契约；兼容性只在必要时增加 adapter |
| Mode 3/4 默认显示行为 | 不继承；新项目以 Character Viewer / Asset Browser 为统一入口 |
| 仅用 Blinn-Phong 并称作 PBR | 明确材质模型名称、通道和物理假设 |
| 程序化全脸噪声 bump 模拟毛孔 | 不再使用；使用区域化烘焙 Normal/Detail Maps 并以近景检验 |
| 头皮壳作为正式头发 | 只允许作为 blockout；生产采用发束、发片或适当的毛发表示 |
| 截面 loft 薄壳作为最终衣服 | 只允许作为早期 blockout；生产服装应有独立结构、厚度和动态检查 |
| 先写大量文档再迟迟没有视觉输出 | 每个阶段以运行产物、截图和测试为中心；文档只维护单一权威版本 |

## 4. PAE 已验证的具体事实

状态板（2026-11-29 更新）记录：
- D1 真机验证了视频 → ML Kit 姿态 → MotionRuntime → Mode 5 动态蒙皮路径；
- D2 外观验证了穿衣、有发、身体表面连续衣物几何；
- 2048×2048 CC0 MakeHuman UV 皮肤贴图已进入真机纹理加载管线；
- 皮肤材质垂直切片改善了硬塑料高光，但脸几何仍未达到最终视觉验收；
- 当前已知问题包括眼窝/眼睑结构、头发块状、服装细节和皮肤微观法线/阴影/AO。

具体报告：
- [PAE PBR Texture Pipeline Report](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/VR-1B/07-demo-pbr-texture-pipeline-report.md)
- [PAE Skin Material Vertical Slice](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/VR-1B/09-demo-skin-material-vertical-slice-report.md)
- [Character Instance Contract](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/architecture/human-character-instance/01-character-instance-contract.md)
- [Rig V2 Architecture](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/architecture/human-rig-v2/01-rig-v2-architecture.md)
- [Human Generation Status Board](https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/roadmap/PAE-HUMAN-GENERATION-STATUS.md)

## 5. PAE 素材引用边界

可以用 PAE 文档、代码、截图作为研究依据；新项目若复制源代码或二进制素材，必须确认：
- 仓库许可证覆盖该文件；
- 文件可能有独立的 asset license；
- 是否含有第三方/用户上传/研究用途素材；
- 代码依赖与专利/商标限制；
- 是否需要保留版权声明和 NOTICE。

更推荐先迁移接口和测试思想，再在新项目中重新实现或使用明确许可的第三方依赖。

## 6. Saltline 的可迁移经验

Saltline 的价值不是“它证明程序化系统不需要成熟渲染器”。它的单文件游戏仍然捆绑了成熟的 Three.js 渲染实现，并在其上用代码生成场景几何、材质参数和程序化纹理。可迁移的是：

- 把几何原语、材质函数和场景内容组织成参数化、可重复构建的系统；
- 用多尺度噪声、分形/Voronoi 等方法表达锈蚀、混凝土、沥青等材质变化；
- 程序化资源不等于从零实现光栅化、BRDF、阴影和色彩管理；
- 成熟渲染器负责通用渲染基础，项目代码专注于资产与风格规则。

AvatarForge 应吸收“参数化表达 + 成熟渲染基础 + 可组合材质函数”的方法，而不是引入 Three.js/JavaScript 到 C++ Runtime。

参考：[Saltline Fable 5.2](https://github.com/realcodebear/saltline-fable-5.2)。PAE 中对应的 ADR-012 明确是 `ACCEPTED — RESEARCH ONLY`，不是生产引擎集成授权。

## 7. PAE 已验证 CC0 皮肤贴图线索

PAE 的 `07-demo-pbr-texture-pipeline-report.md` 记录过一张 MakeHuman UV 布局的 2048×2048 `skin_bronze.png`，来源标注为 Toigo Natural Male Skin / `light_skin_male_bronze`、CC0-1.0。新项目可以把它作为候选测试纹理，但必须从 PAE 的 `assets/human_template/PROVENANCE.md` 和实际文件重新核对来源、哈希和许可后再复制；不得只凭报告文字就将其作为新项目生产资产。
