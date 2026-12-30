# The Lord of the Rings: The Two Towers · Turres Duae NX

[NiceneNerd/Turres-Duae-NX](https://github.com/NiceneNerd/Turres-Duae-NX) · [закреплённое дерево c073f9612ca02db7757441f2f9a92251dbddff2c](https://github.com/NiceneNerd/Turres-Duae-NX/tree/c073f9612ca02db7757441f2f9a92251dbddff2c)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (84 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и bring-up

GLOE69 rev0 → dtk + same Gekko translator used by ROTK/Sonic Riders → 5635 functions in 20 units; 14 unhandled nonzero words documented as data, not runtime verification. configure.py Switch devkitA64 Cortex-A57 soft TLS −O2, optional fixed x28; PC SDL2/OpenGL. OS/DVD/GCI/AX/VI and GX devices modeled, but main logic and **Bink decoder themselves recompiled**. No added native third-party codec; the separate ROTK Sofdec work doesn't apply. ARAM DMA cannot wrap out-of-range to native region, addressed and unit-tested; dtk extab problem was export/metadata, not a graphics fault. [README.md](https://github.com/NiceneNerd/Turres-Duae-NX/blob/c073f9612ca02db7757441f2f9a92251dbddff2c/README.md#L19-L29) [configure.py](https://github.com/NiceneNerd/Turres-Duae-NX/blob/c073f9612ca02db7757441f2f9a92251dbddff2c/configure.py#L61-L105) [docs/PORTING_REFERENCE.md](https://github.com/NiceneNerd/Turres-Duae-NX/blob/c073f9612ca02db7757441f2f9a92251dbddff2c/docs/PORTING_REFERENCE.md#L45-L153) [docs/PROVENANCE.md](https://github.com/NiceneNerd/Turres-Duae-NX/blob/c073f9612ca02db7757441f2f9a92251dbddff2c/docs/PROVENANCE.md#L45-L57)

## GX и измерения

Shared runtime GX→TEV/DKSH/deko3d, frame/copy caches, DFF memory update/earlier frames allow Dolphin replay; early port doesn't claim pixel-exact parity yet. [339f928ff241](https://github.com/NiceneNerd/Turres-Duae-NX/commit/339f928ff241a4cb1fdfa9c78f1d40e40bce5e8d), [e4f4dda865af](https://github.com/NiceneNerd/Turres-Duae-NX/commit/e4f4dda865aff8f0f61a18060737231e0dc847b1) supply console-recorded shaders, generic fallback previously; no separate FPS uplift. [ae54e3c678ca](https://github.com/NiceneNerd/Turres-Duae-NX/commit/ae54e3c678ca54ef4021c96288a1759d77fd377c) wide geometry/HUD and Bink detector use own draw logs, 4:3 image comparison; [3aeadfd5e25f](https://github.com/NiceneNerd/Turres-Duae-NX/commit/3aeadfd5e25f8fa92a8804d395b365e707c70185) corrects cutscene letterbox. No verified DRS/thread/PGO-throughput A/B. [runtime/src/gx_dff.c](https://github.com/NiceneNerd/Turres-Duae-NX/blob/c073f9612ca02db7757441f2f9a92251dbddff2c/runtime/src/gx_dff.c#L1-L40) [docs/PORTING_REFERENCE.md](https://github.com/NiceneNerd/Turres-Duae-NX/blob/c073f9612ca02db7757441f2f9a92251dbddff2c/docs/PORTING_REFERENCE.md#L247-L338)

Front-end ~59,4/60, Bink ~29,97 with 1 fullscreen draw/frame, measured source separates picture motion (3–7% pixels changed) from mere drawing. Switch v0.1.0 reached movie, main menu and level select; these are not combat FPS, and host timeline is not proved a hardware trace for all timestamps. FPS/clock/internal output and full gameplay p95 unknown. For Metalcomp: compare Bink producer cadence, CPU-written pixel buffers, EFB handed to native display, and replay snapshots; don't transplant codec hooks into unopened files.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 15 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 15 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- master: [c073f9612ca0](https://github.com/NiceneNerd/Turres-Duae-NX/commit/c073f9612ca02db7757441f2f9a92251dbddff2c)

</details>

- [Issues](https://github.com/NiceneNerd/Turres-Duae-NX/issues): 0/0 видимых заголовков; [PR](https://github.com/NiceneNerd/Turres-Duae-NX/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/NiceneNerd/Turres-Duae-NX/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 7 из 7 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [339f928ff241](https://github.com/NiceneNerd/Turres-Duae-NX/commit/339f928ff241a4cb1fdfa9c78f1d40e40bce5e8d): config/GLOE69/shader_keys.txt, docs/PORTING_REFERENCE.md.
- [e4f4dda865af](https://github.com/NiceneNerd/Turres-Duae-NX/commit/e4f4dda865aff8f0f61a18060737231e0dc847b1): config/GLOE69/shader_keys.txt.

[Карта охвата и методика](../coverage.md).
