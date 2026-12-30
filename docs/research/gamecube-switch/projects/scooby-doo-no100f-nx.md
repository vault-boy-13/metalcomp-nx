# Scooby-Doo! Night of 100 Frights · no100f-nx

[Eladerino/no100f-nx](https://github.com/Eladerino/no100f-nx) · [закреплённое дерево 761b17f5b91905f290370342e81b5fcd0b8c2e36](https://github.com/Eladerino/no100f-nx/tree/761b17f5b91905f290370342e81b5fcd0b8c2e36)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура, AOT и TLS

WiiCompiled PPC→C++/FrightWorks + Switch adapter derived from spm-nx. Translated TUs и runtime Clang A57, libnx/newlib/GCC ABI на общей границе. Эмулированный TLS стоил около 35 инструкций и три вызова на чтение, включая g_currentCpuContext; заменён local-exec TPIDR_EL0 с init/check в main и wrapped threads, GCC сохраняет soft thread pointer. Не включать смену без теста all thread entry/wrapper/exception, как видно по MGSTTS. PGO linker script/specs отслеживаются [761b17f5b919](https://github.com/Eladerino/no100f-nx/commit/761b17f5b91905f290370342e81b5fcd0b8c2e36). [switch/runtime/horizon_tls.c](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/runtime/horizon_tls.c#L1-L45) [switch/cmake/clang-launcher.sh](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/cmake/clang-launcher.sh#L4-L22) [switch/THIRD_PARTY.md](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/THIRD_PARTY.md)

Aurora GX/TEV → WGSL/Tint/GLSL/uam/DKSH, FW_SWITCH_DEKO path, cache по source+entry+stage и backend identity, один compiler worker с увеличенным stack; single device/queue/cmd record под mutex, serial/fence ring 32, 64 MiB image chunks, retained memory blocks. Async parser cpthread экспериментальный, wip не релиз. Source diagnostics: efbclear/cached staging/storagecache/cpthread and split phases; не считать опцию быстрее без работы/eligibility. [switch/deko/HANDOFF.md](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/deko/HANDOFF.md) [switch/deko/dk.h](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/deko/dk.h#L3-L19) [switch/deko/memory.cpp](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/deko/memory.cpp#L7-L25) [switch/deko/shaders.cpp](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/deko/shaders.cpp#L3-L15)

| SHA / ветка | Результат и ограничение |
|---|---|
| [3431949fc3ca](https://github.com/Eladerino/no100f-nx/commit/3431949fc3ca329b2aedb034ad9f09e64c0d7c0b) / redesign retrace delivery | PGO boot/load stall: того же вечера redesign 8/8 успешных загрузок, resident 2/5; performance v0.1.0 vs resident одинаково 31,55 мс на patrol. Исправление timing/ownership, не прирост FPS. |
| [2aa18606165e](https://github.com/Eladerino/no100f-nx/commit/2aa18606165e472494a7d8a8050aa3e2db167fe1) / RwCameraFrustumTestSphere wrapper | Пробовали восстановить culling на native seam, не переносить RenderWare address в Metal Arms. Отдельных FPS нет. |
| [9add9bcebf9c](https://github.com/Eladerino/no100f-nx/commit/9add9bcebf9cbfc32fb38632dc40834f57c89a95), [dfea678f1b20](https://github.com/Eladerino/no100f-nx/commit/dfea678f1b20ed27696ec8adcf8e96576055c54b), [948bca578e46](https://github.com/Eladerino/no100f-nx/commit/948bca578e461da9cc8bff598c27e3fb55fe9936) / wip/l3r-rpskin, wip/l5-nsauto, wip/l6-clock-reads | Native NEON RpSkin и auto-admit native scene / fewer FIFO timers имеют исходные commit refs; последние два помечены unbuilt/unflown. Не shipped/measured. |
| [aff38bb9fef8](https://github.com/Eladerino/no100f-nx/commit/aff38bb9fef8accc6eb59d6da3882c445d96d4b2), [6be0124877ca](https://github.com/Eladerino/no100f-nx/commit/6be0124877cab6fab7c7452c5833da41a5b369de) | Helpers count cores, не SMT; F2 overlay revert и release guards. Патчи deko плюсуют separate alpha factor и теряемую cmd control-memory при clear; no FPS. [switch/deko3d/PATCHES.md](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/switch/deko3d/PATCHES.md#L26-L39) |

Авторский readback 1020/384/1331,2 handheld, 12×600 кадров Mystic Manor: 31,55 мс, окна 26,93–33,81; плотный f001 dock **уровень, не режим Switch docked**, resident 48,19 мс. 0.1.2 boot-tested, fresh performance run не делался. CPU-bound, устойчивые 60 не достигнуты. [README.md](https://github.com/Eladerino/no100f-nx/blob/761b17f5b91905f290370342e81b5fcd0b8c2e36/README.md#L13-L43) Metalcomp: проверка guest clock/IRQ на медленном restore и thread TLS gate; NEON/RpSkin только при совпадающем контракте.

## Проверенная публичная история

- Git: 11 advertised heads (11 с прочитанным commit record), 4 tags, 542 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 530 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- audit/interp-helper-cap: [aff38bb9fef8](https://github.com/Eladerino/no100f-nx/commit/aff38bb9fef8accc6eb59d6da3882c445d96d4b2)
- audit/menu-copy-filter: [524b87c16aec](https://github.com/Eladerino/no100f-nx/commit/524b87c16aec047ed4241afbc4f8667e7cf51827)
- audit/sync-v0.1.2: [11a64ee1fa06](https://github.com/Eladerino/no100f-nx/commit/11a64ee1fa0681092bd0cd420e513303ff36966c)
- main: [761b17f5b919](https://github.com/Eladerino/no100f-nx/commit/761b17f5b91905f290370342e81b5fcd0b8c2e36)
- stack-v0.1.2: [c9d42e403625](https://github.com/Eladerino/no100f-nx/commit/c9d42e403625b132a710f5cc13970d9395606c79)
- switch/gadget-console-menu: [de8acec63ce4](https://github.com/Eladerino/no100f-nx/commit/de8acec63ce49b6c3f081793d48e39d9fc803284)
- wip/cpthread: [03cca72a931b](https://github.com/Eladerino/no100f-nx/commit/03cca72a931bb905c0841481213c4a993c348e44)
- wip/l3r-rpskin: [9add9bcebf9c](https://github.com/Eladerino/no100f-nx/commit/9add9bcebf9cbfc32fb38632dc40834f57c89a95)
- wip/l5-nsauto: [dfea678f1b20](https://github.com/Eladerino/no100f-nx/commit/dfea678f1b20ed27696ec8adcf8e96576055c54b)
- wip/l6-clock-reads: [948bca578e46](https://github.com/Eladerino/no100f-nx/commit/948bca578e461da9cc8bff598c27e3fb55fe9936)
- wip/n8-levers: [4998efd07acc](https://github.com/Eladerino/no100f-nx/commit/4998efd07acc8cdb6786185decf45e3a72c193f0)

</details>

- [Issues](https://github.com/Eladerino/no100f-nx/issues): 0/0 видимых заголовков; [PR](https://github.com/Eladerino/no100f-nx/pulls): 6/6; открыты тексты 6/6 выбранных обсуждений по технической релевантности. [Releases](https://github.com/Eladerino/no100f-nx/releases): 4 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [pull #3](https://github.com/Eladerino/no100f-nx/pull/3): Count cores, not SMT threads, for interpolation helpers.
- [pull #4](https://github.com/Eladerino/no100f-nx/pull/4): Video: Disable copy filter gets a hint.
- [pull #2](https://github.com/Eladerino/no100f-nx/pull/2): Bring main up to the v0.1.2 release.
- [pull #6](https://github.com/Eladerino/no100f-nx/pull/6): Switch: the gadget console options menu.
- [pull #5](https://github.com/Eladerino/no100f-nx/pull/5): no100f v0.1.2: sync plus two fixes in one branch for one desk build.
- [pull #1](https://github.com/Eladerino/no100f-nx/pull/1): Switch port: land the H2/H3 Switch port layer on main.

</details>

- Для 10 из 11 дополнительно подтверждены имена файлов из публичного commit view; 6 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [9add9bcebf9c](https://github.com/Eladerino/no100f-nx/commit/9add9bcebf9cbfc32fb38632dc40834f57c89a95): wiicompiled/runtime/CMakeLists.txt.
- [dfea678f1b20](https://github.com/Eladerino/no100f-nx/commit/dfea678f1b20ed27696ec8adcf8e96576055c54b): switch/deko/device.cpp, switch/deko/dk.h, wiicompiled/runtime/include/no100f_native_scene.h, wiicompiled/runtime/src/hle/gx/gx_dl.cpp, wiicompiled/runtime/src/hle/no100f_native_scene.cpp.
- [948bca578e46](https://github.com/Eladerino/no100f-nx/commit/948bca578e461da9cc8bff598c27e3fb55fe9936): wiicompiled/aurora-main/lib/gx/command_processor.cpp.

[Карта охвата и методика](../coverage.md).
