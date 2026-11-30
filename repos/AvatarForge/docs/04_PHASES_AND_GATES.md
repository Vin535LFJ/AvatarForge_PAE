# 04 — 阶段路线、交付和验收 Gate

> 规则：阶段顺序不能因为某个模型 Demo 好看就跳过资产、Rig、动画和运行时验证。每个 Gate 必须交付可运行结果、自动测试、截图和性能/质量报告。

## P0 — 需求冻结与技术侦察

**目标：** 建立单一权威目标，选择可合法研究的资产和候选模型，不写生产代码。

交付：
- 最终目标、质量分级、角色样板规格；
- 资产许可台账和数据 provenance 模板；
- glTF importer 库 feature matrix；
- Desktop GLES preview 技术 Spike 计划；
- 选定第一批写实与卡通资产候选。

Gate P0：每个资产能确认来源/许可/允许使用方式；路线没有依赖未确认授权的模型；开发任务有精确文件边界。

## P1 — 最小角色资产导入和桌面预览器

**目标：** 实际加载高质量 GLB，确认新项目运行时能承载复杂角色。

实现：Scene/Camera/Light、Mesh/Material/Texture、Skin、Morph、Animation 的最小可用链路；GLB inspect/validate 报告；标准视角截图。

交付：
- 一个写实人体/头部样本 GLB 能显示；
- 一个卡通角色 GLB 能显示；
- 360° camera orbit；
- Clay、BaseColor、Material 和 lighting debug views；
- asset package manifest。

Gate P1：无丢失纹理、错法线、反向坐标、错骨骼；所有素材来源可追踪；PC viewer 可重复启动并打开同样资产。

## P2 — 写实与可爱风格化两个视觉垂直切片

**目标：** 固定几何，先实现两种视觉表现的明显差异和各自的可接受质量。

写实切片：GGX/IBL、皮肤 Albedo/Normal/Roughness、基础 SSS、眼睛材质、头发与布料材质、影子。  
卡通切片：明确的造型/比例、眼睛系统、头发分束、柔和 stylized BRDF、轮廓光和色彩管理。

交付：
- Realistic Human 01：正面/45°/侧面/背面/脸近景；
- Cute Stylized 01：同样视角；
- Clay vs Material vs Final Lighting 比较；
- 两种角色的固定灯光和动作测试。

Gate P2：真人材质不是塑料/蜡；卡通不是套 Toon 的普通人体；近景和全身都成立。必须先负责人视觉验收。

## P3 — Rig、表情和动态质量

**目标：** 两种角色可以进行基本可控动作。

交付：
- Source skeleton → SemanticSkeleton 映射；
- 基础 Retarget；
- Blink、JawOpen、Smile、Brow 等 Morph 映射；
- idle/walk/reach；
- 肩/腋窝/肘/膝/手指形变对照；
- bind pose identity、weight coverage 和错误关节报告。

Gate P3：无严重蒙皮翻面、穿插、面部破裂；动作可重复、确定性；形变问题有明确报告，不用截图掩盖。

## P4 — Android GLES3 移植与设备分级

**目标：** 在真实 Android 设备上运行 P2/P3 角色。

交付：JNI/asset loading、shader variants、GPU skinning 或可测量的 CPU fallback、纹理格式和 LOD 策略、surface lifecycle。

Gate P4：目标设备列表明确；每台设备有稳定帧时间/内存数据；切后台/恢复、资源释放、重复加载和长时间运行通过。

## P5 — 单图到 3D 离线实验（先评测，不先集成）

**目标：** 同一真人照片、同一卡通参考图横向比较图像到 3D 候选模型。

候选：TRELLIS.2、Hunyuan3D 2.1、Stable Fast 3D；真人方向补充 MHR 参数拟合、DECA/ECON 等研究。每个候选独立环境，不把模型依赖装进 Runtime。

评估：视角补全、形体像不像、面部结构、纹理/材质、拓扑、UV、开放/非流形、是否可重拓扑、Rig 成本、推理时间、显存、许可证。

Gate P5：选出一个主候选和一个备选；明确其输出需要哪些后处理；对商业/分发许可完成书面审查。

## P6 — 图片到可动画 Avatar 的转换链

**目标：** 不只拿到网格，还拿到可控角色。

步骤：输入图像 → 生成/拟合 mesh → 结构检查 → retopo/UV → 材质校正 → rig mapping/weight → facial morph → LOD → `.avpkg` → P1/P2 viewer。

Gate P6：至少一个真人和一个卡通图片输入样本通过多视角、基本动作和材质测试；对单图推测出来的背面/遮挡区域标记不确定性。

## P7 — CharacterSpec 和参数化定制

**目标：** 用户用自然语言/参数控制角色的 style、identity、body shape、face、hair、clothes、material、expression。

LLM 输出严格 schema 的 `CharacterSpec`；Validator 检查范围和冲突；Deterministic Builder 产生配置/资产变体；不能让 LLM 任意生成 C++ 或运行时 shader。

Gate P7：同一 Spec 多次执行得到可复现结果；非法参数安全降级；有 profile/version/hash。

## P8 — 神经反演和视频模型视觉先验增强

**目标：** 把真实图片/视频的视觉知识转成稳定材质或渲染参数，逼近高质量 AI 视频单帧观感。

研究：inverse rendering、G-buffer prediction、Albedo/Normal/Roughness estimation、neural texture/relighting、detail baking、reference-render distillation。DiffusionRenderer 是研究参考，不是开箱即用的角色材质导出器。

Gate P8：生成纹理在多个灯光和角度下稳定；无明显视角贴图欺骗；输出能进入 PAE Runtime；有性能与许可说明。

## 项目完成定义

- 两套角色风格能在 Desktop Viewer/Android 路径表现；
- 支持可控的表情、动作和多角度观察；
- GLB 输入、`.avpkg` 输出和资产来源追踪稳定；
- 至少一条真人和一条卡通图像生成工作流有可复现结果；
- 有明确设备性能等级和视觉基准，而不是笼统宣称“接近 AI 视频”。
