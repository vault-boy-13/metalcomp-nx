# Twilight Princess · Alek’s Ultimate NX Edition

[Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition) · [закреплённое дерево f222c36da8e14ddf65c294b6419ec4014ff4051a](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/tree/f222c36da8e14ddf65c294b6419ec4014ff4051a) · [CSS-20](https://css101.ru/twilight-princess-aleks-ultimate-switch/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и backend

zeldaret/tp decomp + Dusklight layered reimplementation, не генератор PPC. devkitA64/AArch64 CMake и relocatable native mod ABI, condition flags −fno-ipa-ra и −fno-inline-functions-called-once защищают mod/hook boundary. Mod memory/arena/CPU ARM64 checks не равны измеренному PGO. Aurora GX→deko3d (SwitchWaker lineage), Vulkan диагностическая/историческая совместимость, не тот же backend. Quality shadows/bloom/DoF, dynamic mist and EFB/render targets, on-device pipeline cache. Прямой механизм bounds/LOD далеко не универсален, patch loads and draw distance в latest opt-in. [README.md](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/blob/f222c36da8e14ddf65c294b6419ec4014ff4051a/README.md#L37-L59) [README.md](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/blob/f222c36da8e14ddf65c294b6419ec4014ff4051a/README.md#L174-L222) [CMakeLists.txt](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/blob/f222c36da8e14ddf65c294b6419ec4014ff4051a/CMakeLists.txt#L20-L35) [platforms/switch/cmake/DevkitA64Libnx.cmake](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/blob/f222c36da8e14ddf65c294b6419ec4014ff4051a/platforms/switch/cmake/DevkitA64Libnx.cmake)

| SHA / версия | Наблюдение с условиями |
|---|---|
| [v1.1.0](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/releases/tag/v1.1.0) / deko mod effects | Для Twilit Essentials 3 handheld Balanced, заявлены Castle Town ~31→40, Kakariko ~32→40, Zora ~29→36. GPU эффекты Realistic Water до 7 FPS; тяжёлые тени и volumetric fog отдельно. Не обычная игра без модов. |
| [db6e8955cbb0](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/commit/db6e8955cbb0c8ba4076f289ce5a290744418018), [9b9c1256d5e3](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/commit/9b9c1256d5e30939dca52c3278fc62221315ac45), [v1.2.0](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/releases/tag/v1.2.0) | Async end: graphics thread завершает предыдущий frame, game starts next, pinned performance tour. OLED handheld 720p/docked 1080p, Quality + Fancy interpolation, cap60; расход и жёлтые зоны по сценам, не 60 simulation. Мягкая mist path и selective settings; не приписывать весь эффект одной стадии. |
| [eeea484051bb](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/commit/eeea484051bbec359368ede40d55974f39d5f1b4), [v1.2.1](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/releases/tag/v1.2.1) | 2017 original Switch, stock CPU, Fancy interpolation, no mods, 720p handheld Balanced GPU384/Performance 460,8. Heavy fields: Hyrule Field Balanced 58,7 avg, не 60 steady; GPU 12–13 vs 8–9 мс в двух профилях. С Twilit Essentials game thread ограничивает; нельзя сравнить с CPU OC или stock 307,2. |
| [f222c36da8e1](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/commit/f222c36da8e14ddf65c294b6419ec4014ff4051a), [v1.3.0](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/releases/tag/v1.3.0) | Опциональный Increased Draw Distance явно ухудшает perf, новый gain автор не замерял на консоли; не экстраполировать раннюю программу тестов на новый HEAD. [issue #18](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/18) refraction bleed/ghosting и [issue #20](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/20) predictive interpolation lock 15 FPS показывают цену эффектов и иной simulate/present contract. |

CSS-20 фиксировал раньше 30 median stock в Quality и 720p/900p выход; эти цифры не противоречат 1.2.x на другом renderer build, interpolation и quality profiles. Строгое измерение должно писать build, mods, GPU clocks, output vs internal, present/unique/sim и p95. Metalcomp — без переносимой гарантии 60, полезны heavy tour, opt-in quality deltas и mod/renderer thread ownership.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 18 tags, 33 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 33 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [f222c36da8e1](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/commit/f222c36da8e14ddf65c294b6419ec4014ff4051a)

</details>

- [Issues](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues): 24/24 видимых заголовков; [PR](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/pulls): 1/1; открыты тексты 8/8 выбранных обсуждений по технической релевантности. [Releases](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/releases): 18 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #18](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/18): (Visual Bug) Water Refraction shader causes silhouette bleeding at 30 FPS and severe camera-pan ghosting at 60 FPS.
- [issue #11](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/11): Could you please add texture mod support for TP Definitive Edition+ 2.1? It's the texture pack how make the game like th.
- [issue #20](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/20): (Performance) v1.2.0-beta.1: predictive interpolation can lock the game at 15 FPS.
- [issue #21](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/21): Crashing with texture replacements.
- [issue #2](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/2): shaders full download?.
- [issue #22](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/22): Crash while loading area.
- [issue #14](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/issues/14): Crash when entering bladur's shop in cocorico.
- [pull #19](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/pull/19): 720p60: steady 60 FPS in handheld, faster docked.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [db6e8955cbb0](https://github.com/Alexgg1014/The-Legend-of-Zelda-Twilight-Princess-Alek-s-Ultimate-NX-Edition/commit/db6e8955cbb0c8ba4076f289ce5a290744418018): docs/investigaciones/720p60-async-end-frame.md, include/aurora/tuning.h, lib/aurora.cpp, lib/rmlui.cpp, lib/rmlui.hpp, platforms/switch/tools/perf_core_test.cpp, platforms/switch/tools/perf_tour_test.cpp (выборка).

[Карта охвата и методика](../coverage.md).
