# Sonic Heroes · Sonic Heroes Rebuilt

[teclilla18/sonic-heroes-recomp](https://github.com/teclilla18/sonic-heroes-recomp) · [закреплённое дерево 7e9885fd112222a0dbe1a1af94780f6aa82503b2](https://github.com/teclilla18/sonic-heroes-recomp/tree/7e9885fd112222a0dbe1a1af94780f6aa82503b2)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (158 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и GPU

G9SE8P, DOL + 18 REL, та же семейная gcrecomp PPC→C, но собственные symbol/relocation map и RenderWare runtime contracts. A64 Cortex-A57 ARMv8 + soft TLS, −O2 generated, −ffp-contract=off/−fwrapv/−fno-strict-aliasing, optional fixed x28. Видео/DVD/PAD/ARAM предоставлены платформой. GX FIFO → shared TEV GLSL/uam/DKSH EFB on deko3d, PC OpenGL для сверки. Граф ветки включает upstream Riders, не каждое изменение — свой порт. [README.md](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/README.md#L64-L98) [configure.py](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/configure.py#L130-L138) [configure.py](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/configure.py#L291-L307) [runtime/src/platform/switch/render_deko.c](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/runtime/src/platform/switch/render_deko.c)

| SHA / изменение | Эффект и границы |
|---|---|
| [3020e9de4ed0](https://github.com/teclilla18/sonic-heroes-recomp/commit/3020e9de4ed02fcf120243756c90a4558dda79d0) / shader keys loader | OLED handheld, app GPU 384 МГц, sys-clk не проверен: Seaside Hill 30,0 при 0/31743 состояний specialized, GPU 19,9 мс. Встроены 17 снятых ключей: 59,4 FPS, 4,37 мс, все states этого сценария. Не «stock 60 во всей игре». [docs/HISTORY.md](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/docs/HISTORY.md#L85-L105) |
| [ae1acbaf4e3c](https://github.com/teclilla18/sonic-heroes-recomp/commit/ae1acbaf4e3c6418136a78ffc8bd671e95b65d9f) / RenderWare RasterLock и EFB shadows | Нет WRITE-lock у six shadow-copy paths, где пиксели CPU не писались: 7→1 waits/frame, PC 0,50→0,18 мс. OLED dock OC 1785/1152/2133: ранняя группа 1,5–2,65 мс wait, позже ≤0,41; <50 FPS windows 15/142→3/333 на **разных** play. Последний wait texture distortion CPU-written обязателен. [docs/HISTORY.md](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/docs/HISTORY.md#L218-L227) |
| [f4dd652793bf](https://github.com/teclilla18/sonic-heroes-recomp/commit/f4dd652793bfe94ee6db5ab60de70f04e6b33492), [280abd1c39b0](https://github.com/teclilla18/sonic-heroes-recomp/commit/280abd1c39b04654451f3fc4fbd925729072d7a0) | Shadow-corner clear для wide/upscale и 8-row layout исправили артефакты земли/gauge, не FPS. |
| [docs/HISTORY.md](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/docs/HISTORY.md#L228-L242) / tools/recomp/gcrecomp.py, ppc2c.py | Сохранили исходные адреса out-of-range REL24 в linker metadata (71027 calls), не исполняли обрезанный branch; NRO −1,5 MB, особый уровень проверен, прочие дальние REL неизвестны. |

Альфа: 60-ish в Seaside Hill в ограниченных опытах, 1,5× на OC отдельный пользователь, не весь сюжет/сплит. Иной GM1 hologram: GPU 16,9–17,2 мс с переходом на 30 у одного OLED handheld 1,5×. [docs/HISTORY.md](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/docs/HISTORY.md#L287-L298) [README.md](https://github.com/teclilla18/sonic-heroes-recomp/blob/7e9885fd112222a0dbe1a1af94780f6aa82503b2/README.md#L69-L83) Для Metalcomp проверить EFB copy→CPU intent инструментально; не переносить игровые адреса.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 270 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 270 достижимых записей в выборке; горизонт может быть урезан shallow. Границ по всем refs: 1.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [7e9885fd1122](https://github.com/teclilla18/sonic-heroes-recomp/commit/7e9885fd112222a0dbe1a1af94780f6aa82503b2)

</details>

- [Issues](https://github.com/teclilla18/sonic-heroes-recomp/issues): 5/5 видимых заголовков; [PR](https://github.com/teclilla18/sonic-heroes-recomp/pulls): 0/0; открыты тексты 5/5 выбранных обсуждений по технической релевантности. [Releases](https://github.com/teclilla18/sonic-heroes-recomp/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #5](https://github.com/teclilla18/sonic-heroes-recomp/issues/5): (BUG) Flickering Models and textures.
- [issue #4](https://github.com/teclilla18/sonic-heroes-recomp/issues/4): game freeze on rail canyon.
- [issue #1](https://github.com/teclilla18/sonic-heroes-recomp/issues/1): Characters won't stay grabbing the pulley.
- [issue #3](https://github.com/teclilla18/sonic-heroes-recomp/issues/3): Huge frame drop on special stages.
- [issue #2](https://github.com/teclilla18/sonic-heroes-recomp/issues/2): Install Sonic Riders (Switch).

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
