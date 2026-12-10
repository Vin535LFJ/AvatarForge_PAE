# AvatarForge × ProceduralAvatarEngine

## 当前 AI 接手入口

从 [AI_IMPLEMENTATION_BRIEF_2026-12-10.md](AI_IMPLEMENTATION_BRIEF_2026-12-10.md) 开始：它记录用户最新目标、两项目职责、已核对的 PAE 视觉问题、资产/许可边界、Deep Research 提示词和下一阶段实施顺序。该文件是交接入口，不取代子项目的 `AGENTS.md`、PAE `AGENT.md`、已接受 ADR 或正式状态板。

本目录是**唯一 Git 仓库**（monorepo），远端 `https://github.com/Vin535LFJ/AvatarForge_PAE.git`，主分支 `master`。
子项目是仓库内的两个文件夹，**不再各自带 `.git`**。

## 两个子项目

| 文件夹 | 职责 |
|---|---|
| `repos\AvatarForge` | 角色创作与生产系统：CharacterSpec、角色语义参数、风格配置、资产目录与许可证/来源记录、模型导入、离线编译编排、AI 工具接入、编辑体验与质量检查 |
| `repos\ProceduralAvatarEngine` | 底层引擎与 Runtime（PAE）：人体/角色几何、形态变形、Rig、Weights、Animation、运行时资源格式与加载、Renderer、Android/OpenGL ES 真机运行 |

二者通过最小化、版本化的数据契约协作；不把 AvatarForge 代码合并进 PAE，也不复制 PAE 代码进 AvatarForge。各子项目根目录的规则文件（`AGENTS.md` / `AGENT.md` / `.gitignore` / `.gitattributes`）在其目录内继续生效。

## 历史说明（2026-11-30）

- 本仓库为**全新历史**。PAE 旧仓库（`poc-sm/shape-model-v2`，85+ 提交）与 AvatarForge 旧目录的提交历史不在本仓库中，完整保存在本地 `backups\`（不入库）：
  - `PAE-before-migration-20261130.bundle`（`ad9dcd9`，含旧远端 `main` / `feature/procedural-character-foundation` / `poc-sm/shape-model-v2` 全部引用，已 `verify`）
  - `PAE-with-path-update-5f08828-20261130.bundle`
  - `AvatarForge-before-migration-20261130.zip`
- 旧远端 `Vin535LFJ/ProceduralAvatarEngine` 与旧本地目录由负责人另行清理。
- 旧历史可 `git clone backups\PAE-before-migration-20261130.bundle <dir>` 完整恢复。

## 路线文档入口

`docs\AvatarForge_PAE_Final_Baseline_v1.0\`

- `README.md` — 资料包总览
- `docs\00_最终路线冻结决议.md` … `08_本地AI执行顺序与使用方法.md` — 产品方向、职责、数据契约、许可证治理、阶段路线图与验收门、PAE 已知事实基线
- `projects\AvatarForge_PROJECT_RULES.md`、`projects\PAE_PROJECT_RULES.md` — 供子项目规则文件参考的补充规则
- `prompts\` — 分阶段执行提示词（F0 只读基线确认 → F1 新人脸 OBJ 到 Android 真机 Spike → …）
- `PACK_MANIFEST.json` — 23 个文件的 SHA256 清单

当前主线：**F1 — 新人脸 OBJ 到 Android PAE Runtime 的端到端验证**（`prompts\pae\01_新人脸OBJ到Android真机Spike.md`）。

## 本地备份（不入库）

`backups\` — 迁移前 bundle / zip / 状态快照 / robocopy 日志、C 盘退役目录散文件留底、旧快照与早期 bundle（`legacy\`）、既有只读归档（`_PAE-Repository-Archive\`）。

## 治理记录（根目录）

- `00_项目目录统一迁移与PAE分支收敛提示词.md` — 迁移授权任务书
- `01_只读审计报告_2026-11-30.md` — 迁移前审计
- `02_迁移执行记录_2026-11-30.md` — 目录迁移的命令、验证证据与回滚方法
- `03_单仓重组与远端迁移记录_2026-11-30.md` — 单仓化、旧远端处置与经验总结

## 如何打开

VS Code / Cursor：`File → Open Workspace from File…` → `AvatarForge_PAE_Integrated.code-workspace`（或直接打开本目录）。

## 外部依赖目录（未迁入，保持原位）

- `E:\AI-Tools\PAE-human-template-poc` — MakeHuman CC0 原始资产与隔离实验区，被 `repos\ProceduralAvatarEngine\.agents\skills\pae-project-development\scripts\pae_round.ps1` 的 `$Assets` 绝对路径引用。
