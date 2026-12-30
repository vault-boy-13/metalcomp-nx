# The Wind Waker · SwitchWaker (GameCube)

[centollOS/SwitchWaker](https://github.com/centollOS/SwitchWaker) · [закреплённое дерево 108051434f2f67437947e78015b3dd409be6e1c6](https://github.com/centollOS/SwitchWaker/tree/108051434f2f67437947e78015b3dd409be6e1c6) · [CSS-19](https://css101.ru/wind-waker-gc-switch-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и версии

GC code из zeldaret/tww + snrubrm/tww → native Clang 19 для game units, devkitA64 для платформенных частей CMake, GCC/Clang совместимость с libnx. Начиналось с RecompCore, current GC native route — **декомпиляция**; SwitchWakerHD — отдельная Wii U GX2 AOT, только provenance. Aurora HLE SDK/GX over Dawn, DSP HLE derived from Dolphin, platform OS/audio/PAD/DVD/save. Native deko3d использует wgpu object model/adapter с Tint WGSL→GLSL/uam DKSH; исторические Dawn OpenGL ES и NVK сборки не равны выпускному deko. [README.md](https://github.com/centollOS/SwitchWaker/blob/108051434f2f67437947e78015b3dd409be6e1c6/README.md#L15-L43) [switch/native/CMakeLists.txt](https://github.com/centollOS/SwitchWaker/blob/108051434f2f67437947e78015b3dd409be6e1c6/switch/native/CMakeLists.txt#L1-L72) [switch/deko/shader_translate.h](https://github.com/centollOS/SwitchWaker/blob/108051434f2f67437947e78015b3dd409be6e1c6/switch/deko/shader_translate.h#L1-L45) [switch/deko/device.cpp](https://github.com/centollOS/SwitchWaker/blob/108051434f2f67437947e78015b3dd409be6e1c6/switch/deko/device.cpp#L3-L24)

| SHA / код | Наблюдение |
|---|---|
| [084291f791d4](https://github.com/centollOS/SwitchWaker/commit/084291f791d40b0ce2d389659bad0acab375d5f3), [issue #9](https://github.com/centollOS/SwitchWaker/issues/9) / switch/deko, dof | Исправление deko DoF/alpha path без лишнего второго blend прохода для конкретного state, не равенство всех 6-bit EFB режимов. Нет отдельных FPS для DoF. |
| [86c93ff2b098](https://github.com/centollOS/SwitchWaker/commit/86c93ff2b098d0d72eefee4efb814c12ec5c8595), [4566e87385f9](https://github.com/centollOS/SwitchWaker/commit/4566e87385f94161acb3da2ec2892ef7a64f5d3e) | SSAO depth берётся из dynres-части EFB, иначе тень смещалась; scene gate отменён. [5474117397aa](https://github.com/centollOS/SwitchWaker/commit/5474117397aa4c5446ccbcc030f4b1efba4877fd) FXAA в present off default, 1–16× aniso только соответствующие mipmapped linear samplers [ae40016fdfb7](https://github.com/centollOS/SwitchWaker/commit/ae40016fdfb725f6e6f4db8dfea55db532d4a200). |
| [switch/deko/memory.cpp](https://github.com/centollOS/SwitchWaker/blob/108051434f2f67437947e78015b3dd409be6e1c6/switch/deko/memory.cpp#L3-L77) | Frame-local upload/command arenas, fence mutex и deferred free; recreate swapchain после idle на изменении режима, не каждый кадр. cache compiler ID и cached DKSH vs online misses. [switch/deko/shader_cache.cpp](https://github.com/centollOS/SwitchWaker/blob/108051434f2f67437947e78015b3dd409be6e1c6/switch/deko/shader_cache.cpp#L48-L88) |
| [Сравнение разработчиков, сохранённое MP2-NX](https://github.com/FurryLilManChild/MP2-nx/blob/c1141e1fbaaf177fb2b9328a1ec851b97da16f34/docs/deko3d-plan.md#L7-L18) | Handheld CPU1020/GPU460: против **OpenGL ES/Mesa** (не Vulkan) CPU worker 14,5–19,7→1,5–2,1 мс, GPU примерно −30–45%, 3095 warmed pipeline requests 154,6→1,1 с из precompiled file. Это приведённый вторично авторский расчёт. Первичный журнал даёт другой диапазон worker 1,3–2,1 против GL 10–20 мс на своём маршруте, 30 cap и dynres/mist controls; не смешивать sample windows. RAM и p95 не полные, warm-up сравнивает разные стратегии. Fill-rate-heavy не исчезает. [docs/DEKO3D_MIGRATION_PLAN.md](https://github.com/centollOS/SwitchWaker/blob/108051434f2f67437947e78015b3dd409be6e1c6/docs/DEKO3D_MIGRATION_PLAN.md#L18-L59) |

CSS-19 / [редакция GBAtemp](https://gbatemp.net/threads/wind-waker-switch-ports-gain-60fps-modes-and-more-in-new-updates.685314/): 60 опциональных **показов с интерполяцией**, шаги игры остаются 30, 1080p dock выход. [issue #20](https://github.com/centollOS/SwitchWaker/issues/20): пауза/DoF требуют корректной snapshot, не слепое reuse старого кадра. Ukrainian fork имеет тот же source HEAD, отдельный отчёт о refs. Для Metalcomp: cache/transitions и sim/present counters, тестировать только выполненные эффекты.

## Проверенная публичная история

- Git: 8 advertised heads (8 с прочитанным commit record), 17 tags, 891 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 513 достижимых записей в выборке; горизонт может быть урезан shallow. Границ по всем refs: 1.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- claude/fxaa-aniso-gamma: [d05014b27db8](https://github.com/centollOS/SwitchWaker/commit/d05014b27db8e90b5935d399bee99ee84a5a30f7)
- claude/ganon-mod: [dc2a174744e9](https://github.com/centollOS/SwitchWaker/commit/dc2a174744e96d56e2093421195b422f5740fe70)
- claude/mac-build-docs: [a77d42c6e4ee](https://github.com/centollOS/SwitchWaker/commit/a77d42c6e4ee81328ae27f1bf694a3aca754212f)
- debug-server: [71656e4d678e](https://github.com/centollOS/SwitchWaker/commit/71656e4d678e0c87fd4ff1f8e4ece7d4da4c1ec0)
- dev, main: [108051434f2f](https://github.com/centollOS/SwitchWaker/commit/108051434f2f67437947e78015b3dd409be6e1c6)
- feature/randomizer: [baa16a9e0407](https://github.com/centollOS/SwitchWaker/commit/baa16a9e0407551d614fdc23fa82a660f54a8768)
- study/randomizer: [9413dfc8c2b9](https://github.com/centollOS/SwitchWaker/commit/9413dfc8c2b96b667182cca8fb69b09c3e885e52)

</details>

- [Issues](https://github.com/centollOS/SwitchWaker/issues): 47/47 видимых заголовков; [PR](https://github.com/centollOS/SwitchWaker/pulls): 6/6; открыты тексты 13/13 выбранных обсуждений по технической релевантности. [Releases](https://github.com/centollOS/SwitchWaker/releases): 17 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #37](https://github.com/centollOS/SwitchWaker/issues/37): Profile-guided optimisation (PGO) for the Switch NRO.
- [issue #41](https://github.com/centollOS/SwitchWaker/issues/41): Update check before the shader warm-up, so a crash at start can still be fixed from inside the game.
- [issue #33](https://github.com/centollOS/SwitchWaker/issues/33): Extract the deko3d backend into a shared repo for other Aurora ports.
- [issue #18](https://github.com/centollOS/SwitchWaker/issues/18): hd textures.
- [issue #51](https://github.com/centollOS/SwitchWaker/issues/51): Preparing Shaders (first start only) Screen on Every Start.
- [issue #45](https://github.com/centollOS/SwitchWaker/issues/45): Game crashes after placing the third Goddess Pearl.
- [issue #39](https://github.com/centollOS/SwitchWaker/issues/39): Game crashed and didn't work anymore.
- [pull #11](https://github.com/centollOS/SwitchWaker/pull/11): clang 23 boot crash fix (-fno-lifetime-dse), desktop fullscreen.
- [pull #24](https://github.com/centollOS/SwitchWaker/pull/24): Host crashes in game/: a raft without a path, NULL ground planes, 0-bit vibration patterns.
- [pull #30](https://github.com/centollOS/SwitchWaker/pull/30): Graphics options: FXAA, anisotropic filtering, gamma, SSAO and FSR 1.
- [pull #54](https://github.com/centollOS/SwitchWaker/pull/54): File mods: Dolphin's extracted-disc layout, with a Mods list in the Sistema tab.
- [pull #36](https://github.com/centollOS/SwitchWaker/pull/36): docs: build the Switch NRO on a Mac with devkitPro installed (no container).
- [pull #35](https://github.com/centollOS/SwitchWaker/pull/35): Mod: play as Ganondorf (boss movement toggle).

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
