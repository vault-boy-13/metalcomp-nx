# The SpongeBob SquarePants Movie · Rust static recompilation

[csskillbad/Spongebob_movie-switch](https://github.com/csskillbad/Spongebob_movie-switch) · [закреплённое дерево 8a875e8915bad9fdf89f6d41497e51091f8639a6](https://github.com/csskillbad/Spongebob_movie-switch/tree/8a875e8915bad9fdf89f6d41497e51091f8639a6)

**Статус:** Частично: только публичные README, build/commit metadata, issues/releases и названные безопасные текстовые артефакты.
 Игровые файлы, неясные лицензии и history blobs не загружены.

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и проверка claim

GGVE78 US rev1 according to README, PAL claim in builder section not independently proven. PPC binary static compilation with Rust plus C/C++ and AArch64 NEON; Cortex-A57 target/aarch64-unknown-none, C host −O3 with devkitA64 and SDL2, actual linked EGL/GLAD/nouveau OpenGL 4.3, **не deko3d**. README reports LLVM ThinLTO; config/source metadata confirms target, no prototype/measurement chosen to verify benefit. Provenance for protected generated game folders, test objects and tracked .exe not cleared; no release/NRO or uncertain archive fetched. [README.md](https://github.com/csskillbad/Spongebob_movie-switch/blob/8a875e8915bad9fdf89f6d41497e51091f8639a6/README.md) [.cargo/config.toml](https://github.com/csskillbad/Spongebob_movie-switch/blob/8a875e8915bad9fdf89f6d41497e51091f8639a6/.cargo/config.toml) [Cargo.toml](https://github.com/csskillbad/Spongebob_movie-switch/blob/8a875e8915bad9fdf89f6d41497e51091f8639a6/Cargo.toml) [tools/switch/Makefile](https://github.com/csskillbad/Spongebob_movie-switch/blob/8a875e8915bad9fdf89f6d41497e51091f8639a6/tools/switch/Makefile#L4-L9)

| SHA / проверенный file list | Что предложено и чего нет |
|---|---|
| [42c14265fc36](https://github.com/csskillbad/Spongebob_movie-switch/commit/42c14265fc36d96fc1e438b105469e81f3437c22), [5b3a387e378f](https://github.com/csskillbad/Spongebob_movie-switch/commit/5b3a387e378fdd7ad7ef3d3155d181bd97b18eb9) | Large display list vertex decodes on GX + helper core2, Grid/Sphere collision HLE, multi-strip core0/2. Без matched device numerator, изолированной цифры для одного core нет. |
| [14f581b692cf](https://github.com/csskillbad/Spongebob_movie-switch/commit/14f581b692cf9bac652e2c9d10c221eb661fc06e), [6c97b3607953](https://github.com/csskillbad/Spongebob_movie-switch/commit/6c97b3607953f33f0c00b80cd3229d6d3a293a2d), [5e55db8fe2e9](https://github.com/csskillbad/Spongebob_movie-switch/commit/5e55db8fe2e93b2e52f713701fcb99de55b05a34) / arm64_native.rs, gl_renderer.rs, gx_gpu.rs | Native NEON skinning/vertex transforms/xQuickCull, async GL upload and lazy sync, remove per-call HLE profiling overhead. Имеются node scopes в commit history, проверенной эквивалентности всех сцен нет. |
| [a2b91190f6ac](https://github.com/csskillbad/Spongebob_movie-switch/commit/a2b91190f6ac85f4e353f284da8cb2842114987e), [2660822a9435](https://github.com/csskillbad/Spongebob_movie-switch/commit/2660822a9435f30d319a1d7fd9c3e5616d188354), [e1b0d5fecddc](https://github.com/csskillbad/Spongebob_movie-switch/commit/e1b0d5fecddc7d56b94be57af4c81d4cbfba68d0) | Startup prelink shader variants, diagnostics >100 ms, fixed skipped Bink film; не доказательство 60 и не релизная загрузка. [issue #1](https://github.com/csskillbad/Spongebob_movie-switch/issues/1) отсутствие текста — открытое correctness. |

HEAD и switch-perf указывают на один SHA, docs/contributing-guide отдельно. README 60, 720p handheld/1080p dock без matched timing/clock/route, статус NGC «released» без GitHub release. В CHANGELOG есть desktop/mobile и чужая линия; не приписывать те числа Switch. Для Metalcomp: рассмотреть decode/cull/async как вопросы, а не взять код, измерений из этой линии для прогноза нет. Не путать с [Dehydrated](spongebob-movie-dehydrated.md).

## Проверенная публичная история

- Git: 3 advertised heads (3 с прочитанным commit record), 0 tags, 44 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 44 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- docs/contributing-guide: [6e68aad36d2a](https://github.com/csskillbad/Spongebob_movie-switch/commit/6e68aad36d2a0b82c547dbf9885807c9ca19551a)
- main, switch-perf: [8a875e8915ba](https://github.com/csskillbad/Spongebob_movie-switch/commit/8a875e8915bad9fdf89f6d41497e51091f8639a6)

</details>

- [Issues](https://github.com/csskillbad/Spongebob_movie-switch/issues): 1/1 видимых заголовков; [PR](https://github.com/csskillbad/Spongebob_movie-switch/pulls): 0/0; открыты тексты 1/1 выбранных обсуждений по технической релевантности. [Releases](https://github.com/csskillbad/Spongebob_movie-switch/releases): 0 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/csskillbad/Spongebob_movie-switch/issues/1): No text at all.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 1 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [14f581b692cf](https://github.com/csskillbad/Spongebob_movie-switch/commit/14f581b692cf9bac652e2c9d10c221eb661fc06e): tools/make_nsp.sh.
- [a2b91190f6ac](https://github.com/csskillbad/Spongebob_movie-switch/commit/a2b91190f6ac85f4e353f284da8cb2842114987e): build_switch.sh, tools/make_nsp.sh, tools/switch/gl_backend.c.

[Карта охвата и методика](../coverage.md).
