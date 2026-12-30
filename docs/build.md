# Локальная инфраструктура и сборка

**Узкие пробы архитектуры.** [Команды и границы доказательства](architecture-review.md) для проверки Loader.rel по существующим логам, одного сгенерированного AArch64 объекта, отдельного синтетического линка deko3d и DKSH. Не требуется полноценный Switch backend. Результаты остаются локальными.

**Windows x86-64 / D3D11:** отдельная [инструкция воспроизводимой host-сборки](host-baseline.md). Старый workspace CLI ниже остаётся scaffold-only; для реального диагностического пакета см. отдельную команду.

<a id="diagnostic-nro"></a>
## Диагностический ARM64 NRO

Требуются установленный open-source devkitPro/devkitA64 с libnx, **нативный
Windows Python 3.13**, проверенный локальный кэш Route D из [host](host-baseline.md)
и собственная сырая GM5E7D rev 0 ISO/GCM. Сборка офлайн, 20 GiB preflight, исходный
ISO и Windows reference не копируются и не меняются. Импорты из references не используются.

~~~powershell
$python = "$env:USERPROFILE/AppData/Local/Programs/Python/Python313/python.exe"
$disc = 'original/Metal Arms - Glitch in the System (USA).iso'
& $python -X utf8 -B tools/nx/build.py --disc $disc --devkitpro C:/devkitPro --jobs 3
~~~

Результат: ignored build/nx/diagnostic/metalcomp-nx.nro с соответствующими ELF,
map и manifest.json. Для узкого этапа есть --compile-only. Генерация D и
объекты проверяются по входам; повторная сборка переиспользует неизменившиеся TU.
В первом диагностическом варианте RAM bus вынесен из горячих сгенерированных
функций, чтобы сократить время отладки сборки. Это не профиль FPS.

**Только когда владелец решит проверить на Switch:** помести NRO в
**sdmc:/switch/metalcomp-nx/metalcomp-nx.nro**, собственный образ без изменений
в **sdmc:/switch/metalcomp-nx/game/game.iso**. Открой hbmenu в режиме приложения
с полной памятью (title override, не Album). Приложение выведет ID сборки, стадии
проверки ISO/DOL и загрузки гостя; полный SHA ISO с SD занимает время, прогресс
виден на экране. При остановке сохрани **sdmc:/switch/metalcomp-nx/logs/last-boot.log**
и фото экрана. Следующий запуск перезапишет этот журнал. Выход по **+**. Каталог
saves создаётся, но CARD и сохранения ещё не работают.

Это диагностика старта, не игра: нет игрового GX/deko3d backend, аудиовыхода
и управления. Целевое исполнение, реальные точки остановки и производительность
ещё не проверены. Для локальной проверки helpers и того же ISO-загрузчика
используй tools/nx/test_runtime.py --disc <ISO> с установленными Windows LLVM/MSVC.

## Старый workspace CLI

PowerShell 7.4+ и Git (для проверки Git). Запусти из корня проекта metalcomp-nx на Windows:

~~~powershell
pwsh -NoProfile -File tools/workspace.ps1 status
pwsh -NoProfile -File tools/workspace.ps1 build
pwsh -NoProfile -File tools/workspace.ps1 test
pwsh -NoProfile -File tools/workspace.ps1 deploy
~~~

Status показывает отсутствие конфигурации/входа, кандидата devkitPro, наличие host-команд, свободное место и только признак конфигурации optional sysmodule. Не раскрывает IP, значения токенов или приватные пути. Build/deploy по умолчанию сухие; -Execute возвращает ошибку, а не имитирует сборку или подключение. Test запускает офлайн самопроверку, Git check-ignore и локальные ссылки. Никаких запросов к консоли, сетевых загрузок, инсталляций, компиляции или записи артефактов на этом этапе.

