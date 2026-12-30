# Animal Crossing · ACGC / gcNX

[digdat0/ACGC-Switch-Port](https://github.com/digdat0/ACGC-Switch-Port) · [закреплённое дерево 7014b88988ee94c12ebcfb09a42135f58174d525](https://github.com/digdat0/ACGC-Switch-Port/tree/7014b88988ee94c12ebcfb09a42135f58174d525) · [CSS-18](https://css101.ru/animal-crossing-gamecube-switch-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и ARM64

ACreTeam/ac-decomp → Nookery/ACGC PC и Android lineage → decompiled C/C++ → switch CMake, GCC/Clang wrapper, ARMv8 device. Указатели/OSMesg/VI retrace отделены от 32-bit PPC layouts. Это не статический lifter, отдельного гостевого GPR dispatch нет. CMake −O2 −fno-strict-aliasing, не цель PGO/NEON. Graphics source portability, OpenGL ES/Mesa, game audio/file path SDL/libnx shims; по эффективности нельзя отождествлять с deko3d. Mesa disk shader cache (RO/warm state), no DLL/API conflation. [README.md](https://github.com/digdat0/ACGC-Switch-Port/blob/7014b88988ee94c12ebcfb09a42135f58174d525/README.md#L7-L23) [switch/CMakeLists.txt](https://github.com/digdat0/ACGC-Switch-Port/blob/7014b88988ee94c12ebcfb09a42135f58174d525/switch/CMakeLists.txt#L23-L78) [switch/switch_glue.c](https://github.com/digdat0/ACGC-Switch-Port/blob/7014b88988ee94c12ebcfb09a42135f58174d525/switch/switch_glue.c) [switch/mesa/build_mesa.sh](https://github.com/digdat0/ACGC-Switch-Port/blob/7014b88988ee94c12ebcfb09a42135f58174d525/switch/mesa/build_mesa.sh)

## Улучшения, отрицательные случаи, FPS

- [a8819288165b](https://github.com/digdat0/ACGC-Switch-Port/commit/a8819288165bf5d788eff5dcfb24b06dfaf7a2a4), [7b5d69323a60](https://github.com/digdat0/ACGC-Switch-Port/commit/7b5d69323a60892aa081ffcd9e6e5b095b162a34): OSMesg receive widths, retrace count/signatures, поездки/диалоги на 64-битном ABI; позже v1.0.2 save before the train ([issue #5](https://github.com/digdat0/ACGC-Switch-Port/issues/5)). Вылет от u32 указателя — correctness, ни одна замена не даёт подтверждённого FPS.
- [v1.0.0-beta](https://github.com/digdat0/ACGC-Switch-Port/releases/tag/v1.0.0-beta) и [README.md](https://github.com/digdat0/ACGC-Switch-Port/blob/7014b88988ee94c12ebcfb09a42135f58174d525/README.md#L109-L131): DRS от 432p–540p busy (текст 432–480 soft), до 720p; 60 в handheld с requested retail 460 МГц, CPU/RAM не readback; есть 30 cap. Авторская оценка ≈минута cold, later few seconds, не сумма frame times. CSS-18 beta, нельзя автоматически применять к Deluxe/HD или 1.0.2.
- Cached touchpoints и switch build configuration не доказывают отдельный vertex batching or LTO. Android оригинальная ссылка 404, использовали зафиксированный PC source и доступный Switch fork, без ложного полного просмотра Android ветки. Более ранняя версия 1.0.1 про кнопки/мелодию города не новый perf check [4f85b8673696](https://github.com/digdat0/ACGC-Switch-Port/commit/4f85b86736969495a1ee40da3f0ad70732bf6297).

Для Metalcomp переносимы ABI tests и separate DRS state/present instrumentation, не Меса и не режим графики GC Animal Crossing как контроль для шутера.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 3 tags, 228 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 228 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [7014b88988ee](https://github.com/digdat0/ACGC-Switch-Port/commit/7014b88988ee94c12ebcfb09a42135f58174d525)

</details>

- [Issues](https://github.com/digdat0/ACGC-Switch-Port/issues): 5/5 видимых заголовков; [PR](https://github.com/digdat0/ACGC-Switch-Port/pulls): 0/0; открыты тексты 5/5 выбранных обсуждений по технической релевантности. [Releases](https://github.com/digdat0/ACGC-Switch-Port/releases): 3 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #4](https://github.com/digdat0/ACGC-Switch-Port/issues/4): Fast Text boxes.
- [issue #5](https://github.com/digdat0/ACGC-Switch-Port/issues/5): Lost Save Data From Taking Train.
- [issue #3](https://github.com/digdat0/ACGC-Switch-Port/issues/3): Town tune not working after rebooting.
- [issue #2](https://github.com/digdat0/ACGC-Switch-Port/issues/2): A/B/X/Y wrongly mapped.
- [issue #1](https://github.com/digdat0/ACGC-Switch-Port/issues/1): AC Deluxe.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
