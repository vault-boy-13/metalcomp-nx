# True Crime: New York City · GameCube PAL NX

[VadimVF2312/true-crime-nyc-gc-nx](https://github.com/VadimVF2312/true-crime-nyc-gc-nx) · [закреплённое дерево 2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/tree/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35)

**Статус:** Частично: только публичные README, build/commit metadata, issues/releases и названные безопасные текстовые артефакты.
 Игровые файлы, неясные лицензии и history blobs не загружены.

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и реальный pipeline

G2CP52 PAL, gcrecomp static DOL→C + devkitA64/libnx −O2 −fwrapv −fno-strict-aliasing, soft TLS/Cortex-A57. В runtime BE memory/MMIO, original OS scheduling and DVD/ARAM/DSP/VI model. GX FIFO decoded on worker core1 plus OpenGL 4.3/Mesa, game core2, timer/input/audio core0 согласно handoff; software renderer только для сверки. gx_gl.h from gx_raster.c, EFB/shader accuracy described; нет работающего deko backend или independently verified LTO/PGO. [README.md](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/blob/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35/README.md) [docs/HANDOFF.md](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/blob/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35/docs/HANDOFF.md#L8-L35) [platform/switch/Makefile](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/blob/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35/platform/switch/Makefile#L20-L26)

[064b853aee48](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/commit/064b853aee48f2b0dfdf077904a6b53a68b5547d) v0.1.1: guest regs to C locals в runtime/include/ppc.h/tools chain плюс frame pacing and 1,5× default, touched GX/DSP/runtime. Это многокомпонентный diff, не separate FPS for register allocation. [2ec1b02edf1c](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/commit/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35) документация source-only. Тяжёлые сцены первой миссии порядка 10–20 FPS (автор); output 1280×720, default internal 768×720, не доказано что этот config один и тот же у каждого замера. Полный город не проверен, clock/p95 отсутствуют, отсутствует готовый NRO: анонс не полноценное прохождение. [v0.1.1](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/releases/tag/v0.1.1) [docs/ROADMAP.md](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/blob/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35/docs/ROADMAP.md)

Для Metalcomp это отрицательный контроль CPU-heavy third-person: проба C locals/recompiler overhead при same replay, отдельно уменьшение internal rendering; не переносить threaded GL или чужие game patches. Публичный build и handoff прочитаны, исходные файлы с неясными правами и диски не получали.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 2 tags, 3 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 3 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [2ec1b02edf1c](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/commit/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35)

</details>

- [Issues](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/issues): 0/0 видимых заголовков; [PR](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/releases): 2 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 3 из 3 дополнительно подтверждены имена файлов из публичного commit view; 1 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [064b853aee48](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/commit/064b853aee48f2b0dfdf077904a6b53a68b5547d): README.md, docs/HANDOFF.md, docs/ROADMAP.md, platform/common/settings.c, platform/pc/main.c, platform/switch/Makefile, platform/switch/main.c (выборка).
- [2ec1b02edf1c](https://github.com/VadimVF2312/true-crime-nyc-gc-nx/commit/2ec1b02edf1c6b9e3abe21493f4c4e1be593bc35): README.md, docs/HANDOFF.md.

[Карта охвата и методика](../coverage.md).
