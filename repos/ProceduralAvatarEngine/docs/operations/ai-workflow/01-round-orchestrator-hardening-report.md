# PAE-ROUND-ORCHESTRATOR-HARDEN-01 — 编排器 Fail-Closed 硬化报告

- 日期：2026-11-29
- 分支：`poc-sm/shape-model-v2`
- 基线 HEAD：`c7acdc3`（硬化改动尚未提交）
- 触发：专家复核（远端 `c7acdc3`）指出 `pae_round.ps1` 存在 **Fail-Open** 缺陷
- 范围：仅 host 工作流脚本（`.agents/skills/pae-project-development/scripts/`）；**未动 Android、未改 M2 Gate 签署、未引入 M6/DQS**

## 1. 专家指控核实（对照代码逐条，全部属实）

| 优先级 | 指控 | 核实 |
|---|---|---|
| P0 | `Invoke-Tests` 测试非零只记日志不抛错；EXE 缺失 `continue`；ctest 缺失/非零不阻断 → round 失败仍输出 done | 属实（旧 130–147 行） |
| P1 | 构建警告只统计不阻断 | 属实（旧 112–117） |
| P1 | 边界只查未暂存 tracked；生产变更只提示不阻断；paht 只输出哈希无前后比对 | 属实（旧 152/154/158） |
| P1 | 远端不匹配只 NOTE 不失败 | 属实（旧 241） |
| P1 | commit/push 无分支校验；commit 无脚本级白名单 | 属实 |
| P2 | 基线忽略 untracked；默认路径绑 E 盘 | 属实（旧 90/34–35） |

这是 skill 证据协议自身警告的"把失败包装成成功"。承认缺陷，按专家建议优先修复。

## 2. 修复（Fail-Closed）

`pae_round.ps1` 重写为 Fail-Closed：
- **退出码契约**：`0=PASS / 1=FAIL / 2=BLOCKED`。顶层 try/catch 保证可靠退出码（`exit N`）。
- **失败判定靠显式退出码检查 + throw**，不用 `$ErrorActionPreference='Stop'`（避免 native stderr 警告如 git LF/CRLF 误中断；这是实测中发现并修复的次生问题）。
- 测试套件非零→FAIL；必需 EXE 缺失/ctest 目录缺失→BLOCKED；ctest 非零→FAIL。
- 构建警告 > `-MaxWarnings`（默认 0）→FAIL。
- 边界检测**暂存+未暂存+未跟踪**生产路径变更，无 `-AllowProductionChange`→FAIL；paht 与基线/`-PahtExpected` 程序化比对，不一致→FAIL，无参照→BLOCKED。
- commit/push 前校验当前分支 == `-Branch`（不符→BLOCKED）；commit 支持 `-AllowedPaths` 脚本级白名单（超出→FAIL）；noreply 身份不符→FAIL。
- verify-remote 远端 SHA ≠ 本地 HEAD→FAIL。
- commit/push 无 `-AllowWrite`→BLOCKED（非零退出，而非旧版静默 return）。
- 基线展示 untracked；写 paht 基线供边界比对。

## 3. 负向测试 harness（实测证明）

`pae_round_tests.ps1`：编译 stub exe（退出码由 `STUB_DIR/<basename>.exit` sidecar 控制）+ 一次性 git sandbox，记录每用例真实输入/输出/退出码。

**结果：26 项检查，0 意外（harness exit 0）。** 覆盖任务书 PAE-WORKFLOW-ACCEPTANCE-01 §3 要求的全部 **18 项负向用例** + 正向对照：

| 用例 | 期望退出 | 实测 |
|---|---|---|
| N0 构建失败（exit≠0） | 1 FAIL | 1 ✓ |
| N4 构建警告超标 | 1 FAIL | 1 ✓ |
| N1b wp3 非零 | 1 FAIL | 1 ✓ |
| N1 wp4 非零 | 1 FAIL | 1 ✓ |
| N1c host 非零 | 1 FAIL | 1 ✓ |
| N2 必需 EXE 缺失 | 2 BLOCKED | 2 ✓ |
| N3a ctest 目录缺失 | 2 BLOCKED | 2 ✓ |
| N3b ctest 非零 | 1 FAIL | 1 ✓ |
| N5a/b/c 生产变更（未暂存/暂存/未跟踪） | 1 FAIL | 1/1/1 ✓ |
| N6 paht 不一致 | 1 FAIL | 1 ✓ |
| N7 分支不符 | 2 BLOCKED | 2 ✓ |
| N14 远端 ahead | 1 FAIL | 1 ✓ |
| N10 暂存字节不符 | 1 FAIL | 1 ✓ |
| N9a/b 无 -AllowWrite（commit/push） | 2 BLOCKED | 2/2 ✓ |
| N8 远端验证不匹配 | 1 FAIL | 1 ✓ |
| N11 暂存超白名单（额外） | 1 FAIL | 1 ✓ |
| P1 全过 round / P2 授权+白名单 commit / P4/P5/P6/P8/P10 正向 | 0 PASS | 0 ✓ |

N9a 另验证 HEAD 未变（无授权不写入）。N14 夹具曾误（bare HEAD symref 致 clone 分支错），修正后正确 FAIL——脚本逻辑本身无误。

## 4. 真实仓库回归（不破坏现有工作流）

硬化后脚本在真实仓库（HEAD `c7acdc3`）：
- `-Stage round` exit 0：构建 0 警告、wp3 33/33、wp4 30/30、ht 65/65、ctest 22/22、生产零 diff（含暂存/未跟踪）、paht 不变（`d3bcbbe…417b`）。
- `-Stage verify-remote` exit 0：MATCH（remote==local，0/0）。

## 5. 证据

`evidence/round-harden-01/`：`harness-report.txt` + 26 个 `case-*.log`（每用例真实输出）。本轮按 PAE-WORKFLOW-ACCEPTANCE-01 §3 扩展至 18 项负向用例（补 N0 构建失败 / N1b wp3 / N1c host / N14 远端 ahead）。

## 6. 状态与边界

- `ROUND_ORCHESTRATOR_HARDEN = PASS`（Fail-Closed 经负向测试证明）。
- 编排器现可作为**机械 Gate**；但**人工视觉 Gate、授权判断、单变量、不降标准仍由代理/负责人负责**，脚本不替代。
- 专家路线 A 其余项（E2E 八场景验证、宿主适配验证、状态板核对）**未在本轮范围**，待另行授权。
- 状态漂移（MASTER-PLAN/STATUS 停留 `d40e213`、current-project-state 停留 `e636b8c`）已识别；正式 M2 Gate 状态须负责人签署，本轮不静默改写。

## 7. 待授权

- 本轮硬化改动（脚本 + harness + 文档更新 + 报告/证据）commit/push。
- 路线 A 后续：PAE-WORKFLOW-E2E-VALIDATION-01、PAE-AGENT-HOST-ADAPTER-VALIDATION-01、PAE-WORKFLOW-STATUS-RECONCILIATION-01。