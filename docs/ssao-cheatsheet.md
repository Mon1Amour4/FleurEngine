# SSAO и упаковка векторов: шпаргалка

Дата: 2026-09-07. Основание: разбор первой реализации SSAO в `Renderer_Vulkan.cpp`.
Решения приняты по ходу работы, отмечено что уже в коде, а что осталось.

## 1. Формат таргета

`VK_FORMAT_R8_UNORM`.

- AO — скаляр 0..1, UNORM отдаёт `float` 0..1 прямо в шейдере.
- `UINT`/`SINT` не фильтруются (только `texelFetch`), а блюр и половинное разрешение требуют линейной фильтрации.
- `SRGB` нельзя: окклюзия линейна, sRGB-кривая исказит и блюр, и умножение на lighting.
- `USCALED`/`SSCALED` — для image практически нигде не поддержаны, только вершинные атрибуты.
- R8_UNORM обязателен по спеке для `SAMPLED_IMAGE` + `FILTER_LINEAR` + `COLOR_ATTACHMENT` + `BLIT_SRC/DST`, проверять `vkGetPhysicalDeviceFormatProperties` не нужно.

Когда мало 8 бит: многопроходное накопление или тяжёлый bilateral-блюр дают бандинг → `VK_FORMAT_R16_SFLOAT`. Для схемы «SSAO + box blur → умножение» хватает R8.

Фабрика — `FVkTextureDesc::ColorTarget(..., sampled = true)`, **не** `TransientColorTarget`: transient не даёт `SAMPLED`, а результат SSAO обязан читаться следующим проходом.

## 2. Kernel-буфер

- Usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` (читается дескриптором из фрагментного шейдера). С `VERTEX_BUFFER_BIT` `vkUpdateDescriptorSets` даст VUID.
- Хранить `vec4`, не `vec3`. В std140 массив `vec3[]` идёт шагом 16 байт, в std430 `vec3` тоже 16 — плотный `std::vector<vec3>` на CPU разъедется со вторым элементом.
- `normalize` применять к `vec3`, паддинг добавлять последним: `dest.push_back(vec4(v, 0.0f))`. `normalize(vec4(x,y,z,1))` делит на `sqrt(x²+y²+z²+1)` и ломает распределение.
- Кривая уплотнения к центру полусферы должна делиться на фактический размер: `scale = i / (float)kernelCount`, не на константу 64.
- Счётчик клампить: `settings.ssaoKernelCount` — `int32_t`, `m_SSAOKernelsCount` — `uint32_t`. Отрицательное значение через `min` превратится в ~4·10⁹ и переполнит `Write`.

GLSL-объявление (Vulkan запрещает non-opaque uniform вне блока — отсюда ошибка `non-opaque uniforms outside a block`):

```glsl
layout(std430, set = 1, binding = 0) readonly buffer SSAOKernel
{
    vec4 samples[];
};
```

Дескриптор — `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, как у `m_PointLightsBuffer`.

Вариант с UBO: usage `UNIFORM_BUFFER_BIT`, `layout(std140)`, размер массива фиксированный. Раскладка та же (`vec4` шагом 16), разница в производительности для 64 векторов неизмерима.

## 3. Шум: texture vs хеш

`texNoise` даёт каждому пикселю свой поворот kernel вокруг нормали. Без декорреляции ошибка выборки пространственно скоррелирована → полосы вместо шума, и **блюр становится бесполезным**: усредняются соседи с одинаковым смещением.

Увеличение числа сэмплов не заменяет поворот: амплитуда ошибки падает, когерентность остаётся.

Текстуру можно не заводить — хеш от `gl_FragCoord` даёт то же самое:

```glsl
// 4x4-периодичный поворот, совместим с 4x4 блюром
float ign = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
float a = ign * 6.2831853;
vec3 randomVec = vec3(cos(a), sin(a), 0.0);
vec3 tangent = normalize(randomVec - normal * dot(randomVec, normal));
```

Минус дескриптор, минус загрузка текстуры, минус сэмплер с `REPEAT` + `NEAREST` (частый источник ошибок).

## 4. Структура прохода

Отдельный fullscreen-пасс между GBuffer и Lighting.

