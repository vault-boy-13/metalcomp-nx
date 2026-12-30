# Super Mario Strikers · Strikers

[new-coke/strikers](https://github.com/new-coke/strikers) · [закреплённое дерево c855242f5c9743947b83ab0bfcbee1c3d96ced7f](https://github.com/new-coke/strikers/tree/c855242f5c9743947b83ab0bfcbee1c3d96ced7f) · [CSS-21](https://css101.ru/super-mario-strikers-switch-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (21 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и сборка

Decomp Yannick Suter → native C/C++ → WGPU Aurora, Nintendo Switch 1 devkitA64/NVK Vulkan. Port targets отдельно desktop Metal/Vulkan/D3D12 и экспериментальные GL/GLES, не подтверждение Switch deko3d. Source CMake uses pinned libvulkan.a and Dawn, SDL3-on-SDL2, AURORA_CACHE_USE_ZSTD ON (seed inside .nro), DVD through port reader, CARD/Aurora, MusyX/archive. GCC/Clang flags/readback из build scope; явного PGO или NEON FPS gain в Switch build не установлено. tools/switch first compile → genstubs → link/package, gate «линкуется» не доказывает достигнутые EFB peek/poke/deferred semantics. [smstrikers-port/CMakeLists.txt](https://github.com/new-coke/strikers/blob/c855242f5c9743947b83ab0bfcbee1c3d96ced7f/smstrikers-port/CMakeLists.txt#L90-L101) [smstrikers-port/CMakeLists.txt](https://github.com/new-coke/strikers/blob/c855242f5c9743947b83ab0bfcbee1c3d96ced7f/smstrikers-port/CMakeLists.txt#L181-L205) [smstrikers-port/tools/switch/rebuild.sh](https://github.com/new-coke/strikers/blob/c855242f5c9743947b83ab0bfcbee1c3d96ced7f/smstrikers-port/tools/switch/rebuild.sh) [smstrikers-port/tools/genstubs.py](https://github.com/new-coke/strikers/blob/c855242f5c9743947b83ab0bfcbee1c3d96ced7f/smstrikers-port/tools/genstubs.py#L1-L21)

## История и отделение других платформ

- [b0e54c9a51cb](https://github.com/new-coke/strikers/commit/b0e54c9a51cbfcfef7e5487feb02f843ff723d97), [v1.3.0](https://github.com/new-coke/strikers/releases/tag/v1.3.0): Switch CMake/build packaging на pinned devkitPro, shader/cache identity. [b7fe5d3782ec](https://github.com/new-coke/strikers/commit/b7fe5d3782ec88f03b0c7272119f6c1552795515) ранняя ветка switch-port, не современный default.
- [f21db2e0c20d](https://github.com/new-coke/strikers/commit/f21db2e0c20d52cf3e9af2822b57f1a2834107df), [f77e53cae9a4](https://github.com/new-coke/strikers/commit/f77e53cae9a4799486e99a776e183821247d5eb0), [v2.0.0](https://github.com/new-coke/strikers/releases/tag/v2.0.0): lockstep заменён net rollback; восстановление state приводило к audio crashes и неправильным input delays. Исправление correctness, точного локального FPS эффекта нет.
- Vita head отдельно обещает 20→60 от spare core, release note сообщает некоторые общие speedups, desktop background I/O явная оговорка. **Не** записывать эти числа в stock Switch. [issue #31](https://github.com/new-coke/strikers/issues/31) I/O на HDD и [issue #36](https://github.com/new-coke/strikers/issues/36) Clang 22/Linux относятся к другим платформам. CSS-21 говорит о новой поддержке и высокой частоте, нет paired clock/conformance на Switch; [тред](https://gbatemp.net/threads/strikers-a-native-port-of-super-mario-strikers-is-testing-a-switch-port.684553/) не заменяет exact measurement.

Для Metalcomp переносимы AOT link gates, runtime cache ownership и риск задержек rollback/streaming, не NVK/SDL fallback и не донорский build-time путь.

## Проверенная публичная история

- Git: 3 advertised heads (3 с прочитанным commit record), 11 tags, 469 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 87 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 1.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [c855242f5c97](https://github.com/new-coke/strikers/commit/c855242f5c9743947b83ab0bfcbee1c3d96ced7f)
- switch-port: [b7fe5d3782ec](https://github.com/new-coke/strikers/commit/b7fe5d3782ec88f03b0c7272119f6c1552795515)
- vita: [e60e7fa2f397](https://github.com/new-coke/strikers/commit/e60e7fa2f3974e8031926f0a7965c7ea3c512f63)

</details>

- [Issues](https://github.com/new-coke/strikers/issues): 55/55 видимых заголовков; [PR](https://github.com/new-coke/strikers/pulls): 4/4; открыты тексты 11/11 выбранных обсуждений по технической релевантности. [Releases](https://github.com/new-coke/strikers/releases): 10 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #36](https://github.com/new-coke/strikers/issues/36): Game crashes and text is truncated when built with Clang 22 on Linux.
- [issue #31](https://github.com/new-coke/strikers/issues/31): Game Stutters on HDD - Seemingly I/O Limited.
- [issue #14](https://github.com/new-coke/strikers/issues/14): Texture pack support.
- [issue #15](https://github.com/new-coke/strikers/issues/15): Shader compilation stage.
- [issue #64](https://github.com/new-coke/strikers/issues/64): (Request) \textures in game folder.
- [issue #13](https://github.com/new-coke/strikers/issues/13): Crash when finishing a cup match.
- [issue #56](https://github.com/new-coke/strikers/issues/56): Is there any way to change the language?.
- [pull #54](https://github.com/new-coke/strikers/pull/54): Add Android ARM64 port and APK CI.
- [pull #57](https://github.com/new-coke/strikers/pull/57): macOS: support building with toolchains older than Xcode 16.3.
- [pull #49](https://github.com/new-coke/strikers/pull/49): Ship each Linux archive as an AppImage too.
- [pull #25](https://github.com/new-coke/strikers/pull/25): First pass at a Switch port.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 1 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
