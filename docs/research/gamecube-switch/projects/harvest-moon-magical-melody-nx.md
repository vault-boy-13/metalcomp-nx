# Harvest Moon: Magical Melody · HMMMGC-NX

[zxkzxx/HMMMGC-NX](https://github.com/zxkzxx/HMMMGC-NX) · [закреплённое дерево db59b543ed94663be0289546e0da1c5255c50b8b](https://github.com/zxkzxx/HMMMGC-NX/tree/db59b543ed94663be0289546e0da1c5255c50b8b) · [CSS-08](https://css101.ru/harvest-moon-magical-melody-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (14 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и сборка

G4AEE9 US → RodoLy/HMMMGC + WiiCompiled PPC→C++ → devkitA64, HMMMGC runtime and Switch glue. Generated units вне Git. switch/runtime uses −O3 −mcpu=cortex-a57 −ffp-contract=off −fno-fast-math, отдельно platform target. Aurora GX on, Aurora DVD off (диск handled by runtime), SDL3 shim/controller, AX DSP, .gci; ISO/GCM/FST. [README.md](https://github.com/zxkzxx/HMMMGC-NX/blob/db59b543ed94663be0289546e0da1c5255c50b8b/README.md#L7-L34) [README.md](https://github.com/zxkzxx/HMMMGC-NX/blob/db59b543ed94663be0289546e0da1c5255c50b8b/README.md#L84-L96) [switch/runtime/CMakeLists.txt](https://github.com/zxkzxx/HMMMGC-NX/blob/db59b543ed94663be0289546e0da1c5255c50b8b/switch/runtime/CMakeLists.txt) [switch/runtime/switch_glue.cpp](https://github.com/zxkzxx/HMMMGC-NX/blob/db59b543ed94663be0289546e0da1c5255c50b8b/switch/runtime/switch_glue.cpp) [switch/nro/CMakeLists.txt](https://github.com/zxkzxx/HMMMGC-NX/blob/db59b543ed94663be0289546e0da1c5255c50b8b/switch/nro/CMakeLists.txt#L32-L64)

## Renderer и история

Aurora state → patched Dawn/Tint WGSL-to-GLSL → uam/DKSH → deko backend с происхождением SwitchWakerHD. CMake собирает renderer/cache/ImGui и имеет gfx-test независимо от playable NRO; в 14-файловом слое не считать проверенной каждую HLE/audio и allocator upstream. [switch/deko_lib/CMakeLists.txt](https://github.com/zxkzxx/HMMMGC-NX/blob/db59b543ed94663be0289546e0da1c5255c50b8b/switch/deko_lib/CMakeLists.txt#L48-L69) [switch/uam/CMakeLists.txt](https://github.com/zxkzxx/HMMMGC-NX/blob/db59b543ed94663be0289546e0da1c5255c50b8b/switch/uam/CMakeLists.txt) [Upstream pinned source](https://github.com/RodoLy/HMMMGC/tree/9b71aebee9e1d50333a19f5b49cf70a14db0362c).

[392bcf0e6b73](https://github.com/zxkzxx/HMMMGC-NX/commit/392bcf0e6b732a38c113c6328096bd050c3d69d9) — добавление Aurora/deko зависимости; [134de21fd1a2](https://github.com/zxkzxx/HMMMGC-NX/commit/134de21fd1a248b9fccd62eaeecea10864238581), [0.2.0](https://github.com/zxkzxx/HMMMGC-NX/releases/tag/0.2.0) — trimming deps, menu/input и заявлено более ровные 30 FPS, устранение утечки в долгой игре. Автор не дал число RAM, длительность/режим/частоты или A/B по одной функции. CSS-08 называет 720p/30, это описание, не полная проверка сцен. Ценны AX/GCI, link responsibility и долгий memory test, backend совместимость по файлам отдельно; нет публично подтверждённого отдельного PGO/NEON/DRS выигрыша.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 2 tags, 15 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 15 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [db59b543ed94](https://github.com/zxkzxx/HMMMGC-NX/commit/db59b543ed94663be0289546e0da1c5255c50b8b)

</details>

- [Issues](https://github.com/zxkzxx/HMMMGC-NX/issues): 0/0 видимых заголовков; [PR](https://github.com/zxkzxx/HMMMGC-NX/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/zxkzxx/HMMMGC-NX/releases): 2 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 7 из 7 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [134de21fd1a2](https://github.com/zxkzxx/HMMMGC-NX/commit/134de21fd1a248b9fccd62eaeecea10864238581): deps/aurora_patched/lib/dolphin/gx/GXDispList.cpp, deps/aurora_patched/lib/dolphin/pad/pad.cpp, deps/aurora_patched/lib/gx/fifo.cpp, deps/aurora_sw/.github/workflows/build.yml, deps/aurora_sw/CMakeLists.txt, deps/aurora_sw/README.md.
- [392bcf0e6b73](https://github.com/zxkzxx/HMMMGC-NX/commit/392bcf0e6b732a38c113c6328096bd050c3d69d9): deps/aurora_patched/.github/workflows/build.yml, deps/aurora_patched/CMakeLists.txt, deps/aurora_patched/README.md, deps/aurora_patched/cmake/AuroraCopyRuntimeDLLs.cmake.

[Карта охвата и методика](../coverage.md).