- Вершинный шейдер писать не нужно: `deferredLighting.vert` уже fullscreen-треугольник через `gl_VertexIndex` и отдаёт `texCoords`. Пара `{deferredLighting.vert, ssao.frag}` — `getOrCreateShaderProgram` ключуется по именам стадий, получится отдельная программа с тем же вершинным модулем.
- Входы фрагменту: depth (или view-space position) и normal из G-буфера, kernel-SSBO, `SFLSceneDataUBO` ради `proj`/`invProj` для реконструкции позиции из глубины.
- Барьеры: G-буферные attachment'ы `COLOR_ATTACHMENT_OPTIMAL` → `SHADER_READ_ONLY_OPTIMAL` перед SSAO; `m_SSAORenderTarget` → `SHADER_READ_ONLY_OPTIMAL` перед lighting. `vkCmdPipelineBarrier2`, srcStage `COLOR_ATTACHMENT_OUTPUT`, dstStage `FRAGMENT_SHADER`.
- Пайплайн: depth test/write off, cull off, один color attachment R8_UNORM.
- `vkCmdBeginDebugUtilsLabelEXT("SSAO")` — иначе RenderDoc не сгруппирует проход.
- Блюр — отдельный третий пасс (`ssaoBlur.frag`, 4x4 box). Для первой версии допустимо запустить сырой SSAO и сначала посмотреть, что вообще пишется в R8-таргет.

## 5. Range remap (scale-and-bias)

Линейный перевод диапазона, общая форма из `[a, b]` в `[c, d]`:

```
y = (x - a) / (b - a) * (d - c) + c
```

Частные случаи, которые встречаются постоянно:

| Направление | Формула |
|---|---|
| `[0,1] → [-1,1]` (распаковка) | `x * 2.0 - 1.0` |
| `[-1,1] → [0,1]` (упаковка) | `x * 0.5 + 0.5` |

Нужен везде, где знаковая величина ложится в беззнаковое хранилище: нормалмапы, height/displacement со знаком, motion vectors в UNORM-таргете, NDC ↔ UV.

Причина одна: UNORM-форматы не умеют отрицательные числа. `SNORM` умеет — тогда remap не нужен, читаешь [-1,1] напрямую. Normal maps раздают в UNORM просто потому, что их пишут обычные редакторы изображений.

## 6. Нормали

Почему [-1, 1]: нормаль — единичный вектор направления. Направление любое → нужен знак. Длина ровно 1 → `x² + y² + z² = 1`, ни одна компонента не превышает 1 по модулю (компонента = косинус угла с осью).

Совпадение с диапазоном NDC случайно: там [-1,1] по X/Y — выбор конвенции API (в Vulkan Z при этом [0,1]).

**Tangent space — полусфера, не сфера.** Нормаль задана относительно поверхности, Z смотрит наружу: `x, y ∈ [-1,1]`, `z ∈ [0,1]`. Отсюда сиреневый цвет нормалмапов — плоский участок `(0,0,1)` хранится как `(0.5, 0.5, 1.0)`.

Половина диапазона синего канала не используется никогда → BC5 хранит только X и Y, Z восстанавливается (знак известен заранее, `sqrt` без неоднозначности):

```glsl
vec2 xy = texture(normalMap, uv).rg * 2.0 - 1.0;
float z = sqrt(max(0.0, 1.0 - dot(xy, xy)));
vec3 n = vec3(xy, z);
```

Два подвоха при чтении обычного нормалмапа:

- **sRGB.** Карта нормалей грузится как UNORM, не SRGB. Иначе GPU применит sRGB→linear к тому, что не является цветом, и `*2-1` даст кривой вектор — освещение поедет мягко и незаметно. В `SFLImageView` за это отвечает поле `srgb`, для normal-текстур оно `false`.
- **`normalize` не декоративен.** Билинейная фильтрация усредняет тексели, мипы усредняют сильнее, BC квантует — вектор почти никогда не единичный. Без нормализации яркость по поверхности плывёт.

## 7. Статус найденного в коде

Исправлено:

- [x] usage kernel-буфера `VERTEX_BUFFER_BIT` → `STORAGE_BUFFER_BIT`, шаг `vec3` → `vec4`
- [x] `Math::max(SSAO_KERNEL_MAX_VECS, ...)` → `min` (max всегда давал ≥128 и переполнял буфер)
- [x] `normalize` по четырём компонентам → по `vec3`, паддинг `vec4(v, 0)`
- [x] `TransientColorTarget` → `ColorTarget(..., sampled = true)`
- [x] цикл генерации игнорировал `kernelCount`, ходил жёстко до 64

Осталось:

- [ ] `scale = (float)i / 64.0` — при `kernelCount != 64` кривая уплотнения считается не под тот размер
- [ ] `ssaoKernelCount` знаковый: отрицательное значение переполняет `uint32_t` и цикл генерации
- [ ] `m_SSAORenderTarget` не пересоздаётся в `endResize` — после ресайза размер разъедется со swapchain
