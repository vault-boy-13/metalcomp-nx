# SSX On Tour · SSXOnTourNX

[sBananz/SSXOnTourNX](https://github.com/sBananz/SSXOnTourNX) · [закреплённое дерево f2bdedfa2fec5c21b8783b2f6143f6770e01bc03](https://github.com/sBananz/SSXOnTourNX/tree/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (19 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура, runtime и графика

Своё GXOE69 → dtk function layout + таблицы idle/native/patch → ethannicholas/gcn-recomp static PPC→C → GCC devkitA64, отдельный CMake/Sh build для Switch. В точном checkout большая часть GPU и runtime в закреплённом gcn-recomp, а не в 19 файлах оболочки. Контракт Gekko CR/XER, floating conversion, stack/SDA, MMIO обязателен. GC DVD/modules/audio/VI выполняются через отдельный стандартный runtime, не исполняемый PPC JIT. Графический front end/FIFO transform/render из gcn-recomp @ 9e93f1bb7cc4a370af53c895e971fdcab55ed3fc + локальный port patch. Патч 02/70 прямо включает OpenGL ES 3.2, SDL2/EGL/Mesa, не deko3d. Разрешение и timed replay определяются CMake flags. [tools/setup.sh](https://github.com/sBananz/SSXOnTourNX/blob/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03/tools/setup.sh#L1-L16) [patches/gcn-recomp-ssxot.patch](https://github.com/sBananz/SSXOnTourNX/blob/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03/patches/gcn-recomp-ssxot.patch#L233-L275) Механизмы не следует отождествлять с NV2A. [CMakeLists.txt](https://github.com/sBananz/SSXOnTourNX/blob/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03/CMakeLists.txt#L7-L60) [README.md](https://github.com/sBananz/SSXOnTourNX/blob/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03/README.md#L40-L67) [PORTING_PLAN.md](https://github.com/sBananz/SSXOnTourNX/blob/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03/PORTING_PLAN.md#L1-L29) [upstream gcn-recomp runtime](https://github.com/ethannicholas/gcn-recomp/tree/8f55f2fc91d0d68ef7e25e3264a9fa2eeafe43a8/runtime)

## История: отдельные числа вместо суммарного обещания 30

| SHA / путь | Контроль и применимость |
|---|---|
| [b97bf22c17a6](https://github.com/sBananz/SSXOnTourNX/commit/b97bf22c17a6266057fa1365a600e18925605f31) / CMakeLists.txt, recomp/recomp.py upstream | Доказать, что стек и SDA лежат в RAM для каждой функции; исключение лишней адресной проверки 25,48→27,08 FPS на Switch race. Ранний простой inline fast RAM 12,6→13,1; restrict Ctx почти не помог (13,2). Не отменять MMIO/границы. |
| [10df4922d42d](https://github.com/sBananz/SSXOnTourNX/commit/10df4922d42d525667cde6246bc6f8a4f7f247cf) / gcn-recomp patch, module binder | Faster bind 27,08→27,22 FPS overall; секундный spike 18,7→25,0. Хороший пример улучшения worst episode без изменения среднего. |
| [cd5a335b14ac](https://github.com/sBananz/SSXOnTourNX/commit/cd5a335b14acff7222c614d55d2c6de5d4f8bb9a) / CMakeLists.txt DECODE_THREAD | GX decode worker разгружает late FIFO token, гонка 27,55→28,35 FPS (не перепутать с render thread). Token IRQ delay и vsync отдельно: ожидание фронтенда ~3 мс/frame; жёсткий retrace режим 22 вместо 28. Не переносить отсрочку IRQ без timing oracle. |
| [1fcbf2cbe95d](https://github.com/sBananz/SSXOnTourNX/commit/1fcbf2cbe95d8929aba43d718fceb4d876937b6a), [7e3822e795ea](https://github.com/sBananz/SSXOnTourNX/commit/7e3822e795ea05b9f96cc83ba3fcb626732920d6) / build_switch.sh, upstream | PGO race main work 28→24,4 мс; PGO graphics/audio отдельный Switch race 28,95→31,04 FPS. GCC 15 vs Clang 16: 16,67 vs 15,65 (Clang меньше spills, но медленнее), поэтому inspection asm не замена replay. [build_switch.sh](https://github.com/sBananz/SSXOnTourNX/blob/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03/build_switch.sh#L22-L47) |
| [7365a05e529f](https://github.com/sBananz/SSXOnTourNX/commit/7365a05e529f5537831db6303c34e18453886c21), [da711b1ac483](https://github.com/sBananz/SSXOnTourNX/commit/da711b1ac4832f9b1d955b685d0a14c3692d0d24) | Palette hash cache 22,1→29,3 в Trick Point Contest; отдельные native residual/block filters + CI decode intro 26,4→28,3 FPS. Разные сцены, не суммировать. |
| [0a7c6491c19a](https://github.com/sBananz/SSXOnTourNX/commit/0a7c6491c19a12c219272599f0f8f412720c4492) | GPU-limited race при scale 2 vs 1,5 (960×792): 31,0→32,9, доля секунд ниже 30 26→5%. Ничего не говорит о CPU-limited race. |
| [1cd06bb44f5b](https://github.com/sBananz/SSXOnTourNX/commit/1cd06bb44f5b82c26461c5c7e0e13b872070aea9) | FIFO_BP_RELEASE исправил freeze на середине гонки; публичного числа до/после в FPS нет. Важнее совпадение BP/FIFO signalling. |

Авторский unpaced replay (кадры 5600–7380) 29,3 FPS, нижний дециль секунд 23, 45% секунд ниже 30. Main CPU flat (много небольших функций), на тяжёлых секундах ≥195k back-edges/frame, не только хичи. Выключение всех визуальных категорий ~22% в тяжёлых секундах, meshes 12%, terrain 5% и исчезает снег, «Far Plane» — туман, не дальность. Catch-up дал 17–20 и slow motion. Вынесение декодера музыки на ядро снижало guest work ~15%, но worker медленнее, главный ждёт; поздний wake замораживал старт. Native ресемплер дал лишь 4,35→4,29 мс audio thread [570fdbb43fa1](https://github.com/sBananz/SSXOnTourNX/commit/570fdbb43fa19ebdd05a61413bcb706af231598c). Эти отрицательные результаты важнее необоснованного «распараллелить мир». [PORTING_PLAN.md](https://github.com/sBananz/SSXOnTourNX/blob/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03/PORTING_PLAN.md#L71-L104)

Условия: normal clock по автору, точные clocks GPU/EMC/консоль/percentiles полного маршрута неизвестны. Для Metalcomp использовать one replay function-count/time vs present и отличать CPU/GPU bottleneck при resolution sweep; не переносить игровые layout/таймеры.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 71 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 71 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [f2bdedfa2fec](https://github.com/sBananz/SSXOnTourNX/commit/f2bdedfa2fec5c21b8783b2f6143f6770e01bc03)

</details>

- [Issues](https://github.com/sBananz/SSXOnTourNX/issues): 1/1 видимых заголовков; [PR](https://github.com/sBananz/SSXOnTourNX/pulls): 0/0; открыты тексты 1/1 выбранных обсуждений по технической релевантности. [Releases](https://github.com/sBananz/SSXOnTourNX/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/sBananz/SSXOnTourNX/issues/1): Proposal: a .recomp.json so recomp.board shows your projects as you describe them.

</details>

- Для 5 из 10 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [1fcbf2cbe95d](https://github.com/sBananz/SSXOnTourNX/commit/1fcbf2cbe95d8929aba43d718fceb4d876937b6a): build_switch.sh, tools/switch_run.sh.
- [cd5a335b14ac](https://github.com/sBananz/SSXOnTourNX/commit/cd5a335b14acff7222c614d55d2c6de5d4f8bb9a): CMakeLists.txt.
- [1cd06bb44f5b](https://github.com/sBananz/SSXOnTourNX/commit/1cd06bb44f5b82c26461c5c7e0e13b872070aea9): CMakeLists.txt.
- [b97bf22c17a6](https://github.com/sBananz/SSXOnTourNX/commit/b97bf22c17a6266057fa1365a600e18925605f31): CMakeLists.txt.
- [0a7c6491c19a](https://github.com/sBananz/SSXOnTourNX/commit/0a7c6491c19a12c219272599f0f8f412720c4492): CMakeLists.txt.

[Карта охвата и методика](../coverage.md).
