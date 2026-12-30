# Metalcomp NX · паттерны архитектуры

Это критерии для проектирования, не новый roadmap исполнения. [База методов](knowledge-base.md) · [Привязка к D](metalcomp-applicability.md). Фиксировать решения как ADR: точный контракт, допустимый fallback, что наблюдает результат, какой тест закрывает гейт, какой факт заставит изменить выбор.

## 1. Поздно менять дорого

| Решение | Как провести границу | Почему поздно дорого / чем подтвердить |
| --- | --- | --- |
| Guest ABI и адреса | Fixed-width guest state и explicit bus, `PPCContext*` отдельно от Horizon context. 32-bit EA, typed RAM/IO and BE, alias bounds; HLE/guest call identity и поколение executable map. | Изменение требует перегенерации C, новых hooks и baseline. H02 - ARM64 conformance, reached indirect/errors, Gekko FP/IRQ/ordered writes. [A02](knowledge-base.md#mkb-a02) · [A03](knowledge-base.md#mkb-a03). |
| Принадлежность runtime и часов | Один владелец guest state, event queue/alarms/IRQ, bounded host services; host workers публикуют результат, но не исполняют чужую guest continuation. Timebase/VI/audio/real actions independent from frame cap. | Иначе любые sleep/save/AI/timing glitches недетерминированы и трудно сверить оригинал. [A04](knowledge-base.md#mkb-a04) · [A05](knowledge-base.md#mkb-a05) · [G09](knowledge-base.md#mkb-g09). |
| Где заканчивается GX | Raw FIFO → typed GX state/events → backend packet incl ordered copy/PE and CPU observable spans; D3D эталон отдельно, no D3D emulation. Сохранять inline/display-list и mutation sequence. | При «портировании D3D» повторяется Windows-специфичная модель, а GP semantics и XFB теряются. [G01](knowledge-base.md#mkb-g01) · [G02](knowledge-base.md#mkb-g02). |
| Владение GPU ресурсом | CPU producer ≠ decoder ≠ GPU queue; immutable packet or owned ranges retained after encoding and to last fence. Guest address not identity, slot serial/generation prevents ABA. | Иначе поздний async read/lifetime приводит к blink, corruption и teardown faults без очевидной причины. [G05](knowledge-base.md#mkb-g05) · [G06](knowledge-base.md#mkb-g06) · [G08](knowledge-base.md#mkb-g08). |
| Shader program vs pipeline | Отделить структуру TEV от значений, compiler/entry/layout в stable identity; allow correct cold path; desktop seed optional. Pinned UAM/license check first. | Замена ключа после сотен recipes может тихо разломать весь bloom/alpha/fog либо запуск. [G03](knowledge-base.md#mkb-g03) · [G04](knowledge-base.md#mkb-g04) · [Q03](knowledge-base.md#mkb-q03). |
| Provenance и измерительный контракт | Allowlist per file and owner licence, exact input/artifacts and immutable saved baseline; game assets/captures local. Регистрировать first reached stop/compatibility/stale warnings. | Без этого нельзя воспроизвести расхождение, защищать лицензии и отличить реальные FPS. [A01](knowledge-base.md#mkb-a01) · [A06](knowledge-base.md#mkb-a06) · [X03](knowledge-base.md#mkb-x03). |

## 2. Предпочтительный порядок слоёв

1. **D host untouched.** Existing PC route and reproducible scripts used as reference, not a component of NX. Отдельные synthetic CPU bits и свой route trace. При несовпадении CPU clocks/FP/order остановить перенос до первого различия.
2. **Portable semantic core → Horizon services.** Tie first H02 proof to own generated AOT input; report stack/TLS/ISA and wait ownership. Begin explicit sequential semantics, not naive new threads or globally removed barriers.
3. **Сначала serial GX correctness на deko3d.** Recover CP/XF/BP + draw/copy packets in exact order. Fixtures: clear/triangle → texture/TLUT → alpha/depth → EFB→texture/CPU/XFB + PE events. Semantically complete first real interactive scene is distinct from synthetic clear, NRO, splash or title. Gaps PC D3D path get own reference expected values.
4. **Только затем fast path в доминирующей стадии.** Model: guest scheduled vs waiting → GX handoff/decode/encode → GPU busy/copy → displayed/new frame. Resource and fences needed even serial; optimization may skip an operation only if independent observable trace does not change.

**Почему не полный Aurora-адаптер сразу.** LM реально показывает native deko без создания Dawn graphics device, MP2 показывает Dawn Null с shadow-объектами. У D ни Aurora/WGPU, ни legacy GL front-end не являются точкой входа: подмена `gxb_*` после проверяемого GX seam меньше меняет за раз. Рассматривать отдельные reusable components с пофайловым разрешением и trace equivalence, а не навязывать Tint/Dawn/Plume. Старые NVK/GL времена нужны для comparator/рисков, не для переноса готового качества. [Сравнение семейств](gamecube-switch/architecture-comparison.md) · [MKB-X04](knowledge-base.md#mkb-x04).

## 3. Профилирование: какой прибор на какой вопрос

| Прибор | Использовать для | Не заключать |
| --- | --- | --- |
| `tools/host_qa.py`, Windows readback/trace, PDB/map | Уже есть для реальной последовательности X64: input, VI, AI, Present calls, pixels, first failure and save artifacts. | FPS устройства; GPU pre-Present staging означает картинку, не scanout; D CPU peek не oracle. |
| GDB + точное ELF/map и bounded counters | Exact AArch64 call site, registers/memory, raw order, crash stack, current flags, что реально вызвалось. | Замер FPS под остановленным debugger. |
| deko timestamps/fences + собственные trace phases | Различие GPU busy / queue / submit / acquire / fence; correlate CPU scheduled+wait, copy/draw counts. | Не прибавлять интервалы разных ядер как serial frame time; timestamp outlier на границе submit может включать idle. |
| SaltyNX / внешний capture, экранный FPS overlay | В разрешённом аппаратном сеансе trend/present, long frame, visually distinct rendered scene. Нужны baseline-ID и readings CPU/GPU/EMC. | Не считать duplicated/interpolated presents уникальной игрой или заменой внутреннему profiler. |
| Switch Frame Tap/autopilot и capture replay | Только проверенная рабочая связка/permit: выбранные frame captures, отчет без значительной instrumentation cost; emulator PC RenderDoc — GPU correctness и поиск стадии. | Нет обещания одновременно работающих модулей; emulator runs не физический Erista/Mariko test. |
| Dolphin trace/сравнение GX пикселей | Опорные GX/TEV/copy semantics с собственным диском, synthetic fixtures in Git. [ROTK DFF](gamecube-switch/projects/return-of-the-king-nx.md). | CPU/GPU frametimes Switch; идеальные pixels для всех форматов без отдельного теста. |

Reported clocks всегда readback (если доступен) или explicit unknown. Паспорт пишет cap, scene/camera/route, start/cold/warm, hardware & profile, internal EFB/output, NRO/ELF/map and trace cost. Один активный кандидат, requested/effective + fallback, сравнительный контроль повторить лишь при дрейфе условий. [Проектный протокол](../performance.md) и [реестр](../optimization-registry.md) главнее рекомендаций.

## 4. Автоматизация: узкие быстрые контроли до больших

- **Уже есть:** host verified fetch/build manifest (`tools/host_baseline.py`, lock), bounded isolated scenarios (`tools/host_qa.py`), CLI `tools/workspace.ps1`, тесты текущего host. При current task не запускались. Не приписывать им Switch deploy/readback.
- **Следом, если порт отдельно разрешён:** independent format/ABI synthetic tests, exact input gate, generated object/ELF import & architecture check, verify exact mapping/source hashes, compare ordered trace/pixel fixture with first diff, clocks/workload fingerprint. Смотреть подходы Palaven `check_switch_build.py`/MK `prof_report.py` как примеры интерфейса, не зависимости build. UI маркер one mechanism + safe fallback; сохранять единственный актуальный baseline and a candidate, отдельное тяжёлое regression после существенного результата.
- **После паритета:** тренирующие и holdout routes/own recipe coverage, versioned cache checks, crash/soak fixtures, log size/lost-event/callback guard; выдавать компактный machine-readable результат и ссылки на local receipts. Не автоматизировать скрытый доступ к Switch, не включать случайный OC, не писать на live GCI или чужой profile.

### Рекомендации к общим skills, без изменений пакетов

- **GameCube build/runtime:** шаблон `build → reached → gameplay → parity → performance`; версионируемый паспорт входа, CPU/REL reachability, separate observer fixtures; нет автоматического перехода к другому lifter/port при единичном сбое. Аналогичные гейты полезны другим AOT, но примеры ISA принадлежат конкретной платформе.
- **GameCube GPU:** включить ownership checklist `FIFO byte completion / queue fence / PE IRQ / XFB read / Present`, consumer census для копий, replay multi-frame with resource generations, разделить warm coverage и perf specialization. Xenos/NV2A skills могут использовать общий «писатель → наблюдатель → fence», но не регистры/форматы GX.
- **GameCube performance / прочие Switch:** один сохранённый совместимый baseline, actual clocks, profiler cost, measurement strength tags и явная диагностика coverage≠speed; контрольный CPU и GPU workload check обязателен. Быстрые тесты сохранять и не гонять полный набор на каждый флаг. Никаких названий сцен, функций, адресов, SHA или Windows workarounds Metalcomp в общем skill.
