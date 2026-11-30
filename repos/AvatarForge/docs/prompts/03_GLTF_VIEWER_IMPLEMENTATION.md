# Prompt 03 — P1：GLB 导入与 Desktop Viewer 实施

```text
任务：实施 P1 的最小角色资产导入与 Desktop Viewer。只有在用户明确授权后执行。

前置：
- 已通过 P0 技术 Spike；
- 已确定 glTF reader、窗口/上下文方案及其 license；
- 至少有一个明确许可的写实 GLB 和一个明确许可的风格化 GLB；
- 已获得明确文件白名单。

实施范围：
1. GLB inspect/validate；
2. Mesh、Normal、UV、Index、Texture、Material 的基础读取；
3. Scene/Node/Transform 和相机轨道；
4. Skin / Skeleton / Animation 最小读取；
5. Morph Target 读取与命名映射；
6. Clay、BaseColor、Normal、Material Debug；
7. 固定相机截图：front、three-quarter、side、back、face close-up；
8. Asset manifest 和 provenance 输出。

明确禁止：
- 不实现图像到 3D；
- 不实现完整 Character Creator UI；
- 不修改 Android 生产路径；
- 不引入 Python/PyTorch 到 C++ Runtime；
- 不写新的自研 mesh editor；
- 不为了支持所有 glTF 扩展而扩大范围。

测试：
- Khronos Sample Assets 的静态网格、PBR、skin、animation、morph 代表案例；
- 缺失纹理/坏索引/不支持扩展的明确错误处理；
- 单位、坐标系、法线方向和 sRGB/linear 验证；
- 重复加载/释放和 deterministic screenshot。

结束时输出：Git diff、构建命令、测试结果、截图、性能、内存、已支持/未支持 GLTF 功能清单、未解决问题。
```
