# AvatarForge × ProceduralAvatarEngine 最终路线基线 v1.0

**基线日期：** 2026-11-30  
**路线状态：** 待用户确认后冻结  
**已核对的 PAE 公开代码参考点：** `poc-sm/shape-model-v2 @ ad9dcd9d5e18ea177dd5fee24f296cdbab065df2`

## 这份资料包的用途

这是一套可长期执行的产品与工程基线，不是一次性头脑风暴。它把 AvatarForge 与 PAE 定义为同一产品系统的两个独立仓库：AvatarForge 负责创作、资产治理与生产工作流；PAE 负责几何/变形/动画/运行时资产与渲染。目标是从目前已有的 PAE 人体模板和 Android GLES 能力出发，逐步形成可编辑、可验证、可复现的写实数字人与原创风格化角色生产系统。

**本版最重要的路线决策：不推倒 PAE、不新建第二套核心渲染器、不要求所有模型从零生成、不要求用户必须通过 Blender/Maya 等 DCC 手工制作。** 合法外部模型和多种生成来源可以进入离线导入/分析/编译流程；正式运行时使用 PAE 自己掌握和验证的运行时数据与渲染路径。

## 文件目录

- `docs/00_最终路线冻结决议.md`：最终路线与不可随意改变的架构决策。
- `docs/01_产品目标与双仓库职责.md`：AvatarForge 和 PAE 的职责边界。
- `docs/02_统一系统架构与数据流.md`：端到端资产数据流和运行时链路。
- `docs/03_核心数据契约.md`：CharacterSpec、资产来源记录、编译产物和 Runtime 接口。
- `docs/04_资产来源许可证与AI治理.md`：外部资产、导入格式、AI 模型和来源治理。
- `docs/05_阶段路线图与验收门.md`：阶段顺序、交付物、验收条件和停止条件。
- `docs/06_工程纪律与路线变更控制.md`：冻结原则、变更门槛、Git 和 Agent 执行纪律。
- `docs/07_PAE已知事实基线_2026-11-30.md`：当前 PAE 已有能力、未完成项和证据链接。
- `docs/08_本地AI执行顺序与使用方法.md`：何时使用每条提示词。
- `projects/AvatarForge_PROJECT_RULES.md`：供 AvatarForge 根目录 `AGENTS.md` 参考/合并的补充规则。
- `projects/PAE_PROJECT_RULES.md`：供 PAE 根目录 `AGENT.md` 参考/合并的补充规则。
- `prompts/`：分仓库、跨仓库和独立审查提示词。

## 如何放进你现有的工作区

你之前的 AvatarForge 目录为 `E:\AI-Tools\AvatarForge_Starter_Pack`，且统一资料已有一部分直接放在 `docs\` 根目录。为了避免覆盖或路径混乱：

1. 解压本资料包到一个独立目录，先不要把内容覆盖到现有仓库。
2. 建议把本包的 `docs` 整个子目录复制到 AvatarForge 仓库的 `docs\AvatarForge_PAE_Final_Baseline_v1.0\`，即形成 `docs\AvatarForge_PAE_Final_Baseline_v1.0\00_最终路线冻结决议.md` 等路径。
3. 把 `prompts` 放在本包独立目录中使用；也可复制到 AvatarForge 的 `docs\prompts\final-baseline-v1.0\`。不要覆盖原有 Prompt 00 或 Starter Pack 内容。
4. `projects` 中的规则是补充建议，不要直接覆盖已有 `AGENTS.md` 或 PAE 的 `AGENT.md`。先比较冲突，再由你决定是否合并。
5. IDE 使用 Multi-root Workspace 分别打开 AvatarForge 和 PAE 两个 Git 根目录。保持两个仓库独立，不移动、不合并。

**注意：** 你本地之前使用的是 `docs` 根目录平铺布局，因此本资料包内所有新提示词都要求 Agent 先确认实际文件路径，不能假设存在 `docs/pae-avatarforge-unified/`。

## 正式执行顺序

1. `prompts/common/00_双仓库本机基线确认_只读.md`：只读确认本机两个仓库、当前分支、HEAD、工作区状态、文档路径和构建条件。
2. 你确认本资料包路线与本机审计没有重大冲突后，将本版标记为 `APPROVED / BASELINE v1.0`。
3. `prompts/pae/01_新人脸OBJ到Android真机Spike.md`：先做方案/文件白名单，得到你明确批准后才实现。
4. Spike 通过后，按 `docs/05_阶段路线图与验收门.md` 顺序推进 AvatarForge 生产管线和 PAE 能力。
5. 每个阶段都独立 Code Review 和 Retro；不允许 Agent 自动启动下一阶段。

## 冻结意味着什么

冻结的是**系统方向、仓库职责、数据流原则、阶段先后和变更程序**，不是把尚未实现的能力写成已实现，也不是禁止根据真实证据修复设计缺陷。正常的实现细节可以演进；改变核心边界必须提交 ADR、证据、迁移与回滚方案，并由项目负责人批准。

## 当前事实边界

本包参考的是 2026-11-30 可见的 PAE 公开源码和报告，不代表你的本机工作树已与远端一致。尤其：最新 Stage1 人脸恢复 OBJ 仍是 Host 产物；既有 `.paht` v3 Android 静态人体渲染已验收，但两者尚无证据证明已端到端接通。RigV2、生产权重、完整写实视觉质量及成熟风格化生产链都不能宣称完成。
