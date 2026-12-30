# Metroid Prime 2: Echoes · MP2-NX

[FurryLilManChild/MP2-nx](https://github.com/FurryLilManChild/MP2-nx) · [закреплённое дерево c1141e1fbaaf177fb2b9328a1ec851b97da16f34](https://github.com/FurryLilManChild/MP2-nx/tree/c1141e1fbaaf177fb2b9328a1ec851b97da16f34) · [CSS-13](https://css101.ru/metroid-prime-2-echoes-switch-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (57 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и GPU

G2ME01, Echoes Unbound + matching decomp в C/C++, не DOL translator. Native Switch build дополняет platform SDK, controls, GCI/DVD/DSP и Aurora features, а не guest CPU ABI. У двух renderers одна игра: Vulkan/NVK reference, с 0.5.0 native deko3d default. В отличие от LM-NX, **Dawn Null** сохраняется как object model: --wrap создаёт deko shadow объектов WGPU и имитирует порядок WriteBuffer/WriteTexture/Submit; EFB/depth readback учитываются. Bind scheme, immediates в UBO 15, GPU memory map direct CPU ptr, upload ring с барьерами и lifetime; Tint WGSL→GLSL, uam→DKSH, compiler ID для cache; отдельная offline ROMFS и local fallback. [README.md](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/README.md#L1-L38) [docs/deko3d-phase1-design.md](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/docs/deko3d-phase1-design.md#L9-L52) [switch/cmake/mp2_deko3d.cmake](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/switch/cmake/mp2_deko3d.cmake#L46-L104) [switch/deko/shader_translate.cpp](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/switch/deko/shader_translate.cpp#L75-L92) [switch/deko/shader_cache.cpp](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/switch/deko/shader_cache.cpp#L59-L97)

| SHA / код | Механизм, эффект и ограничение |
|---|---|
| [2fd9ca7d2606](https://github.com/FurryLilManChild/MP2-nx/commit/2fd9ca7d2606eb271135d69158f122733863bdb0) / dk_encoder.cpp | Zoomed map 6407 draws, avoid same state calls; 19,5→23,2 FPS, recording 24,1→13,5 мс, реально 6542/36510 вызовов пропущено, не плановые 60%. Dynamic offsets, indices range и immediates часто различались. [docs/progress-log.md](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/docs/progress-log.md#L261-L288) |
| [80fe58474de9](https://github.com/FurryLilManChild/MP2-nx/commit/80fe58474de9b38106993d62d684eb5f09514906), [e847f6d32b60](https://github.com/FurryLilManChild/MP2-nx/commit/e847f6d32b60eed46cf99fae6d979a509d01c2cd) / map diagnostics, native draw/line path | Old GX 23,9 на тяжёлой карте (6400 draws); наивный CPU batch 800 draws/18,8 FPS, GPU 37→6,4 мс, зато CPU line expansion + GX writes. Исправленная GPU path expand/batch 23,7→60 в 3-с окнах той же карты и примерно то же изображение; map draw 4,1–5,0 мс, не вся игра. Первый pipeline ~360 мс. [docs/progress-log.md](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/docs/progress-log.md#L158-L201) |
| [7e357e9c913c](https://github.com/FurryLilManChild/MP2-nx/commit/7e357e9c913c088694901b86aacba0763aaec3d2) | deko3d default после staged tests; исходная zoomed map Vulkan ~25,1 vs deko ~23,2, путь API сам по себе не ускорил плохую геометрию GX. [docs/progress-log.md](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/docs/progress-log.md#L244-L250) |
| [MP2-nx-0.5.1](https://github.com/FurryLilManChild/MP2-nx/releases/tag/MP2-nx-0.5.1) и [docs/progress-log.md](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/docs/progress-log.md#L60-L85) | Новая Agon area cold shaders: 515275 skipped draws, 203 new pipeline requests и freeze ~20 с. uam worker на 0–2 вместо единственного busy core, расширен opportunistic compile/diagnostics и pack. Не доказано, что старый freeze всегда вызван компилятором; нет честного A/B частот для 0.5.1. |
| [docs/progress-log.md](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/docs/progress-log.md#L523-L554), [switch/deko/shader_translate.cpp](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/switch/deko/shader_translate.cpp#L75-L83) | Dawn Null копировал около 270 MiB буферов; версии 1700 против 1950 MiB в **разных** сценах, не чистый RSS A/B. Убирать shadow copies нельзя без map/readback. Robust buffer indexing нужен: отказ от clamp повредил heap. |

CSS-13 выделяет выпуск deko, не даёт эквивалентного gameplay FPS. Шейдеры из ROMFS не покрывают новую область. Issue [issue #10](https://github.com/FurryLilManChild/MP2-nx/issues/10) (EUR) и отдельная corruption path — проверка версии/allocator, не исправляются графикой. Для Metalcomp карта — контроль: меньше draw не тождественно меньше CPU, WGPU Null layer не обязателен и имеет собственную стоимость.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 2 tags, 90 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 90 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [c1141e1fbaaf](https://github.com/FurryLilManChild/MP2-nx/commit/c1141e1fbaaf177fb2b9328a1ec851b97da16f34)

</details>

- [Issues](https://github.com/FurryLilManChild/MP2-nx/issues): 14/14 видимых заголовков; [PR](https://github.com/FurryLilManChild/MP2-nx/pulls): 0/0; открыты тексты 7/7 выбранных обсуждений по технической релевантности. [Releases](https://github.com/FurryLilManChild/MP2-nx/releases): 2 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #10](https://github.com/FurryLilManChild/MP2-nx/issues/10): Game crashes about 30 min in.
- [issue #13](https://github.com/FurryLilManChild/MP2-nx/issues/13): Torvus Bog final boss broken.
- [issue #9](https://github.com/FurryLilManChild/MP2-nx/issues/9): Light and Dark ammo drops might be glitched?.
- [issue #7](https://github.com/FurryLilManChild/MP2-nx/issues/7): Some graphical errors.
- [issue #5](https://github.com/FurryLilManChild/MP2-nx/issues/5): European ROM compatibility.
- [issue #4](https://github.com/FurryLilManChild/MP2-nx/issues/4): Audio so quiet?.
- [issue #3](https://github.com/FurryLilManChild/MP2-nx/issues/3): Graphical Issues when facing Dark Samus the 1st Time.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
