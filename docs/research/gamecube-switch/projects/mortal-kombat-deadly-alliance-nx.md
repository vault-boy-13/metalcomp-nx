# Mortal Kombat: Deadly Alliance · MKDA GC Switch

[IamEric06/mkda-gc-switch](https://github.com/IamEric06/mkda-gc-switch) · [закреплённое дерево a32649c348608a966764bec2b3831a8dd2cc6a33](https://github.com/IamEric06/mkda-gc-switch/tree/a32649c348608a966764bec2b3831a8dd2cc6a33) · [CSS-05](https://css101.ru/mortal-kombat-deadly-alliance-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (13 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Нативный PPC→C

PAL GMKP5D rev0 → DolRecomp → tools/translate.py второй проход: ищет горячие контекстные GPR/FPR/paired locals, замещает только разобранные calls/flows и пересчитывает sync, потом C/devkitA64. AArch64 soft TLS, −O2 generated, −O3 native.c, −ffp-contract=off, −fwrapv/−fno-strict-aliasing, нет зафиксированного PGO/LTO. Макросы fast.h/fast2.h, карта symbol→handler и retained CPUState; несколько helper функций cache/memfill/copy в C. [build.sh](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/build.sh#L12-L35) [tools/translate.py](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/tools/translate.py) [src/native.c](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/src/native.c) [src/rt.c](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/src/rt.c#L92-L123)

## GX, потоки и выпуски

GX FIFO гонит 32-byte bursts через bounded ring на GX thread; CPU/SI/ARAM/AI/DVD runtime и YUYV XFB объединяют видео и 3D. В дереве есть CPU raster fallback с worker pool/tiles и conditional GL path gxgl.h; результаты CPU пути не смешивать с заявленным OpenGL выпуском. Vsync/PAL 50, hooks audio; ни layout memory, ни GL draw/EFB детальные времена не опубликованы. [src/gx.c](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/src/gx.c#L54-L96) [src/gx.c](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/src/gx.c#L125-L153) [src/gxgl.h](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/src/gxgl.h) [src/rt.c](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/src/rt.c#L92-L119)

- [0f57dd38f269](https://github.com/IamEric06/mkda-gc-switch/commit/0f57dd38f269a506752f9ca8a08682da11ebebab) initial native selective fast paths. README признаёт две hand-tuned routines раннего частного билда, отсутствующие в репозитории: релизные фильмы/бои могут требовать больше CPU, точного A/B нет.
- [a32649c34860](https://github.com/IamEric06/mkda-gc-switch/commit/a32649c348608a966764bec2b3831a8dd2cc6a33) v0.5 добавляет двух игроков, ранняя CSS-05 однопользовательская не покрывает этот режим. Автор на original Switch сообщает плавность меню/боёв, но core clocks: CPU boost 1785 **по умолчанию** и opt-out no-boost.txt; нет доказательства stock performance, необходимости разгона или устойчивого 60. [README.md](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/README.md#L7-L16) [README.md](https://github.com/IamEric06/mkda-gc-switch/blob/a32649c348608a966764bec2b3831a8dd2cc6a33/README.md#L59-L69)

Metalcomp: повторно проверять PPC locals и FIFO pacing на своих TUs, не брать GL/software backend и адреса. Ограничения двух первых hot paths задокументировать как missing provenance, не «регресс WiiCompiled», это DolRecomp.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 2 tags, 5 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 5 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [a32649c34860](https://github.com/IamEric06/mkda-gc-switch/commit/a32649c348608a966764bec2b3831a8dd2cc6a33)

</details>

- [Issues](https://github.com/IamEric06/mkda-gc-switch/issues): 0/0 видимых заголовков; [PR](https://github.com/IamEric06/mkda-gc-switch/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/IamEric06/mkda-gc-switch/releases): 2 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 5 из 5 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [a32649c34860](https://github.com/IamEric06/mkda-gc-switch/commit/a32649c348608a966764bec2b3831a8dd2cc6a33): README.md, build.sh, src/rt.c.
- [0f57dd38f269](https://github.com/IamEric06/mkda-gc-switch/commit/0f57dd38f269a506752f9ca8a08682da11ebebab): README.md, build.sh, setup.sh, src/fast.h.

[Карта охвата и методика](../coverage.md).
