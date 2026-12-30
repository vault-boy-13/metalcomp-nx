# Splatterhouse → Metalcomp NX: навигатор по исследованиям

Срез локальных материалов **29.12.2026**. Назначение: использовать уже проделанную работу, а не перенести порт Xbox 360. Маршрут Metalcomp не меняется: **GameCube USA GM5E7D rev 0 → Gekko/PPC AOT → AArch64/Horizon → GX/deko3d**; Windows x64/D3D11 остаётся оракулом поведения, не результатом Switch. Базовый HEAD Metalcomp: `86cf88345e04222a5809095a3113407fc473a3bf`. В этом проходе исходный проект Splatterhouse читался без изменений; запусков, сборок, импорта кода и обращения к Switch не было.

[Техники, которые имеет смысл проверять](transferable-techniques.md) · [Что не переносить и индекс всех 150 карточек](platform-specific-techniques.md) · [Соседний аудит GameCube](../gamecube-switch/coverage.md#deep-technical-audit)

## Первоисточники в локальном Splatterhouse NX

Пути ниже **относительно корня Splatterhouse**, не ссылки-зависимости Metalcomp. Идентификаторы Иxx и Hxx сохранены, чтобы находить исходные строки и проверять детали без копии исследований.

| Материал | Что найдено и где искать |
|---|---|
| И01 · `research/01-recomp-audit.md`, 421 строка | Шесть маршрутов Xbox 360, матрица L72–102; codegen/ABI L148–188; GPU L189–263; runtime L264–315; границы публичных демонстраций L316–336. |
| И02 · `research/02-game-version.md`, 83 | Проверка идентичности входа и ревизии, отдельно исполняемый образ и манифест данных; фактическая проверка L73–83. Метод идентификации переносится, значения и формат — нет. |
| И03 · `research/03-css101-pages-1-3.md`, 853 | Имя историческое: **12 страниц Xbox 360, по 12**, 144 разных ID; первые 20 по исследовательской ценности L44–67, все карточки и ссылки L69–275, 187 GitHub-адресов L276–836, пробелы L837–853. Это каталог источников, не рейтинг FPS. |
| И07 · `research/07-vibeporter-audit.md`, 512 | Lazarus, Dunwall, Blume, Palaven: версии/история L25–98, codegen/LTO/PGO L125–153, Horizon L154–197, D3D/GPU/Lifetime L198–329, аудио/I/O L330–401, удачные и рискованные игровые замены L402–432. |
| И08 · `research/08-toolchain-audit.md`, 707 | Карта форков L95–190, codegen L191–238, CPU/OS L239–295, рендер L296–358, лицензии и инструменты L359–439; метод подтверждения ELF/включённых ветвей L640–664. |
| И09 · `research/09-engine-middleware.md`, 436 | Движок, Havok/NavPower/GFx/Wwise/Bink L17–159, рендер/шейдеры L160–269; контрольные примеры за пределами CSS101 L301–325. Названия middleware не означают совместимый ABI. |
| И10 · `research/10-optimization-catalog.md`, 1999 | 23 заметки об эффектах, отказах и измерениях H01–H23 (в исходнике H1…H23); 150 карточек с символом, commit-permalink, тестом, границей/эффектом. B/C/T/M/Q/S/R/V/I/A — группы исходного каталога, **не** наши классы A–F. |
| `docs/REFERENCE_MATRIX.md`, `docs/OPTIMIZATION_REGISTRY.md` | Первая фиксирует SHA, повторную сверку объектов и возражения к предварительным выводам. Второй различает 150 исходных `candidate` и отдельный `SHNX-IO-001` со статусом `trial`. |
| `PROJECT_BRIEF.md`, `docs/ARCHITECTURE.md`, `docs/DEPENDENCIES.md`, `docs/GAME_VERSION.md` | Исходные проектные решения и зафиксированные зависимости; предложения из них не равны выполненному. Досье в `.agents/projects/splatterhouse-nx/current-state.md` описывает этап U/Z, для более поздней NX-проверки читать её отдельный отчёт. |
| `docs/ROADMAP.md`, `docs/RISK_REGISTER.md`, `docs/LOCAL_WORKFLOW.md`, `docs/PC_SCENARIOS.md` | Критерии этапов, отказов и отката; режимы NX/PC, заданные профили и маршрут разметки VdSwap/паузы. |
| `docs/reports/2026-12-27-infrastructure.md`, `2026-12-27-pc-baseline.md` (там же) | Инфраструктурные пробы; ранняя остановка S до сборки. Его неудача не означает, что Windows-эталона не было позже. |
| `docs/reports/2026-12-28-pc-gv1.md` и `2026-12-28-pc-pacing.svg` | Успешная отдельная Windows/Vulkan ветка Z; U — только генератор и пробные объекты. График производный от VdSwap, не показ экрана. |
| `docs/reports/2026-12-28-nx-platform.md`, `2026-12-28-nx-imports.md` | Экспериментальный ARM64 NRO в Ryubing; импортный аудит, запуск CRT, проверка сервиса до GPU-границы. Это не готовый порт. |
| `.local/reports/`, `.local/runs/`, `.local/nx/`, `.local/nx-first/` | 12 групп build/test квитанций и 10 каталогов прогонов; объектно/логово сверены указанные ниже пробы. Остальное — производные логи, кэши, тестовые артефакты, а не дополнительные доноры. Ни один бинарник, дамп, графический захват или игровой файл не переносился. |

**Проверка полноты.** На месте перепосчитаны 12 секций/144 неповторяющихся post-ID, 187 уникальных адресов GitHub, 150 неповторяющихся карточек и точное совпадение ID с 150 строками реестра (`candidate`). Штатные обходы И03 не перезапускались: 183×200, 3×404, 1×451 по корням, 1331 прочитанный небольшой текстовый файл; ограничения 429 затронули 127 историй и 119 списков релизов. Это **сведения исходного обхода**, не текущий результат проверки всех сайтов. И03 заменяет И04–И06, как зафиксировано в матрице; отдельные файлы 04–06 не потеряны. Среди строк есть форки, PC-контроли и upstream: адреса не равны числу игр или подтверждённых портов. Например, автоматические метки И03 приписывают UE3 Fallout 3, но для технического вывода используется более предметный И09 и код Gamebryo.

## Локальные исходники и версии

| Checkout или источник | Проверенная привязка |
|---|---|
| `.local/pc/u` | [Ultimate Base U][u] `4618885d51af913d13ec39c08fdf6164107ed415`. Здесь доступен закреплённый **SDK**, не весь публичный app/renderer; HEAD проверен локально, tracked-правок не видно. Для ядра сверены Git-объекты `threading_switch.cpp`, `xboxkrnl_io.cpp`, `context.cpp`, `xevent.cpp` и звуковой backend. Полное публичное дерево U нельзя выдавать за содержимое локальной копии. |
| `.local/pc/z` | [Splatterhouse-recomp Z][z] `ac7c8f710766e3a64458b34f4ac3160e010554d9`, верхний checkout без tracked-правок при исключении поддеревьев. Gitlink Xenia = `95a5c3ee250f80c3b9d139658649d9ffb6db3eec` и XenonRecomp = `ddd128bcca99fe8bfbb99bea583c972351fa6ace` подтверждены, соответствуют HEAD дочерних деревьев. В них 43 и 3 tracked-правки соответственно, не очищались. Локальный SDL2 `fa24d868ac2f8fd558e4e914c9863411245db8fd` — вспомогательная копия, не gitlink Z. |
| S и портовые деревья | [Splatterhouse-PC S][s], Lazarus, Palaven, Dunwall, Blume, Fallout и др. перечислены в И01/И03/И07/И08/И10 и матрице; самостоятельных checkout’ов этих проектов **в обследованном дереве Splatterhouse** не обнаружено. Приоритетные публичные фрагменты сверены на SHA, а не клонированы. |
| Своя база Metalcomp | Локальный Git-объект [Metal Arms: Recompiled D][d] `782354560c177fbccc4306b04dd25540c52fe1db`. Прочитаны `runtime/ppc.h`, `runtime/sched.c`, `runtime/gx/gx_fifo.c`, `gx_d3d.cpp`, `hle_dvd.c` и `audio.c`. Локальный [deko3d][deko] `373bfd43d8b2d805fa2eb7d406dbb823032df958` и [libnx][nx] `846b36ed45ee65afaafc683edc77cb115b58c689` подтверждают target-контракты. Это методологические референсы, не новые зависимости. |

### Фактические результаты самого Splatterhouse

- **Windows/Z, собственная предыдущая проверка проекта.** Меню → начало кампании, управление, бой, пауза, отдельные сохранение и загрузка; ненулевой PCM, качество на слух не подтверждено. Повторно прочитаны `.local/reports/pc-u-01/trace{2,3,4}/metrics.json`: в трёх сопоставимых, но не побайтно одинаковых игровых окнах по 60 с **27,99 / 29,48 / 29,99 VdSwap/с**, p95 **36,77 / 36,43 / 36,61 мс**, p99 **42,83 / 40,96 / 40,53 мс**, максимум **1605,25 / 535,56 / 48,29 мс**. Это RTX 3070 Laptop/Vulkan, не stock Switch и не счётчик уникальных кадров. Первый trace с длинными остановками и пропущенным вводом был исключён как несопоставимый, не как «починенный». U не имел игрового PC-адаптера.
- **Ryubing/NX, прежняя диагностическая проба.** В `090749-431` прочитаны `platform.log` и `run.json`: четыре тестовые заливки deko3d, исполнялась гостевая инициализация до **STOP VdInitializeEngines**, игрового draw нет; host exit 0, строгий `passed=false`. Более поздняя запись `092428-342` не содержит подтверждения той же границы: `terminal=null / passed=false`. Не превращать синтетический clear в кадр игры или тест на Switch.
- **I/O `SHNX-IO-001`.** Сверены SHA обоих `runtime.log` и последняя строка mount: **89 734,4 → 1 961,2 мс**, 11 513 записей, Ryubing + RenderDoc. Менялась ветка перечисления, возможны прогрев и другой режим SaltyNX. Лог с новым результатом также содержит старую строку; сравнивались последние строки каждого прогона. Это не изолированное ускорение, не размер эффекта для Metalcomp и не замер кадров. Не повторять сам тест на чужой игре.

## Значимые доноры и вес результатов

**Код** означает наличие конкретного механизма на SHA. **Автор** означает опубликованное измерение разработчика, а не новый или независимый результат этой работы. **Отдельный пользователь** обычно сообщает симптом, без совпадающих SHA, частот, сцены и сравнительной статистики. Детали конфигурации не объединяются между строками.

| Проект и закреплённый материал | Наблюдение с условиями и почему стоит читать |
|---|---|
| **Lazarus / Mass Effect 2**, [история и замеры][laz-time], [профиль][laz-read] | Автор: ранний MT/codegen/Z+natives пакет **~14 → 21–23 FPS**; отдельно с четвёртым доступным ядром и переносом аудио **13–16 → 26–30** в тяжёлых местах. На Omega комплексная латентная видимость **16 → 27**; это работа UE3/Umbra и camera guards. На выпускном срезе **медиана 29,4 FPS, 48% времени у 30**, 540p, CPU **1785**, GPU **998 МГц**; это OC, не устойчивые 30 на стоке. Измеренный эксперимент с разделением UE3 render thread отвергнут: неатомарные refcounts. |
| **Palaven / Mass Effect 3**, [отчёт][pal-read], [настройки][pal-conf] | Автор: Earth, неподвижная камера, последовательные наборы оптимизаций; бой B90 **30,8 → 37,1 FPS** пакетом. Menae на базе 1020/460,8 МГц, 4 доступных ядра: B93 360p **41,9 сред./31,4 худшее 10-с окно**; B94 480p **36,1/26,4**. Сборка и нагрузка разные, не изолированный эффект разрешения. Полезна декомпозиция списков, jobs, GPU waits, загрузки и длинных кадров. |
| **Dunwall / Dishonored**, [timeline][dun-time], [условия][dun-read], [issue пользователя][dun-issue] | Автор: пять ротаций A/B, тяжёлое место **21 → 23–24 FPS**, **1305 → ~760–870 draws/кадр** за пакет LOD/видимости/prepass. README отдельно описывает 480p/720p HUD, GPU 460,8 и CPU около 1323 МГц; это не подтверждает точные clocks каждой ротации. Отдельный пользователь подтвердил дефект перехода, не эффект FPS. Полезны ошибка CDevice, динамический depth bias и реальная диагностика переполнения GPU queue. |
| **Dante’s Inferno**, [метод и замер][dante] | Автор: та же сцена после загрузки Chasing Beatrice, 10-с окна ≥500 draws, CPU 1020/GPU 307 МГц: **38,2–38,3 → 44,3–45,8 FPS**; GPU **21,1–21,8 → 20,7–21,6 мс**, NRO 44,2 → 36,5 MB. Это пакет локализации регистров, доказанного инлайна и работы со стеком, короткий сеанс, не доказательство всей кампании. Хороший независимый от VibePorter пример CPU codegen. |
| **F3NX / Fallout 3**, [README на SHA][f3-read], [fast draw на SHA][f3-code] | Автор: Mariko handheld CPU 1020/GPU 460,8/RAM 1600; Megaton **29,9–30,0 сред., 25,2–28,5 1% low**, похожие цифры для нескольких маршрутов. Исторический отчёт И10 H13 приводит −38% CPU frame time для **пакета** PGO/LTO/HOT_IN_PLACE при CPU 1020; конкретный исторический diff `79c6e70f…` повторно через web не открылся, текущий закреплённый код fast draw доступен. Старые сцены при GPU 768 не объединять с этими. |
| **FNV-NX / Fallout New Vegas**, [validation][fnv] | Доля Fast Draw **4,75 → 75,59%**, маршруты менялись и выросли конфликты. В другой пробе range cache **18 → 46%** попаданий, максимальное XMA-чтение **63,9 → 10,9 мс**, окна 210/300 с; для FPS причинного вывода нет. Полезный пример честной отрицательной проверки и проверки «последняя привязка ≠ последняя запись». FG/LSFG и output cap не считаются производительностью игры. |
| **Blume / Watch Dogs**, [README][blume] | Автор: 360p, 1020/460,8 МГц, ранние серии **2–3 → 6,5 → 10–12 → 13–15,5 FPS**, пакет изменений и один кадр ahead. Нынешний тогда `wd-s3` аппаратно не проверен. Не эталон высокой скорости; ценно как контрпример неверного владения поверхностями и скрытых команд. |
| **Mini Ninjas**, [профиль v1.0.8][mini]; **Dead Space 2**, [журнал][ds2] | Рост/retirement RT, stencil/depth, native MSAA и условное устранение копирования; у Mini Ninjas есть синтетическая проверка поверхностей, самостоятельного FPS от этой операции нет. Xenos packing не переносить в GX. |
| **Gears of War**, [журнал codegen][gears]; **NoXblivion**, [draw reuse][ob]; **Deadpool**, [дерево][dead] | Gears показывает закрытие реальных ошибок split functions, таблиц и reachability, а не универсальный speedup; «30 в 720p» в И03 с просадками и GPU 460,8. NoXblivion — работоспособность повторного draw требует строгой математики; Deadpool — PGO/линковочные проверки, не доказательство изолированного FPS. |
| **Sonic Adventure 2, Silent Hill, Remember Me, Mafia II, TimeShift, NFS MW, другие** | Список и условия по первичным/редакторским данным остаются в И03. [Профиль SHH][shh] полезен как раскладка CPU-render/GPU. Обзор не считает дополнительные выпуски независимыми проверками общей кодовой линии. |

## Следствие для Metalcomp

Раздельные наблюдения **VI/симуляция, GX decode/encode, fences/submit, GPU, уникальный кадр/вывод, DVD/AI** и проверка ARM64-семантики дадут больше, чем перенос цельных оптимизированных runtime или чужих частот/профилей. Ближайшее сравнение механизмов после паритета — с [GameCube-аудитом CPU](../gamecube-switch/cpu-optimization.md) и [GX/EFB](../gamecube-switch/graphics-techniques.md), а не с исходным графиком FPS другой игры.

Предел проверки: весь локальный корпус проиндексирован и использован; существенные решения сверялись с локальным Git, доступным закреплённым кодом, авторскими протоколами или накопленным И01–И10. Никаких внешних повторных A/B или текущей гарантии доступности всех 187 источников. Архивные цитаты нельзя принимать за установленную лицензию: GPL/иные условия проверяются по файлам и зависимостям отдельно перед возможным последующим использованием. Не создавалась копия исследовательских деревьев, игровых данных или артефактов.

[u]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/tree/4618885d51af913d13ec39c08fdf6164107ed415
[z]: https://github.com/zonehammer/Splatterhouse-recomp/tree/ac7c8f710766e3a64458b34f4ac3160e010554d9
[s]: https://github.com/mattfj10/splatterhouse-PC/tree/ed1d19a69863b8a484b366816c5806e8a25b1244
[d]: https://github.com/matheussvml/Metal-Arms-Recompiled/tree/782354560c177fbccc4306b04dd25540c52fe1db
[deko]: https://github.com/devkitPro/deko3d/blob/373bfd43d8b2d805fa2eb7d406dbb823032df958/source/dk_queue.cpp#L100-L147
[nx]: https://github.com/switchbrew/libnx/blob/846b36ed45ee65afaafc683edc77cb115b58c689/nx/include/switch/kernel/svc.h#L185-L193
[laz-time]: https://github.com/VibePorter/Lazarus/blob/b7d1253d370dc90158a30d882d28b64347d218b7/docs/timeline.md#L28-L66
[laz-read]: https://github.com/VibePorter/Lazarus/blob/b7d1253d370dc90158a30d882d28b64347d218b7/README.md#L75-L101
[pal-read]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/README.md#L47-L76
[pal-conf]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/docs/configuration.md#L178-L245
[dun-time]: https://github.com/VibePorter/Dunwall/blob/57e7125d73efb15f8e537c4eaf00588906850a16/docs/timeline.md#L48-L88
[dun-read]: https://github.com/VibePorter/Dunwall/blob/57e7125d73efb15f8e537c4eaf00588906850a16/README.md#L83-L95
[dun-issue]: https://github.com/VibePorter/Dunwall/issues/1
[dante]: https://github.com/VasilkovND/dantes-inferno-nx/blob/fad1e7e0202c98425a6dc6d267d22f06b53f47f2/dante/CPU_OPTIMIZATION.md
[f3-read]: https://github.com/YottaImoto/F3NX/blob/ad73610f57b0a2d70c71c8c04e06a9467cc7d30a/README.md
[f3-code]: https://github.com/YottaImoto/F3NX/blob/ad73610f57b0a2d70c71c8c04e06a9467cc7d30a/app/src/renut_engine/gpu/render/draw.cpp#L14075-L14115
[fnv]: https://github.com/CypherNoodle/FNV-NX/blob/5670d771eb68ce59c3bf583e7cff967e9b1d79b6/docs/fnv-v1.2-validation.md
[blume]: https://github.com/VibePorter/Blume/blob/88fe3c8ed9b8a85f4e10b49208a6b1626a0350fe/README.md#L80-L106
[mini]: https://github.com/infriker/mini-ninjas-nx/blob/7c83f0017fd16d79a1ef347b2d08d9243f8bddc9/docs/performance.md#L16-L76
[ds2]: https://github.com/VasilkovND/ds2-nx/blob/61e819ec78cbab6e128457680b33f9460dc298a8/CHANGELOG.md
[gears]: https://github.com/StevensND/Gears-NX/blob/8927255487e20810844203e63d2d6ec4eac3bff6/docs/codegen-crash-fixes.md
[ob]: https://github.com/jorgespfear/NoXblivion/commit/140386f1b8bd0715f99c725875324eeb20b4e05f
[dead]: https://github.com/BanhMi93P/deadpool-nx/tree/370d46b620a6b292bb6f366b64052dd7eb1c642d
[shh]: https://github.com/gerisson1996/SHH-NX-PORT/blob/5f1b153522a6fd673bf7e33877a276d585dad260/docs/perfil-shh.md
