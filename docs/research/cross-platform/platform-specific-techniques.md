# Границы переноса: Xbox 360/Xenon/Xenos и патчи конкретных игр

[Источники и прогоны](splatterhouse-research.md) · [Что проверять в Metalcomp](transferable-techniques.md). **Никакой основы ReXGlue/reNut, таблиц гостевых функций, настроек игры, чужих шейдеров или готовых артефактов в Metalcomp не переносится.** Ни Xbox 360, ни Xbox Original не являются ABI выбранного маршрута D. Этот анализ не закрывает вопросов лицензии и не меняет код, современный host baseline, план релиза или игровое поведение.

**A** — Switch 1; **B** — AArch64; **C** — общая статическая рекомпиляция; **D** — только при совпадении *наблюдаемого контракта* graphics pipeline; **E** — детали Xbox 360/Xenos/Xenon/ReXGlue; **F** — детали игры/движка. Наличие аналогичной задачи не превращает реализацию E/F в переносимый патч.

## Что не переносить и какое доказательство потребовалось бы

| Тематика | E/F: найденная конкретика (прецедент, не предложение) | Почему не Metalcomp; возможна только новая проверка |
|---|---|---|
| Образ/адреса/dispatch **E/F** | Splatterhouse GV1: [XEX-bound генератор U][u], [Windows/Z][z], [карта S][s], 33 дополнительные границы CRT в собственном NX-профиле, 19 protective stops. Gears, Palaven, Lazarus заключают данные о диапазонах и регистрах конкретных Xbox версий; [Lazarus timeline][laz] описывает смену TU и перестройку адресов. | D использует DOL, GC ABI, отдельные границы sections и возможный Loader.rel. Проверка 0 статически неразобранных не устанавливает runtime reachability. Следующий шаг — наблюдать собственные indirect/REL, оригинальный контроль и address–symbol map; ни один адрес или fake-success hook не подходит. |
| Регистры/инструкции/FP **E** | Xenon VMX128, физические alias, `r13/PCR`, `vperm/vsel`, spill masks, `MSR`, reNut/SDK hooks завязаны на гостевой runtime. [Gears][gears] исправил split tails, [Dante][dante] — пропущенное условие в проходе; [U call optimizer][ucalls] и И10/H1 — случай ложной пересылки состояния. [Blume][blume] снял некоторые Xbox global locks, но измерял другие сборки и loads. | Gekko — big-endian, другой CR/XER, scalar FPU/paired singles/PSQ/GQR, отдельные MMIO/PIX/IRQ. В D [runtime/ppc.h][dppc] `gqr` и PSQ-квантизация видны в коде; чужой VMX128 endian/NaN/ABI не эквивалент. Не переносить MSR/lock-free, 50-МГц timebase, register skip/spill policy; по своему гостю отдельно доказать side effects, fault, FP state и конкурентные наблюдатели. |
| Ожидания и I/O **E** | [U xboxkrnl_io.cpp][uio], [XEvent snapshot][uevent], [Palaven completion][palio]: STATUS_PENDING, XFile, IOSB/APC, manual/auto-reset, Mutant, physical maps, LZX/XMA. В локальном Splatterhouse поправлена метаинформация события и проверено несколько GO/NO-GO ожиданий; это узкое исправление U, не общий runtime. | Console SDK очереди, Alarm, DVD callbacks, VI, Memory Card и DSP не повторяют Windows NT или XAM. Переносится тест потерянного wake и публикации результата до уведомления. Отказы/отмена дерева I/O, suspend и сохранения нужно построить по контракту GC, а не сдвигать его для скорости. |
| Семантика D3D/Xenos **E** | [Dunwall f5e9f82][dunfix] исправляет чужие CDevice lock slots; [Blume replay][blumeq] хранит вложенные командные буферы и predication; [U Xenos resolve][ures] и [FNV][fnv] разбирают EDRAM, tile alias, recency, export, MSAA packing. | Ни D3D CDevice, ни PM4, export streams, EDRAM, depth reinterpretation и XDK Lock/Resolve не являются командами GX. Первичны GX FIFO CP/VAT/VCD/XF/BP, EFB→XFB, ordered clears/TEV and PE observations. Проверить свой pass/format/lifetime по наблюдаемому кадру, не импортировать исходный renderer; сходство общего deko3d не меняет границу. |
| Шейдеры и готовые кэши **E/F** | Динамические Xenos/HLSL variants, `0×∞` в шейдерной арифметике, UE3 material/bytecode scanner и готовые GLSL/DKSH/PSO caches из И07 `8, И08 `6 и И09 `10. [Dunwall][duntime] исправил покрытие сканера; оно ничего не говорит о TEV. | Не брать Xenos ISA, binary shader library, «всегда выключить discard», dirty masks или чужой UAM patch. На GX структурное TEV состояние, stage-by-stage clamp, alpha/depth/fog и copy quantization доказываются на своих inputs. Разрешён лишь выбор собственного build/cache по наблюдениям; shader count другой игры не KPI. |
| Статический рендер, видимость и тени **F** | UE3/Umbra — [Lazarus Answer][umbra], [Palaven MirroredView][view], [его static list][static], Dunwall Dark Vision, конкретные LOD/prepass меры. По [исправлениям Palaven][palfix] view/скрипты регрессировали; [Dunwall timeline][duntime] подчёркивает зависимость prepass от dynamic shadows и потерю силуэтов из-за cull. | Не тащить Umbra, pointer lists, hook addresses, occluder thresholds, far lights or profile. Для Metal Arms нужен свой полный набор видимых потребителей с prove-before-GX, консервативный fallback и сравнение настоящего кадра. Попадания, коллизии, скрипты, видимость сквозь двери, тени и спецэффекты не меняются ради FPS. |
| Pose/GC/particles/скрипты **F** | [Palaven native pose][pose], [GC mark][gc], [jobs][jobs]; собственные UE3 layout и порядок RNG. Автор: mark **31→17 мс**, выгрузка **~18→3 мс** (единичное наблюдение), Menae **4,3→3 GC/мин**, B90 в бою **30,8→37,1 FPS** пакетом. Прицел/скрипты в следующем снимке исправлялись. | В Metal Arms Fang/GC путь не предполагает UE3 UObject GC, пакеты анимации, класс эффектов или те же таймеры. Только идея измерить reuse/ownership и отдельно отвергнуть изменение game updates. «Не вызывать невидимых NPC», «снизить physics ticks» и «заменить инвентарь» не эквивалентны рендерному сокращению. |
| Аудио/видео/загрузки **E/F** | [U Switch audio][uaudio], [Palaven Wwise/native cache отчёт][palconf], [Lazarus audio/forwarder][laz]: XMA и свои микшеры, shader Bink planes, чужие дефолты больших buffers/cache. [FNV validation][fnv] показывает, что поднятая очередь снижает некоторые underrun, не гарантируя отсутствие слышимого сбоя. | Metal Arms D: AI/DSP/guest timing, исходный Bink и GCI плюс механизм чтения с диска; поддержать их исходные lifetimes, PCM format, сохранение и callbacks. Нельзя брать XMA контекст, BSA/LZX/VFS semantics, format/path, bypass movie или внешние timing presets. |
| Изменение качества и платформы **E/F** | Palaven, Lazarus, Dunwall и Blume дают цифры при **разных** OC/кадровом scale/HUD/числе доступных ядер; FG/LSFG в других портах, оригинальный NVK и PC Vulkan не меняют частоту реальных game frames. | Erista/Mariko, dock/handheld и clocks читать фактически. Нужен **deko3d-only** и шлюзы корректности, отдельно реальная симуляция, декод, submit, present. 60/30 stock оценивается по собственным реальным кадрам. Эмулятор, OC, замороженный мир, обрезанный render, FPS overlay и чужой forwarder не являются stock приёмкой. |

## Отрицательные уроки, которые не нужно повторять

| Источник | Наблюдавшийся отказ или ложное сравнение | Правило для Metalcomp |
|---|---|---|
| Lazarus, [timeline][laz], И10 H4/H6/H16 | Два render-потока без атомарного владения refcounts — **отвергнуто**. Латентная видимость без устойчивого view/occluder не гарантирует присутствие объектов. | Не распараллеливать общий mutable render state; generation, retained resources, safe fallback. |
| Dunwall, [timeline][duntime], [issue 2][dun2] | 3–7 FPS из-за per-draw depth-bias в ключе плюс отдельный дефицит shader variants; restart без прогресса после второго open shader cache; shader archive и пакет CPU можно спутать с работающими на экране. В issue 2 повреждение текстур установлено как симптом, LZX причина не доказана. | Измерить отдельно key cardinality, miss, I/O under lock, dirty resources и provenance. При ошибке воспроизвести на одном asset hash, а не выключать эффекты. |
| Dunwall, [channel incident][duntime] | «GPU timeout» оказался полной очередью channel на 2048 entries, GPU оставался жив; несколько правдоподобных объяснений не выдержали логов. | Отдельно software FIFO, command list memory, hardware channel capacity, fences и consumer. Не исправлять таймаут глобальным waitIdle. |
| Ultimate Base, [история a362ebfb4][uoff] → [cbb77d8b0][uon], И08 и И10 H1 | На PC Banjo 4650 ложных замен context value при пропущенных вызывающих; поздний merge U имел воспроизводимую ошибку компиляции. | Unknown/host hook invalidates conservative dataflow; полный ELF/ownership проверяется в закреплённой ревизии, а не по бренду SDK или статическому тесту. |
| Dante / Gears / F3NX | [Dante][dante]: условные блоки и setjmp/longjmp требуют отдельных edge. [Gears][gears]: split tail читал регистры родителя. В И10 H3 — [поправка F3NX][f3hov] для alias представления VMX, сломавшего Havok. | Дифференциальные fixtures: tail/shim/exception/condition/alias не считать ручными исключениями «другой игры». Исправить свой анализ до локализации регистров. |
| Palaven, [c157da9e][palfix] | Отражение приняли за камеру; при aim мелькали объекты, скриптовый вызов терял аргументы. | Повтор capture/cut/aim/boss route, точный camera ID/generation; показывать fallback, не сохранять единственный показатель FPS. |
| Blume, [README][blume] / [порядок replay][blumeq] | Draw читал уже перезаписанную поверхность при frames-ahead; изменение объявления/size не спасает ресурс. | Capture immutable state + retain old resources until fence, even if GPU resource has same guest key. |
| FNV-NX, [протокол][fnv] | Доля fast path выросла, но разные маршруты и cache collisions меняют нагрузку; усиление queue не доказало чистого аудио/FPS. | Match counters и workload; если не совпали, дать абсолютные результаты с границей доказательства, не проценты выигрыша. |
| NoXblivion, [дифф FP contraction][nox] | Fast path для повторных draw давал flicker shadow без строгой математики; нет замера вклада отключения contraction. | Сравнить повторное положение/глубину и pass ordering, не включать глобальный fast-math. |
| Splatterhouse, `docs/reports/2026-12-28-pc-gv1.md` и `…-nx-platform.md` | Длинные остановки в Windows/Z, стабильные 30 не доказаны; эмулятор exit=0 и 4 заливки не прошли строгий тест. | Разводить return code, известную защитную остановку, настоящий кадр и real-time hardware. Лог времени загрузки также не FPS. |

## Полная карта 150 карточек И10

Строки обозначают исходные разделы И10, столбцы — **наши A–F**. Каждый ID сохранён ровно один раз; диапазоны включительные. Индекс классифицирует наиболее строгую переносимость **описанной карточки**, а не всей идеи: например, V03 — реализация Umbra (F), а XPT-G02 — только новый conservative GPU/GX подход (D). Для каждого исходного ID: `research/10-optimization-catalog.md#opt-<id-в-нижнем-регистре>` в Splatterhouse; там есть конкретный символ, SHA/строки, риски, условия проверки и поле эффекта либо H-ссылка. В этой карте намеренно нет дубликата исходных карточек, чтобы не плодить и не рассинхронизировать исследования. В `docs/OPTIMIZATION_REGISTRY.md` все 150 по-прежнему `candidate`; `SHNX-IO-001` отдельный A/`trial`, не 151-я карточка И10.

