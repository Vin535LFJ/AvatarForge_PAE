# Prompt F1｜Stage1 新人脸 OBJ → PAE Runtime → Android 真机 Spike

**目标：** 让 PAE 最新 Stage1 Host 人脸产物在现有 PAE Android GLES Runtime 中真实加载和显示。先做差距审计和方案，再经负责人批准后实施。

## 背景事实（必须本机复核）

参考 PAE commit：`ad9dcd9d5e18ea177dd5fee24f296cdbab065df2`。Stage1 工具为 Host-only，读取 MakeHuman CC0 base、`asian-male-young` Target 和眼球 proxy，输出灰模/指标/OBJ。R3 眼球遮挡关系为 PARTIAL。既有 `.paht` v3 静态人体在指定 Android 设备已有真机报告，但没有证据证明 Stage1 OBJ 已进入该 Runtime。

## 第一步：只读追踪数据链路

检查并报告：
- `wp7_face_recovery_main.cpp` 的输出结构和单位/坐标变换；
- OBJ reader 对 object/group/material/UV/normal/index 的处理；
- body 与 eye proxy 是否独立、分组是否保留；
- 当前 PAHT v3 schema、Host writer、Runtime loader；
- `BaseHumanRenderMeshBuilder` 等 mesh build path；
- Android AAssetManager 入口、mode-4 draw path、RenderThread 资源生命周期；
- 当前 Renderer 对多 Mesh Part、UV、材质与纹理的实际支持；
- 现有旧版 `.paht`、legacy mode 和 JNI 兼容风险。

不能只看文档；必须引用当前函数、结构和调用链。

## 第二步：提出最小方案

比较最少两种方案：
- 尽可能使用现有 PAHT v3 表达；
- 在保持旧 v3 兼容的前提下增加最小 Mesh Part/辅助资源表达。

是否引入独立 mesh payload、manifest 或扩展字段必须由实际差距决定。不要预设新建大型容器格式。明确眼球独立网格/材质/UV 的保留策略，明确 R3 PARTIAL 如何处理或标记。

## 第三步：申请实施批准

先交付：架构方案、文件白名单、测试列表、固定机位清单、性能/内存采集、回滚策略。**停在此处等待用户明确批准。**

## 获批后的实施范围

- 只修改白名单文件；
- 编译一个 Stage1 运行时资产；
- 通过 APK/AAssetManager 在目标 Android 真机加载；
- 固定相机输出 Clay、Wireframe、Material 视图；
- 保留旧 `.paht` v3 和 legacy mode 回归；
- 记录日志、产物 hash、设备型号/GPU/分辨率/FPS/P95/内存；
- 不顺手重构 RigV2、Renderer、ShapeModel 或 AvatarForge UI。

## F1 验收

- 新脸确实在 Android PAE GLES Runtime 中出现；
- body/eye geometry 没有静默丢失；
- 坐标、比例、法线、UV/材质状态明确；
- R3 已修复或保留 PARTIAL 风险并说明可见影响；
- 旧模板兼容回归通过；
- 有完整测试日志、固定图像、资源 hash 和设备数据。

静态成功仅代表 G1 静态 Runtime Gate，不代表 Rig、动画或最终写实视觉通过。完成后停止。
