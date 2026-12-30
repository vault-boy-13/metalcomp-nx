# The Lord of the Rings: The Return of the King · Reditus Regis NX

[NiceneNerd/Reditus-Regis-NX](https://github.com/NiceneNerd/Reditus-Regis-NX) · [закреплённое дерево c2fd71abb8be9ed80600004890d18dc1a059fe35](https://github.com/NiceneNerd/Reditus-Regis-NX/tree/c2fd71abb8be9ed80600004890d18dc1a059fe35)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (92 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и сборка

GKLE69 DOL SHA-1 + dtk symbol census → Sonic Riders derivative PPC→C → AArch64 devkitA64, configure.py/Ninja, source + runtime on PC SDL2/OpenGL, Switch deko3d/libnx. Не пошли C source build: большая часть byte-matching decomp оставалась PPC asm, непригодной на ARM64. Guest MEM1/locked window, separate ARAM and KSEG folding distinct from KUSER. MMIO, IRQ/OS threads, GX FIFO, VI/DVD/AX/CARD/SI пласты runtime. Fixed x28 route inherited, no PGO gain published. [README.md](https://github.com/NiceneNerd/Reditus-Regis-NX/blob/c2fd71abb8be9ed80600004890d18dc1a059fe35/README.md#L19-L48) [configure.py](https://github.com/NiceneNerd/Reditus-Regis-NX/blob/c2fd71abb8be9ed80600004890d18dc1a059fe35/configure.py#L65-L113) [docs/PORTING_REFERENCE.md](https://github.com/NiceneNerd/Reditus-Regis-NX/blob/c2fd71abb8be9ed80600004890d18dc1a059fe35/docs/PORTING_REFERENCE.md#L20-L36) [docs/PROVENANCE.md](https://github.com/NiceneNerd/Reditus-Regis-NX/blob/c2fd71abb8be9ed80600004890d18dc1a059fe35/docs/PROVENANCE.md#L27-L42)

## GX и исправления

Generic TEV + target specialization on inherited GPU path; FIFO 32-byte bursts, CP write pointer/status, halt at breakpoint, IRQ asserted recheck; EFB BP copy color repairs and diagnostic DFF capture. [cc94759963ef](https://github.com/NiceneNerd/Reditus-Regis-NX/commit/cc94759963ef159cc0cab68582f17facc330cb27) TEV PREV and 8-bit masking/non-sampling stage texture corrections in runtime/shaders/gx.frag. [d1438267af8f](https://github.com/NiceneNerd/Reditus-Regis-NX/commit/d1438267af8f4f801f71aad3daa2a16ad9b00d6b) BP copy-clear register decode and DFF for replay against Dolphin; resource dependencies taken from preceding frames. [e2db197c98e7](https://github.com/NiceneNerd/Reditus-Regis-NX/commit/e2db197c98e7e49f4867603a7635fede2dd12aef) green video attributed to movie composite, ruled out alternative cause; [ac2c195f8b84](https://github.com/NiceneNerd/Reditus-Regis-NX/commit/ac2c195f8b845133952122b3ca064ee23d8fed8a) luma-only, TEV repair not proof all frames match. Native float32 Sofdec helpers (not Bink) optional by codegen. [docs/PORTING_REFERENCE.md](https://github.com/NiceneNerd/Reditus-Regis-NX/blob/c2fd71abb8be9ed80600004890d18dc1a059fe35/docs/PORTING_REFERENCE.md) [runtime/src/gx_dff.c](https://github.com/NiceneNerd/Reditus-Regis-NX/blob/c2fd71abb8be9ed80600004890d18dc1a059fe35/runtime/src/gx_dff.c) [configure.py](https://github.com/NiceneNerd/Reditus-Regis-NX/blob/c2fd71abb8be9ed80600004890d18dc1a059fe35/configure.py#L65-L70)

v0.1.0 [v0.1.0](https://github.com/NiceneNerd/Reditus-Regis-NX/releases/tag/v0.1.0) host/console compilation path represented; no equivalent reports of normal combat FPS, clocks, resolution or completion, and no isolated CPU/GPU/memory gains for fixes. Use this project's source provenance and GX FIFO/EFB difference workflow for Metalcomp, do not treat visually animating FMV as color-correct or timing-correct.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 25 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 25 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- master: [c2fd71abb8be](https://github.com/NiceneNerd/Reditus-Regis-NX/commit/c2fd71abb8be9ed80600004890d18dc1a059fe35)

</details>

- [Issues](https://github.com/NiceneNerd/Reditus-Regis-NX/issues): 0/0 видимых заголовков; [PR](https://github.com/NiceneNerd/Reditus-Regis-NX/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/NiceneNerd/Reditus-Regis-NX/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 8 из 8 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [d1438267af8f](https://github.com/NiceneNerd/Reditus-Regis-NX/commit/d1438267af8f4f801f71aad3daa2a16ad9b00d6b): configure.py, docs/PORTING_REFERENCE.md, runtime/src/gx_dff.c, runtime/src/gx_fifo.c, runtime/src/gx_render.c, runtime/src/main.c, runtime/src/rotk_stubs.c.

[Карта охвата и методика](../coverage.md).