| И10 | A: Switch | B: ARM64 | C: AOT | D: graphics | E: Xbox 360 | F: игра/движок |
|---|---|---|---|---|---|---|
| B | B01–B06, B08, B09 | B07 | — | — | — | — |
| C | — | C01, C11, C14, C18–C20, C23, C24 | C02–C10, C12, C13, C22 | — | C15–C17, C21, C25 | — |
| T | T03, T04, T06–T09, T13 | T11 | T01 | — | T02, T05, T12 | T10 |
| M | M07, M09, M10 | M06 | — | M08 | M01–M05 | — |
| Q | Q02, Q03, Q10–Q13 | — | — | Q01, Q04, Q05, Q07, Q09, Q14–Q16, Q18–Q21 | Q06, Q08 | Q17 |
| S | — | — | — | S02–S12, S14–S18 | S01, S13 | — |
| R | R12, R14 | — | — | R05, R07–R09, R11, R13, R15 | R01–R03, R06 | R04, R10 |
| V | — | — | — | — | — | V01–V13 |
| I | I01–I04, I08, I09 | — | — | I11–I13 | I05–I07 | I10 |
| A | A05, A07–A09, A11 | — | — | A12 | A01–A04, A06 | A10, A13 |

**Итог по классам:** A 37 · B 11 · C 13 · D 40 · E 29 · F 20. Это число источников для анализа, не приоритетов или готовых работ. Никого не просили заново собирать, устанавливать, запускать аппаратный тест, коммитить или публиковать. В [переносимых техниках](transferable-techniques.md) оставлены только адаптируемые принципы с гейтами D-host/GX и измерениями там, где они существовали.

