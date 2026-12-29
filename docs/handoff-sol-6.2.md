# Sol 6.2 · Metalcomp NX · передача технического решения

**Обновление после передачи:** вход GM5E7D rev 0 и точный DOL подтверждены. Согласованные компоненты P0/P1 для Windows baseline и команды QA теперь в [Windows host reference](host-baseline.md). Ниже сохраняется исходная техническая передача, включая шаги P2–P8. [Узкий PC follow-up](host-baseline.md#targeted-gameplay-follow-up) подтверждает in-session checkpoint и движение/захват вражеской цели, но не естественный переход, продолжение с GCI после завершённой миссии или реакцию на попадание. Для будущего N02/N04 фиксировать эти случаи отдельно; не переносить Windows teardown, не объявлять источник intermittent Bink cadence до захвата сбойного окна.

**Начать с P0 и P1.** Дата решения 2026-12-29. Основа инфраструктуры `081a8a46ea4b957586b6d6d5f589ef9313b63c9c`. [Аудит](donor-audit.md) объясняет выбор, [реестр](donor-refs.md) содержит полные SHA. Повторный аудит всех форков для начала не нужен. При смене пина проверить только дельту, лицензию, точку сопряжения и затронутые тесты.

## Исходная точка

- **D** — [matheussvml/Metal-Arms-Recompiled](https://github.com/matheussvml/Metal-Arms-Recompiled/tree/782354560c177fbccc4306b04dd25540c52fe1db) @ `782354560c177fbccc4306b04dd25540c52fe1db`. Брать за основу для проверки только инструментальную часть с установленным происхождением. Сравнение [тег → HEAD](https://github.com/matheussvml/Metal-Arms-Recompiled/compare/dde7f28d96166f681fe3d728c07fd40c5d698c0f...782354560c177fbccc4306b04dd25540c52fe1db) меняет лишь launcher metadata. Цель GM5E7D USA, SHA-1 DOL `b01e7602f08f26219cda00bbfcee7985155821c2`, entry `0x80003154`. Это ожидаемые значения, своей ревизии в проекте пока нет.
- **E в резерве** — Original Xbox x86 → статический C/C++ → AArch64. Scrapcomp NX и kit доступны только для изучения. Использовать текущие ревизии инструментов из аудита как отправные точки проверки. Соседние проекты не участвуют в сборке. Из source-портов нет разрешённых к cherry-pick коммитов. У Xbox Bridge нет роли в пути исполнения.
- Только Switch 1 Erista/Mariko, Horizon OS, devkitA64/libnx/deko3d. Не включать D3D, DXVK, Vulkan, OpenGL, Rosetta, Wine либо PPC/x86 JIT/интерпретатор в runtime NX. Отдельно учитывать DSP-интерпретатор, скриптовую VM и декодер GX.
- На момент передачи нет private config, подтверждённого входа, lock на интеграцию, сборки NRO, разрешения на устройство или результатов игры. Инфраструктурный CLI сохраняет прежний контракт. Не выдавать dry-run за исполнение. AGENTS.md и локальные правила остаются в силе.

Первые команды из корня проекта только читают состояние и выполняют офлайн-проверку.

~~~powershell
rtk git status -sb
rtk proxy pwsh -NoProfile -File tools/workspace.ps1 status
rtk proxy pwsh -NoProfile -File tools/workspace.ps1 test
~~~

## Последовательность небольших изменений

P0–P8 — предложенные отдельные коммиты, сами изменения не созданы. Имена новых файлов проектные. Сначала выполнить узкие проверки. Массовую генерацию и расширение поддержки сцен отложить до решения по H01–H03. Для каждой пробы записывать версии инструментов, вход, параметры, результат и первый расходящийся факт.

### P0 · Идентификация единственного входа

- `tools/workspace.ps1`, новые `tools/gc/identify.py` и `tests/gc/test_identify.py`. Не менять существующий dry-run. Ввести отдельную офлайн-проверку. Использовать существующие `game.platform=gamecube`, `game.input` через игнорируемый `config/workspace.local.json`. При отсутствии входа можно написать тесты парсера заголовков и отрицательные сценарии.
- Прочитать ID6, disc number, revision, GC magic, BE offset DOL, границы 7 text + 11 data, BSS и entry. Учитывать CISO mapping отдельно от хеша контейнера. Начать с ISO/GCM. До реализации корректного reader прочие контейнеры отклонять явно. Использовать границы [gc_extract.py](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/tools/gc_extract.py#L81-L92) для сопоставимого хеша. Считать SHA-256 исходного контейнера и DOL, сверить ожидаемый SHA-1 DOL и entry. Запретить выход секций за файл и гостевую память. Оригинал только для чтения, не дублировать диск.
- Отчёт `reports/input/<id>.json` только локально. Отрицательные тесты — другой регион, тот же ID с другим DOL, усечённый заголовок, переполнение диапазона, неверный CISO block, отсутствующий вход. При отказе нет генерации. H01 требует реальную положительную проверку.

### P1 · Состав исходников и инструментов

- Новый `tools/dependencies.lock.json`, `tools/verify_sources.py` и тест отказа при несовпадении SHA. `config/*` уже игнорируется, поэтому публичный lock хранить под tools. Для каждого входа URL, commit, путь, SHA-256 исходника/патча/результата, лицензия, причина включения. До первого импорта — согласованная совместимая лицензия затрагиваемых файлов, привязка notices и изменений согласно [инвентарю](../LICENSES/README.md). Не менять лицензию проекта автоматически.
- Проверять по очереди `recomp/gen.py`, `runtime/ppc.h`, `runtime/host.c`, затем `runtime/gx/gx_internal.h`, `gx_fifo.c`, `gx_tex.c`. Не копировать дерево D. Таблицы symbols/hle и derived metadata изолировать до решения об их происхождении. Ресурсы, код игры, generated, ROM, .dsy, artwork, SDK, готовые библиотеки и релизный zip не входят в публичный набор. Преобразование пользовательского DOL выполняется только локально.
- Снимок для проверки свежести — [deko3d HEAD](https://github.com/devkitPro/deko3d/tree/373bfd43d8b2d805fa2eb7d406dbb823032df958) `373bfd43d8b2d805fa2eb7d406dbb823032df958`, [v0.5.0](https://github.com/devkitPro/deko3d/tree/5cc144dcf5606fbcd78430f6c62923546e5f9cf4), [libnx HEAD](https://github.com/switchbrew/libnx/tree/846b36ed45ee65afaafc683edc77cb115b58c689) `846b36ed45ee65afaafc683edc77cb115b58c689`, [v4.12.0](https://github.com/switchbrew/libnx/tree/7644c9b26099aa2d2145bc72a21ee24190e92085), [UAM v1.1.0, лицензия с исключением mesa-imported](https://github.com/devkitPro/uam/blob/5a5afc2bae8b55409ab36ba45be63fcb73f68993/LICENSE) `5a5afc2bae8b55409ab36ba45be63fcb73f68993`. У UAM latest Release API указывал v1.0.0, тег v1.1.0 существует. Выбирать совместимый набор по headers, фактическим архивам, линковке и записи в manifest. Не подменять installed package версией HEAD.
- Выход — разрешённый пофайловый список либо перечень исключений. Если права ещё не определены, делать только свой независимый P0 и синтетические проверки, без вендоринга и без зависимости от приватной папки исследования.

Для P1 сверены исходные байты шести файлов по Git blob ID в указанном дереве D. В таблице — SHA-256 содержимого с исходными LF. Если значения расходятся, проверить версию и окончания строк, остановить импорт до выяснения. Таблица не является разрешением на перенос.

| Путь в D | SHA-256 | Что отделить |
| --- | --- | --- |
| `recomp/gen.py` | `f68a351938591acd2c9c715af90aea116484da5cd220d609a987771f51f66dd4` | Генерация на ПК, без результатов в Git |
| `runtime/ppc.h` | `2b1270c08a4e715a66a84aa90702fb8ef5c3f44c2ad516aed6730203f4223d36` | Семантика PPC, преобразования BE и MMIO |
| `runtime/host.c` | `45db85271a3dc320f901667c30877a452f2f072b8cd65c8dbf5e32180581f457` | Таблица вызовов и ошибки отдельно от загрузки диска |
| `runtime/gx/gx_internal.h` | `e22e08eee6554c0ea16b3fc2ed938858cbe24ffbad9d3a3d152b5e7c693ebc56` | GXVertex и граница backend без rt.h |
| `runtime/gx/gx_fifo.c` | `49cd83ed3aa660fdbdc871f5e7a6a62ecefad75ec219aa3b930051595d63ed30` | Декодер отдельно от Win32 events и потока |
| `runtime/gx/gx_tex.c` | `1703e0469cf0c574f32161f421369f147ffdc8ff37bc97e886582c84d417d728` | Pure CPU decode и тесты TLUT |

### P2 · Минимальный переносимый ABI

- Новые `src/cpu/ppc_port.h`, `tests/cpu/ppc_vectors.c`, `cmake/targets/host.cmake` и `cmake/targets/switch.cmake`. [Точка старта](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/ppc.h#L67-L95) и [эмиттер](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/recomp/gen.py#L388-L410). Не предполагать 32-битный long. Закрыть пять уже воспроизведённых ошибок MSVC из аудита, отдельно `_umul128` для часов. Использовать фиксированные типы и memcpy + bswap для невыравненных BE, явный порядок двух MMIO read32, типобезопасный XF float. Проверять EA до маскирования. Исключить UB сдвига на 32 и clz(0).
- Сравнить независимые ожидаемые ответы и host O0/O2, затем собрать AArch64 объект и отдельный минимальный ELF. Проверить readelf, дизассемблером реальные load/bswap, символы и unresolved. asm-проба аудита не заменяет эти шаги. Векторы — края MEM1, переход страницы, физический/кэшированный alias, BE64, unordered FP, ±0, NaN, carry/overflow, GQR saturate, PSQ W, CR/LR/CTR. Начать без fast-math и FP contraction. Фиксировать каждый случай расхождения. Исполнение на ARM отмечать отдельно от cross-compile.

### P3 · Воспроизводимая генерация и headless CPU

- `tools/gc/generate.py`, `src/cpu/dispatch.c`, `tests/cpu/replay.c` и `generated/gc/<input-id>/`. Использовать только допущенную часть D. Ключ генерации включает DOL, разметку и HLE, генератор, параметры, ABI, компилятор и флаги. Начать с малой выборки по образцу [test_core](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/tests/test_core.c#L290-L304). Не запускать донорские build scripts. Перечень файлов брать из свежего manifest, не glob. Сохранять коды ошибок компилятора. Запретить линковку `test_stubs.c` в игровой target.
- Валидировать все границы, branch targets, HLE и таблицу entry. Протоколировать first reached unknown с PC, LR, CTR, потоком, фазой, guest/host stack и опкодом. Отдельные счётчики static/reached. Сравнить состояние, упорядоченные записи и поведение непрямого пути с эталоном. Не перезапускать частично исполненную инструкцию. Допуск H02 требует исполнения, а не только сборки.

### P4 · Планировщик, диск и сервисы

- `src/runtime/{scheduler,clock,mmio,disc,card}.c` и `src/platform/{host,switch}/`. Разорвать Win32-зависимости [sched](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/sched.c), [DVD](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/hle_dvd.c), [CARD](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/hle_card.c). Начать с одного владельца PPC, стековых контекстов или явных продолжений с теми же yield, тестов приоритетов, alarm, callback и блокировок. Сохранить guest stack отдельно от host stack, измерить high-water и watchdog. Порядок событий через монотонную TB 40,5 MHz. [VI 60000/1001](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/mmio.c#L125-L166) не заменять частотой дисплея.
- Проверить загрузку FST/MST, короткое чтение, callbacks, смену уровня, создание и повторное чтение GCI в изолированном QA-слоте. При недоступной записи сохранить старое состояние. `src/platform/switch/input.c` — HID, four-channel mapping, analog trigger policy, reconnect, остановка rumble на HOME, выходе и потере устройства. Сценарии B #90 полезны для проверок поведения.

### P5 · Аудио и FMV

- `src/audio/{dsp_adapter,ai_ring}.c`, `src/platform/switch/audio.c`, `tests/audio/timeline.c`. Не подключать DSP до решения P1. Проверять mailbox → ARAM/DMA → PCM 32 kHz, порядок байтов, пересэмплирование только там, где требует выход, счётчики ring fill, underrun/overrun и drift. Отдельная задача DSP с измеренной стоимостью и проверенными atomics. При невозможности разрешённого DSP проверить самостоятельную реализацию нужной семантики, не отключать звук для прохождения.
- Оставить оригинальный игровой путь Bink, `MA_SKIP_MOVIES` выключен. Проверить лого, intro, ролик загрузки, realtime cinematic и переход в gameplay со звуком. B #95 использовать только как гипотезу о стоимости масштабирования.

### P6 · Контракт GX

- `src/gx/{fifo,state,texture,replay}.c` и `src/gx/backend.h`. Стык [gx_internal.h](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/gx/gx_internal.h#L50-L66). Разделить данные GX и зависимости от генерируемого PPC. Зафиксировать примитивы, индексы, CP/XF/BP, TEV key, версии texture/TLUT, источник и назначение copy, PE и связь с VI. Запись настоящей сцены только локально, в публичных тестах — собственный синтетический поток.
- Воспроизвести индексированный треугольник, alpha/depth, paletted texture, EFB → texture → HUD → XFB. Проверить заданный порядок PE_DONE/token, dirty state и изменения за границей первых 4 KiB копии. Не игнорировать unknown opcode, не заменять текстуру белой и чтение EFB нулём. Каждый отказ содержит offset, состояние и кадр. Первая настоящая запись — переход на титул со штатной загрузкой.

### P7 · Только deko3d

- `src/gpu/deko/{device,draw,resources,copy,present}.cpp`, `src/gpu/tev/{key,emit}.cpp`, `src/gpu/shader_cache.cpp`. От [gxb_draw](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/gx/gx_fifo.c#L245-L291) и [BP copy](https://github.com/matheussvml/Metal-Arms-Recompiled/blob/782354560c177fbccc4306b04dd25540c52fe1db/runtime/gx/gx_fifo.c#L337-L346) к [API deko3d](https://github.com/devkitPro/deko3d/blob/373bfd43d8b2d805fa2eb7d406dbb823032df958/include/deko3d.h#L1266-L1342). Сначала один serial replay и reference readback. Затем bounded upload ring и retirement по fence, явные barriers для RT → sample, submit, acquire, present. CPU-доставка PE и фактическое завершение GPU учитываются раздельно.
- Проверить clip/depth, cull и winding, blend/alpha, sampler, TEV indirect, copy clear и XFB. Ключ шейдера включает версию генератора, stage, всё влияющее состояние, ABI и UAM. Тесты cold/warm/corrupt, неизвестная комбинация должна проходить реальный путь генерации или явно останавливать кадр. Проверять отсутствие обязательного PC seed. H03 требует кадр из собственной игры и сравнение с эталоном, включая HUD и depth/copy. Если для него нужен тестовый NRO, вынести минимальную упаковку P8 вперёд. До разрешения устройства оставить аппаратную часть открытой.

### P8 · Приёмка узкого пути и решение о расширении

- `tools/package_switch.py`, `src/platform/switch/{main,diagnostics}.c`, `tests/manifest/`. Раздельные build dirs. Одной командой из чистого checkout получить `metalcomp-nx.nro`, согласованные ELF/map и manifest с SHA-256 всех артефактов, input ID, compiler/flags, lock, списком HLE и достигнутых отказов. Проверить архитектуру ELF, отсутствие заглушек и desktop renderer, фактические символы и шейдерный путь.
- Диагностика Start/Stop, Mark, сохранить отчёт на SD, лимиты и потери. [N01–N08](test-matrix.md) только в разрешённой сессии. Первый маршрут — запуск → профиль → Start Adventure → Seal the Mines/WEDMmines01 → движение и бой → цель → естественный переход к WEDMmines02 → checkpoint/reload. Далее тяжёлый бой, транспорт, split-screen, сон и возврат. Прямая подмена MA_LEVEL не доказывает переход.
- Фиксировать кадры симуляции, VI, подготовку, показ и пропуски независимо. При 30 FPS не пропускать физику, AI, DSP, обратные вызовы и необходимые EFB-копии. Отдельно сравнить реальное время мира и ввод с эталоном на длинном интервале для 59,94 и целевых 60. Бюджеты 33,333 и 16,667 мс. Разницу номинального NTSC и целевого present согласовать по измерениям, без ускорения гостевых часов и без автоматического зачёта 59,94 за 60.
- Следовать [performance](performance.md) и [реестру](optimization-registry.md). Один механизм, совместимый сохранённый контроль, actual CPU/GPU/EMC, p95/p99, misses, GPU timestamps, audio drift, work counts. Отдельные Erista/Mariko и доступные режимы. Без OC в зачёте.

## Когда остановиться или сменить направление

**Проход к расширению D** требует H01, разрешённого и воспроизводимого состава, H02 без guest CPU fallback, H03 на реальном пути, результатов согласования времени и работы аудио. Отдельно фиксировать то, что ещё не проверено. Первый кадр не закрывает N02, N08 или R01.

**Возврат к E** только если объективно недоступна совместимая собственная версия GC при наличии допустимого Xbox-входа, невозможно выделить необходимый публичный набор с подтверждёнными правами или воспроизводимая техническая проба выявила неустранимую зависимость от CPU-эмуляции, другого GPU API либо несовместимый бюджет с сохранением поведения. Сначала зафиксировать вход, отклонённое условие, лог, проверенные варианты устранения и решение в current-state. Одна ошибка компиляции, отсутствие private config сейчас или отсутствие HW-сессии не доказывают непригодность D. E начинает с собственного H01 для XBE. Никакого fallback на source drop.


## Будущая задача владельца: выбор/пропуск миссий

После принятия PC baseline сначала спроектировать внутриигровой диагностический выбор сцены. Источник каталога — проверенные штатные маршруты именно GM5E7D rev 0 и реально достигнутые стадии; не предлагать тестовую Generic (0) и не смешивать 43–56 арен с кампаниями 1–42. До появления интерфейса проверять допустимые ID узким `MA_LEVEL` из донора только в изолированном QA-профиле. Каждый прямой вход явно маркирует принуждение и сохраняет requested и actual stage; это не подтверждает естественный переход, правильный инвентарь или состояние скриптов.

Отдельно согласовать опциональный режим для игрока: тренировка/повтор не меняет живую карточку по умолчанию, а намеренный skip применяет только явно выбранную политику прогрессии после проверки инвентаря, checkpoint, mission flags, целей, загрузки и восстановления. Недопустимый этап/отсутствие нужного состояния — явный отказ без записи. По умолчанию обычная кампания, её скрипты/порядок и сохранения не меняются. Текущий PC baseline не модифицировать ради этой функции. Критерии — M01 в [матрице](test-matrix.md).
