# 06 — 视觉对照资源与基准图册

## 1. 说明

本文件定义视觉验收的参考标准，不把任何电影或商业角色资产当作可直接复制的生产资源。外部图片用于研究和观感对照；下载、嵌入产品或用于模型训练前必须另行确认许可。

## 2. 本项目原创视觉目标图

### Realistic Human 01 — 写实人物目标参考

![Realistic Male 01 Turnaround](../assets/reference-images/realistic_male_01_turnaround_reference.png)

文件：`assets/reference-images/realistic_male_01_turnaround_reference.png`

用途：统一人物规格和镜头布局的视觉方向参考。它是原创 AI 生成的二维图像，不是网格、扫描、精确解剖参考或绑定资产。不得将其视为已经解决拓扑和 Rig 的 3D 样板。

验收需在实际 3D 模型中复现：正面、三分之四、侧面、背面和脸部近景；同一人物身份必须在各视角保持一致。

### Cute Stylized 01 — 可爱动画电影风格目标

当前采用文字基准和外部观察参考，后续由项目原创角色设计补齐本地 turnaround 图。目标为：原创、圆润、亲和、眼神表达强、头身比例协调、发束造型明确、柔和电影动画灯光和高品质材质。禁止复制特定电影角色的可识别外形。

外部观察参考（只用于分析，不代表可再分发）：
- [SplitShire — Cute 3D Cartoon Kid](https://www.splitshire.com/images/a-cute-3d-cartoon-kid-in-realistic-background-NqI3)：大眼睛、圆润脸型、柔和皮肤和发型体块的观察参考。图片/素材使用前核验网站许可。
- [MetaHuman 官方作品页](https://www.metahuman.com/)：观察高质量角色面部、头发和材质工艺；其资产不得假定可自由提取或分发。

## 3. 写实视觉参考资源

- [MetaHuman 官方作品页面](https://www.metahuman.com/)：真人皮肤、面部结构、眼睛、头发、电影级角色生产流程。
- [MetaHuman 文档](https://dev.epicgames.com/documentation/en-us/metahuman)：研究角色生成、导出、Rig/动画和工作流；注意 Epic 许可。
- [MHR 官方仓库](https://github.com/facebookresearch/MHR)：人体网格、Rig、LOD、身份/姿态/表情参数化和形变系统；不是皮肤材质最终参考。
- [PBR 人脸多通道示例](https://www.chongyangma.com/publications/)：观察 Albedo、Roughness、Normal 与最终皮肤外观之间的关系。
- [NVIDIA DiffusionRenderer](https://research.nvidia.com/labs/toronto-ai/DiffusionRenderer/)：研究视频扩散模型作为神经正向/反向渲染先验的路线。

## 4. 格式与资产测试参考

- [Khronos glTF Sample Assets](https://github.khronos.org/glTF-Assets/)：官方整理的 glTF 测试模型；每个模型页提供描述、截图和许可信息。适合验证基础材质、动画、Morph、sheen、clearcoat、transmission 等读取能力。
- [glTF 2.0 Specification](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html)：作为导入字段和 PBR 通道的权威格式依据。
- [glTF Extension Registry](https://github.com/KhronosGroup/glTF/blob/main/extensions/README.md)：查看当前已批准的材质和动画扩展。

## 5. 固定截图相机

每个角色每次验收统一输出：
1. `front_full.png`：全身正面，A-pose 或自然站姿；
2. `three_quarter_full.png`：全身 45°；
3. `side_full.png`：标准侧面；
4. `back_full.png`：背面；
5. `face_front.png`：脸部正面近景；
6. `face_three_quarter.png`：脸部 45° 近景；
7. `eyes_closeup.png`：眼睛、眼睑、眼球近景；
8. `hair_closeup.png`：发际线和发束层次；
9. `material_clay.png` / `material_basecolor.png` / `material_final.png`：材质分层对照；
10. `motion_contact_sheet.png`：眨眼、微笑、转头、举臂、行走帧。

相机、焦距、曝光、环境、色调映射和输出分辨率都要保存在 benchmark preset 中。

## 6. 视觉评分卡

每项 0–5 分，并附截图证据；3 分表示可用原型，不代表目标完成。

| 维度 | 写实角色 | 可爱风格化角色 |
|---|---|---|
| 轮廓/比例 | 真人身体和头部比例 | 风格化但协调、有辨识度 |
| 脸部结构 | 眼窝、鼻、唇、耳、下颌 | 大眼/圆脸/表情结构完整 |
| 皮肤/脸部材质 | 微细节、区域粗糙度、SSS | 柔和、干净、有层次，不塑料 |
| 眼睛 | 角膜、虹膜、湿润度和视线 | 眼神、虹膜层次和高光设计 |
| 头发 | 发际线、分束和方向高光 | 发型剪影、发束造型和层次 |
| 服装 | 布料、结构、褶皱和接缝 | 形状/色彩/材质协调 |
| 动态 | 变形可信、无明显穿插 | 动作可爱且形体稳定 |
| 多视角 | 360° 结构成立 | 360° 设计一致 |
| 光照稳定性 | 不同灯光下不失真 | 各灯光下保持风格 |

通过条件建议：各主维度至少 4/5；任何关键项目低于 3/5 不得用总分平均掩盖。

## 7. 视觉回归规则

- 每个重要 Shader/Asset 变更必须生成固定相机 golden renders。
- 同时比较 pixel diff 和人眼评价；pixel diff 不能代替感知质量判断。
- 保存截图来源：Git SHA、Asset SHA256、Shader version、相机 preset、灯光 preset、设备型号、GLES version、分辨率、帧统计。
- 参考图不能被 AI 改图后再用作真实输出验收；原始 benchmark 需只读保存。
