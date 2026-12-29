# Test matrix

| ID | Сценарий | Критерий | Текущее состояние |
| --- | --- | --- | --- |
| S01 | Офлайн preflight / dry-run / self-test | Только чтение, явное состояние, fail-closed | Проверено CLI; см. [сборку](build.md) |
| S02 | Изоляция Git и private config | Нет enclosing index; private paths, данные, артефакты и refs не добавляются | Проверено CLI и Git ignore |
| H01 | Вход GameCube DOL или Xbox XBE | Точная ревизия, owned input hash, неверный регион отклонён | NOT RUN |
| H02 | ARM64/runtime parity | Гостевое состояние, indirect, flags/FP, threading, память/ошибки | NOT RUN |
| H03 | deko3d shaders/resources | Эталонный кадр, depth/stencil, texture/copy/UI, cold/warm/corrupt | NOT RUN |
| N01 | Первый запуск и нормальное меню | Доказан NRO/ELF/map; реальный ввод, изображение, аудио, выход | NOT RUN |
| N02 | Кампания: первый уровень и переход | New Game, вход, бой, AI/физика, цель, переход | NOT RUN |
| N03 | Тяжёлый бой/плотный обзор | Поведение этих сцен, оба stock-профиля 30/60 | NOT RUN |
| N04 | Checkpoint, save/load, порча/обрыв | Восстановление/совместимость, отдельный QA профиль | NOT RUN |
| N05 | FMV и realtime cinematic → gameplay | Полный A/V, HUD, состояние, frame pacing | NOT RUN |
| N06 | Местный split-screen (если входит в доказанный scope) | Реальные доп. контроллеры, UI и parity; нагрузка отдельной строкой | NOT RUN |
| N07 | HOME/резюмирование, сон, HID reconnect | Нет потери ввода, звука, saves; сохранение состояния | NOT RUN |
| N08 | Отчёты и перфоманс на Lite/Mariko и Erista | Телеметрия, clock readback; handheld и docked где применимо; loss, A/B и no silent fallback | NOT RUN |
| R01 | Чистый checkout → сборка → установка | Ни зависимости от донора, ни прежних кэшей/артефактов | NOT RUN |

Каждый маршрут уточнить после выбора версии: записать штатную точку входа, условия начала/завершения, ввод, fixture/seed, снимок HUD/камеры, ожидаемое событие, constraints. Прямой прыжок из QA меню применять только после проверки оригинальной логики входа; не заменять тест естественного перехода и не менять пользовательский save. Сценарии, требующие нескольких контроллеров/устройств, явно помечать.

**Automation.** Сейчас только [офлайн команды](build.md). Для будущего sys-autopilot-plus проверь конфигурацию проекта и свежее разрешение до любых запросов. Exact artifact/readback, отдельный QA профиль, право владения PID, bounded readiness, один capture и pull, валидатор и сценарный прогресс. После RST первый read-only reconnect через 30 с, последующие ограниченные 30/60 с, никогда не повторять неизвестного результата запись. Без доступа владелец запускает вручную и сохраняет локальный отчёт. Без standby/polling/discovery вне разрешённого окна.
