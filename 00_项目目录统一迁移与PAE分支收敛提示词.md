# AvatarForge × PAE 项目统一迁移与 PAE 分支收敛提示词

> 用途：交给 Cursor、Claude Code、Codex 或其他能够访问本机文件系统与 Git 的编程代理。
>
> 工作方式：先盘点并给出执行计划；经用户明确批准后，再进行目录迁移和 PAE 本地分支清理。远程分支删除必须单独批准。
>
> 目标项目根目录：`E:\AI-Tools\AvatarForge_PAE_Integrated`

---

## 可直接交给本地 AI 的完整提示词

你现在担任本机项目迁移负责人、Git 仓库管理员和工程安全审查员。请协助我把 AvatarForge 与 ProceduralAvatarEngine（PAE）统一整理到一个总项目目录中，并让 PAE 只保留经过核验的最新开发分支。

这不是把两个代码仓库合并成一个仓库，而是建立一个统一的项目工作区：**一个总目录、两份独立 Git 仓库、一套共同的产品路线文档和一份多根工作区配置。**

## 1. 已知环境与目标

总项目根目录已经存在：

```text
E:\AI-Tools\AvatarForge_PAE_Integrated\
```

我已经把 `AvatarForge_PAE_Final_Baseline_v1.0.zip` 解压到了这个目录附近。当前能确认的路线文档目录为：

```text
E:\AI-Tools\AvatarForge_PAE_Integrated\AvatarForge_PAE_Final_Baseline_v1.0\AvatarForge_PAE_Final_Baseline_v1.0\docs\
```

该 `docs` 目录内有：

- `00_最终路线冻结决议.md`
- `01_产品目标与双仓库职责.md`
- `02_统一系统架构与数据流.md`
- `03_核心数据契约.md`
- `04_资产来源许可证与AI治理.md`
- `05_阶段路线图与验收门.md`
- `06_工程纪律与路线变更控制.md`
- `07_PAE已知事实基线_2026-11-30.md`
- `08_本地AI执行顺序与使用方法.md`

AvatarForge 和 PAE 的原始仓库目前位于其他本机目录，**具体源路径尚未在本提示词中确认**。你必须先搜索并识别真实仓库路径，不能仅凭文件夹名称猜测，也不能把旧副本、压缩包解压副本或备份误认成当前工作仓库。

目标目录结构建议如下：

```text
E:\AI-Tools\AvatarForge_PAE_Integrated\
│  README.md
│  AvatarForge_PAE_Integrated.code-workspace
│
├─docs\
│  └─AvatarForge_PAE_Final_Baseline_v1.0\
│      ├─README.md
│      ├─docs\
│      ├─projects\
│      └─prompts\
│
├─repos\
│  ├─AvatarForge\                  # AvatarForge 独立 Git 仓库，保留自己的 .git
│  └─ProceduralAvatarEngine\       # PAE 独立 Git 仓库，保留自己的 .git
│
├─workspace\                       # 可选：本机工作区辅助文件，不放项目源代码
└─backups\                         # 迁移前备份、PAE 分支 bundle 等
```

如实际仓库名称与建议名称不一致，可以在报告中提出更合适的目标目录名，但不能擅自改变两个仓库的身份或仓库内部结构。

## 2. 两个仓库的长期职责不可改变

- **AvatarForge**：角色创作与生产系统，负责 CharacterSpec、角色语义参数、风格配置、资产目录、许可证和来源记录、模型导入、离线编译编排、AI 工具接入、编辑体验和质量检查。
- **PAE**：底层几何、角色数据处理和实时运行时，负责人体/角色几何、形态变形、Rig、Weights、Animation、运行时资源格式与加载、Renderer 和 Android/OpenGL ES 真机运行。
- 二者保持独立 Git 历史与独立仓库规则，通过清晰、最小、版本化的数据契约协作。
- 不把 AvatarForge 代码合并进 PAE，也不把 PAE 代码复制进 AvatarForge。
- 不重写 PAE，不另建一套重复的核心 Renderer。
- 允许依法使用 OBJ、GLB、FBX 等外部模型和 AI 生成资产作为参考、输入、离线编译来源或测试样本；不得因此引入专业 DCC 软件作为最终 Runtime 必需依赖。
- 以 `00_最终路线冻结决议.md` 和 `05_阶段路线图与验收门.md` 为产品方向和阶段顺序的基线；本次只做目录治理和 Git 分支治理，不重新设计产品架构。

