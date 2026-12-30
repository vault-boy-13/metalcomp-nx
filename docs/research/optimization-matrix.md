# Metalcomp NX · матрица оптимизаций и решений

**46 уникальных карточек**, одна основная стадия на карточку. [Полные паспорта](knowledge-base.md) · [Привязка к D](metalcomp-applicability.md). Это очередь проектных решений, не backlog реализации и не реестр shipped optimization. Стоимость/риск Н/С/В см. [рубрику](knowledge-base.md). Не планировать исполнение B/R без доказанного гейта; числа доноров не складывать.

## Заранее: фиксировать контракт

| Карточка | Что должно быть истинно | Цена/риск |
| --- | --- | --- |
| [MKB-A01](knowledge-base.md#mkb-a01) Сборка · идентичность входа и результата | Точный вход/repro build • уже есть Windows | Н/Н |
| [MKB-A02](knowledge-base.md#mkb-a02) AOT · покрытие и явный отказ | Достигнутые вызовы и HLE • обязателен | С/В |
| [MKB-A03](knowledge-base.md#mkb-a03) Guest ABI · Gekko и память | Gekko host→A64 conformance • блокер | В/В |
| [MKB-A04](knowledge-base.md#mkb-a04) Runtime · один владелец, scheduler и события | Режим владелец/IRQ • блокер | В/В |
| [MKB-A05](knowledge-base.md#mkb-a05) Timing · несвязанные шкалы кадров | Симуляция и пропуск deadline • обязателен | С/В |
| [MKB-A06](knowledge-base.md#mkb-a06) Диагностика · workload и совместимый baseline | Паспорт и контроль • первый день | С/Н |
| [MKB-A07](knowledge-base.md#mkb-a07) Память · инвентарь владения и пределов | Память/lifetime ledger • первый день | Н/С |

## При первой реализации NX backend

| Карточка | Что должно быть истинно | Цена/риск |
| --- | --- | --- |
| [MKB-G01](knowledge-base.md#mkb-g01) GX · разделить декодер и бэкенд | A03 + typed GX seam • обязателен | В/В |
| [MKB-G02](knowledge-base.md#mkb-g02) GX · EFB, XFB, depth и PE как наблюдаемые эффекты | G01 + CPU/GPU EFB oracle • обязателен | В/В |
| [MKB-G03](knowledge-base.md#mkb-g03) Shader · структурный TEV и ключ состояния | G01 + shader fixtures • обязателен | В/В |
| [MKB-G04](knowledge-base.md#mkb-g04) Shader · безопасный холодный путь и кэш | G03 + Q03 • API/формат сейчас | С/С |
| [MKB-G05](knowledge-base.md#mkb-g05) GPU memory · staging, fence retirement и lifetime | G01 + fences • базовый ring | С/В |
| [MKB-G06](knowledge-base.md#mkb-g06) GX · текстуры и TLUT с поколениями | G01/G05 + all writers • корректность | С/В |
| [MKB-G07](knowledge-base.md#mkb-g07) Debug · trace, replay и честный oracle | G01/G02 • до реальной сцены | С/Н |
| [MKB-G08](knowledge-base.md#mkb-g08) Horizon · жизненный цикл окна, ввода и очередей | G05 + lifecycle • обязателен | С/В |
| [MKB-G09](knowledge-base.md#mkb-g09) Audio/DVD/Card · корректный платформенный I/O | A04/A05 • заменить Win32 host services | В/В |

## ARM64: только совпадающий runtime mechanism

| Карточка | Что должно быть истинно | Цена/риск |
| --- | --- | --- |
| [MKB-R01](knowledge-base.md#mkb-r01) Build · семантически нейтральный A57 baseline | A03 + narrow ARM64 gate | С/С |
| [MKB-R02](knowledge-base.md#mkb-r02) Codegen · материaлизация register state по наблюдателям | Flat ctx/GPR hot • лишь один leaf | В/В |
| [MKB-R03](knowledge-base.md#mkb-r03) Codegen · условно быстрый indirect dispatch | Hot lookup, A02 • уже dense table | С/В |
| [MKB-R04](knowledge-base.md#mkb-r04) Codegen · доказанный RAM fast path | Flat RAM check, A03 • exact origins | В/В |
| [MKB-R05](knowledge-base.md#mkb-r05) ARM64 · SIMD поверх эквивалентной математики | Own weighted pure kernel, strict FP | С/В |
| [MKB-R06](knowledge-base.md#mkb-r06) ARM64 · fixed guest base register | Hot global base address, A03/A04 | С/В |
| [MKB-R07](knowledge-base.md#mkb-r07) ARM64 · модель TLS и реальная core mask | Baseline TLS/current core mask; native tuning только hot | С/В |

## После первого корректного игрового маршрута

| Карточка | Что должно быть истинно | Цена/риск |
| --- | --- | --- |
| [MKB-P01](knowledge-base.md#mkb-p01) QA · расширить реплей от титула до штатного прогресса | P2/H02,H03 • first interaction доказан | С/Н |
| [MKB-P02](knowledge-base.md#mkb-p02) Pacing · 30/60 выбор без смены скорости мира | A05/G02 + parity • не менять sim | С/В |
| [MKB-P03](knowledge-base.md#mkb-p03) Shader · покрытие прогревом из своих маршрутов | G04 + свои маршруты • покрытие, не шейдерная экономия | С/С |

## Только после измеренного bottleneck

| Карточка | Что должно быть истинно | Цена/риск |
| --- | --- | --- |
| [MKB-B01](knowledge-base.md#mkb-b01) CPU/GX · reuse стабильного prep и привязок | GX prep/encode cache hits | С/В |
| [MKB-B02](knowledge-base.md#mkb-b02) GPU · переупаковка геометрии, batching и instancing | CPU packing/geometry or render submit | В/В |
| [MKB-B03](knowledge-base.md#mkb-b03) Visibility · ранние консервативные отказы | До GX: доказанный pure render-only | В/В |
| [MKB-B04](knowledge-base.md#mkb-b04) GPU · убрать лишь ненаблюдаемую копию или лишний проход | GPU copy/readback or synchronization hot | В/В |
| [MKB-B05](knowledge-base.md#mkb-b05) CPU/waits · мелкие независимые jobs и bounded overlap | CPU scheduled or known wait; A04/G05/R07 | В/В |
| [MKB-B06](knowledge-base.md#mkb-b06) GPU · specialize горячие TEV variants | GPU-heavy generic variant, G03/G04 | С/В |
| [MKB-B07](knowledge-base.md#mkb-b07) GPU · разрешение по фактической пиксельной нагрузке | GPU busy scales with pixels; G02/G03 | С/В |
| [MKB-B08](knowledge-base.md#mkb-b08) I/O · позиционное чтение, bounded prefetch и асинхронный commit | DVD/SD long-tail or storage lock | С/В |
| [MKB-B09](knowledge-base.md#mkb-b09) Audio · buffer and wake measured before latency change | Audio starvation causal, G09/Q02 | С/В |
| [MKB-B10](knowledge-base.md#mkb-b10) CPU · PGO/LTO/layout on training and holdout | Flat AOT CPU, R01/P01 | С/С |
| [MKB-B11](knowledge-base.md#mkb-b11) GPU/RAM · upload residency и snapshots | Snapshot/upload bytes or RAM pressure, G05/G06 | С/В |

## Нужно доисследовать

| Карточка | Что должно быть истинно | Цена/риск |
| --- | --- | --- |
| [MKB-Q01](knowledge-base.md#mkb-q01) AOT · найти реальную потребность в Loader.rel | Exact REL event before adding loader | С/В |
| [MKB-Q02](knowledge-base.md#mkb-q02) FMV · найти общий stall до замены аудио/декодера | Repro original FMV stall before changing codec/queue | С/С |
| [MKB-Q03](knowledge-base.md#mkb-q03) Toolchain · независимый probe UAM/embedded ABI | Minimal toolchain proof, not proposed backend build | С/В |
| [MKB-Q04](knowledge-base.md#mkb-q04) Engine · поиск безопасной точки high-level замены | Only exact engine seam / protected-source exclusion | В/В |

## Не применять

| Карточка | Что должно быть истинно | Цена/риск |
| --- | --- | --- |
| [MKB-X01](knowledge-base.md#mkb-x01) Guest · импорты ReXGlue/reNut/XboxRecomp и неподходящий GPU | Xenon/x86/NV2A + foreign runtime/addresses | —/В |
| [MKB-X02](knowledge-base.md#mkb-x02) Guest · on-device translation/JIT/interpreter как обход | PPC CPU interpreter / JIT / on-device AOT loader | —/В |
| [MKB-X03](knowledge-base.md#mkb-x03) Provenance · реконструированный Fang2/игровые байты не донор | Fang-derived proprietary code and assets | —/В |
| [MKB-X04](knowledge-base.md#mkb-x04) Renderer · desktop wrappers не целевая зависимость | Mandatory GL/Vulkan/DXVK/Win32 backend | —/В |
| [MKB-X05](knowledge-base.md#mkb-x05) Correctness · не выдавать вырезание поведения за «ускорение» | Fake success, missed work, OC/emulator as stock | —/В |

## Что планировать с первого дня, что не трогать

**Самая дорогая переделка поздно:** границы guest/host ABI, host event ownership, GX→deko seam, EFB/PE/IRQ, resource generations, shader key/cache format и profile artifact identity. См. [паттерны](architecture-patterns.md).

**С первого дня, как дешёвые инженерные решения, а не обещанный FPS:** сохранить уже работающий узкий baseline; не копировать ISO/реплей/состояние целиком; не делать обязательные synchronous per-draw readback/flush/логирование, если зависимости отсутствуют; ограничить live queues/arenas с точными fences; отделить shader structure от uniform values и версию кэша; дешёвые быстрые проверки перед каждым серьёзным запуском, счётчики потерь и длительных ожиданий. Это не включает оптимизацию частоты, удаление оригинальной работы или полный PGO pipeline.

**Отложить безопасно после корректного 3D:** дополнительные EFB scale/mipmap/AA/wide профили, warm packs и свое advanced QA scene selector, сложное перекрытие потоков, DRS, сложный batching/instancing, предвыборку, ARM64 register specializations, PGO, large cache/asset packs. Аудио/загрузку/сохранение и корректное frame pacing до них не откладывать.

**Не прекращать диагностику на первом FPS:** кандидат полезен лишь если уменьшились причина и p95/хвост либо доказана корректность при той же или меньшей нагрузке. Пропали draws при визуальном дефекте или вырос GPU headroom при худшем total → no-go. См. [антипаттерны](anti-patterns.md).

## Как свёрнуты старые исследовательские входы

11 [GC-сводок и 40 отчётов](gamecube-switch/coverage.md#deep-technical-audit) остаются проверяемыми источниками. Архитектура/CPU lift → A/R/Q; graphics/shaders → G и B04/B06; threads/memory → A04/A07/G05/B05/B11; GPU/CPU/perf → B и A06; failed → X и [антипаттерны](anti-patterns.md). Семейства Riders/Heroes/PSO/ROTK/TTT, Aurora/LM/MP2 и одинаковые SwitchWaker refs не считались независимыми голосами. 404/README-only/гибриды служат границей охвата, не подтверждением механизма.

[Предыдущая переносимая выжимка](cross-platform/transferable-techniques.md) → канонические карточки (связь «идея → contracts», не импорт):

| XPT IDs | Metalcomp |
| --- | --- |
| M01/M02/M03 | [MKB-A06](knowledge-base.md#mkb-a06) / [MKB-A06](knowledge-base.md#mkb-a06) / [MKB-A01](knowledge-base.md#mkb-a01) |
| C01/C02/C03/C04/C05 | [MKB-R01](knowledge-base.md#mkb-r01) / [MKB-B10](knowledge-base.md#mkb-b10) / [MKB-R02](knowledge-base.md#mkb-r02) / [MKB-R03](knowledge-base.md#mkb-r03) / [MKB-R05](knowledge-base.md#mkb-r05) |
| T01/T02/T03/T04/T05/T06 | [MKB-R07](knowledge-base.md#mkb-r07) / [MKB-B05](knowledge-base.md#mkb-b05) / [MKB-A04](knowledge-base.md#mkb-a04) / [MKB-B05](knowledge-base.md#mkb-b05) / [MKB-A07](knowledge-base.md#mkb-a07) / [MKB-G05](knowledge-base.md#mkb-g05) |
| G01/G02/G03/G04/G05/G06 | [MKB-B01](knowledge-base.md#mkb-b01) / [MKB-B03](knowledge-base.md#mkb-b03) / [MKB-G02](knowledge-base.md#mkb-g02) и [MKB-B04](knowledge-base.md#mkb-b04) / [MKB-G03](knowledge-base.md#mkb-g03) / [MKB-G04](knowledge-base.md#mkb-g04) и [MKB-P03](knowledge-base.md#mkb-p03) / [MKB-B07](knowledge-base.md#mkb-b07) и [MKB-B11](knowledge-base.md#mkb-b11) |
| I01/I02/I03/I04 | [MKB-B08](knowledge-base.md#mkb-b08) / [MKB-G09](knowledge-base.md#mkb-g09) и [MKB-B08](knowledge-base.md#mkb-b08) / [MKB-B09](knowledge-base.md#mkb-b09) / [MKB-A05](knowledge-base.md#mkb-a05) и [MKB-P02](knowledge-base.md#mkb-p02) |

[Точные 150 уникальных И10 IDs A37/B11/C13/D40/E29/F20](cross-platform/platform-specific-techniques.md#полная-карта-150-карточек-и10) остаются в источнике. A/B сведены по Switch/A57 механизму, C требует гостевого доказательства D, D требует эквивалентного GX контракта, E/F прямыми кандидатами **не стали**. Даже 40 D-кандидатов не означают 40 совместимых GPU патчей; встречные доказательства (например, CPU expansion в MP или stale RT в Blume) входят в тот же механизм, а не создают новую карточку. Этапы не заменяют проектные [H/N/R-ворота](../test-matrix.md).
