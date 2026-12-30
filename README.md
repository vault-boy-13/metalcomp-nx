# Metalcomp NX

Unofficial native porting project for **Metal Arms: Glitch in the System** on Nintendo Switch 1 (Erista / Mariko).

**Status: early native Switch bring-up.** The ARM64/deko3d build reaches the original main menu and Hero Training on Ryubing. A physical Switch launch and original title menu were verified on 30 December 2026; performance is very poor and visible white pixel artifacts remain. This is not a playable release. The pinned Windows x86-64 reference is separate.

## Goals

- Native ARM64; no emulation of the original game CPU.
- deko3d graphics only on Switch.
- Sustained 60 FPS at stock clocks as the target; stable 30 FPS as the minimum acceptance goal. Neither has been demonstrated.
- Preserve gameplay, physics, AI, audio and saves.
- Reproducible source-based build requiring the player's own copy of the game.

## Getting started

This is not a playable Switch release. The separate [Windows host reference](docs/host-baseline.md) documents the pinned source build and QA from your own disc. See the [separate diagnostic NRO build](docs/build.md#diagnostic-nro); the old workspace CLI remains inspection-only.

See [build instructions](docs/build.md), [current state](docs/current-state.md), [roadmap](docs/roadmap.md) and [donor audit](docs/donor-audit.md).

## Copyright and disclaimer

**Original game.** Metal Arms: Glitch in the System was developed by Swingin' Ape Studios, Inc. and released in 2003. The [original Xbox manual (printed pages 31–34)](https://mktplassets.xbox.com/NR/rdonlyres/25A867DC-599A-40A8-92BF-643FFA2EBCC6/0/MA_English.pdf#page=18) credits Sierra Entertainment and Vivendi Universal. Its copyright notices identify Sierra Entertainment, Inc. (2003) and attribute certain elements to Swingin' Ape Studios, Inc. (2000–2003). It also acknowledges Bink Video from RAD Game Tools. These are historical credits, not a determination of present-day IP ownership.

All rights to the original game, its name, characters, artwork, images, source and executable code, music, sound effects and other materials remain with their respective rights holders. Nintendo, Nintendo Switch and Nintendo GameCube are Nintendo trademarks. Xbox and Microsoft are trademarks of the Microsoft group of companies. Other names and marks belong to their respective owners.

**Independent fan project.** Metalcomp NX is an unofficial research and compatibility project. It is not affiliated with, sponsored, approved or endorsed by Nintendo, Microsoft, the original developers or publishers, or any of the game's rights holders. Product names are used only to identify the original title and compatible hardware. The project does not use official branding or logos.

**Distribution.** Future builds require your own lawfully obtained copy of the original game. This repository does not distribute original game source code, XBE or DOL executables, ISO/disc images, game assets, generated game code, keys, proprietary SDKs, system firmware or prebuilt NROs. It grants no rights to the original materials; this disclaimer is not a substitute for any applicable permissions or licence terms.

Project-authored infrastructure and any future third-party components have separate licensing considerations. There is no blanket licence grant covering all original contributions. See the [third-party notices](THIRD_PARTY_NOTICES.md) and [licence inventory](LICENSES/README.md).

## Русский

Metalcomp NX — подготовка неофициального нативного ARM64-порта игры Metal Arms: Glitch in the System на Nintendo Switch первого поколения. Рендерер deko3d. Цели на штатных частотах: устойчивые 60 FPS, минимум 30 FPS; это цели, не результаты.

Выбрана версия GameCube USA GM5E7D rev 0. Для проверки есть отдельная [команда Windows-сборки из своего диска](docs/host-baseline.md); локальная сборка NRO доходит до Hero Training в Ryubing; запуск и главное меню на физической Switch подтверждены. Производительность крайне низкая, есть белые точки; играбельность и целевые FPS не подтверждены. [Начать с документации](AGENTS.md) · [Команды](docs/build.md) · [Состояние](docs/current-state.md).

### Авторские права и статус проекта

Игра Metal Arms: Glitch in the System разработана Swingin' Ape Studios, Inc. и выпущена в 2003 году. В оригинальном руководстве Xbox указаны Sierra Entertainment и Vivendi Universal, исторические уведомления об авторских правах Sierra Entertainment, Inc. (2003), Swingin' Ape Studios, Inc. (отдельные элементы, 2000–2003) и Bink Video от RAD Game Tools. Текущее распределение прав на IP этим не устанавливается. Права на игру, её название, персонажей, изображения, код, музыку и остальные материалы остаются у соответствующих правообладателей.

Nintendo, Nintendo Switch и Nintendo GameCube — товарные знаки Nintendo; Xbox и Microsoft — товарные знаки группы компаний Microsoft. Metalcomp NX — независимый неофициальный фанатский проект, не связанный с этими компаниями, авторами, издателями или правообладателями игры и не заявляющий об их одобрении. Названия используются исключительно для обозначения игры и совместимого оборудования, без официальной символики.

Для будущей сборки потребуется собственная законно полученная копия игры. Проект не распространяет исходники оригинальной игры, XBE/DOL/ISO, игровые ресурсы, сгенерированный игровой код, проприетарные SDK, ключи, прошивки и готовые NRO. Уведомление не предоставляет права на исходные материалы и не заменяет необходимые разрешения. Лицензии инфраструктуры и будущих сторонних компонентов рассматриваются отдельно; единого лицензионного гранта нет.
