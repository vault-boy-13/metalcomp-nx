# Mario Kart: Double Dash!! · MKDD-NX

[digdat0/mkdd-nx](https://github.com/digdat0/mkdd-nx) · [закреплённое дерево 3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b](https://github.com/digdat0/mkdd-nx/tree/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b) · [CSS-15](https://css101.ru/mario-kart-double-dash-switch-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (187 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и сборка

GM4E01 → dtk/symbol map → tools/gen_c.py генерирует native C с функциями-локалами, реестром косвенных переходов и нативными HLE. Оригинальные игра, IRQ/VI и большая часть SDK остаются гостевой логикой, но CPU/MMIO/DSP/DVD/карта и GX аппаратно заменены. Сборка devkitA64/libnx: AOT TUs −O2, горячий runtime −O3; −fno-math-errno для sqrt, −ffp-contract=off, −fwrapv/−fno-strict-aliasing; frame pointer выключаем отдельно ради x29, но нужен для inclusive профиля. Hot-order по снятому профилю явный layout, **не PGO GCC по себе**. [docs/ARCHITECTURE.md](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/docs/ARCHITECTURE.md#L11-L81) [switch/CMakeLists.txt](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/switch/CMakeLists.txt#L21-L48) [switch/CMakeLists.txt](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/switch/CMakeLists.txt#L98-L124)

## GX, память и синхронизация

Guest code core 1 → FIFO decode core 2 → frame → native deko3d replay. На границе gfx.h вынесены вспомогательные 2D-вызовы, PC OpenGL был сверочным oracle, не Switch fallback. render_dk.c держит три fence slots, 8 MiB data ring на slot с ростом, 1 MiB command memory до overflow, image blocks 32 MiB, 16 MiB code, descriptors и отдельно EFB copy textures. TEV GLSL и фиксированные bindings, в том числе неручной uam runtime cache; индексы/вершины из decoded stream, моды текстур не эквивалентны гостевым ресурсам. SDL2 на Switch остаётся для звука. [docs/DEKO3D_MIGRATION.md](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/docs/DEKO3D_MIGRATION.md#L42-L79) [switch/render_dk.c](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/switch/render_dk.c#L1-L49) [switch/tev_gen.c](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/switch/tev_gen.c) [runtime/gx.c](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/runtime/gx.c)

## История оптимизаций и отрицательные результаты

| SHA / код | Механизм, эффект, условия и предел |
|---|---|
| [4e57bd3158c6](https://github.com/digdat0/mkdd-nx/commit/4e57bd3158c6deb5242913c32257f3d3af06d44e) / render_dk.c, DEKO3D_MIGRATION.md | Одинаковые трасса/handheld/1P/1,5×: GL примерно 42→deko3d 53 screen FPS, CPU render 5–9→~2,5 мс. GPU 23→~18 мс по разным таймерам. Попытки ZCULL (~0,2 мс) и mip/depth compression (неизмеримо) не объясняли стоимость. 15 EFB copies = 9,35 мс из ~17; исключили нулевые веса фильтра и сократили needless resolution у подходящих копий: ~5,4 мс вместе, следующий замер 59,9 FPS на другой трассе. Не один чистый A/B «42→60». |
| [e8b6ee9cae16](https://github.com/digdat0/mkdd-nx/commit/e8b6ee9cae1675a31168583703f527037f71096a) / render_dk.c, gfx.h | Удаление финального EFB→XFB рендера в допускающем это режиме: direct 14,60 против 16,56 мс с копией при общем GPU TEST; не значит, что framebuffer копия вообще не нужна. Функция xfb_blit отказалась от конкретного пиксельного формата, тест 2D не доказан. 2× limit копий 14,60 против 14,33 uncapped, фильтрация/биты Z в шуме. |
| [e8b6ee9cae16](https://github.com/digdat0/mkdd-nx/commit/e8b6ee9cae1675a31168583703f527037f71096a) / tools/gen_c.py, runtime/gx.c | Пропустить проверку MMIO только вне surveyed keep-list; FPR C double + это изменение сократили generated code 51,1→44,8 MB, отдельно FPS не измерен. Листовые jobs core0 копируют retained vertex lists, hash проверяется периодически. Генератор не дублирует вручную уже сделанное GCC слияние compare/branch. |
| После v1.9.1: [docs/OPTIMIZATION.md](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/docs/OPTIMIZATION.md#L94-L119) / runtime/gx.c, switch/prof_switch.c, tools/prof_report.py | Подешевели повторные сохранения vertex cache, кеш до 64 texture-matrix combinations. 0x28/0x25, RTGP Classic hardware: decoder busy 60→38%, reuse 72→92%, worst 5 s 188→283 новых кадров; одиночные хичи остались. Затем разделили image lock и read window lock, выпустили guest turn только при допустимых blocking call, перенесли log в 256 KB ring: **PC replay only**, hardware gains не измерены. |
| [PR #10](https://github.com/digdat0/mkdd-nx/pull/10), [0e2dc4261140](https://github.com/digdat0/mkdd-nx/commit/0e2dc4261140ca7becc311a898c4808d0bc790a5) | Read-ahead голосов на потоке; отдельного FPS нет, проверить I/O pressure и lifetime. |
| [e923e1ae26d2](https://github.com/digdat0/mkdd-nx/commit/e923e1ae26d24f0f4047da2f68cde390dc61ed6c), [7b3c2258f222](https://github.com/digdat0/mkdd-nx/commit/7b3c2258f2228b6f420ec9359ecf187bc5938d9b), [issue #23](https://github.com/digdat0/mkdd-nx/issues/23) | Параллельный startup precompile → зависание при наличии glprog.bin → починка. В наблюдении Windows AMD, не дефект DKSH Switch. Отдельно [PR #46](https://github.com/digdat0/mkdd-nx/pull/46) и [PR #45](https://github.com/digdat0/mkdd-nx/pull/45) показывают, что TEV indirect semantics и sampler state нельзя исключить из correctness-ключа. |

В 128-draw-разбиении 219 из 221 «дорогих» draw совпадали с submit boundary. Новый запуск profile одним submit показывает ~11,3 мс GPU 2P, а не ~15 мс с ожиданиями. Одна карточка CSS-15 о разрешениях не описывает более поздние профили: dock 4× около 60 presents, 98,5% новых кадров чаще и примерно 92% на Turnpike (~55 game FPS), 2P 55–57 на 1,5× / 39–53 на 4× на Turnpike, 4P AUTO 30 или меньше; 50+ после OC без читаемой тройки частот. В 8 гонках в разных cups 59,0 новых кадров/с без загрузок и нижние 5% 5-с окон около 55. Не подменять этими данными стабильные 60. [docs/OPTIMIZATION.md](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/docs/OPTIMIZATION.md#L121-L164) [docs/DEKO3D_MIGRATION.md](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/docs/DEKO3D_MIGRATION.md#L7-L33) [docs/DEKO3D_MIGRATION.md](https://github.com/digdat0/mkdd-nx/blob/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b/docs/DEKO3D_MIGRATION.md#L114-L145)

Metalcomp: приоритет раздельным счётчикам present/new, EFB per-pass и FIFO decode/queue wait; AOT flags и cache-register метод только после CPU профильного снимка; не переносить игровые адреса.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 39 tags, 116 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 116 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [3fb1aa1b4f6e](https://github.com/digdat0/mkdd-nx/commit/3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b)

</details>

- [Issues](https://github.com/digdat0/mkdd-nx/issues): 37/37 видимых заголовков; [PR](https://github.com/digdat0/mkdd-nx/pulls): 19/19; открыты тексты 14/14 выбранных обсуждений по технической релевантности. [Releases](https://github.com/digdat0/mkdd-nx/releases): 38 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #23](https://github.com/digdat0/mkdd-nx/issues/23): (v2.0.4 Regression / Windows AMD) Infinite freeze on shader precompile screen when glprog.bin exists.
- [issue #16](https://github.com/digdat0/mkdd-nx/issues/16): Super Stutter Kart.
- [issue #55](https://github.com/digdat0/mkdd-nx/issues/55): Incorrect texture colors in the mushroom cup desert..
- [issue #21](https://github.com/digdat0/mkdd-nx/issues/21): Slow shader precompilation (~60s) on every startup on Windows (AMD OpenGL).
- [issue #24](https://github.com/digdat0/mkdd-nx/issues/24): Original Gamecube Controller Adapter not working on Pop!  24.04 LTS.
- [issue #32](https://github.com/digdat0/mkdd-nx/issues/32): Feature Request: Manual Character / Kart Selection in LAN Mode.
- [issue #56](https://github.com/digdat0/mkdd-nx/issues/56): (Windows) It no longer launches..
- [pull #46](https://github.com/digdat0/mkdd-nx/pull/46): Indirect texturing in the specialised TEV shaders (Dolphin's semantics).
- [pull #15](https://github.com/digdat0/mkdd-nx/pull/15): Versus with CPUs (Game > Versus CPUs: Off by default).
- [pull #45](https://github.com/digdat0/mkdd-nx/pull/45): Texture cache: key includes the sampler state (Rainbow Road's road colours).
- [pull #37](https://github.com/digdat0/mkdd-nx/pull/37): Projected texture coordinates: divide by q per pixel (creases on characters' shine).
- [pull #34](https://github.com/digdat0/mkdd-nx/pull/34): GX diagnostics: indirect texturing state, dropped draws, F9 frame dump.
- [pull #30](https://github.com/digdat0/mkdd-nx/pull/30): PC: supersampling anti-aliasing, 5x-8x render resolution and sharpening.
- [pull #10](https://github.com/digdat0/mkdd-nx/pull/10): Read character voices ahead on a thread.

</details>

- Для 16 из 16 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [7b3c2258f222](https://github.com/digdat0/mkdd-nx/commit/7b3c2258f2228b6f420ec9359ecf187bc5938d9b): switch/CMakeLists.txt, win/render_gl.c.
- [e923e1ae26d2](https://github.com/digdat0/mkdd-nx/commit/e923e1ae26d24f0f4047da2f68cde390dc61ed6c): runtime/misc.c, switch/CMakeLists.txt, win/render_gl.c.
- [e8b6ee9cae16](https://github.com/digdat0/mkdd-nx/commit/e8b6ee9cae1675a31168583703f527037f71096a): README.md, docs/DEKO3D_MIGRATION.md, runtime/charpack.c, runtime/core.c, runtime/disc.c, runtime/gc_core.h.
- [4e57bd3158c6](https://github.com/digdat0/mkdd-nx/commit/4e57bd3158c6deb5242913c32257f3d3af06d44e): README.md, docs/ARCHITECTURE.md.

[Карта охвата и методика](../coverage.md).
