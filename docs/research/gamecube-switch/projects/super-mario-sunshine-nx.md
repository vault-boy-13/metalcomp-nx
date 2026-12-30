# Super Mario Sunshine · SMS-Switch

[chasem-dev/sms-switch](https://github.com/chasem-dev/sms-switch) · [закреплённое дерево 7cadf4c642f32ad4b38888767a21397c9e871955](https://github.com/chasem-dev/sms-switch/tree/7cadf4c642f32ad4b38888767a21397c9e871955) · [CSS-17](https://css101.ru/super-mario-sunshine-switch-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (50 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и backend

sms-pc-port + matching GC decomp → native AArch64: около 600 source units, CMake/devkitA64, CCache. Signed char GameCube → −fsigned-char; Release −O3 −fno-semantic-interposition, NX thread-create wrap. PC GX frontend записывает calls через GL-подобную границу: Mesa GL path vs **dkgl**, где необходимые GL-вызовы реализованы непосредственно deko3d. Не путать deko-capable release и CI сборку без libuam (OpenGL only). Eclipse — другой мод-артефакт с собственными config/GCI/DKSH. [CMakeLists.txt](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/CMakeLists.txt#L3-L48) [CMakeLists.txt](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/CMakeLists.txt#L109-L150) [README.md](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/README.md#L147-L184)

| SHA / путь | Измерение или ограничение |
|---|---|
| [1e013fa04b6d](https://github.com/chasem-dev/sms-switch/commit/1e013fa04b6d6fec43b3be57b25fcd010d5f89c2), [PR #3](https://github.com/chasem-dev/sms-switch/pull/3) / switch/src/dkgl, tools/uam, CMake | deko renderer, uam on miss и PC pack builder; автор примерно вдвое меньше GL-thread time, не вдвое быстрее вся игра. Mesa cold 2–5 с в области, персистентный driver cache отдельно. devkitPro default deko blend заставлял тени стать сплошными. [README.md](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/README.md#L156-L184) [tools/mesa/build-mesa.sh](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/tools/mesa/build-mesa.sh#L1-L12) |
| [f3b4213bfdcb](https://github.com/chasem-dev/sms-switch/commit/f3b4213bfdcb4d1196a3ae75f0e513e5bd71e135), [e60d5c84c22f](https://github.com/chasem-dev/sms-switch/commit/e60d5c84c22fc4fe76218ffc99b04d655d4ae2a0) / performance.cpp, PC-port GX code | Async present и GPU decoder worker, reuse EFB peek snapshot и stream ring без GL roundtrip, HD lookup once/frame. Автор несколько FPS в CPU-bound 2×+HD с ценой около кадра input latency; A/B env switches, не фиксированная экономия. Core0 game, core1 GL, rest 2/0 с разрешённым mask 0–2. |
| [23ac5d32e6fb](https://github.com/chasem-dev/sms-switch/commit/23ac5d32e6fb1b72dd4fbed1d6e7e200f62197b9), [f01481dd81e7](https://github.com/chasem-dev/sms-switch/commit/f01481dd81e79882ad5a572235d53a3f3cc9cd94) | Audio/movie decode рядом с игрой, sampling profiler; уменьшение GPU wait, изолированных чисел нет. [README.md](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/README.md#L151-L164) |
| [2fbcce4656c2](https://github.com/chasem-dev/sms-switch/commit/2fbcce4656c21489b5cae94261e6cb0acf3afbeb), [53dd5d825a6f](https://github.com/chasem-dev/sms-switch/commit/53dd5d825a6fff84fe6f96393f9452ff5341bde4) / deko patch, diagnostics | Command slack, GPU/потоки в freeze log. Неверный invalidate register, изменение записи VertexBuffer, ошибка 2359-0001, зависание при acquire; hardware vs emulator сравниваются отдельно. [tools/deko3d/build-deko3d.sh](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/tools/deko3d/build-deko3d.sh#L8-L17) |
| [2fd4813228a3](https://github.com/chasem-dev/sms-switch/commit/2fd4813228a308b12df770aaa1b6a3b9fba3d9ed) / switch/src/performance.cpp | Boost не назван OC автором, но **это** 768/1600 dock rates в руках: CPU 1020, Plaza 2× ≈27 при 307,2/1331,2 vs 60 с boost. CPU 1785 добавил лишь немного кадров и вентилятор. [README.md](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/README.md#L154-L160) |

CSS-17 и README: deko + graphics worker, 1×/2× dock stock или boost handheld, Delfino Plaza/Bianco Hills, HD 58–60, один примерно часовой прогон; независимый [Reddit-опыт](https://www.reddit.com/r/decomps/comments/1x5qh5b/super_mario_sunshine_and_eclipse_native_switch/) 30 не тот же revision/profile. Не 60 на обычном handheld 307,2. Wide draw optimisation не требует повторного скана vertices. [README.md](https://github.com/chasem-dev/sms-switch/blob/7cadf4c642f32ad4b38888767a21397c9e871955/README.md#L245-L255) Для Metalcomp: не нужен обязательный GL/Mesa, async с учётом input/audio latency.

## Проверенная публичная история

- Git: 8 advertised heads (8 с прочитанным commit record), 8 tags, 83 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 81 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- atan-table-wrap: [27e38c62d5de](https://github.com/chasem-dev/sms-switch/commit/27e38c62d5de59c3a13bc2c3193e06a6994e61a6)
- ci/no-prebuilt-nros: [497bd4923faa](https://github.com/chasem-dev/sms-switch/commit/497bd4923faab44076dde990cf2738f737ddc206)
- deko3d: [fdea4cd7c76b](https://github.com/chasem-dev/sms-switch/commit/fdea4cd7c76bac30a796543b6bd296c56c7eef18)
- eclipse: [c6376c107e2a](https://github.com/chasem-dev/sms-switch/commit/c6376c107e2a09c5f1d4ef05fc048580a29664f6)
- eclipse-deko3d: [8375d9ac0db3](https://github.com/chasem-dev/sms-switch/commit/8375d9ac0db35bc7ee4e09b8b153295a71589746)
- handheld-boost: [2fd4813228a3](https://github.com/chasem-dev/sms-switch/commit/2fd4813228a308b12df770aaa1b6a3b9fba3d9ed)
- main: [7cadf4c642f3](https://github.com/chasem-dev/sms-switch/commit/7cadf4c642f32ad4b38888767a21397c9e871955)
- perf-60fps: [582e62a3ec45](https://github.com/chasem-dev/sms-switch/commit/582e62a3ec45d71c456ae695359fa00a689b449f)

</details>

- [Issues](https://github.com/chasem-dev/sms-switch/issues): 0/0 видимых заголовков; [PR](https://github.com/chasem-dev/sms-switch/pulls): 7/7; открыты тексты 7/7 выбранных обсуждений по технической релевантности. [Releases](https://github.com/chasem-dev/sms-switch/releases): 8 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [pull #3](https://github.com/chasem-dev/sms-switch/pull/3): deko3d renderer (dkgl): GL on deko3d, with uam built in.
- [pull #5](https://github.com/chasem-dev/sms-switch/pull/5): Eclipse on deko3d, crash and freeze reports that work, HD packs without full mip chains.
- [pull #2](https://github.com/chasem-dev/sms-switch/pull/2): Toward 60 fps on the Switch: queue the swap, give the GL thread a core, play at 60.
- [pull #7](https://github.com/chasem-dev/sms-switch/pull/7): Stop publishing NROs: build from source.
- [pull #6](https://github.com/chasem-dev/sms-switch/pull/6): Mario's tentacle pull: the atan table read wrapped as on the GameCube.
- [pull #4](https://github.com/chasem-dev/sms-switch/pull/4): Handheld boost by default, R soft spray / ZR full spray / − map.
- [pull #1](https://github.com/chasem-dev/sms-switch/pull/1): Super Mario Eclipse: sms-eclipse.nro, built and released with sms.nro.

</details>

- Для 12 из 12 дополнительно подтверждены имена файлов из публичного commit view; 3 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [2fd4813228a3](https://github.com/chasem-dev/sms-switch/commit/2fd4813228a308b12df770aaa1b6a3b9fba3d9ed): README.md, switch/src/performance.cpp.
- [2fbcce4656c2](https://github.com/chasem-dev/sms-switch/commit/2fbcce4656c21489b5cae94261e6cb0acf3afbeb): CMakeLists.txt, switch/src/diagnostics.cpp, switch/src/dkgl/dkgl.h, switch/src/dkgl/dkgl_api.cpp.
- [f01481dd81e7](https://github.com/chasem-dev/sms-switch/commit/f01481dd81e79882ad5a572235d53a3f3cc9cd94): CMakeLists.txt, switch/src/performance.cpp, switch/src/profiler.cpp, switch/src/switch_main.cpp.
- [1e013fa04b6d](https://github.com/chasem-dev/sms-switch/commit/1e013fa04b6d6fec43b3be57b25fcd010d5f89c2): .github/workflows/build.yml, CMakeLists.txt, README.md, build.sh.

[Карта охвата и методика](../coverage.md).
