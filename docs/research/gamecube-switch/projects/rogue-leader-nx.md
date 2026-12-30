# Star Wars Rogue Squadron II: Rogue Leader · RogueLeaderNX

[digdat0/RogueLeaderNX](https://github.com/digdat0/RogueLeaderNX) · [закреплённое дерево a1bff9457c25cd7b432224754160f030e96c170f](https://github.com/digdat0/RogueLeaderNX/tree/a1bff9457c25cd7b432224754160f030e96c170f) · [CSS-09](https://css101.ru/star-wars-rogue-leader-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и ARM64

GSWE64 из собственной копии → Red Two static PPC→C++ → отдельно host recompiler и cap параллельных задач 96 generated TUs → AArch64, devkitA64/libnx и опциональный Clang game pass. Guest SDK DVD/CARD/THP выполняется кодом игры, Aurora отдаёт GX и платформу, заменяет низкоуровневые hardware hooks, а не логику миссий. Независимые варианты fastmem и instrumentation compile-out; guest watch на каждой записи заведомо меняет нагрузку. Stage160/161 ThinLTO объединяет runtime и game bitcode в relocatable pass, исключает naked-asm/context и особые объекты; связывание и проверка ABI не опциональны для Metalcomp. [CMakeLists.txt](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/CMakeLists.txt#L18-L52) [switch/CMakeLists.txt](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/CMakeLists.txt#L1-L44) [switch/cmake/ar-rsp.sh](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/cmake/ar-rsp.sh#L1-L60) [switch/profiles/4846/README.md](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/profiles/4846/README.md) [switch/profiles/4858/README.md](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/profiles/4858/README.md)

## GX и важные версии

Red Two GX → Aurora shader/state layer → deko3d adapter из SFA-NX (Melee/KartPadNX/SwitchWaker), не новый независимый backend. Per-slot fences, mapped command/stream slices, descriptor cache и deferred frees: bytes учтены до прохождения того же fence. WGSL/Tint → GLSL/uam/DKSH; separate recipe vs compiled seeds; built-in present shaders не смесь с пайплайнами игры. HD packs downsample лишь дополнительное качество; рендер-матрица wide, dock internal/output и конфигурация mods должны участвовать в сравнениях. [switch/README.md](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/README.md#L7-L19) [switch/deko/memory.cpp](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/deko/memory.cpp#L66-L106) [switch/deko/backend_pipelines.cpp](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/deko/backend_pipelines.cpp) [switch/deko/shader_translate.cpp](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/deko/shader_translate.cpp) [switch/builder/integrate-deko.py](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/builder/integrate-deko.py)

| SHA | Изменение и подтверждение |
|---|---|
| [ce235696c322](https://github.com/digdat0/RogueLeaderNX/commit/ce235696c322f53e56dd2f2d8cc899eca074ff5e), [43773e0ce297](https://github.com/digdat0/RogueLeaderNX/commit/43773e0ce2978acbd95a44b7c6306b54fd3ca17b) | Fastmem, GX meshes, level-load deadlock; Stage135 fastmem V→F, malloc tcache, nonblocking DI, zero-copy FIFO и deko fast paths. Файлы switch/deko/direct.cpp и CMake, общий game/OS runtime; эффект отдельной части не дан. Для Metalcomp сначала proof read/write, alignment/reentrancy и stale-buffer lifetime. |
| [92a16d4fe079](https://github.com/digdat0/RogueLeaderNX/commit/92a16d4fe079d2fe1dc93bd66bf3d957edae8fa0), [bc57ee0ae8ec](https://github.com/digdat0/RogueLeaderNX/commit/bc57ee0ae8ecb8a3836bdc6c534f84aefec8d9a1), [0c150e265ef0](https://github.com/digdat0/RogueLeaderNX/commit/0c150e265ef00c48714dadf3893bd3ecfedee83f) | Render/geometry Stage137, затем core0/1/2, profile-guided order и PGO, HLE hot model paths, seed 5670 shaders. Метки авторских сборок и PGO профили не доказывают отдельный FPS; сравнивать baseline отдельно от нового pack. |
| [28fa098d6732](https://github.com/digdat0/RogueLeaderNX/commit/28fa098d673210b1fec14dad509d45b034ce3e6f), [84901f6ca390](https://github.com/digdat0/RogueLeaderNX/commit/84901f6ca3900d589e7ce7bf214d34e94f469d24), [d9d299daf998](https://github.com/digdat0/RogueLeaderNX/commit/d9d299daf998c8b52b55cae6cf43f6ab1f632388) | Stage166b/167 меньше повторного draw, нет core2 spin; дальнейшая Yavin/Hoth и графические команды. Не приписывать проценты каждому эффекту: авторская таблица A/B этих стадий одного сценария отсутствует в прочитанном тексте. |
| [7bf5e7347096](https://github.com/digdat0/RogueLeaderNX/commit/7bf5e734709694ce0db3f2e21a4583f3135de6e6), [ebdeaccbda7a](https://github.com/digdat0/RogueLeaderNX/commit/ebdeaccbda7a8b8cbe38a9217739471048521cfb) | Перезапуск переносится на game thread в vblank вместо join самого bridge worker; отдельная починка shutdown, не throughput. Emulated window binder 0xF59 и путь тестового окна не подтверждают runtime на консоли. [switch/deko/device.cpp](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/switch/deko/device.cpp#L243-L252) |

Публичная [1.0.3](https://github.com/digdat0/RogueLeaderNX/releases/tag/v1.0.3) и HEAD теперь шире ранней CSS-09: 16 авторских mission averages 58,9–59,9, Hoth 59,7, Yavin 59,1 при handheld 1280×720 wide с HD textures, паузы и загрузки выкинуты. Не указаны clocks, разброс, cold state, не все p95 и minimum. Dock 1080p в больших боях хуже; штатные 60 не верифицированы. [README.md](https://github.com/digdat0/RogueLeaderNX/blob/a1bff9457c25cd7b432224754160f030e96c170f/README.md#L88-L113) Рекомендация Metalcomp: использовать каталог pass/compile/link/layout идей, не переносить конкретные HLE по чужой игре.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 4 tags, 45 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 45 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [a1bff9457c25](https://github.com/digdat0/RogueLeaderNX/commit/a1bff9457c25cd7b432224754160f030e96c170f)

</details>

- [Issues](https://github.com/digdat0/RogueLeaderNX/issues): 2/2 видимых заголовков; [PR](https://github.com/digdat0/RogueLeaderNX/pulls): 0/0; открыты тексты 2/2 выбранных обсуждений по технической релевантности. [Releases](https://github.com/digdat0/RogueLeaderNX/releases): 4 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/digdat0/RogueLeaderNX/issues/1): Battle of Hoth crashing.
- [issue #2](https://github.com/digdat0/RogueLeaderNX/issues/2): Installation from EU/german disc do not work.

</details>

- Для 10 из 10 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [bc57ee0ae8ec](https://github.com/digdat0/RogueLeaderNX/commit/bc57ee0ae8ecb8a3836bdc6c534f84aefec8d9a1): 60FPS-PLAN.md, AGENTS.md, config/GSWE64/hooks.txt, config/GSWE64/symbols.txt, extern/aurora/lib/gfx/recording.cpp, extern/aurora/lib/gfx/recording.hpp.
- [0c150e265ef0](https://github.com/digdat0/RogueLeaderNX/commit/0c150e265ef00c48714dadf3893bd3ecfedee83f): config/GSWE64/hooks.txt, config/GSWE64/symbols.txt, extern/aurora/lib/gfx/encoding.cpp, extern/aurora/lib/gfx/pipeline_cache.cpp, extern/aurora/lib/gfx/recording.cpp, extern/aurora/lib/gfx/recording.hpp.
- [43773e0ce297](https://github.com/digdat0/RogueLeaderNX/commit/43773e0ce2978acbd95a44b7c6306b54fd3ca17b): extern/aurora/lib/gfx/uniform_writer.hpp, extern/aurora/lib/gx/texture.cpp, src/runtime/ctx.h, src/runtime/gfx/gx_bridge.cpp, src/runtime/hw/gx_fifo.cpp.
- [d9d299daf998](https://github.com/digdat0/RogueLeaderNX/commit/d9d299daf998c8b52b55cae6cf43f6ab1f632388): 60FPS-PLAN.md.
- [84901f6ca390](https://github.com/digdat0/RogueLeaderNX/commit/84901f6ca3900d589e7ce7bf214d34e94f469d24): 60FPS-PLAN.md.
- [28fa098d6732](https://github.com/digdat0/RogueLeaderNX/commit/28fa098d673210b1fec14dad509d45b034ce3e6f): 60FPS-PLAN.md, AGENTS.md, README.md.
- [ce235696c322](https://github.com/digdat0/RogueLeaderNX/commit/ce235696c322f53e56dd2f2d8cc899eca074ff5e): AGENTS.md, README.md, config/GSWE64/fmchecked.txt, config/GSWE64/hooks.txt, config/GSWE64/symbols.txt.

[Карта охвата и методика](../coverage.md).
