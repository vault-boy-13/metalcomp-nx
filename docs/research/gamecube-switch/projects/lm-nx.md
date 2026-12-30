# Luigi’s Mansion · LM-NX

[StevensND/lm-nx](https://github.com/StevensND/lm-nx) · [закреплённое дерево 65e5a7175a1d170f522aa12cf35ae4913afbf524](https://github.com/StevensND/lm-nx/tree/65e5a7175a1d170f522aa12cf35ae4913afbf524) · [CSS-14](https://css101.ru/luigis-mansion-switch-lm-nx-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и сборка

GLME01/GLMP01 → recompiler от rob646464 (декодер PPC, границы функций, ветвления, jump tables) → C++ f_XXXXXXXX(Ctx&) → нативный devkitA64 GCC. В Ctx остаются GPR, FPR/парная половина, CR, LR, CTR, XER, FPSCR и GQR. Прямые вызовы нативные, непрямые идут через адресную таблицу, известные таблицы превращены в switch; для непрямого входа в середину символа потребовались дополнительные точки входа. GameCube SDK заменяется HLE для OS/VI/GX, DVD, карты памяти, шума и устройств; код игры и JAudio сохраняются. PC host reference и консольный NRO не одно исполнение. Игровая сборка использует [tools/build_game_switch.py](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/tools/build_game_switch.py#L16-L61), диагностический CMake target [platforms/switch/CMakeLists.txt](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/platforms/switch/CMakeLists.txt#L1-L37) не является фактическим входом PGO. Опции Cortex-A57, запрет fast-math и FP contraction; LTO в своём коде по умолчанию, PGO включается выбранным режимом; сборка умеет отдельно сделать non-LTO reference. PAL-генерация имеет эксперимент с локальными PPC-регистрами, а не утверждение о специальном ARM-регистраторе. [docs/RECOMPILER.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/RECOMPILER.md#L7-L59)

## GX, ресурсы и графический путь

GX FIFO → Aurora state/draw/copies → native adapter LMNX-Deko3D → заимствованный plume encoder → deko3d. Dawn **не создаёт Switch graphics device**; Tint только компилирует WGSL→GLSL, uam→DKSH. Переносимый контракт: задать вершины из pipeline descriptor, не потерять Tint location, uniform immediates binding 15, различить render box L/T/R/B и представление W/H, не привязывать незаполненные attachments, завершать EFB→texture/RAM перед чтением. Packet удерживает буферы, текстуры и таблицы descriptors до fence, но не владеет encoder циклически. Большие GPU memory blocks режутся на aligned ranges; fenced segment не перезаписывается. Direct batch переиспользует state/texture table, не переупорядочивает проходы через EFB, blending или depth hazards. [docs/native-renderer.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/native-renderer.md#L7-L68) [LMNX-Deko3D/src/aurora_gpu.cpp](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/LMNX-Deko3D/src/aurora_gpu.cpp) [LMNX-Deko3D/src/shader_cache.cpp](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/LMNX-Deko3D/src/shader_cache.cpp#L32-L73)

## История и подтверждения оптимизаций

Публичная история начинается уже с работающего релизного дерева [143a56505a00](https://github.com/StevensND/lm-nx/commit/143a56505a0065f638ac90671e6426567712cc57). Датированные эксперименты до него зафиксированы в [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md) и [docs/deko3d-devlog.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/deko3d-devlog.md), добавленных к публичному дереву на этапе docs [68465080ea16](https://github.com/StevensND/lm-nx/commit/68465080ea16108f6a62178ff7856266bb626404). Для опытов ниже это **ссылка на архивное описание, а не SHA отдельного исторического бинарника**.

| Узел | Механизм и подтверждение | Граница и применение |
|---|---|---|
| Неиграбельный bring-up | Убран искусственный keep-warm Aurora: 64 MiB многократно, до 400 проходов. PC 48→1 мс на светлом экране, Switch в раннем запуске чёрный экран и 337 длинных fence waits, 0,46 попытки present/с. [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L39-L62) | PC-эффект не Switch FPS. Проверить собственные отладочные проходы; не считать present доказательством drawable кадра. |
| Submission/batch | Direct batch encoder; с корректным удержанием ресурсов 4→32 in-flight сегмента дали 15,7→17,7 FPS. Фильтр snapshots по отмеченным страницам: 1,68 MB→378 KiB, 2,10→1,39 мс/frame; foyer 17,9→19,2 FPS. [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L84-L125) | Ранний hardware-срез, не каждый clock записан. Не увеличивать ring без upper bound и срока жизни; snapshots полезны только при асинхронном чтении меняющихся массивов. |
| Depth/alpha | Диагностическое отключение дублированного split-прохода: 1016→634 draws и −9,2 мс GPU, но ломает точность. Рабочий one-pass сохранил alpha cutout и поддержал два targets: 34,4→23,8 мс GPU, EFB pass 13,6→6,4. [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L127-L147) | Проверить eligibility по hit/fallback. Не обобщать сведение проходов на произвольный TEV, alphatest и normal buffer. |
| EFB и CPU | Устранение readback, который требовало лишь cache invalidate: −2,3 мс game и −3,8 мс GPU в авторском тесте; Game Boy Horror перепроверен. RGB565 варианты и убрать redundant clears отдельный пакет (замер 4,99 мс **не** величина экономии). Paired-single unquantized + native lookup: 37,1→35,9 мс game; в PAL 537 FIFO writes объединены в 66 статических местах, не 537 операций за кадр. [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L149-L182) | Для Metal Arms сперва проверить наблюдаемость EFB-данных CPU, а не удалять копии. Preserve FIFO width, byte order, IRQ, alignment и fallback. |
| PGO, layout, таймеры | Сначала buffered logs + LTO Aurora/deko, foyer 29,5 FPS без PGO. 54 мин аппаратного обучения, 214 файлов профиля (~3,9 MB); foyer cap30 не изменился, тяжёлая спальня ~26,5→29,4 avg, game 27,7/GPU 30,2 мс, 1% low 21,5. Позднее 29,7 avg/21,6 low. Оставили 64-byte alignment. [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L183-L230) [platforms/switch/pgo_switch.cpp](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/platforms/switch/pgo_switch.cpp#L10-L29) | Отдельный PGO режим, обучать тяжёлую сцену; не считать переход 26,5→29,4 чистым сравнением одного флага без совпадающего артефакта. |
| Offline shaders | Проверка compiler/backend fingerprint, полный stage/source identity и pack. 6110 pipeline requests ≠ 2028–2051 отдельных шейдеров. Три подготовки, компилятор не три независимых работы; холодный NX 772–778 с, исторический warm ~3,6 с, desktop browser 11 workers ~20 с. Инвалидный pack не переименовывают. [docs/shaders.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/shaders.md#L24-L90) [docs/deko3d-devlog.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/deko3d-devlog.md#L126-L145) | Прогрев и длительность миссии измерять раздельно. Профиль без pack нужен для диагностики, но не для оценки стабильного steady state. |

## Отказанные подходы, синхронизация и проверка

Четвёртое ядро под FIFO не ускорило и сократило доступное время; overlap 41,96→43,65 мс и гонки меню; зеркалирование active render target для 6-bit blending добавило ~11 мс; принудительный inline accessors 42→80 MB .text при ~46,9 мс game без улучшения; vertex-format cache 1,19→1,64 мс snapshots; погрешность mallinfo ~10 мс и per-GX timer ~2 мс. Переключение потолка room-heap у sky на реальном медленном (~9 FPS) загрузочном маршруте устранило падение, signed-wrap само не помогло. Guest CPU освобождается только вокруг допустимых host wait, а IRQ handler сохраняет порядок. [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L207-L265) [docs/RECOMPILER.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/RECOMPILER.md#L41-L56) [platforms/switch/thread_policy.c](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/platforms/switch/thread_policy.c#L1-L45)

Автор называет handheld 1020/460,8/1331,2 «stock»; это не профиль 307,2. Dock 1020/768/1600, 1920×1080 при старте: foyer 30,0 FPS median 33,3 мс, GPU 30,46 мс (запас около 2,5 мс), не вся игра. CSS-14 согласуется с авторским общим ориентиром 30; [независимое сообщение](https://gbatemp.net/threads/luigis-mansion-game-cube-switch-port-lm-nx.686090/) о V1 без OC не график frametime. Патч PAL/цветов 1.0.1 [7dc57cd0e4f8](https://github.com/StevensND/lm-nx/commit/7dc57cd0e4f8efee6bd3b879007da311d0f81d1a) не новый benchmark. [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L11-L20) [docs/performance-history.md](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/docs/performance-history.md#L232-L250) [PR #2](https://github.com/StevensND/lm-nx/pull/2) предлагает предупреждение, а не доказательство ABI другой ревизии. Для Metalcomp это сильный источник методики, не готовая замена D3D11 или GX-контрактов.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 2 tags, 12 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 12 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [65e5a7175a1d](https://github.com/StevensND/lm-nx/commit/65e5a7175a1d170f522aa12cf35ae4913afbf524)

</details>

- [Issues](https://github.com/StevensND/lm-nx/issues): 3/3 видимых заголовков; [PR](https://github.com/StevensND/lm-nx/pulls): 1/1; открыты тексты 4/4 выбранных обсуждений по технической релевантности. [Releases](https://github.com/StevensND/lm-nx/releases): 2 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #4](https://github.com/StevensND/lm-nx/issues/4): Texture packs and mods?.
- [issue #1](https://github.com/StevensND/lm-nx/issues/1): True 4:3 option. Game always display stretched..
- [issue #3](https://github.com/StevensND/lm-nx/issues/3): Switch Pro Controller not supported.
- [pull #2](https://github.com/StevensND/lm-nx/pull/2): Warn instead of exiting when main.dol SHA-1 does not match.

</details>

- Для 12 из 12 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [7dc57cd0e4f8](https://github.com/StevensND/lm-nx/commit/7dc57cd0e4f8efee6bd3b879007da311d0f81d1a): CMakeLists.txt, README.md, docs/editions.md, docs/installer.md.
- [68465080ea16](https://github.com/StevensND/lm-nx/commit/68465080ea16108f6a62178ff7856266bb626404): README.md, docs/BUILDING_SWITCH.md, docs/HowToDeko3d.md.
- [143a56505a00](https://github.com/StevensND/lm-nx/commit/143a56505a0065f638ac90671e6426567712cc57): .github/workflows/pages.yml.

[Карта охвата и методика](../coverage.md).
