# Prompt 03｜PAE RigV2、Weights 与动作变形质量

**使用条件：** 已有静态新人脸/人体 Runtime 基线；本轮获得独立授权。

## 目标

把静态可渲染角色推进为可编辑、可变形、可驱动的角色。优先解决 PAE 现有 HumanRigV2/自生成权重研究中的肩部拉伸和动作方向问题，而不是立即增加骨骼数量或手指复杂度。

## 硬边界

- LegacyRigV1 的 BoneId 0–21、UBO[22]、64B vertex packing、JNI ABI 冻结。
- RigV2 必须使用独立骨骼语义和调色板路径；不能把 20-bone core 误当成 LegacyRigV1 的 22 个 BoneId。
- 不从未经许可的 MakeHuman `default.mhskel` 或 `default_weights.mhw` 复制数据。
- Rig/Weights 使用 PAE 自己定义和生成的版本化数据，记录来源和算法。

## 需要完成

1. 梳理 RigV2 hierarchy、rest transform、joint placement、region mapping。
2. 检查 skin weights：finite、nonnegative、sum、top-k、unweighted fallback、bone index。
3. Bind Pose 恢复：skin(bindPose) 应恢复基线位置，量化 max/RMS error。
4. 骨骼动作：shoulder abduction/flexion、elbow flexion、hip flexion、knee flexion、wrist/ankle rotation。每个动作提供方向断言、对侧关节不动和视觉截图。
5. 优先解决肩部拉伸；对比当前 distance-based weights、改进分区/表面距离/heat diffusion/体积保持方案。不要在未测量前直接切换 DQS。
6. CPU/GPU skinning parity：同一输入、同一姿态、同一顶点，输出误差有定义。
7. 变形后 topology、normal、self-intersection、volume/edge stretch 和肉眼可见塌陷检查。
8. 按真实目标设备采集帧时间和内存。

## 验收材料

- 每项动作的正/侧/3⁄4 视角前后图；
- 权重热力图；
- Bind Pose 恢复日志；
- CPU/GPU parity 日志；
- 动作方向测试原始日志；
- 肩部/肘部/髋部/膝部近景；
- 失败与未验证清单。

动作数据和权重未通过时，不要进入复杂面部表情或完整动作捕捉整合。不得自动将 Gate 标 PASS。
