# Super Smash Bros. Melee · Melee-NX-NetPlay

[rkoh46/Melee-NX-NetPlay](https://github.com/rkoh46/Melee-NX-NetPlay) · [закреплённое дерево 3a82a3135b1d2bb487e93a3886331b0ec44843ba](https://github.com/rkoh46/Melee-NX-NetPlay/tree/3a82a3135b1d2bb487e93a3886331b0ec44843ba)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Отличие от основного Melee-NX

Исходный PowerPC main.dol с разрешённым Slippi patch list → Dashdance PPC→C++ AOT → нативный devkitA64 GCC C / Clang C++ AArch64. Нет основания считать той же decomp codegen/renderer, что [Melee-NX](melee-nx.md). CMake headless (измеряет только simulation) или Aurora Dawn/NVK; исходный recompiled runtime обслуживает DVD/CARD/THP, WGPU shadows deko текущего upstream сюда автоматически не переносятся. Toolchain Cortex-A57, −O3, PIC, −fwrapv/−fno-strict-aliasing/FP contract, compat charset CP932. [README.md](https://github.com/rkoh46/Melee-NX-NetPlay/blob/3a82a3135b1d2bb487e93a3886331b0ec44843ba/README.md#L1-L36) [CMakeLists.txt](https://github.com/rkoh46/Melee-NX-NetPlay/blob/3a82a3135b1d2bb487e93a3886331b0ec44843ba/CMakeLists.txt#L9-L28) [switch/cmake/SwitchGCC.cmake](https://github.com/rkoh46/Melee-NX-NetPlay/blob/3a82a3135b1d2bb487e93a3886331b0ec44843ba/switch/cmake/SwitchGCC.cmake#L15-L53) [switch/cmake/Graphics.cmake](https://github.com/rkoh46/Melee-NX-NetPlay/blob/3a82a3135b1d2bb487e93a3886331b0ec44843ba/switch/cmake/Graphics.cmake#L1-L26)

[1287a5acacfd](https://github.com/rkoh46/Melee-NX-NetPlay/commit/1287a5acacfdf24fb02e6f8b15edfedb2f01ab57) native-engine experiment snapshots <0,5 мс на одном Switch build по сообщению автора, [1c556fc590c8](https://github.com/rkoh46/Melee-NX-NetPlay/commit/1c556fc590c8b8998b884e8f3dffaeec7c8678e7) один net match 555 rollbacks сохранил sync. Ветка продолжала фиксировать runner sync [15d3142ec346](https://github.com/rkoh46/Melee-NX-NetPlay/commit/15d3142ec34635924795ce0ba94eea2f09442c7c). Не считать эти свидетельства функциональности full-match GPU frametime, nor independent A/B snapshot. Все non-simulation audio/card/render globals нельзя слепо присоединять к rollback snapshot. SDK tag — build support, не гарантированный пользователю headless→gameplay perf.

Цель в README 60 на OC Erista, не доказанный stock и не переносимый baseline; game/desktop mod layers и SD bring-up дают свои costs. Для Metalcomp — native tests on simulation vs present, scope/fencing snapshot, не использовать Vulkan backend, rollback и Slippi не требуются.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 267 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 267 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [3a82a3135b1d](https://github.com/rkoh46/Melee-NX-NetPlay/commit/3a82a3135b1d2bb487e93a3886331b0ec44843ba)

</details>

- [Issues](https://github.com/rkoh46/Melee-NX-NetPlay/issues): 0/0 видимых заголовков; [PR](https://github.com/rkoh46/Melee-NX-NetPlay/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/rkoh46/Melee-NX-NetPlay/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
