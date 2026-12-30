# Kirby Air Ride · KirbyAirRide-NX

[dimadibil1337-a11y/KirbyAirRide-NX](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX) · [закреплённое дерево 2879edada1d221c5c528a153bab0e7db1bb73de9](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/tree/2879edada1d221c5c528a153bab0e7db1bb73de9) · [CSS-01](https://css101.ru/kirby-air-ride-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и сборка

Disc DOL → Dragoon, форк gcn-recomp → C → devkitA64 AArch64; build_game.py компилирует с −O2, −mtune=cortex-a57, soft TLS, −ffp-contract=off и −fno-strict-aliasing, реестр из 96 runtime objects и SDL3, link garbage collection. AOT output создаётся локально отдельно от checked pin SDL/build runtime. Нет доказательства включённого PGO/LTO или штатного выигрыша от конкретного флага. [build_game.py](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/blob/2879edada1d221c5c528a153bab0e7db1bb73de9/build_game.py#L6-L28) [build_runtime.sh](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/blob/2879edada1d221c5c528a153bab0e7db1bb73de9/build_runtime.sh) [README.md](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/blob/2879edada1d221c5c528a153bab0e7db1bb73de9/README.md#L3-L26)

GC HLE/guest memory/MMU/ARAM, SDL3 PAD/audio и SD/DVD/card. GX decoder/transform/frame batching из Dragoon, GL/EGL hardware backend, не deko3d. Отдельные GX FIFO, TEV/texture/vertex state paths в runtime; полный per-pass расход/синхронизация на железе не опубликованы. [dragoon/gcn-recomp/runtime/port_memory.cpp](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/blob/2879edada1d221c5c528a153bab0e7db1bb73de9/dragoon/gcn-recomp/runtime/port_memory.cpp) [dragoon/gcn-recomp/runtime/gx/batch_queue.cpp](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/blob/2879edada1d221c5c528a153bab0e7db1bb73de9/dragoon/gcn-recomp/runtime/gx/batch_queue.cpp) [dragoon/gcn-recomp/runtime/gx/cmd.cpp](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/blob/2879edada1d221c5c528a153bab0e7db1bb73de9/dragoon/gcn-recomp/runtime/gx/cmd.cpp) [dragoon/gcn-recomp/runtime/audio_sdl.cpp](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/blob/2879edada1d221c5c528a153bab0e7db1bb73de9/dragoon/gcn-recomp/runtime/audio_sdl.cpp)

## История, FPS и урок

Видимый публичный корень [2879edada1d2](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/commit/2879edada1d221c5c528a153bab0e7db1bb73de9) и v0.1.2: прежний GX init crash связан с unsupported pthread_detach devkitA64, задачи GX/XF/audio/timing переведены на native thread create и reaping; до/после FPS либо частота crash не опубликованы. Ранний бинарник и отдельный pre-fix SHA отсутствуют в видимой истории, успешный startup не throughput. CSS-01 сообщает на Switch Lite плавность без длительного exact FPS/clock/resolution. Встроенные bench/synthetic tools видимы, публичного matrix result нет. Для Metalcomp отделить canary thread API/joins и компактный guest RAM от выбора backend; OpenGL renderer не переносить.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 1 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 1 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [2879edada1d2](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/commit/2879edada1d221c5c528a153bab0e7db1bb73de9)

</details>

- [Issues](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/issues): 1/1 видимых заголовков; [PR](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/pulls): 0/0; открыты тексты 1/1 выбранных обсуждений по технической релевантности. [Releases](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/issues/1): Feature request: in-game settings menu, true 16:9 widescreen and Switch button mapping.

</details>

- Для 1 из 1 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [2879edada1d2](https://github.com/dimadibil1337-a11y/KirbyAirRide-NX/commit/2879edada1d221c5c528a153bab0e7db1bb73de9): PINS.txt, README.md, RELEASE-NOTES.md, SDL3-LICENSE.txt, build.sh, build_game.py, build_runtime.sh (выборка).

[Карта охвата и методика](../coverage.md).