## 3. 最高优先级：数据安全与禁止事项

在完成盘点并得到我明确批准前，只允许只读操作。

绝对禁止：

1. 不得运行 `git reset --hard`、`git clean -fd`、`git checkout -- .`、`git restore` 等会丢弃工作区内容的命令。
2. 不得自动 stash、commit、amend、rebase、merge、cherry-pick、push 或 pull。
3. 不得覆盖目标目录中已有的同名文件夹或文件。
4. 不得删除原始 AvatarForge / PAE 源目录；迁移完成并验证前，原始目录必须保留。
5. 不得移动或删除 `.git`，不得将两个仓库合并为一个 Git 仓库，不得对总目录执行 `git init`。
6. 不得因为某分支提交日期较新，就直接认定它是计划要求保留的分支；必须结合路线文档、远端状态、提交历史和差异审计。
7. 不得未经批准删除远程服务器上的分支。删除本地分支与删除远程分支是两项不同操作。
8. 不得删除 tag、release、Git LFS 对象、submodule 或其他仓库元数据。
9. 不得为了让目录整齐而删除日志、构建产物、未跟踪文件、忽略文件、用户素材或本地配置。先识别、记录，再由我决定。
10. 不得把备份放到将被清理的仓库目录里面。

若发现工作区有未提交修改、未跟踪文件、冲突、正在使用的 worktree、submodule、Git LFS、`.git` 文件（而非目录）、超出目标根目录的链接或其他迁移风险，必须先报告并停止相关操作，不能自行“修复”。

## 4. 第一阶段：只读盘点（现在立即执行）

### 4.1 识别真实目录

在 `E:\AI-Tools\AvatarForge_PAE_Integrated` 及其合理的上级/同级目录内识别：

- 当前实际使用的 AvatarForge Git 仓库根目录；
- 当前实际使用的 PAE Git 仓库根目录；
- 路线资料包的真实根目录；
- 是否存在重名副本、旧副本、备份、压缩包解压副本；
- 目标 `repos`、`docs`、`backups` 是否已存在及是否含有内容。

通过 `.git`、`git rev-parse --show-toplevel`、远程 URL、项目配置和近期提交判断仓库身份。不能仅凭目录名判断。

### 4.2 分别检查两个仓库

对 AvatarForge 和 PAE 分别收集：

```powershell
git rev-parse --show-toplevel
git status --short --branch
git branch -avv
git branch --show-current
git log -n 15 --date=iso-strict --format="%h %ad %d %s"
git log --all -n 30 --date=short --format="%h %ad %d %s"
git remote -v
git tag --list
git worktree list --porcelain
git submodule status
```

根据情况补充：

- `git status --porcelain=v2 --branch`；
- `git count-objects -vH`；
- `git lfs ls-files` / `git lfs status`（仅在已安装且仓库使用 LFS 时）；
- 检查 `.git` 是目录还是文件，以及 `gitdir` / `commondir` 指向；
- 检查 `.gitmodules`、`.git/info/exclude`、`.gitignore` 和仓库内的本地配置依赖。

报告必须明确区分：已跟踪修改、未跟踪文件、忽略文件、暂存区修改、冲突和干净工作区。不能把 `git status` 未显示的忽略文件当作不存在。

### 4.3 确认 PAE 唯一保留分支

已知此前对 PAE 的核查基线是：

```text
候选分支：poc-sm/shape-model-v2
候选提交：ad9dcd9d5e18ea177dd5fee24f296cdbab065df2
核查日期：2026-11-30
```

这只是**待核验候选**，不是授权你无条件切换到该分支。你必须在当前本机仓库和远端上验证：

1. 该分支是否仍存在；
2. 它是否包含计划所依赖的最新实现和提交；
3. 是否有比它更新且属于当前正式计划的分支；
4. 它与 `origin` 对应分支是否一致，是否存在 ahead / behind / diverged；
5. 其他分支是否包含目标分支没有的独有提交、修复或用户工作；
6. 是否有 worktree 正在使用待删除分支；
7. 当前仓库是否有多个 remote，不能只检查名为 `origin` 的远端。

至少通过以下方式比较候选保留分支与其他本地分支：

```powershell
git log --left-right --cherry-pick --oneline <保留分支>...<待评估分支>
git diff --stat <保留分支>...<待评估分支>
git merge-base <保留分支> <待评估分支>
```

根据结果将每个分支分为：

