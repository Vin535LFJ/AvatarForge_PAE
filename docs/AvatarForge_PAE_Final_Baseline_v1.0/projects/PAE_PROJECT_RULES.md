# PAE 项目补充规则（供根目录 AGENT.md 合并参考）

> 本文件是补充建议，不自动覆盖现有 AGENT.md。PAE 当前正式规则文件为 `AGENT.md`。若冲突，先报告，不自行选择覆盖。

## 项目定位
PAE 是统一系统中的核心几何处理、运行时数据、变形/动画与渲染底座。优先复用和演进当前 C++ / Android NDK / OpenGL ES 代码及已验收路径，不为 AvatarForge 重写引擎。

## 必须保护的兼容边界
- 当前 `.paht` v3 的已验收加载/渲染路径必须有回归测试。
- LegacyRigV1 的 BoneId 0–21、UBO[22]、64B vertex packing 和关联 JNI ABI 未经独立兼容验证不得静默改写。
- Android AAssetManager 和 GLES RenderThread 生命周期需按当前实现追踪，不能只凭 README 推断。
- 新 schema/资源类型要有版本号、兼容策略和损坏输入测试。

## 资产路线
- 允许按 ADR-014 使用逐文件核验许可的离线输入；不得复制 MakeHuman/MPFB2 的 AGPL/GPL 软件代码。
- Runtime 不直接依赖任意 OBJ/FBX/glTF/DAE、DCC 软件、Python 或在线服务。
- 输入格式支持按 Parser / Compiler / Runtime 三个层次分别声明。
- 不将未核验社区资产、Rig/Weights 或纹理加入分发包。

## 核心职责
- Topology/Mesh、PAHT、Morph/Shape、Rig/Weights、Animation、Runtime Loader、Material/Renderer、Android/GLES 设备能力。
- PAE 拥有权威 Runtime schema 和低层编译逻辑；AvatarForge 通过 CLI/API 调用。
- 不承担 AvatarForge UI、产品项目管理、AI 服务编排和资产运营数据库。
- 不新建第二套核心 Renderer；若有证据证明当前 Renderer 不满足目标，先提出独立 Spike。

## 工程纪律
- 开工先记录两个仓库实际路径及 PAE 自身 Git 状态，不覆盖用户 WIP。
- 严格遵守本仓库 `AGENT.md`。
- 只修改任务白名单内文件；超范围依赖先停下请求批准。
- 不未经授权 checkout/reset/clean/restore/pull/rebase/cherry-pick/merge/stash/submodule update。
- 不未经授权安装依赖、下载资产、改环境、commit 或 push。
- Host 证据不能冒充 Android Runtime 证据；静态显示不能冒充 Rig/Animation 完成；Shader 近似不能冒充完整 PBR。
- 完成后交付真实 Diff、测试/构建日志、设备截图、性能数据、哈希和 PASS/FAIL/PARTIAL/NOT RUN，随后停止。