Единственный приватный конфиг: config/workspace.local.json, при необходимости создать из [примера](../config/workspace.example.json). До следующего этапа его не нужно создавать. game.platform допускает null, gamecube или xbox-original. Для будущего запуска game.input — относительный к корню проекта либо абсолютный путь к единственной своей копии (образ или каталог с данными); CLI проверяет только существование, не регион и не содержимое. После выбора получить SHA исходного образа/исполняемого файла без копии дерева. Если единственный экземпляр уже существует за пределами проекта, ссылаться на него приватным путём и не переносить. tools.devkitPro — необязательный Windows-путь, при отсутствии проверяется окружение и C:\devkitPro. Наличие файлов SDK не доказывает рабочую сборку. switch.host/port/authTokenEnv опциональны: не угадывать IP, credentials или автоматически использовать конфиг другого проекта. authTokenEnv — имя переменной, не значение.

Для будущего build: проверять ожидаемый объём на реальном томе назначения и минимум 20 GiB запаса; больше — если смета выше. CLI 20-GiB preflight смотрит только на том проекта. Аварийно закрывать операции при недоступном диске или нехватке. Не разархивировать/генерировать до проверки. Не копировать всё дерево для тестов; разрешены только минимально необходимые производные в ignored местах с зафиксированной идентичностью и без записи в исходные данные.

После выбора платформы проверить и закрепить совместимые версии открытых devkitA64, libnx, deko3d, генератора и шейдерных инструментов; не устанавливать SDK правообладателей. Выбираем минимальный затронутый target, host и Switch builds раздельны, инкрементальные outputs переиспользуются при неизменной идентичности. Ожидаемые артефакты: metalcomp-nx.nro (+ metalcomp-nx.elf / metalcomp-nx.map) и манифест с commit/input/toolchain/ABI/config/артефактами, identity renderer deko3d only и список reached failures. Будущая проверка чистого checkout запускает задокументированную команду и обязана работать без references, sibling checkout, PC prewarm, локальных shader seeds и прежнего generated.

<a id="m0-nx-receipt"></a>
## M0 · отдельный offline паспорт NX

`tools/nx/manifest.py verify --manifest <path>` проверяет локальный манифест v1, не исполняя перечисленные в нём команды. Есть стадии `partial_compile` (ABI диагностический, без package artifacts) и `full_package` (ABI v1, ELF/map/NRO + DKSH и сверка фактического линка). Ничего не скачивается, не компилируется и не меняется при `verify`. Ошибка даётся в JSON с кодом и ненулевым exit. Файлы манифеста привязаны к корневым именам `project/work/sdk/python`, по размеру и SHA. Произвольные host/references inputs, выход относительного пути из корня, несовместимые флаги, чужой input, stale generated и изменённый link graph не принимаются.

Экспериментальная команда генерирует только локальные C и два узких AArch64 объекта в двух чистых слотах `build/nx-m0/`. Для неё нужен native Windows Python 3.13.12, установленный devkitPro, уже gated кэш проверенных Route D файлов и единственный собственный raw GM5E7D ISO. Перед запуском проверяется 20 GiB; host build и host generated директории независимы. Не выдавать это за R01, выполнение Gekko или готовый игровой стек.

~~~powershell
rtk proxy $python -X utf8 -B tools/probe_nx.py --m0-repro --devkitpro C:/devkitPro
rtk proxy $python -X utf8 -B tools/nx/manifest.py verify --manifest build/nx-m0/<слот-A>/manifest.json --devkitpro C:/devkitPro
~~~

При отсутствии локальной настройки передай `--disc $disc` обеим командам; угаданный путь к игре не используется. `<слот-A>` печатается первой командой. При равном graph из B остаются только manifest и команды рядом с A, при несовпадении сохраняются обе рабочие папки и первый diff. Дополнительный локальный отчёт `docs/reports/2026-12-29-m0-s1-s2.md` объясняет ограничения. Эти команды не создают пакет. [Задание M1](handoff-sol-6.2.md) включает минимум BR-02 и отдельный промежуточный линк. Полный игровой пакет проверять только при фактической интеграции.
