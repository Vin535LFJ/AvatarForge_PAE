# Prompt 01｜Stage1 新人脸接入 PAE Android GLES 的端到端 Spike

**使用条件：** Prompt 00 已完成，用户已审核本机基线，并明确授权本轮修改。未经授权不得执行。

## 目标

把 PAE Stage1 Host-only 人脸恢复结果，经过 PAE 自有离线编译/资产打包流程，送入已验证的 PAE Android GLES Runtime，输出同一角色的 Android 灰模证据。不是重新写 Viewer，也不是完成整个角色生产系统。

## 先做实施前确认

1. 重新检查 repo branch/HEAD/status；如与授权基线不一致或有用户未提交文件，停止。
2. 对照 F0 报告确定的精确文件白名单；超出范围先停下请求授权。
3. 读取 ADR-014、WP1/WP2/WP2.1 报告、Stage1 源码与 metrics、`.paht v3` format/loader、BaseHumanRenderMeshBuilder、RenderThread mode-4、AAssetManager path。
4. 确认源 OBJ 实际 fields：v/vt/vn/f/group/usemtl/material references、body/eye part；不凭报告猜测。
5. 确认 OBJ 许可证和 SHA-256 与固定 MakeHuman source revision 一致。新导出 OBJ 也记录编译工具版本、参数和 SHA-256。

## 技术任务

### 1. 数据结构审计

列出 Stage1 OBJ 与当前 PAHT v3 的字段差异：
- positions / faces / triangulation;
- UV / normal / tangent;
- body region / eye mesh part / materials;
- Morph/Target references;
- rig / joints / weights;
- units / coordinate / winding / origin;
- source provenance and compiled hash.

明确缺失字段。不要用默认值悄悄填充成“支持”。

### 2. 选择最小兼容设计

优先考虑两种实现并给出依据：
- 保持现有 PAHT v3 不变，增加 manifest 引用 eye mesh / face auxiliary mesh；
- 设计 PAHT v4 或可选扩展 section，但必须有版本检测、校验、旧 v3 loader 回归和明确向后兼容策略。

不得因 Stage1 OBJ 需要 eye mesh 就贸然改写所有 `.paht`。

眼球/眼睑/身体关系必须保留独立语义；不能把所有部分合并后失去各自材质、层次和调试能力。

### 3. Host 编译与验证

- 使用 PAE 自己的 parser/编译器；运行时不依赖 MakeHuman/Blender/Python。
- 明确 OBJ 解析、法线生成、UV corner split、三角剖分、部件 ID、坐标和单位转换。
- 校验 finite values、index bounds、winding、degenerate、non-manifold/self-intersection（按现有工具能力）。
- 对眼球执行独立检测：R3 已报告 hidden socket-closing intersection 66 faces；分析其是否影响可见遮挡、近景和运动。若暂不修复，明确记录 PARTIAL 和风险。
- 生成可重复编译资产，同输入同工具同配置的内容哈希应稳定。

### 4. Android GLES 接入

- 优先复用既有 AAssetManager `.paht` 资产加载和 mode-4 绘制入口。
- 新增路径必须与 LegacyRigV1/mode-3/旧 `.paht v3` 隔离。
- 维持 EGL/GL thread 上的资源创建和释放规则。
- 不允许从 Android Runtime 直接加载 OBJ/FBX/GLB 源文件作为捷径。
- 先输出 Clay 视图验证几何，再逐步验证 UV/材质。

### 5. 固定视角证据

同一个 Stage1 编译产物在 Host 和 Android 输出：
- Front;
- 3/4 left/right;
- Profile left/right;
- eye close-up;
- head close-up;
- full body;
- wireframe / normals。

相机、模型缩放、姿态、背景和曝光保持一致。图像必须来自本轮实际运行。Host 软件渲染不能冒充 Android GLES。

### 6. 性能和回归

记录：APK SHA-256/size、template/package SHA-256/size、FPS、P95 frame time、draw calls、triangle count、texture memory、native heap、load time。

执行旧 v3 模板回归、mode-0/mode-3 回归、损坏包拒绝、surface recreate、APK 内置 asset 加载。若 Rig/Weights 仍未验证，不得打开动画验收。

## 严格保留

- LegacyRigV1、BoneId 0–21、UBO[22]、64B vertex packing、现有 JNI ABI；
- 旧 `.paht v3` 加载兼容；
- mode-3 canonical 的原有行为；
- PAE 当前生产入口与用户已有 WIP。

RigV2 可以保留为独立研究/新路径，但本轮只做静态几何接入，除非授权另行说明。

## 必须交付

- 实际代码 Diff；
- 新版资产编译器/格式/manifest 设计（如需）；
- 新资产来源/许可证/哈希记录；
- Host 编译和验证原始日志；
- Android 构建日志、安装/运行日志；
- 本轮新截图和至少一段录屏（不能录屏就标 NOT RECORDED）；
- PAE 旧路径回归结果；
- R3 partial 的明确状态；
- 未实现/未验证清单；
- 一页结论：新人脸是否真的进入 PAE Android GLES，证据在哪里。

## 停止条件

数据格式字段不足、需修改冻结 ABI、许可不明、旧 v3 不兼容、用户 WIP 冲突、渲染线程生命周期不清、R3 风险不可控或超出白名单时，立即停止并报告，不要偷偷扩大本轮范围。

不自动 commit/push；完成后等待用户验收。