[u]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/tree/4618885d51af913d13ec39c08fdf6164107ed415
[z]: https://github.com/zonehammer/Splatterhouse-recomp/tree/ac7c8f710766e3a64458b34f4ac3160e010554d9
[s]: https://github.com/mattfj10/splatterhouse-PC/tree/ed1d19a69863b8a484b366816c5806e8a25b1244
[laz]: https://github.com/VibePorter/Lazarus/blob/b7d1253d370dc90158a30d882d28b64347d218b7/docs/timeline.md
[gears]: https://github.com/StevensND/Gears-NX/blob/8927255487e20810844203e63d2d6ec4eac3bff6/docs/codegen-crash-fixes.md
[dante]: https://github.com/VasilkovND/dantes-inferno-nx/blob/fad1e7e0202c98425a6dc6d267d22f06b53f47f2/dante/CPU_OPTIMIZATION.md
[blume]: https://github.com/VibePorter/Blume/blob/88fe3c8ed9b8a85f4e10b49208a6b1626a0350fe/README.md#L80-L106
[dppc]: https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/ppc.h#L194-L245
[uio]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/blob/4618885d51af913d13ec39c08fdf6164107ed415/sdk/src/kernel/xboxkrnl/xboxkrnl_io.cpp#L937-L1036
[uevent]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/blob/4618885d51af913d13ec39c08fdf6164107ed415/sdk/src/system/xevent.cpp#L67-L105
[dunfix]: https://github.com/VibePorter/Dunwall/commit/f5e9f82032b8254ccef296039385ee140cfa6f87
[duntime]: https://github.com/VibePorter/Dunwall/blob/57e7125d73efb15f8e537c4eaf00588906850a16/docs/timeline.md
[dun2]: https://github.com/VibePorter/Dunwall/issues/2
[fnv]: https://github.com/CypherNoodle/FNV-NX/blob/5670d771eb68ce59c3bf583e7cff967e9b1d79b6/docs/fnv-v1.2-validation.md
[palfix]: https://github.com/VibePorter/Palaven/commit/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84
[palconf]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/docs/configuration.md#L172-L250
[uoff]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/commit/a362ebfb45de0d7ac8e960437c1566ee1e7f838e
[uon]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/commit/cbb77d8b019359e61268c7cb4e4c1ecea37f4dcb
[f3hov]: https://github.com/YottaImoto/F3NX/commit/ccf9e4ecf1c582a1e53be82e870239175e955474
[nox]: https://github.com/jorgespfear/NoXblivion/commit/140386f1b8bd0715f99c725875324eeb20b4e05f
[ucalls]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/blob/4618885d51af913d13ec39c08fdf6164107ed415/tools/call_reloads.py#L245-L352
[palio]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/sdk/src/system/xfile.cpp#L125-L138
[blumeq]: https://github.com/VibePorter/Blume/blob/88fe3c8ed9b8a85f4e10b49208a6b1626a0350fe/app/src/renut_engine/gpu/guest/command_buffers.cpp#L821-L893
[ures]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/blob/4618885d51af913d13ec39c08fdf6164107ed415/app/src/renut_engine/gpu/render/draw.cpp#L31003-L31086
[umbra]: https://github.com/VibePorter/Lazarus/blob/b7d1253d370dc90158a30d882d28b64347d218b7/app/me2_src/me2_occlusion.cpp#L681-L756
[view]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/app/me3_src/me3_occlusion_queries.cpp#L902-L930
[static]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/app/me3_src/me3_static_base.cpp#L191-L221
[pose]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/app/me3_src/me3_pose_native.cpp#L268-L344
[gc]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/app/me3_src/me3_gc_mark.cpp#L463-L503
[jobs]: https://github.com/VibePorter/Palaven/blob/c157da9e7bd2cf5982a7b92cf3c62ab3e631ea84/app/me3_src/me3_particles_parallel.cpp#L364-L413
[uaudio]: https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base/blob/4618885d51af913d13ec39c08fdf6164107ed415/sdk/src/audio/switch/switch_audio_system.cpp#L209-L236
