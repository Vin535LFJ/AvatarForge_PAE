# Prompt 08 — First Sprint：P0 侦察与 P1 最小 Spike

```text
你正在全新 AvatarForge 项目中执行第一个 Sprint。首先只读检查当前工作区、开发环境和本资料包。除非用户另行明确批准，不得修改源码或第三方依赖，不得下载大模型权重，不得 commit/push。

目标不是一次性实现角色引擎，而是用最小实验回答 P1 的三个关键风险：
1. C++17 角色资产导入器能否可靠读取目标 GLB 的 mesh/material/skin/morph/animation？
2. Desktop 是否能建立 GLES 兼容上下文，并与 Android 复用同一套 shader/renderer 语义？
3. 是否存在许可明确、质量合适的写实与风格化样板资产用于首轮验证？

请执行：
A. 环境盘点：OS、编译器、CMake、Android NDK、Gradle、GPU、驱动、Android 目标设备、可用显存；
B. 对 cgltf / fastgltf / 其他候选做 C++17、license、morph、skin、animation、material extension、embedded texture 特性矩阵；
C. 对 SDL/EGL/ANGLE/GLFW 等桌面上下文方案做最小兼容性调查，只提出 1 个首选 + 1 个备选；
D. 检查 Khronos glTF sample assets 的许可和测试类型；
E. 建立写实和可爱风格化角色样板候选清单，并检查资产 license；
F. 依据 docs/05 和 docs/08 输出候选选择与未决风险。

输出：
- Sprint report；
- 选型矩阵；
- 最小 P1 工作包及精确文件白名单；
- 推荐的第一批 GLB 测试资产和来源/许可；
- 是否进入 P1 的结论。

不要在这个 Sprint 开始就做：AI 图像生成、神经渲染、完整 UI、材质编辑器、角色编辑器或 Android 高级优化。
```