- 建议保留为唯一活动分支；
- 已合并，可安全删除本地分支；
- 未合并但已确认无价值（必须列出独有提交和差异）；
- 未合并且可能包含有价值工作，禁止删除；
- 远程分支，等待远程删除的单独决策；
- worktree 正在使用，暂不能删除。

不能以“分支旧”“提交时间早”或“名字不像最新”作为删除理由。

### 4.4 第一阶段输出

请输出完整审计报告，至少包括：

1. 当前目录树和真实仓库绝对路径；
2. 两个仓库的远程 URL、当前分支、HEAD、工作区状态；
3. 路线包当前实际位置和目标位置；
4. 目标目录中已有内容和冲突；
5. PAE 分支清单、唯一候选保留分支及证据；
6. 每个拟删除分支的独有提交、diff 概况和删除风险；
7. worktree、submodule、LFS、`.git` 文件、符号链接等特殊情况；
8. 文件迁移前备份方案、预计磁盘占用和回滚办法；
9. 分步骤迁移命令（先展示，不执行）；
10. 分步骤分支清理命令（先展示，不执行）；
11. 需要我明确批准的事项。

**第一阶段结束后停止。不要开始移动文件、切换分支或删除任何分支。等待我审阅报告并批准。**

## 5. 第二阶段：经批准后统一目录（不得提前执行）

只有我明确回复批准目录迁移后，才执行本节。

### 5.1 迁移前保护

- 确认两个仓库的工作区状态与第一阶段报告完全一致；若发生变化，重新审计。
- 先确认目标目录不存在同名仓库，或者目标内容已被我明确指定如何处理。
- 选择可回滚方式。优先采用“同盘目录重命名/移动”或“复制、验证、切换、保留源目录”的方式；具体方案必须考虑仓库大小、`.git` 形态、硬链接/符号链接、submodule、LFS 和 worktree。
- 不要用 `/MIR` 等可能删除目标多余文件的镜像命令。
- 不覆盖、不清空任何目录。
- 在 `backups` 中记录迁移清单；如果要复制仓库，应验证关键 Git 状态、文件数量和必要的校验值。

### 5.2 放置路线资料

把现有资料包完整整理为：

```text
E:\AI-Tools\AvatarForge_PAE_Integrated\docs\AvatarForge_PAE_Final_Baseline_v1.0\
```

保留 `README.md`、`docs`、`projects`、`prompts`、`PACK_MANIFEST.json`（如存在）等全部原始内容。不要只搬运 `docs` 下的 Markdown 而遗漏项目规则和提示词。

目前资料包可能存在重复嵌套的目录名：

```text
AvatarForge_PAE_Final_Baseline_v1.0\AvatarForge_PAE_Final_Baseline_v1.0\
```

应根据实际目录结构确定资料包根目录，正确取出其完整内容；不要再制造第三层同名目录。

### 5.3 迁移两个独立仓库

目标建议：

```text
E:\AI-Tools\AvatarForge_PAE_Integrated\repos\AvatarForge\
E:\AI-Tools\AvatarForge_PAE_Integrated\repos\ProceduralAvatarEngine\
```

必须完整保留各自 `.git`、工作区文件、忽略文件、未跟踪文件、Git 配置、hooks（若有）、submodule 关系、LFS 配置和原始提交历史。若仓库有 linked worktree 或 `.git` 指向外部 common dir，先设计专门迁移方案并报告，不得简单移动主目录后留下损坏引用。

迁移后分别验证：

```powershell
git -C <新仓库路径> rev-parse --show-toplevel
git -C <新仓库路径> rev-parse HEAD
git -C <新仓库路径> status --short --branch
git -C <新仓库路径> remote -v
git -C <新仓库路径> worktree list --porcelain
git -C <新仓库路径> submodule status
```

新旧位置的 HEAD、分支和工作区状态应与迁移前一致。验证失败时停止后续操作，优先回滚，不得删除旧目录。

### 5.4 创建统一工作区

在总目录创建 `AvatarForge_PAE_Integrated.code-workspace`，包含两个仓库目录：

- `repos/AvatarForge`
- `repos/ProceduralAvatarEngine`

可添加 `docs/AvatarForge_PAE_Final_Baseline_v1.0` 作为只读参考目录。工作区配置不能改变两个仓库的 Git 根目录。

在总目录创建简洁的 `README.md`，说明：

