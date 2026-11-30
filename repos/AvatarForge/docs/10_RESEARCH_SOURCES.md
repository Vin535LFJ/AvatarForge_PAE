# 10 — 资料文档与权威来源

> 快照日期：2026-11-30。模型版本、许可、API 和硬件要求可能变化；开始集成前重新核验官方仓库、model card、license 和 dependencies。

## 人体模型 / 面部重建

1. **Meta MHR — Momentum Human Rig**  
   https://github.com/facebookresearch/MHR  
   官方 README 描述：45 identity parameters、204 pose/model parameters、72 facial expression controls、7 LOD、non-linear pose correctives；仓库标注 Apache-2.0。适合学习身体形状、Rig、表情和姿态修正。注意它是模型系统/参数化身体基础，不是完整电影级服装和头发资产。
2. **MHR face expression mapping**  
   https://github.com/facebookresearch/MHR/blob/main/docs/face-expressions.md  
   72 个 artist-sculpted sparse semantic blendshapes，参考 FACS；研究表情语义和映射方式。
3. **SMPL-X**  
   https://smpl-x.is.tue.mpg.de/  
   统一身体、手和面部参数化人体研究。下载、权重和衍生资产许可单独确认。
4. **DECA**  
   https://deca.is.tue.mpg.de/  
   人脸形状、表情和细节分层重建的研究参考；代码/权重/数据许可另核验。
5. **ECON**  
   https://econ.is.tue.mpg.de/  
   单图穿衣人体重建研究；检查依赖模型许可。
6. **MetaHuman**  
   https://www.metahuman.com/  
   https://dev.epicgames.com/documentation/en-us/metahuman  
   高保真角色生产和视觉质量参考。不要默认其资产可以在 UE 外自由分发。

## 图像到 3D

7. **Microsoft TRELLIS.2**  
   https://github.com/microsoft/TRELLIS.2  
   https://www.microsoft.com/en-us/research/workbench/project/trellis  
   官方描述为 4B image-to-3D、O-Voxel arbitrary topology 和 PBR attributes。当前 README 列 Linux/CUDA 环境，并提到至少 24GB NVIDIA GPU；MIT 代码/模型声明，第三方依赖有独立许可。
8. **Tencent Hunyuan3D 2.1**  
   https://github.com/Tencent-Hunyuan/Hunyuan3D-2.1  
   `Notice.txt` 与 License 规定 Community License 和第三方依赖条款；务必阅读最新协议全文。
9. **Stability AI Stable Fast 3D**  
   https://github.com/Stability-AI/stable-fast-3d  
   面向单图快速网格重建、UV 和材质预测；使用 Stability AI Community License，不能简单视为 MIT。
10. **Tripo**  
    https://www.tripo3d.ai/  
    托管式 image/text-to-3D 供应方；检查 API terms、隐私、输出权利和 SLA。

## 3D 资产与材质交换

11. **Khronos glTF 2.0 Specification**  
    https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html  
    作为 mesh、skin、animation、morph target 和 Metallic-Roughness 资产格式主规范。
12. **Khronos glTF Extension Registry**  
    https://github.com/KhronosGroup/glTF/blob/main/extensions/README.md  
    查看材质扩展：clearcoat、sheen、transmission、volume、ior、specular、anisotropy、texture_basisu 等。
13. **Khronos glTF Sample Assets**  
    https://github.khronos.org/glTF-Assets/  
    用于建立 importer conformance / golden test，每个模型带许可说明。
14. **Blender glTF Manual**  
    https://docs.blender.org/manual/en/latest/addons/scene_gltf2.html  
    作为可选离线导入/导出和扩展兼容检查参考；Blender 不是 Runtime 依赖。

## 神经渲染 / 视频模型技术

15. **NVIDIA DiffusionRenderer: Neural Inverse and Forward Rendering with Video Diffusion Models, CVPR 2025 Oral**  
    https://research.nvidia.com/labs/toronto-ai/DiffusionRenderer/  
    研究视频扩散先验如何用于神经反向/正向渲染。适合后续研究 G-buffer / scene attribute prediction / relighting；不是即插即用的皮肤贴图导出器。

## PAE 经验来源

16. PAE Status Board  
    https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/roadmap/PAE-HUMAN-GENERATION-STATUS.md
17. PAE PBR texture pipeline report  
    https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/VR-1B/07-demo-pbr-texture-pipeline-report.md
18. PAE Skin material vertical slice  
    https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/phases/VR-1B/09-demo-skin-material-vertical-slice-report.md
19. PAE Character Instance Contract  
    https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/architecture/human-character-instance/01-character-instance-contract.md
20. PAE Rig V2 Architecture  
    https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/architecture/human-rig-v2/01-rig-v2-architecture.md
21. PAE ADR-012 Saltline method study (Research Only)  
    https://github.com/Vin535LFJ/ProceduralAvatarEngine/blob/poc-sm/shape-model-v2/docs/architecture-decisions/ADR-012-saltline-module-study.md

## 搜索/引用时的注意

- 先查论文/官方仓库，再查二手教程；
- 把论文结果、官方 README、自己运行结果分开写；
- 不把“模型可以生成 3D”写成“可以生成带 Rig 的生产级数字人”；
- 对硬件时间/显存必须注明官方测试环境，不将 H100 数据外推到普通 GPU；
- 对许可必须查看实际下载的权重版本和依赖许可证，仓库 README 只是起点。
