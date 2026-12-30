# Star Wars Rogue Squadron III: Rebel Strike · Rebel Strike NX

[thcolin/rebelstrike-nx](https://github.com/thcolin/rebelstrike-nx) · [закреплённое дерево 13be7be04eaf404ce384ddb310b447a98ade35c3](https://github.com/thcolin/rebelstrike-nx/tree/13be7be04eaf404ce384ddb310b447a98ade35c3) · [CSS-02](https://css101.ru/star-wars-rogue-squadron-iii-rebel-strike-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура, AOT и native back end

GLRE64 US → Red Three (родственник Red Two) static PPC→C++ → 96 TUs, отдельно build-host compiler; runtime сохраняет оригинальные guest DVD/CARD/THP where noted и DSP-контракты; Aurora используется для GX/платформы, соответствующие дублирующие SDK switches отключены. 256 MiB arena не равна всему working set. Switch CMake разделяет devkitA64 runtime и возможный Clang aarch64-none-elf game compile, Cortex-A57; диагностические store-watch/ICOUNT/oracle opt-in, не выпускные измерения. Portable SD/.rvz/.wia не повод импортировать чужие образы. [CMakeLists.txt](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/CMakeLists.txt#L18-L55) [switch/CMakeLists.txt](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/CMakeLists.txt#L1-L58) [switch/cmake/clang-game.sh](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/cmake/clang-game.sh) [switch/cmake/Graphics.cmake](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/cmake/Graphics.cmake)

Aurora GX to native bridge через Tint WGSL→GLSL и uam→DKSH, renderer recording в собственном backend. Direct path, descriptor/texture binding cache, EFB targets, fence slots/data and cmd rings, image heap; GLSL static present shaders + offline pack + on-demand miss. Once-per-frame ownership, GPU timestamps отделены от CPU graphics worker. Test pattern NRO не доказательство рендера тысяч GX-команд. [switch/cmake/Deko3D.cmake](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/cmake/Deko3D.cmake#L9-L77) [switch/deko/memory.cpp](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/deko/memory.cpp#L3-L105) [switch/deko/backend_commands.cpp](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/deko/backend_commands.cpp) [switch/deko/binding_cache.h](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/deko/binding_cache.h) [switch/builder/make-shaderpack.py](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/switch/builder/make-shaderpack.py)

## История и отрицательные решения

| SHA / файл | Изменение, наблюдение и граница |
|---|---|
| [476d8f1b8413](https://github.com/thcolin/rebelstrike-nx/commit/476d8f1b8413e3e9c310f47057a48a898bd5b4c9), [7dfb2b5ed02f](https://github.com/thcolin/rebelstrike-nx/commit/7dfb2b5ed02f79ae61832064d643dbd2a90daa8a) | Найти готовый pipeline по одному state hash, одинаковый texture set по handles; commit reports + short FIFO paths [d58205b6c996](https://github.com/thcolin/rebelstrike-nx/commit/d58205b6c9969f87a47ca67a8211f8d3757c47d2): 16% меньше work для graphics thread в **Linux**. Не считать изолированным Switch FPS каждого hash. |
| [32725e1d029f](https://github.com/thcolin/rebelstrike-nx/commit/32725e1d029fbf44c0280963d5c93e73ebb1b502), [1dfb9aed97e9](https://github.com/thcolin/rebelstrike-nx/commit/1dfb9aed97e9c24aab30b7fda35840742b2d002f), [30dc70dab4d8](https://github.com/thcolin/rebelstrike-nx/commit/30dc70dab4d846641bbffadf51e0df35bbd35664) | Прямое one-pass построение triangle indices, уменьшение retained z-freeze reference у merged draw; разбиение vertex upload назад отменено, вернулся upload одним блоком. Это не удаление исходной геометрии; размер cache и фактическую eligibility сверять. |
| [2f546db86c1a](https://github.com/thcolin/rebelstrike-nx/commit/2f546db86c1ad38466f2d19b505f8d88aecd0a56), [7b13ecdf5f1b](https://github.com/thcolin/rebelstrike-nx/commit/7b13ecdf5f1b8a138ca8947308bef8ef7bcf6216), [6342b0aa3606](https://github.com/thcolin/rebelstrike-nx/commit/6342b0aa3606047d08dc7796da3e9ad3608fb995) | Отложить старые журналы, заранее собрать шейдеры bike/missions. Автор сообщает запуск ~3 с в своём сценарии, первые посещения без shader coverage по-прежнему 10–25 и могут не отрисовать часть сцены. Startup не GPU steady state. |
| [README.md](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/README.md#L87-L98), [docs/CONSOLE_RUNS.md](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/docs/CONSOLE_RUNS.md) | Apollo проверки FIFO: тот же 68-с Ralltiir, 26→28 Dec 480/4:3 40,5→45,0 avg; low second 19→24, gfx 18,4→14,6 мс. 28 Dec 720/16:9 fast vs R2_FIFO_FAST=0: 37,8 vs 32,4 avg, min second 19 vs 15, gfx 19,1 vs 25,0. Один проход каждой строки, только CPU1785/GPU460, RAM н/д; не изоляция одной конкретной строки shader/encoder. |

## Производительность и риск экстраполяции

CSS-02 был более ранним срезом. Авторский 28 Dec scripted handheld: 720 lines 16:9, shader pack, CPU1785/GPU460, stock CPU и dock не измерены. 5 сцен дают 60 avg, под нагрузкой Ralltiir 28 avg, минимум 17 в бою, Triumph 24 avg; co-op и два bike races ниже 30 в тяжёлом диапазоне. Изменение 4:3→16:9 увеличило draw count на Linux Ralltiir на 14%, до 13,8 тыс. draws для 2P против 10,2 тыс. single. Ниже 30 замедляется сама игра, поэтому FPS/симуляция записываются отдельно. SD-стопы 16 с и ~90 с за ~50 прогонов пережиты, это не FPS. Eden/другой renderer не даёт аппаратных чисел. [README.md](https://github.com/thcolin/rebelstrike-nx/blob/13be7be04eaf404ce384ddb310b447a98ade35c3/README.md#L43-L98)

Для Metalcomp ценен отделённый bottleneck frame preparation. Перед аналогичным batch/key иметь A/B с тем же кадром, разрешением и warmed cache и отдельно проверить alpha copy, shadows, two-target EFB. Никаких внешних backend как обязательной зависимости.

## Проверенная публичная история

- Git: 2 advertised heads (2 с прочитанным commit record), 0 tags, 151 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 151 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main, thcolin/rebelstrike-suite: [13be7be04eaf](https://github.com/thcolin/rebelstrike-nx/commit/13be7be04eaf404ce384ddb310b447a98ade35c3)

</details>

- [Issues](https://github.com/thcolin/rebelstrike-nx/issues): 0/0 видимых заголовков; [PR](https://github.com/thcolin/rebelstrike-nx/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/thcolin/rebelstrike-nx/releases): 0 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 16 из 16 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [30dc70dab4d8](https://github.com/thcolin/rebelstrike-nx/commit/30dc70dab4d846641bbffadf51e0df35bbd35664): docs/DEBUGGING.md, docs/rogueleader-nx-1.0.3.md, src/runtime/gfx/array_sizes.h, src/runtime/gfx/gx_bridge.cpp.
- [2f546db86c1a](https://github.com/thcolin/rebelstrike-nx/commit/2f546db86c1ad38466f2d19b505f8d88aecd0a56): src/runtime/gfx/gx_bridge.cpp, switch/src/sqlite_vfs.cpp.
- [d58205b6c996](https://github.com/thcolin/rebelstrike-nx/commit/d58205b6c9969f87a47ca67a8211f8d3757c47d2): docs/rogueleader-nx-1.0.3.md.

[Карта охвата и методика](../coverage.md).
