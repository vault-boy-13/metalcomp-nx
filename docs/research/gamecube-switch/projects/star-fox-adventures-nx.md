# Star Fox Adventures · SFA-NX / Foxhollow

[digdat0/sfa-nx](https://github.com/digdat0/sfa-nx) · [закреплённое дерево a881b16aa05f719b15ee18d880b873b8ab4fb343](https://github.com/digdat0/sfa-nx/tree/a881b16aa05f719b15ee18d880b873b8ab4fb343) · [CSS-11](https://css101.ru/star-fox-adventures-switch-gamecube-decomp-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура/бэкенд

GSAE01 USA 1.0, SFA-Decomp → Foxhollow source build из явного port/compiling.txt → native ARM64. CMake C/C++/ASM, optional game Clang по умолчанию, gcc platform; Clang Cortex-A57 launcher, −fwrapv/−fno-strict-aliasing; no guest PPC context of lifter. Своя логика игры, SDK/controls/DVD/CARD/Aurora/MusyX и SDL platform заменены/адаптированы. GX через Melee/KartPadNX/SwitchWaker adaptation, Tint/glsl/uam/DKSH на deko3d, identity-aware shader cache. [switch/CMakeLists.txt](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/CMakeLists.txt#L29-L73) [switch/cmake/clang-game.sh](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/cmake/clang-game.sh) [switch/README.md](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/README.md#L1-L12) [switch/deko/THIRD_PARTY.md](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/deko/THIRD_PARTY.md)

| SHA / связь | Наблюдение и граница |
|---|---|
| [220e6ffd842e](https://github.com/digdat0/sfa-nx/commit/220e6ffd842ef4003002b9930c5bb5834c927428), [249a4a183c8b](https://github.com/digdat0/sfa-nx/commit/249a4a183c8b17867492c918e62feae4b7fec6cb) / switch/README, pipeline_cache.cpp upstream | Внешний sfa-shaderdb.bin: DKSH с compiler ID и отдельно recipes. recipes распаковываются в RAM, не merge в player DB: историческая цена merge ~32 с first и ~6 с subsequent. Не gameplay gain. |
| [96fcee28cc57](https://github.com/digdat0/sfa-nx/commit/96fcee28cc578681c40ad22b00ee1929df526d1b), [a881b16aa05f](https://github.com/digdat0/sfa-nx/commit/a881b16aa05f719b15ee18d880b873b8ab4fb343) / switch/seed workflow | Faster recipe load в 1.0.9, после — 1328 compiled shaders и 10319 recipes snapshot. Два знаменателя; сухие секунды для каждого нового релиза не заявлены. |
| [switch/CMakeLists.txt](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/CMakeLists.txt#L50-L75) | Build 1347 −fno-data-sections/−fno-toplevel-reorder дал spiky models на реальной консоли; откат. Проверять pointer/data assumptions, CPU-only flags не безопасны по одному compile PASS. |
| [switch/deko/memory.cpp](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/deko/memory.cpp#L66-L97), [switch/cmake/Deko3D.cmake](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/cmake/Deko3D.cmake#L39-L70) | Fence slots, staging/command alloc and deferred release, optional asynchronous flush, wait-after-every-draw диагностика медленная. Tool switch/tools/ryujinx-save-tour.py повышает coverage рецептов, emulator capture не измеряет NV Tegra frametime. [switch/README.md](https://github.com/digdat0/sfa-nx/blob/a881b16aa05f719b15ee18d880b873b8ab4fb343/switch/README.md#L64-L88) |

CSS-11 и [авторский тред](https://gbatemp.net/threads/starfox-adventures-gamecube-port-of-foxhollow.686822/) сообщают «почти 60» handheld авторского stock, док с повышенным разрешением тяжелее. Длительности, p95, readbacks нет; ранние и 1.0.9 результаты не объединять. Смысл для Metalcomp: reusable backend contract и лицензии файлов, прогрев по своему save-route и отдельно память/копии/draw setup.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 10 tags, 78 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 78 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [a881b16aa05f](https://github.com/digdat0/sfa-nx/commit/a881b16aa05f719b15ee18d880b873b8ab4fb343)

</details>

- [Issues](https://github.com/digdat0/sfa-nx/issues): 6/6 видимых заголовков; [PR](https://github.com/digdat0/sfa-nx/pulls): 0/0; открыты тексты 6/6 выбранных обсуждений по технической релевантности. [Releases](https://github.com/digdat0/sfa-nx/releases): 10 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #5](https://github.com/digdat0/sfa-nx/issues/5): Krazoa Palace lighting is broken.
- [issue #6](https://github.com/digdat0/sfa-nx/issues/6): Switch 2 port pleeeasseee.
- [issue #3](https://github.com/digdat0/sfa-nx/issues/3): SnowHorn Wastes gates arent working, Fox gets stuck inside the hallway.
- [issue #2](https://github.com/digdat0/sfa-nx/issues/2): Zooming map brings map outside bounds of the resized map window with 16:9 + widescreen correction.
- [issue #1](https://github.com/digdat0/sfa-nx/issues/1): Climbing a wall drops Fox into the ground before climbing.
- [issue #4](https://github.com/digdat0/sfa-nx/issues/4): Portable mode, rumble not sent to pro controller.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [220e6ffd842e](https://github.com/digdat0/sfa-nx/commit/220e6ffd842ef4003002b9930c5bb5834c927428): README.md, extern/aurora/lib/gfx/pipeline_cache.cpp, port/src/vi_shim.c, switch/CMakeLists.txt, switch/README.md.
- [249a4a183c8b](https://github.com/digdat0/sfa-nx/commit/249a4a183c8b17867492c918e62feae4b7fec6cb): switch/CMakeLists.txt.

[Карта охвата и методика](../coverage.md).
