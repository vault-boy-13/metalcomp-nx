# F-Zero GX · FZeroGX-NX

[Thaolia/FZeroGX-nx](https://github.com/Thaolia/FZeroGX-nx) · [закреплённое дерево afa7facdc9706c3856bda2868e2c06e7472b82b9](https://github.com/Thaolia/FZeroGX-nx/tree/afa7facdc9706c3856bda2868e2c06e7472b82b9) · [CSS-07](https://css101.ru/f-zero-gx-switch-native-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и ARM64

Не PPC lifter. GFZE01/GFZP01 → лицензируемый слой fzero-gx-decomp branch port/portable-types → devkitA64 GCC AArch64 recompilation decompiled C, отдельные SDK/native shims. Главные риски: расхождение ABI между TUs, указатели меняют размер, совместимость wire layouts/REL, в регионах различаются отдельные части игры. make abi-check анализирует mismatched signatures/LTO merge; compile-game, link-game, game_archive и gates не превращают неподдержанный оригинальный объект в нативную функцию. OS threads/cache/MMU, DVD/FST, 16 MiB ARAM+ARQ, AX+32→48 kHz, VI, карта заменены; симуляция происходит в коде игры. [Makefile](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/Makefile#L1-L38) [docs/ARCHITECTURE.md](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/docs/ARCHITECTURE.md#L5-L37) [docs/FINDINGS.md](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/docs/FINDINGS.md#L149-L235)

## GX/deko3d, измеренные и непроверенные изменения

FIFO → command stream decoder, vertex/XF + TEV ubershaders, frame queue/deko run, buffers keyed by actual format/state. GX texture tiled decoder, palette/CMPR, EFB copies and fence; texture hash широкие lanes: 4×128-bit (NEON Switch, SSE host) вместо serial chain, несколько MB/frame; отдельной экономии FPS для hash не опубликовано. TEV structural mask + XF keys, host tools/tev_spec.py и аналог gx_spec_build.c на Switch делают packs ubershader/fallback; uam library on-console, построение начинается с конкретных ключей, not game texture conversion. [src/platform/gx/gx_texture.c](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/src/platform/gx/gx_texture.c#L280-L314) [src/platform/gx/gx_tev.c](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/src/platform/gx/gx_tev.c#L60-L103) [docs/ARCHITECTURE.md](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/docs/ARCHITECTURE.md) [Makefile](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/Makefile#L9-L21)

| SHA / код | Наблюдение / граница |
|---|---|
| [7e5a0a242d57](https://github.com/Thaolia/FZeroGX-nx/commit/7e5a0a242d57b7a2e4598dd890ea5666f2630627) | Writer логов выделен отдельно, никто не блокируется на SD. Нет paired FPS/hitch-числа; проверять время handler и лимит очереди. |
| [65dceab882c0](https://github.com/Thaolia/FZeroGX-nx/commit/65dceab882c05dc1e371cf1e6853fdc1d1a361de), [a3ea8ab46a8d](https://github.com/Thaolia/FZeroGX-nx/commit/a3ea8ab46a8d44ea5d942e6279397c6bf0ab9d8b) | Capture TEV/XF на гонках, 5 TEV + 1 XF из одного Ruby Cup, более раннее пополнение 50+2. Количество ключей говорит о покрытии, не о сокращении времени кадра. |
| [1f2bd4608cbd](https://github.com/Thaolia/FZeroGX-nx/commit/1f2bd4608cbd87e777e298df043f08471baf1fae), [4a8f167f0f0b](https://github.com/Thaolia/FZeroGX-nx/commit/4a8f167f0f0b1134ebe9bd9f037019338801bb12) | Join своих workers при stop; branch online-determinism проверяет получившиеся симуляционные кадры/checksum, runnable сеть не равна полному прохождению и render FPS. |
| [docs/ARCHITECTURE.md](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/docs/ARCHITECTURE.md), [docs/FINDINGS.md](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/docs/FINDINGS.md) | Записаны оконные GPU/vertex методы, removed stale ABI declarations и endian pitfalls. Фактический render/perf gate нельзя заменить успешным compile: публичный decomp coverage меняется на каждой ветке и PAL состоит из отдельного набора доступных TUs. |

Автор: EFB 1, 4:3 stretch, Auto frame skip, штатные по нему часы — 60 game ticks и отрисовок на сыгранных им трассах; EFB 2 (в 4 раза пиксели) тяжёлые участки 35–47 FPS, экран 1500 draws около 50, загрузка ниже 60. CSS-07 ссылался на ранний build (a0ca2a3/3dd44ca44); HEAD README раскрывает пределы, [v0.1.1](https://github.com/Thaolia/FZeroGX-nx/releases/tag/v0.1.1) не новый эквивалентный benchmark. Clock readback, все трассы/сплит и хвост p99 не указаны. [README.md](https://github.com/Thaolia/FZeroGX-nx/blob/afa7facdc9706c3856bda2868e2c06e7472b82b9/README.md#L43-L63)

Metalcomp: хороший ориентир раннего разделения GX decode/vertex/TEV/copies и тестов ABI/format. Отдельно EFB render scale, не output resolution. Антипример применения «60 на stock» к тяжёлым Metal Arms сценам.

## Проверенная публичная история

- Git: 2 advertised heads (2 с прочитанным commit record), 3 tags, 382 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 382 достижимых записей в выборке; горизонт может быть урезан shallow. Границ по всем refs: 1.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [afa7facdc970](https://github.com/Thaolia/FZeroGX-nx/commit/afa7facdc9706c3856bda2868e2c06e7472b82b9)
- online-determinism: [bea67834b884](https://github.com/Thaolia/FZeroGX-nx/commit/bea67834b884d6f4839c56cec0e0852e86bfd340)

</details>

- [Issues](https://github.com/Thaolia/FZeroGX-nx/issues): 3/3 видимых заголовков; [PR](https://github.com/Thaolia/FZeroGX-nx/pulls): 0/0; открыты тексты 3/3 выбранных обсуждений по технической релевантности. [Releases](https://github.com/Thaolia/FZeroGX-nx/releases): 3 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #3](https://github.com/Thaolia/FZeroGX-nx/issues/3): Games closing after Aeropolis 1.
- [issue #2](https://github.com/Thaolia/FZeroGX-nx/issues/2): Sharing my findings from own in-progress port attempt.
- [issue #1](https://github.com/Thaolia/FZeroGX-nx/issues/1): Other languages?.

</details>

- Для 14 из 14 дополнительно подтверждены имена файлов из публичного commit view; 1 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [7e5a0a242d57](https://github.com/Thaolia/FZeroGX-nx/commit/7e5a0a242d57b7a2e4598dd890ea5666f2630627): .claude/rules/switch-homebrew.md, docs/ARCHITECTURE.fr.md, docs/ARCHITECTURE.md, src/launcher/log.c, src/launcher/log.h, src/launcher/nx_abort.c, tests/host_switch/switch.h.

[Карта охвата и методика](../coverage.md).
