# Prompt 09 — 角色创作与 CharacterSpec 提示词

这些提示词用于创作原创角色参考图、整理用户需求或驱动离线 3D 生成。生成图像只是视觉参考，不能当作 3D 网格或自动 Rig 结果。

## A. 写实人物参考图 — Realistic Human 01

```text
Create an original, photorealistic, full-body 3D digital-human character reference of an adult East Asian man with an apparent age around 30. He has a natural average build, short black hair, calm neutral facial expression, and modern understated casual clothing: charcoal crew-neck T-shirt, blue jeans, neutral sneakers. Keep facial proportions natural and unexaggerated. Show the exact same identity in a clean studio character sheet: front view, three-quarter view, true side profile, rear view, and a large face close-up. Neutral gray background, soft neutral studio lighting, consistent camera scale, no dramatic pose, no props, no text, no logo, no watermark. This is an original character design, not a depiction of a specific real person or celebrity.
```

## B. 可爱风格化角色参考图 — Cute Stylized 01

```text
Design an original, lovable, high-quality stylized 3D animated-feature character. The character should feel warm, expressive, charming, and visually coherent, with a softly rounded face silhouette, large expressive eyes with carefully designed eyelids and irises, a small but well-formed nose and mouth, a distinctive sculpted hairstyle made of readable hair clumps, and a colorful layered outfit with a clear silhouette. Use slightly exaggerated but harmonious proportions, appealing facial expression, refined soft materials, subtle fabric detail, controlled highlights, and gentle cinematic key/fill/rim lighting. Present the same original character in front, three-quarter, side, and rear views plus a face close-up on a neutral studio background. Do not imitate or reproduce any existing film, animation, game, or comic character, costume, logo, or recognizable signature design.
```

## C. 文本 → CharacterSpec 的 LLM 提示词

```text
你是 AvatarForge 的 CharacterSpec 编译助手。把用户的自然语言描述转换为严格 JSON，不要输出代码，不要臆造模型不存在的功能。

Schema 字段：
- schemaVersion
- styleFamily: realistic | cute_stylized
- identityBrief
- body: stature, proportions, build, shapePreset
- face: headShape, eyeStyle, noseStyle, mouthStyle, expressionProfile
- hair: style, length, color, representation
- clothing: outfitId, materials, colorPalette
- appearance: skin/material profile, eye profile, hair profile
- rigProfile
- requestedMorphs
- constraints: forbiddenFeatures, sourceReferences, confidenceNotes

规则：
1. 用户未指定的字段使用已定义 preset 或 null，不要填随机精确数值。
2. 任何超出 preset 范围的值标记需要人工确认。
3. styleFamily 决定可用的 face/appearance profile，不把写实和卡通参数混为一类。
4. 不复制受版权保护角色；用户提到电影风格时只提取抽象视觉原则。
5. 输出 JSON 前进行 schema 校验；无法确认时在 confidenceNotes 中明确说明。
```

## D. 用户照片 → Avatar 生成任务描述

```text
请将输入照片作为待重建的视觉参考，生成 AvatarForge 的离线 3D 重建任务，不要声称单图能提供不可见的真实几何。

输出：
1. 人物可见属性与视角信息；
2. 遮挡区域/背面/头发内部/衣物背面的不确定性；
3. 推荐路线：参数化人体拟合、单图 3D asset generation 或多图重建；
4. 对几何、材质、拓扑、UV、Rig、Morph 的预期可用程度；
5. 生成后必须执行的修复步骤和 QA；
6. 不确定性和人工检查点。

只有输入图片有授权时才允许处理；默认不得将照片用于训练。
```
