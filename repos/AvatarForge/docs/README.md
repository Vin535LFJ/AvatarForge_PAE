# AvatarForge × PAE 统一推进资料包

**版本：** 1.0  
**整理日期：** 2026-11-30  
**PAE 复核基线：** `poc-sm/shape-model-v2 @ ad9dcd9d5e18ea177dd5fee24f296cdbab065df2`

## 这份资料包要解决什么

把两条看似独立的项目路线统一成一个产品系统：

- **PAE：当前可运行的 C++ / Android NDK / OpenGL ES 3.x 实现与渲染基础。** 优先复用它已经验证的模板加载、网格构建、Android GLES 渲染、材质和设备测试能力。
- **AvatarForge：长期的可编辑 3D 角色生产系统。** 建立角色语义参数、资产来源/许可证管理、离线导入与编译、形态控制、Rig/Weights、材质、头发/服装、角色编辑、验证、AI 辅助生成等能力。

这不是“PAE 一个项目、AvatarForge 另一个完全独立的渲染器”。它们是同一产品体系的底座和扩展层。**短期代码可以继续放在两个 Git 仓库中，先通过清晰接口协作；不急着合并仓库，也不重复建设渲染器。**

## 如何放入现有 AvatarForge 工作区

这是一份**增量文档包**，不是要覆盖你之前解压的 Starter Pack。

1. 解压本 ZIP。
2. 将其中 `docs/pae-avatarforge-unified/` 整个目录复制到现有 AvatarForge 根目录的 `docs/` 下。
3. 不覆盖旧文件；如果目标目录已存在，先比较再合并。
4. 在 IDE 中使用 Multi-root Workspace 同时打开：
   - 现有 AvatarForge 根目录（此前审计记录的路径为 `E:\AI-Tools\AvatarForge_Starter_Pack`，以你本机实际目录为准）；
   - 本地 `ProceduralAvatarEngine` 仓库根目录。
5. 确认两个 Git 根目录分别识别，当前分支和工作区状态可查看。
6. **先只发送 `prompts/00_跨仓库联合只读审计.md`。** 不要一次性把所有 Prompt 发给 Agent。

如果 IDE 暂时不能打开 Multi-root Workspace，至少先打开 AvatarForge 项目，并在提示词中提供 PAE 本地仓库路径；不要让 Agent 自行遍历整个磁盘寻找仓库。

## 先读哪些文件

| 顺序 | 文件 | 用途 |
|---|---|---|
| 1 | `00_统一产品定位与架构.md` | 确认这是一套系统，而不是两个独立引擎 |
| 2 | `01_PAE最新代码复核与事实边界.md` | 区分已经实现、部分实现和未验证 |
| 3 | `02_统一资产数据与运行时架构.md` | 定义 CharacterSpec、PAEHumanTemplate、Asset Compiler、PAE Runtime 的关系 |
| 4 | `03_阶段路线图与验收门.md` | 按阶段推进，避免再次大规模转向 |
| 5 | `04_图片参考与代码证据链接.md` | 真实灰模图、材质图、代码与报告链接 |
| 6 | `05_资产许可证与来源治理.md` | 防止误用第三方模型、贴图或代码 |
| 7 | `prompts/` | 按阶段调用的本地 AI 提示词 |

## 对原 Starter Pack 执行顺序的调整

原 Starter Pack 中“先独立实现 Desktop GLB Viewer”的路线保留为历史备选，但**不再是当前第一项工程任务**。PAE 已有经 Android 真机验收的 `.paht` 静态人体模板加载与 GLES 渲染。当前先验证 Stage1 新人脸能否进入现有 PAE Runtime；GLB/glTF 继续作为可选离线交换/导入格式。不要因此删除或覆盖旧 Prompt/文档，等联合审计后再形成明确的 supersession 记录。

## 重要边界

- 本资料包没有修改你的 PAE 或 AvatarForge 本地仓库。
- 本资料包**没有**把 PAE 最新人脸恢复 OBJ 冒充为已经进入 Android；它仍是 Host-only 产物。
- PAE 的静态 `.paht` 人体 Android 渲染已在指定设备验收；RigV2 动画、生产权重、最终数字人视觉质量仍未完成。
- 所有 PAE 代码、报告和图片链接均固定到可追溯的 GitHub 分支/提交或文件路径。文档内图片使用远程 raw URL，Markdown 预览时需要联网。
- 外部作品图只用于观察质量维度，不授权复制角色、纹理、模型或训练数据。
- 任一阶段均不自动获得 Git commit / push、破坏性操作、目录迁移或大规模重构授权。

## 推荐的第一步

在 IDE 中打开双仓库工作区，阅读 `00_统一产品定位与架构.md`，随后发送：

`docs/pae-avatarforge-unified/prompts/00_跨仓库联合只读审计.md`

本轮只读。审计报告经你审核后，再单独授权 PAE 人脸接入 Spike。