- 本目录是统一工作区，不是第三个 Git 仓库；
- AvatarForge 与 PAE 的分工；
- 两个仓库的本机相对路径；
- 最终路线文档入口；
- 当前 PAE 唯一活动分支（以实际核验结果为准）；
- 如何打开工作区。

不要在总目录执行 `git init`。不要擅自更改两个子仓库的 `.gitignore` 或项目规则。

## 6. 第三阶段：PAE 本地分支收敛（必须单独批准）

只有我明确批准 PAE 本地分支清理后，才执行本节。

目标是：**PAE 本地只保留一条经核验的正式活动分支；AvatarForge 分支策略不在本次范围内。**

### 6.1 清理前的强制条件

- PAE 工作区必须干净；如果不干净，停止并报告，不得 stash、提交或丢弃。
- 当前分支必须已经是我批准的唯一保留分支。
- 所有 linked worktree 必须核实；不能删除仍被 worktree 使用的分支。
- 所有非保留分支的独有提交和差异必须已经展示给我。
- 必须先在仓库外的 `backups` 目录生成分支备份 bundle，例如：

```powershell
git -C <PAE仓库路径> bundle create <总项目目录>\backups\PAE-before-branch-cleanup.bundle --all
git bundle verify <bundle文件绝对路径>
```

如果 bundle 创建或验证失败，停止，不删除分支。备份文件不得位于 PAE 仓库内部。

### 6.2 本地分支删除原则

- 保留我批准的唯一活动分支。
- 已合并分支优先使用 `git branch -d <branch>`。
- 未合并分支只有在我明确批准其删除、bundle 已验证且已逐条展示独有提交后，才可使用强制删除；不能自动将所有 `-d` 失败的分支改为 `-D`。
- 不删除 tags。
- 不删除 remote-tracking refs，除非有证据表明对应远端分支已经被删除；`git remote prune` 也必须先展示 dry-run/预期影响再操作。
- 删除后用 `git branch -avv` 和 `git status --short --branch` 验证。

### 6.3 远程分支策略

本次默认**不删除服务器上的远程分支**，不执行 `git push origin --delete ...`，也不对其他 remote 做删除。

完成本地清理后，单独列出远端分支及建议处理方式。如果我以后明确要求远程也只保留一条分支，必须先列出 remote 名称、分支名、HEAD、独有提交、是否为默认分支、是否受保护、是否被 PR/MR 使用，然后再取得一次针对远程删除的明确批准。

### 6.4 后续开发纪律

- 后续 PAE 默认在批准保留的唯一正式分支上开发。
- 未经讨论，不创建新的长期并行开发分支。
- 每个阶段按路线文档的验收门推进；完成后以提交记录和测试证据留痕。
- 不允许为了“保持最新”而盲目 reset 到远端，必须先审阅 ahead/behind 和工作区状态。
- 重要里程碑可以打 tag；tag 不等于额外开发分支。

## 7. 最终验收

完成已批准的操作后，提供最终报告：

### 目录结果

```text
E:\AI-Tools\AvatarForge_PAE_Integrated\
├─README.md
├─AvatarForge_PAE_Integrated.code-workspace
├─docs\AvatarForge_PAE_Final_Baseline_v1.0\...
├─repos\AvatarForge\        # 独立 Git 仓库
├─repos\ProceduralAvatarEngine\ # 独立 Git 仓库
└─backups\                   # 迁移/分支备份
```

### 必须证明

1. 两个仓库都位于总项目根目录之下；
2. 两个仓库仍是独立 Git 仓库，remote 和历史未丢失；
3. 路线资料包完整，README、docs、projects、prompts 均在；
4. 两个仓库的迁移前后 HEAD、分支和工作区状态一致；
5. PAE 当前分支是用户批准的唯一活动分支；
6. PAE 本地其他分支按批准范围处理，并有已验证 bundle 备份；
7. 远程分支没有被擅自删除；
8. 原始源目录仍保留，直到我亲自确认新目录可正常工作；
9. 工作区文件能够同时打开两个仓库；
10. 没有擅自执行构建、安装依赖、修改源码、提交或推送。

报告列出实际执行的命令、结果、备份文件路径、未解决事项和回滚方法。不要只说“迁移成功”，必须给出验证证据。

---

## 8. 现在开始

请立即执行**第一阶段只读盘点**。本轮不得进行任何文件移动、目录重命名、分支切换或分支删除。完成后给我审阅完整报告和明确的执行计划，并等待批准。
