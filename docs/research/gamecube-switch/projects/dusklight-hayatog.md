# Twilight Princess · Dusklight (HayatoG)

[HayatoG/dusklight](https://github.com/HayatoG/dusklight) · [закреплённое дерево 95322b8616d3f18ec438ab37479bbca1d22d73a6](https://github.com/HayatoG/dusklight/tree/95322b8616d3f18ec438ab37479bbca1d22d73a6) · [CSS-24](https://css101.ru/twilight-princess-switch-first-ports/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (54 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и выпускной путь

zeldaret/tp C/C++ → Dusklight/CMake/Aurora → ARM64 devkitA64/libnx, порт заменяет native input/audio (audren), SD memory/SDL и presentation. Фактический released NVK Vulkan; PLAN_GLES, PLAN_OPENGL, PLAN_DEKO3D описывают попытки и будущие границы, не действующие backend. Нативный deko-план предполагает сохранение части GX IR, но записанный SPIR-V→DKSH — план автора, не доказательство работающей uam цепочки (другие проверенные проекты используют GLSL). [platforms/switch/README.md](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/platforms/switch/README.md) [platforms/switch/PLAN_NVK.md](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/platforms/switch/PLAN_NVK.md) [platforms/switch/PLAN_GLES.md](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/platforms/switch/PLAN_GLES.md) [platforms/switch/PLAN_OPENGL.md](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/platforms/switch/PLAN_OPENGL.md) [platforms/switch/PLAN_DEKO3D.md](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/platforms/switch/PLAN_DEKO3D.md#L1-L55)

| SHA и файл | Наблюдение |
|---|---|
| [b931b0ca5af8](https://github.com/HayatoG/dusklight/commit/b931b0ca5af868f0d562b3fcd6e216a636fe6bf3) / CMakeLists, Aurora cache | Persistent WebGPU cache заменяет memory/null (sync compile на render worker) отдельным persistent/async worker. Релиз отмечает меньше recompilation hitches, числового paired timing нет. [CMakeLists.txt](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/CMakeLists.txt#L120-L129) |
| [d9d8d7e8fccc](https://github.com/HayatoG/dusklight/commit/d9d8d7e8fccca22e3121beb717469e9584e583c1), [4daa245a823e](https://github.com/HayatoG/dusklight/commit/4daa245a823ea39d32010d5a375594be683de77d) / WSI recreate | Смена aspect и resolution приводила к тому же hardware crash, EGL bring-up не покрывает surface ownership. Triple buffering требует дополнительной VRAM и нового теста владельцев GPU images. [platforms/switch/PLAN_ASPECT_WSI_RECREATE.md](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/platforms/switch/PLAN_ASPECT_WSI_RECREATE.md) [platforms/switch/PERF_BACKLOG.md](https://github.com/HayatoG/dusklight/blob/95322b8616d3f18ec438ab37479bbca1d22d73a6/platforms/switch/PERF_BACKLOG.md#L7-L34) |
| [b08b5fa36718](https://github.com/HayatoG/dusklight/commit/b08b5fa36718dc7191f25dc17ede7d1a5561e572), [f451660e7979](https://github.com/HayatoG/dusklight/commit/f451660e7979268ac0358c9c61ef142f5da45817) | OSWaitCond lost wake на write, post-save grey-screen и yes/no; correctness saved flow, не FPS. |
| [d063eed825f4](https://github.com/HayatoG/dusklight/commit/d063eed825f49409104336c10e38e65fcfe659dc), [1b5329c0270d](https://github.com/HayatoG/dusklight/commit/1b5329c0270d598ce5458031257487a35e125432), [switch-v1.4.1-opt-20260620](https://github.com/HayatoG/dusklight/releases/tag/switch-v1.4.1-opt-20260620) | GPU optimized preset 720p/bilinear без bloom/DoF/texture replacements: ~40–50 reported, ниже resolution до 60, sim 30 при interpolation. Точные clocks для этих цифр не привязаны. [6e516ac34d5d](https://github.com/HayatoG/dusklight/commit/6e516ac34d5dd11d116d8c63281d9dc033d43204) v1.4.2 Boost+ 1785/921/1600 отдельный OC, не объяснение stock. |

CSS-24 описывает ранние выпуски; v1.4.3 [30a95f91409e](https://github.com/HayatoG/dusklight/commit/30a95f91409ec1263f5003c29ea0b936c92bac1d) input/remap/texture boot, не новый perf. Issues [issue #9](https://github.com/HayatoG/dusklight/issues/9), [issue #26](https://github.com/HayatoG/dusklight/issues/26) различают regression и cold shader. Для Metalcomp полезен отрицательный референс WSI/state/thread lifecycle и cache fallback, без переноса NVK.

## Проверенная публичная история

- Git: 5 advertised heads (5 с прочитанным commit record), 7 tags, 2213 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 2205 достижимых записей в выборке; горизонт может быть урезан shallow. Границ по всем refs: 11.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- claude/add-discord-readme-y1y73z: [d3c62095d1a7](https://github.com/HayatoG/dusklight/commit/d3c62095d1a729dcad90d06e43ea2393f7022b2d)
- main: [95322b8616d3](https://github.com/HayatoG/dusklight/commit/95322b8616d3f18ec438ab37479bbca1d22d73a6)
- switch-port/community-feedback: [30a95f91409e](https://github.com/HayatoG/dusklight/commit/30a95f91409ec1263f5003c29ea0b936c92bac1d)
- switch-port/launcher-png: [260936bf7be2](https://github.com/HayatoG/dusklight/commit/260936bf7be217a73376eea66de0c8bdba549cbb)
- switch-port/v1.4.1-report: [d9d8d7e8fccc](https://github.com/HayatoG/dusklight/commit/d9d8d7e8fccca22e3121beb717469e9584e583c1)

</details>

- [Issues](https://github.com/HayatoG/dusklight/issues): 24/24 видимых заголовков; [PR](https://github.com/HayatoG/dusklight/pulls): 3/3; открыты тексты 10/10 выбранных обсуждений по технической релевантности. [Releases](https://github.com/HayatoG/dusklight/releases): 7 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #9](https://github.com/HayatoG/dusklight/issues/9): (Switch) Autosave: validar no HW (possivel regressao pos-merge upstream).
- [issue #15](https://github.com/HayatoG/dusklight/issues/15): Replacement textures not load at startup.
- [issue #26](https://github.com/HayatoG/dusklight/issues/26): compiling shaders on cutscenes.
- [issue #22](https://github.com/HayatoG/dusklight/issues/22): dusklight.nro crashes on launch.
- [issue #8](https://github.com/HayatoG/dusklight/issues/8): (Switch) Pipeline cache: limpar/separar ao trocar a imagem do jogo.
- [issue #2](https://github.com/HayatoG/dusklight/issues/2): Feature Request: Add support for EU version (contains Chinese translation via French language).
- [issue #14](https://github.com/HayatoG/dusklight/issues/14): bug in 1.4.2.
- [pull #13](https://github.com/HayatoG/dusklight/pull/13): Switch: bump NRO version to v1.4.2.
- [pull #12](https://github.com/HayatoG/dusklight/pull/12): Switch: community-feedback batch (gyro/autosave/shadows/single-folder/disc/Boost+/i18n).
- [pull #1](https://github.com/HayatoG/dusklight/pull/1): docs: add Discord community links to README.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 3 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [d063eed825f4](https://github.com/HayatoG/dusklight/commit/d063eed825f49409104336c10e38e65fcfe659dc): src/dusk/ui/preset.cpp.
- [1b5329c0270d](https://github.com/HayatoG/dusklight/commit/1b5329c0270d598ce5458031257487a35e125432): CMakeLists.txt, include/dusk/perf.hpp, include/dusk/settings.h, platforms/switch/src/switch_perf.cpp, src/dusk/settings.cpp, src/dusk/ui/graphics_tuner.cpp, src/dusk/ui/settings.cpp (выборка).

[Карта охвата и методика](../coverage.md).
