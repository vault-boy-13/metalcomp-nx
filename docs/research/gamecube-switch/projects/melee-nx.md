# Super Smash Bros. Melee · Melee-NX

[KawaiiBunga/Melee-NX](https://github.com/KawaiiBunga/Melee-NX) · [закреплённое дерево 5fd90e1cc31f1015306d8ba499475b4508a3e2bd](https://github.com/KawaiiBunga/Melee-NX/tree/5fd90e1cc31f1015306d8ba499475b4508a3e2bd) · [CSS-23](https://css101.ru/smash-bros-melee-switch-port/)

**Статус:** Частично: только публичные README, build/commit metadata, issues/releases и названные безопасные текстовые артефакты.
 Игровые файлы, неясные лицензии и history blobs не загружены.

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и изменение относительно каталога

Опубликованные README/BUILDING и Switch CMake читаются в точном pin; игровой источник и неясный архив не брались. Оригинальный путь melee-pc, source/decomp C → devkitA64 GCC game C + Clang C++ AArch64, −O3, Cortex-A57, −fwrapv/−fno-strict-aliasing и FP contract; SDL host input/audio. **CSS-23 и v0.2.5 Beta** относятся к старому Aurora Dawn→NVK. Текущий HEAD документации подтверждает **единственный deko3d**, NVK path удалён 9 ноября. Dawn Null остаётся object model и Tint producer, не Vulkan renderer. [README.md](https://github.com/KawaiiBunga/Melee-NX/blob/5fd90e1cc31f1015306d8ba499475b4508a3e2bd/README.md) [switch/cmake/SwitchGCC.cmake](https://github.com/KawaiiBunga/Melee-NX/blob/5fd90e1cc31f1015306d8ba499475b4508a3e2bd/switch/cmake/SwitchGCC.cmake#L15-L53) [switch/CMakeLists.txt](https://github.com/KawaiiBunga/Melee-NX/blob/5fd90e1cc31f1015306d8ba499475b4508a3e2bd/switch/CMakeLists.txt) [docs/DEKO3D.md](https://github.com/KawaiiBunga/Melee-NX/blob/5fd90e1cc31f1015306d8ba499475b4508a3e2bd/docs/DEKO3D.md#L1-L24)

## Что действительно проверялось

- [d5795cd3e28d](https://github.com/KawaiiBunga/Melee-NX/commit/d5795cd3e28d46aa4453fe3ae5d5045cd159b7fb) [0.2.5-beta](https://github.com/KawaiiBunga/Melee-NX/releases/tag/0.2.5-beta): приоритет использованных shader keys, меньше SD cache reads, async first-hit holes. CPU OC рекомендован, GPU/RAM меньше помогает; isolated stock A/B неизвестен.
- [d4927c7e0e34](https://github.com/KawaiiBunga/Melee-NX/commit/d4927c7e0e3437eaf1c33431b5a2a5f4e206a404), [2ecb3b971310](https://github.com/KawaiiBunga/Melee-NX/commit/2ecb3b97131019b3a561198408c57ecc6a8e98b6): shader pipeline/cache PGO-adjacent optimisations in patch/build lists, не доказательство отдельного PGO. Адаптер KartPadNX: replay WebGPU frame→deko, WGSL Tint GLSL → uam DKSH cache; native buffer textures/descriptors and recorded state; interval32 async submission optional, per-op wait только диагностика. Link inspection документации: 0 Vulkan/NVK symbols, первая native release-size ~70,9 MB NRO, не gameplay speed claim. [docs/DEKO3D.md](https://github.com/KawaiiBunga/Melee-NX/blob/5fd90e1cc31f1015306d8ba499475b4508a3e2bd/docs/DEKO3D.md#L17-L55)
- Незасеянный deko: авторский наблюдаемый compile ~287 мс/pipeline в конкретном запуске. Числа KartPadNX 3600 pipelines / 3,7–7,7 с и old NVK 25–40 мс сравнение не равно Melee live 30/60, coverage влияет. [docs/DEKO3D.md](https://github.com/KawaiiBunga/Melee-NX/blob/5fd90e1cc31f1015306d8ba499475b4508a3e2bd/docs/DEKO3D.md#L34-L41)
- [issue #1](https://github.com/KawaiiBunga/Melee-NX/issues/1) Falco action/fx crash, [issue #3](https://github.com/KawaiiBunga/Melee-NX/issues/3) end-of-match crash, [issue #5](https://github.com/KawaiiBunga/Melee-NX/issues/5) launcher precompile. Не заменять новой документацией старые измерения.

CSS-23: 55,4 reported на 4 персонажах 720p stock, конфиг/clock tail неизвестны. [GBAtemp #419](https://gbatemp.net/threads/ultimate-switch-port-thread.683071/page-21) сообщает тяжёлое время загрузки и сбои на своём OC, не тот же A/B. Нет подтверждённых эквивалентных чисел новой ветки. Отдельный [NetPlay fork](melee-nx-netplay.md) использует иной CPU путь и не доказывает этот release. Для Metalcomp: не исключать пригодность deko source из-за старого теста NVK, но выпуск и source HEAD не приравнивать.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 3 tags, 42 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 42 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [5fd90e1cc31f](https://github.com/KawaiiBunga/Melee-NX/commit/5fd90e1cc31f1015306d8ba499475b4508a3e2bd)

</details>

- [Issues](https://github.com/KawaiiBunga/Melee-NX/issues): 5/5 видимых заголовков; [PR](https://github.com/KawaiiBunga/Melee-NX/pulls): 0/0; открыты тексты 5/5 выбранных обсуждений по технической релевантности. [Releases](https://github.com/KawaiiBunga/Melee-NX/releases): 3 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #3](https://github.com/KawaiiBunga/Melee-NX/issues/3): Game crash after end of match.
- [issue #1](https://github.com/KawaiiBunga/Melee-NX/issues/1): Falco's side b crashes the game and missing fx..
- [issue #5](https://github.com/KawaiiBunga/Melee-NX/issues/5): Can you precompile the launcher or make a separate build only for the launcher?.
- [issue #4](https://github.com/KawaiiBunga/Melee-NX/issues/4): Rainbow Cruise camera.
- [issue #2](https://github.com/KawaiiBunga/Melee-NX/issues/2): GameCube Controller Support/Analog Trigger Support.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 1 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [d4927c7e0e34](https://github.com/KawaiiBunga/Melee-NX/commit/d4927c7e0e3437eaf1c33431b5a2a5f4e206a404): BUILDING.md, README.md, builder/build-graphics.sh, docs/DEPS.md, switch/patches/README.md.
- [2ecb3b971310](https://github.com/KawaiiBunga/Melee-NX/commit/2ecb3b97131019b3a561198408c57ecc6a8e98b6): BUILDING.md, PERFORMANCE.md, README.md, builder/build-graphics.sh, builder/build-melee.sh, builder/patch-common.sh.

[Карта охвата и методика](../coverage.md).
