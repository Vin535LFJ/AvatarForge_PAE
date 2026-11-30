# AvatarForge 项目补充规则（供根目录 AGENTS.md 合并参考）

> 本文件是补充建议，不自动覆盖现有 AGENTS.md。若与仓库现有规则冲突，必须先报告并由负责人决定。

## 产品定位
AvatarForge 是 AvatarForge × PAE 统一系统中的创作、生产、资产治理和用户交互层。它不是第二个角色 Runtime，也不是第二个核心 Renderer。

## 核心职责
- Character Project、CharacterSpec、StyleProfile、Parameter Catalog。
- Asset Catalog、License/Provenance、版本/hash 管理。
- Source Asset Intake 和 Import/Build Orchestration。
- 角色编辑交互、任务组织、AI 工具接入、QA 面板。
- 调用 PAE Offline Core/Compiler，不复制 PAE 网格、Morph、Rig、Weights 或 Renderer 算法。

## 数据原则
- CharacterSpec 只表达语义意图，不暴露 PAE 内部顶点索引或 GPU 布局。
- 每个参数必须有 unit/range/default/status/backend mapping/validation。
- 未验证参数必须标为 DECLARED 或 EXPERIMENTAL，禁止伪装为 SUPPORTED。
- 所有源资产登记来源、revision、license、SHA-256 和允许用途。
- 外部 OBJ/GLB/FBX/AI 结果走离线 Intake/Compiler；不得把外部 DCC 程序作为产品 Runtime 依赖。

## PAE 集成原则
- 通过版本化 CLI/API、构建产物和报告与 PAE 协作。
- 固定 PAE commit/release，不直接依赖不稳定内部源文件。
- 不复制 PAE 核心算法、不新建并行 Renderer。
- 不擅自改变 PAHT/Runtime Package schema；提出兼容变更时必须附 ADR/Spike。

## AI 与外部资源
- AI 是可选工具，不是角色 Runtime 的必要条件。
- AI 产物按普通资产管理，必须通过许可、结构和视觉 QA。
- 不把参考图自动视为可再分发纹理或训练材料。

## 工程纪律
- 开工先检查路径、Git 状态、分支、HEAD 和用户未提交变更。
- 先只读 Audit/Plan，再审批文件白名单，之后才实现。
- 不未经授权执行破坏性 Git 命令、安装、下载、系统设置修改、commit/push。
- 每轮只解决一个阶段目标，输出 Diff、测试、日志、截图、哈希和风险。
- 完成后停止，不自动启动下一阶段。
