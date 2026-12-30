# Fire Emblem: Path of Radiance · FEPoR-NX

[seaman-271/PathofRadiance-NX](https://github.com/seaman-271/PathofRadiance-NX) · [закреплённое дерево c685d9229265112768a50b671baddf3bb332b3f5](https://github.com/seaman-271/PathofRadiance-NX/tree/c685d9229265112768a50b671baddf3bb332b3f5) · [CSS-04](https://css101.ru/fire-emblem-path-of-radiance-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (168 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура/AOT и релизы

GFEE01 → Rust fepor-recomp PPC→C++ → Clang AArch64 generated units и GCC/devkitA64 runtime link. REL программы неподвижны после AOT: relocation/data в фиксированных layout. Makefile: optional ThinLTO (включён), PGO при доступном fepor.profdata, по умолчанию профиль из PC/подходящего Clang, **не Switch-trained**; stamp профиля учитывается. Generated flags O3, -funroll-loops, −fwrapv, −fno-strict-aliasing, −ffp-contract=off; trim_calls.py убирает только копии регистра без потребителя вокруг перехода, отдельного FPS нет. RTL OS/context, disc I/O, GCI, native input/AudioOut, movie path nxthp. [switch/Makefile](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/Makefile#L22-L74) [switch/Makefile](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/Makefile#L87-L114) [tools/trim_calls.py](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/tools/trim_calls.py) [tools/pgo_train.sh](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/tools/pgo_train.sh) [docs/PORTING_PROMPT.md](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/docs/PORTING_PROMPT.md#L23-L48)

## GX/deko3d и доказательный результат

GX stream → state slots, frame_queue, native deko3d render_draw/render_present; TEV generic fallback и exact-match specialized formula (direct, affine, разные counts, two-stage EFB shadow), draw merging только для соседей с тем же effective state. Texture and image pools; readbacks/copies and alpha/fog preserved separately. [switch/render/renderer.h](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/render/renderer.h) [switch/render/tev_spec.h](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/render/tev_spec.h#L1-L66) [switch/render/render_draw.cpp](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/render/render_draw.cpp) [switch/render/render_present.cpp](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/render/render_present.cpp)

- [f8baeb869cdc](https://github.com/seaman-271/PathofRadiance-NX/commit/f8baeb869cdcd9144953787261c221bb443b10ea) v1.3.0 faster drawing, RVZ, DDS; prefetch replaces first-frame appearance of custom texture at memory/startup cost, no isolated before/after. [v1.4.0](https://github.com/seaman-271/PathofRadiance-NX/releases/tag/v1.4.0) changes image filters, prompts, widescreen, not repeated benchmark.
- [switch/render/menu.h](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/render/menu.h#L15-L26) EFB compression toggle default on, no measured difference. [docs/PORTING_PROMPT.md](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/docs/PORTING_PROMPT.md#L54-L60) suspects compiler TEXS pairing mistaken written/read register; hypothesis must be reproduced, not a confirmed universal UAM defect. Logs/saves behind worker, input poll 500 Hz; input work not publicly priced per frame. [switch/render/input.cpp](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/switch/render/input.cpp#L185-L199)
- CSS-04: автор «mostly 60 stock», load map/battle dips, ранние главы и выборочно примерно до 12; внутренний режим измерения и clocks неизвестны. 720p handheld / 1080p dock output; тяжёлые оригинальные spell 30 визуально blend to 60, это не 60 simulation. [README.md](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/README.md#L21-L44) [README.md](https://github.com/seaman-271/PathofRadiance-NX/blob/c685d9229265112768a50b671baddf3bb332b3f5/README.md#L66-L78) [issue #1](https://github.com/seaman-271/PathofRadiance-NX/issues/1).

Для Metalcomp — раздельные профили PGO PC vs real console LM-NX/SSX и game-state contracts. Использовать узкие condition checks trim_calls, frame lifecycle, matrix/TEV equivalence, не универсальные FPS пошагового титула.

## Проверенная публичная история

- Git: 2 advertised heads (2 с прочитанным commit record), 6 tags, 17 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 17 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- claude/serene-wright-f1qcpx: [1b1a19a48bf3](https://github.com/seaman-271/PathofRadiance-NX/commit/1b1a19a48bf39204f1594085443074c2163167af)
- main: [c685d9229265](https://github.com/seaman-271/PathofRadiance-NX/commit/c685d9229265112768a50b671baddf3bb332b3f5)

</details>

- [Issues](https://github.com/seaman-271/PathofRadiance-NX/issues): 1/1 видимых заголовков; [PR](https://github.com/seaman-271/PathofRadiance-NX/pulls): 0/0; открыты тексты 1/1 выбранных обсуждений по технической релевантности. [Releases](https://github.com/seaman-271/PathofRadiance-NX/releases): 6 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/seaman-271/PathofRadiance-NX/issues/1): Add PAL Support.

</details>

- Для 8 из 8 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [f8baeb869cdc](https://github.com/seaman-271/PathofRadiance-NX/commit/f8baeb869cdcd9144953787261c221bb443b10ea): CHANGELOG.md, README.md, THIRD_PARTY_NOTICES.md, build.sh, switch/Makefile.

[Карта охвата и методика](../coverage.md).
