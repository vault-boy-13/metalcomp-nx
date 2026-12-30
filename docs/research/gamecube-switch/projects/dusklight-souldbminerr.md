# Twilight Princess · Dusklight-NX (souldbminerr)

[souldbminerr/dusklight-nx](https://github.com/souldbminerr/dusklight-nx) · [закреплённое дерево 83813840443154811bd50c383cbe6da247071282](https://github.com/souldbminerr/dusklight-nx/tree/83813840443154811bd50c383cbe6da247071282) · [CSS-22](https://css101.ru/twilight-princess-switch-dusklight/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (61 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура, текущий pin и публичные версии

GC decomp zeldaret/tp + Dusklight C++ reimplementation → devkitA64/libnx + Aurora. Проверенное дерево 8381384 содержит CMake FindNXVK, switch_vulkan_nxvk.cpp, switch_nvk_dispatch.cpp; исходный backend **NXVK/NVK Vulkan**. Много рекламируемых веток — upstream mod/decomp, не независимые Switch port builds. Старые GPU/CARD/Audio/Aurora SHIM; нет guest PPC emitter, отдельные PGO/NEON gains не доказаны. Перечитан исходный [пост автора #1 от 18 сентября](https://gbatemp.net/threads/dusklight-switch-port-720p-30fps-at-stock-clocks-2x-performance-compared-to-old-port.684545/): репозиторий и тред согласуются — **Vulkan через NXVK**, кастомный SDL3. В самом посте показана конфигурация с mild OC: RAM 1600, GPU 460, названо 30–40 FPS, CPU readback отсутствует. Заголовок «720p 30 stock, 2×» не приложил сопоставимую пару и не свидетельствует о deko3d. [README.md](https://github.com/souldbminerr/dusklight-nx/blob/83813840443154811bd50c383cbe6da247071282/README.md#L20-L29) [docs/building-switch.md](https://github.com/souldbminerr/dusklight-nx/blob/83813840443154811bd50c383cbe6da247071282/docs/building-switch.md#L45-L60) [platforms/switch/cmake/FindNXVK.cmake](https://github.com/souldbminerr/dusklight-nx/blob/83813840443154811bd50c383cbe6da247071282/platforms/switch/cmake/FindNXVK.cmake) [platforms/switch/source/switch_vulkan_nxvk.cpp](https://github.com/souldbminerr/dusklight-nx/blob/83813840443154811bd50c383cbe6da247071282/platforms/switch/source/switch_vulkan_nxvk.cpp)

## История и измерения

- [v2.0.0](https://github.com/souldbminerr/dusklight-nx/releases/tag/v2.0.0) @ [66cfe2dce997](https://github.com/souldbminerr/dusklight-nx/commit/66cfe2dce997fd37a75c8374ce7200081be9c8f2) предупреждает об I/O cost сжатого образа, рекомендует uncompressed; не отдельный замер в мс. [v2.0.0-nx2](https://github.com/souldbminerr/dusklight-nx/releases/tag/v2.0.0-nx2) @ [63f8d2ba4543](https://github.com/souldbminerr/dusklight-nx/commit/63f8d2ba45431091a4dfb6bbd48dd32ff0a9339d) абстрактный улучшенный perf, не воспроизводимый A/B.
- [088fdd6c9ec3](https://github.com/souldbminerr/dusklight-nx/commit/088fdd6c9ec379b940c8f2ee1202306f7709a5f5) options/settings/tuner/CMake, улучшения без табличного результата. Revert [d8de438b4437](https://github.com/souldbminerr/dusklight-nx/commit/d8de438b44375e01e27efda65676bac5c84c4e36) J3DMaterial/texture change и [113f632a021d](https://github.com/souldbminerr/dusklight-nx/commit/113f632a021d2695570759a436a9e17cb395f7ac) J3DMaterial::needsInterpCallBack; это rollback correctness в общей истории, не доказательство конкретного uplift. [issue #7](https://github.com/souldbminerr/dusklight-nx/issues/7) cache path не deko cache evidence.
- CSS-22 относится к ранней NVIDIA/NVK ветке и 30 FPS 720/1080. Нет одинаковых THRESHOLD/config/stock readback для сравнения «2×»; в source/author различаются версии. Для Metalcomp давать отдельные таблицы backend experiments и cache/I/O результаты, не заимствовать вывод «deko в HEAD найден» и не переносить игровые материалы.

## Проверенная публичная история

- Git: 22 advertised heads (22 с прочитанным commit record), 32 tags, 3553 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 3027 достижимых записей в выборке; горизонт может быть урезан shallow. Границ по всем refs: 4.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- 26-04-14-bad-apple: [3ca2e4d77a37](https://github.com/souldbminerr/dusklight-nx/commit/3ca2e4d77a37a9fbe190a6195bdccc5404e9ffc7)
- ci: [625f752fb9f1](https://github.com/souldbminerr/dusklight-nx/commit/625f752fb9f10a92fe9eb079e7d5d6086078adda)
- crash-reporting-option-portability: [92d11863f60d](https://github.com/souldbminerr/dusklight-nx/commit/92d11863f60db93e333cd18e858f419825c848f9)
- depth-bias-poc-hack: [ad9bb06a294c](https://github.com/souldbminerr/dusklight-nx/commit/ad9bb06a294c3662a65827ff5c09811c6f8463dd)
- disable-map-scale: [b247eaa5d347](https://github.com/souldbminerr/dusklight-nx/commit/b247eaa5d3471e5bfe9b406a74f3ebcb8c6e389b)
- feature/easy-quick-spin: [18807f7910b7](https://github.com/souldbminerr/dusklight-nx/commit/18807f7910b76fdd0d2fa3b62490e69702578340)
- feature/hyper-enemies: [27274e734123](https://github.com/souldbminerr/dusklight-nx/commit/27274e73412384b3799cc7c587cdb2cca6c46fd1)
- feature/third-item: [0cdcd71b6a36](https://github.com/souldbminerr/dusklight-nx/commit/0cdcd71b6a360e646a27d1ce867c98f79f66c9ba)
- first-person-cam: [c6d65de5af2e](https://github.com/souldbminerr/dusklight-nx/commit/c6d65de5af2e4a1c5cf7c9e2ea36def89475326f)
- magic-armor-cheat-refactor: [b6f1fbf074cd](https://github.com/souldbminerr/dusklight-nx/commit/b6f1fbf074cd7fc50d1855f8056f4bd5410010dd)
- main: [838138404431](https://github.com/souldbminerr/dusklight-nx/commit/83813840443154811bd50c383cbe6da247071282)
- mods: [a5de0c276a3d](https://github.com/souldbminerr/dusklight-nx/commit/a5de0c276a3d5cd4406c3d0531ac7980b9cc92f0)
- ook-crash-fix-maybe: [99ea28e9f78a](https://github.com/souldbminerr/dusklight-nx/commit/99ea28e9f78a231700afbdcf84cb256ce7526597)
- phong: [d204de47bf06](https://github.com/souldbminerr/dusklight-nx/commit/d204de47bf068995f761ff92b9c6d1d3a22033ff)
- rando-archi: [589c6675fe41](https://github.com/souldbminerr/dusklight-nx/commit/589c6675fe419901782b43527bfcb11fb5808352)
- rando/new-item: [957ab06fc2a6](https://github.com/souldbminerr/dusklight-nx/commit/957ab06fc2a6f5b8ec38ba1ec00d72860f774c84)
- randomizer-old: [07a4d1ec6c7d](https://github.com/souldbminerr/dusklight-nx/commit/07a4d1ec6c7d80794f6ea865774ff9f45bd7da0e)
- rpx-loading: [529a61001a62](https://github.com/souldbminerr/dusklight-nx/commit/529a61001a62c112cb4254a7c13a4209266bcb23)
- temp: [e1b75801ad44](https://github.com/souldbminerr/dusklight-nx/commit/e1b75801ad44c1067b8194a790249d81ecd1f4ba)
- tphd: [d6e4d0b58def](https://github.com/souldbminerr/dusklight-nx/commit/d6e4d0b58deff9c20519060493e285c13a5f1887)
- tracy-ci: [bc651d259262](https://github.com/souldbminerr/dusklight-nx/commit/bc651d2592625d5e36a7aa755b4d7450f18b5505)
- vmem: [1520205403aa](https://github.com/souldbminerr/dusklight-nx/commit/1520205403aafb38514052db630a0df050cb1a55)

</details>

- [Issues](https://github.com/souldbminerr/dusklight-nx/issues): 9/9 видимых заголовков; [PR](https://github.com/souldbminerr/dusklight-nx/pulls): 1/1; открыты тексты 8/8 выбранных обсуждений по технической релевантности. [Releases](https://github.com/souldbminerr/dusklight-nx/releases): 2 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #7](https://github.com/souldbminerr/dusklight-nx/issues/7): Mesa shader cache folder location.
- [issue #4](https://github.com/souldbminerr/dusklight-nx/issues/4): Update to version 2.0.1..
- [issue #6](https://github.com/souldbminerr/dusklight-nx/issues/6): Rumble not working.
- [issue #5](https://github.com/souldbminerr/dusklight-nx/issues/5): Can't select disc image.
- [issue #3](https://github.com/souldbminerr/dusklight-nx/issues/3): Low Fps in zone open areas.
- [issue #2](https://github.com/souldbminerr/dusklight-nx/issues/2): Select disk image not work.
- [issue #10](https://github.com/souldbminerr/dusklight-nx/issues/10): Gyro aim settings rework.
- [pull #1](https://github.com/souldbminerr/dusklight-nx/pull/1): upstream.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [d8de438b4437](https://github.com/souldbminerr/dusklight-nx/commit/d8de438b44375e01e27efda65676bac5c84c4e36): libs/JSystem/include/JSystem/J3DGraphBase/J3DTexture.h, libs/JSystem/src/J3DGraphBase/J3DMatBlock.cpp, libs/JSystem/src/J3DGraphBase/J3DMaterial.cpp, libs/JSystem/src/J3DGraphBase/J3DPacket.cpp, libs/JSystem/src/J3DGraphBase/J3DTevs.cpp, libs/JSystem/src/J3DGraphBase/J3DTexture.cpp, src/d/actor/d_a_midna.cpp.
- [088fdd6c9ec3](https://github.com/souldbminerr/dusklight-nx/commit/088fdd6c9ec379b940c8f2ee1202306f7709a5f5): cmake/SwitchOptions.cmake, platforms/switch/CMakeLists.txt, src/dusk/data.cpp, src/dusk/logging.cpp, src/dusk/settings.cpp, src/dusk/settings.h, src/dusk/ui/graphics_tuner.cpp (выборка).
- [113f632a021d](https://github.com/souldbminerr/dusklight-nx/commit/113f632a021d2695570759a436a9e17cb395f7ac): libs/JSystem/src/J3DGraphBase/J3DMaterial.cpp.

[Карта охвата и методика](../coverage.md).
