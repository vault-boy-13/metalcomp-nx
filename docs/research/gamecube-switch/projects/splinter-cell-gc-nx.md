# Tom Clancy’s Splinter Cell · GameCube NX

[VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch) · [закреплённое дерево 23ccf21db17acab6258e4b7e5cbb3522ce55eb94](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/tree/23ccf21db17acab6258e4b7e5cbb3522ce55eb94) · [CSS-03](https://css101.ru/splinter-cell-switch-gamecube-recomp/)

**Статус:** Частично: только публичные README, build/commit metadata, issues/releases и названные безопасные текстовые артефакты.
 Игровые файлы, неясные лицензии и history blobs не загружены.

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и реальные слои рендера

PAL DOL → DolRecomp PPC→C → Switch Makefile/devkitA64 −O2, ARMv8 Cortex-A57, soft TLS, −fwrapv/−fno-strict-aliasing. Runtime моделирует SPR/PSQ, MMIO/interrupt, EXI/RTC, DVD/FST, ARAM/AX voices, SI/VI. Оригинальный Unreal/игровая логика нативно, не full emulation. README различает старый software GX (CPU tiles) и собственный OpenGL backend gx_gl.h на PC/Switch. Handoff: C CPU decodes state/vertices into s_tri/s_vtx/s_st, TEV generated GLSL, XFB/EFB as native textures, deko3d не найден. [README.md](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/blob/23ccf21db17acab6258e4b7e5cbb3522ce55eb94/README.md) [platform/switch/Makefile](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/blob/23ccf21db17acab6258e4b7e5cbb3522ce55eb94/platform/switch/Makefile#L20-L27) [docs/HANDOFF.md](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/blob/23ccf21db17acab6258e4b7e5cbb3522ce55eb94/docs/HANDOFF.md#L25-L45)

[2340c07b9dfa](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/commit/2340c07b9dfa901b94d36f57c3924640cbee11e6) initial runtime; [23ccf21db17a](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/commit/23ccf21db17acab6258e4b7e5cbb3522ce55eb94) Switch exe-relative path/0.1.0, не fps release. GL copies EFB остаются dirty in GPU и resolve по texture/palette use; **CPU при чтении может увидеть старые данные**. У software путь state_usage фиксирует используемые TEV inputs, 16px runs ускоряют непрозрачный raster и 60 мкс рабочие waits before sleep — нет изолированного GPU/CPU A/B. eglQuerySurface на Switch 0×0, нужен размер NWindow; PC GL selftest 8 способов вывода не доказательство на железе. Ни актуальный обычный FPS, ни readback stock/OC, ни перфоманс after load не опубликованы; CSS-03 описывает first-level progress и ограничения, источник сообщает то же. Save/complete campaign unknown.

Для Metalcomp: bring-up MMIO/DSP/DVD, async EFB correctness и test calls useful; **не** повторять lazy copy в чтении CPU без explicit sync и не брать GL как required backend. Публичный текст Makefile/handoff проверен, остальные лицензии/исходники и distributions за границами этого среза.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 2 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 2 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [23ccf21db17a](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/commit/23ccf21db17acab6258e4b7e5cbb3522ce55eb94)

</details>

- [Issues](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/issues): 0/0 видимых заголовков; [PR](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 2 из 2 дополнительно подтверждены имена файлов из публичного commit view; 1 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [2340c07b9dfa](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/commit/2340c07b9dfa901b94d36f57c3924640cbee11e6): README.md, build_pc.sh.
- [23ccf21db17a](https://github.com/VadimVF2312/Tom-Clancy-s-Splinter-Cell-GameCube-statically-recompiled-to-Nintendo-Switch/commit/23ccf21db17acab6258e4b7e5cbb3522ce55eb94): README.md, docs/HANDOFF.md, platform/switch/Makefile, platform/switch/main.c.

[Карта охвата и методика](../coverage.md).
