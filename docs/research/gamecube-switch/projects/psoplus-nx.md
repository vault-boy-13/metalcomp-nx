# Phantasy Star Online Episode I & II Plus · PSOPlus-NX

[FurryLilManChild/PSOPlus-nx](https://github.com/FurryLilManChild/PSOPlus-nx) · [закреплённое дерево 92f0f7df20b5eaf4e01e1c12366a177738f54ee0](https://github.com/FurryLilManChild/PSOPlus-nx/tree/92f0f7df20b5eaf4e01e1c12366a177738f54ee0) · [CSS-10](https://css101.ru/phantasy-star-online-episode-1-2-plus-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (165 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и GPU

US Plus GPOE8P rev 2, DOL и модули → Sonic Riders Gekko C emitter → AArch64 через configure.py, на Switch DX/GL не используются для gameplay. Runtime хранит 24 MiB MEM1 + locked cache, не выделяет физические 4 GiB; A64 x28 с −ffixed-x28 только на guest entry, native threads не обязаны его инициализировать. Гостевой scheduler/IRQ сочетается с host audio, ISO/RVZ/DVD, PAD/menu и GCI; GX pipe, GP decode и native render три разные стадии. Аналогично Riders: общий GLSL, uam DKSH, GX texture/TLUT и EFB caches, EFB max 2×, deko3d frame/vertex buffers. Ранний «только офлайн» устарел: автор документирует тест community server, включая отделённую интерпретацию загружаемого сервером PPC-кода; она не исполняет основной DOL и **не допустима как путь Metalcomp**. [README.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/README.md#L1-L17) [docs/upstream.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/upstream.md) [runtime/include/ppc.h](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/runtime/include/ppc.h#L23-L44) [runtime/src/platform/switch/render_deko.c](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/runtime/src/platform/switch/render_deko.c#L1-L38) [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L377-L425)

## История и измерения

| SHA | Механизм / файл | Результат и предел |
|---|---|---|
| [37c5f64af6e0](https://github.com/FurryLilManChild/PSOPlus-nx/commit/37c5f64af6e04508aaa15bf15c20d3cfb75545fd), [92f0f7df20b5](https://github.com/FurryLilManChild/PSOPlus-nx/commit/92f0f7df20b5eaf4e01e1c12366a177738f54ee0) | runtime/src/gx_fifo.c: dl_offscreen, gx_dlcull.h: объектный AABB кэш, проверка 8 углов с FOV margin; разрешены только конечные позиции и чистые triangle lists без per-vertex position matrices, CP/BP/XF side effects, nested calls и неверных индексов. Не отбрасывать HUD 16:9. Размер таблицы 4096, refresh 30 GP frames, bypass для диагностических capture. | Один VR Temple replay, skip off/on: 27,6→30,1 FPS, GP 35,4→18,3 мс, render 21,2→6,5, GPU 25,1→19,9; 817/1520 листов отсечено. Автор отдельно прошёл VR Temple с боссом 30 stock. 53 host checks не равны железу; прочие комнаты и режимы сверяются отдельно. [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L3-L68) |
| [af8af73ec15b](https://github.com/FurryLilManChild/PSOPlus-nx/commit/af8af73ec15b0e057fd26210e14b8a679de4ae5f), [37c5f64af6e0](https://github.com/FurryLilManChild/PSOPlus-nx/commit/37c5f64af6e04508aaa15bf15c20d3cfb75545fd) | ubo_copy.h: 16-byte vector copy register blocks; бенч из GP handoff, не универсальная memcpy. | На Switch replay 6,44→1,32 мс/frame в конкретном копировании. Отдельный помощник core0 и wake batching измеряются иначе. [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L30-L55) |
| [21eacd9ead14](https://github.com/FurryLilManChild/PSOPlus-nx/commit/21eacd9ead14280bd444431388893caa6d443bd1), [07ec5133e38f](https://github.com/FurryLilManChild/PSOPlus-nx/commit/07ec5133e38f60fa3660438879d4fcdb1983bf69) | Compact decoded vertices/reused draw plans; соседние совместимые draw merge, helper wake batching, введены timings по стадиям. | Начальный VR Spaceship 26 FPS, 6700 draws/58k vertices, GP 27,3 мс. Нельзя приписать всё изменение v1.2 одному из этих коммитов: сначала test builds. [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L141-L235) |
| [be386d2537b2](https://github.com/FurryLilManChild/PSOPlus-nx/commit/be386d2537b2f55ef23137cdd570470e6ba748b5) | Native MPEG-1 hot decoder, сверка picture VLC/IDCT, не игнорирование роликов. | Test 468ad988: attract movie 30 FPS, decode 6,2–6,6 мс; прежний 11–16 FPS с длинными кадрами на movie path. Не Bink-патч. [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L563-L608) |
| [3123b4d7e70e](https://github.com/FurryLilManChild/PSOPlus-nx/commit/3123b4d7e70e6bed82dbccf94190b48b92c03c3d) | Bound RVZ offsets/records; старший decoder/writer split, first-start conversion. IRQ issue: native dispatch dequeue in one-at-a-time correct order, без списка pending, застрявшего на parked guest. | Проверка отказов/совместимости, не FPS; event ordering важен для телепорта и загрузок. [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L13-L32) [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L637-L675) |

CSS-10 описывал старую линию замеров: stock CPU 1020 Episode II 23,8–30, 1428 29,2–30; свежий README рекомендует 1224 для самых тяжёлых мест, но лабораторный VR Temple 1.2.0 30 stock не универсален. Switch handheld GPU profile допускает 384 вместо 307,2 и dock 768; actual readbacks конкретного VR Temple не опубликованы. 4P всё ещё отдельный риск [issue #1](https://github.com/FurryLilManChild/PSOPlus-nx/issues/1). Матрицы по sampling проверяли и оставили; ранний game-thread cull off, новый GP-cull не эквивалентен удалению целых комнат. Для Metalcomp важнейший кандидат после доказательства GX side effects: late conservative cull c измерением skip/reject reasons, затем раннее отсечение той же чистой примитивной работы. [docs/progress-log.md](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/docs/progress-log.md#L1030-L1074) [runtime/src/platform/switch/platform_switch.c](https://github.com/FurryLilManChild/PSOPlus-nx/blob/92f0f7df20b5eaf4e01e1c12366a177738f54ee0/runtime/src/platform/switch/platform_switch.c#L76-L82)

## Проверенная публичная история

- Git: 2 advertised heads (2 с прочитанным commit record), 6 tags, 82 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 82 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [92f0f7df20b5](https://github.com/FurryLilManChild/PSOPlus-nx/commit/92f0f7df20b5eaf4e01e1c12366a177738f54ee0)
- release-0.6: [e98e7bcd272b](https://github.com/FurryLilManChild/PSOPlus-nx/commit/e98e7bcd272be35af69966e07acf3f02e75b6c16)

</details>

- [Issues](https://github.com/FurryLilManChild/PSOPlus-nx/issues): 3/3 видимых заголовков; [PR](https://github.com/FurryLilManChild/PSOPlus-nx/pulls): 0/0; открыты тексты 3/3 выбранных обсуждений по технической релевантности. [Releases](https://github.com/FurryLilManChild/PSOPlus-nx/releases): 6 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/FurryLilManChild/PSOPlus-nx/issues/1): Local Multiplayer Performance (4 Players).
- [issue #3](https://github.com/FurryLilManChild/PSOPlus-nx/issues/3): not sure where to post request.
- [issue #2](https://github.com/FurryLilManChild/PSOPlus-nx/issues/2): patches from pso palace.

</details>

- Для 14 из 14 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [07ec5133e38f](https://github.com/FurryLilManChild/PSOPlus-nx/commit/07ec5133e38f60fa3660438879d4fcdb1983bf69): docs/progress-log.md, runtime/src/di.c, runtime/src/dsp.c, runtime/src/exi.c, runtime/src/gx_fifo.c, runtime/src/gx_render.c, runtime/src/main.c (выборка).
- [af8af73ec15b](https://github.com/FurryLilManChild/PSOPlus-nx/commit/af8af73ec15b0e057fd26210e14b8a679de4ae5f): README.md, docs/progress-log.md.
- [21eacd9ead14](https://github.com/FurryLilManChild/PSOPlus-nx/commit/21eacd9ead14280bd444431388893caa6d443bd1): docs/progress-log.md.
- [37c5f64af6e0](https://github.com/FurryLilManChild/PSOPlus-nx/commit/37c5f64af6e04508aaa15bf15c20d3cfb75545fd): README.md, docs/progress-log.md, runtime/src/bench.c.
- [92f0f7df20b5](https://github.com/FurryLilManChild/PSOPlus-nx/commit/92f0f7df20b5eaf4e01e1c12366a177738f54ee0): docs/progress-log.md.
- [be386d2537b2](https://github.com/FurryLilManChild/PSOPlus-nx/commit/be386d2537b2f55ef23137cdd570470e6ba748b5): README.md, docs/progress-log.md, tools/write_version.py.

[Карта охвата и методика](../coverage.md).
