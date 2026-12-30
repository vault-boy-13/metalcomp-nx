# Sonic Riders · Riders Rebuilt

[teclilla18/sonic-riders-recomp](https://github.com/teclilla18/sonic-riders-recomp) · [закреплённое дерево 51c2e8d4a6bb89b6bc410e277d5aa639946510e1](https://github.com/teclilla18/sonic-riders-recomp/tree/51c2e8d4a6bb89b6bc410e277d5aa639946510e1) · [CSS-16](https://css101.ru/sonic-riders-switch-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (220 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и ARM64

GXEE8P, DOL+REL и dtk символы; custom gcrecomp fork ZeldaWWHDRecomp (MPL-2.0), а не DolRecomp. gcrecomp.py relocates modules, ppc2c/leaflocal/singleflow/crlive решают известные jump tables, локальные CR/FPR и прямые/косвенные вызовы; таблица адресов и fixed REL metadata сохраняют гостевой layout. Гостевой scheduler, alarms, queues/mutexes остаются в translated code, но context switch/IRQ, DVD, SRAM/CARD, SI/PAD и GX устройства нативные. configure.py генерирует Ninja Switch 1 devkitA64/libnx/deko3d, не Vulkan мобильной ветки. Совместимые FP/BE flags, O2 для generated; guest base x28 держится до конца каждого гостевого потока, −ffixed-x28 на скомпилированных единицах, libnx/newlib/deko3d сохраняют callee-saved. Device threads грузят base явно. --no-base-reg позволяет честный A/B. [docs/notes/architecture.md](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/docs/notes/architecture.md#L28-L65) [configure.py](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/configure.py) [runtime/include/ppc.h](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/runtime/include/ppc.h#L23-L44) [runtime/include/recomp_table.h](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/runtime/include/recomp_table.h)

## GX, оптимизации и измерения

GX write-gather → 32-byte FIFO producer ring → GP decode (core2) → gx_render frame/draws/EFB → deko3d; SR_GX_SYNC возвращает синхронный decode, горячие GP поля отделены от write-gather cache line. Shared GLSL TEV ubershader + structural key (stage/order/env/kswap/indirect/alpha), цвета и матрицы как uniforms. Без dynamic vector indexing из-за ошибок/spills uam. Tiled BE texture/CI-TLUT → RGBA8 cache (8192), EFB copy по адресу, release ids после backend lifetime. Batching не заменяет PE finish/token. [runtime/src/gx_fifo.c](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/runtime/src/gx_fifo.c#L12-L82) [runtime/src/gx_texture.c](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/runtime/src/gx_texture.c#L1-L40) [runtime/src/platform/switch/render_deko.c](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/runtime/src/platform/switch/render_deko.c) [runtime/shaders/gx.frag](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/runtime/shaders/gx.frag#L63-L77)

| SHA / файл | Механизм, эффект, предел |
|---|---|
| [068c94cd91bb](https://github.com/teclilla18/sonic-riders-recomp/commit/068c94cd91bb59d36851c6b203267989a2565b8c) / gx_render.c | Indexed geometry: один decode вершины, quad/strip/fan превращаются в indices. Нет изолированного FPS; проверить winding и reuse. |
| [a261117648b1](https://github.com/teclilla18/sonic-riders-recomp/commit/a261117648b120f38ad155b841b1bada2ff61943), [8db1dc60e845](https://github.com/teclilla18/sonic-riders-recomp/commit/8db1dc60e8456ad97469feaf35ecce0e0acc0495) / tools/gen_shaders.py, config shader_keys | До specialization generic fragment ~33 мс для ~120 draws при 2× в авторском состоянии. v0.5.1/ранние release build теряли key list и оставались на ubershader; checked-in recipe восстановил fast path, 30→59,4 относится к Heroes. [docs/notes/architecture.md](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/docs/notes/architecture.md#L45-L56) [34f3702af7ef](https://github.com/teclilla18/sonic-riders-recomp/commit/34f3702af7ef0b43e7075a799ff81df960cb06d6) |
| [d4ef43f3c3b6](https://github.com/teclilla18/sonic-riders-recomp/commit/d4ef43f3c3b6ea5130848de80d36a0cdcd299edb) / ppc.h, ppc2c.py, configure.py | Single-precision tracking, known GQR и x28 в одном пакете; A64 ABI/rounding checks, изолированной цифры нет. |
| [4998b32f0c24](https://github.com/teclilla18/sonic-riders-recomp/commit/4998b32f0c24fbd06bfc7270231dc3d6832ca78d) / tools/perf_test.py | Две demo races: present FPS отдельно, game ms без retrace, p95/max. Switch OC CPU1785/GPU1152/MEM2133, один run Auto: 58,1/56,4 FPS, game 13,5/13,7 мс; 77/385 steps >16,7 мс. [docs/PERF.md](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/docs/PERF.md#L12-L65) |

CSS-16 и актуальный README: гонки steady 30 на заявленных stock, 60 только в лёгких местах; OC 1785/1152/2133 даёт в основном 60 1–2P, 4P около 30. [issue #1](https://github.com/teclilla18/sonic-riders-recomp/issues/1) и [issue #89](https://github.com/teclilla18/sonic-riders-recomp/issues/89) не подтверждают тяжёлые сцены в универсальном режиме. Mobile Vulkan fallback и Raspberry Pi [PR #50](https://github.com/teclilla18/sonic-riders-recomp/pull/50) — не backend Switch 1. Online lockstep до state sync делал клиента лимитом всей комнаты (две Switch, 26 FPS на старте), не offline A/B. Для Metalcomp полезны fastmem ABI/trace, const-propagation и shader coverage, а не адреса из гонки. [README.md](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/README.md#L214-L235) [docs/notes/loading-hang.md](https://github.com/teclilla18/sonic-riders-recomp/blob/51c2e8d4a6bb89b6bc410e277d5aa639946510e1/docs/notes/loading-hang.md)

## Проверенная публичная история

- Git: 161 advertised heads (161 с прочитанным commit record), 64 tags, 2173 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 1708 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- android: [3cdd4bb02049](https://github.com/teclilla18/sonic-riders-recomp/commit/3cdd4bb020493502adba76eaa5d68554ab64c0f6)
- claude/address-letters: [a7ed4554db1d](https://github.com/teclilla18/sonic-riders-recomp/commit/a7ed4554db1d78cfd1547f4dcf8bd3485449c168)
- claude/android-armv7: [a06bdc5327bf](https://github.com/teclilla18/sonic-riders-recomp/commit/a06bdc5327bfcf16ecb817e07df843ccd82d88af)
- claude/android-overlay-fix: [3b1d55614acd](https://github.com/teclilla18/sonic-riders-recomp/commit/3b1d55614acdb1f07cf9f8909057ebaf2ad81ffc)
- claude/apple-release: [741a684bef46](https://github.com/teclilla18/sonic-riders-recomp/commit/741a684bef4617aa82e80d6a99335de622c5a85b)
- claude/apple-zips: [1ab58cfddf5c](https://github.com/teclilla18/sonic-riders-recomp/commit/1ab58cfddf5c31ac6ddc1af9f20f594c0645464a)
- claude/audio-steady: [5b1bee7dd8f8](https://github.com/teclilla18/sonic-riders-recomp/commit/5b1bee7dd8f8177cd30c92bd73dfa1aa2a690f69)
- claude/audio-steady-bat: [91fc8df0731a](https://github.com/teclilla18/sonic-riders-recomp/commit/91fc8df0731a36fbb6170bf4bd290e73c08022e8)
- claude/auto-spin: [c87039c662d8](https://github.com/teclilla18/sonic-riders-recomp/commit/c87039c662d817c4812c4c0988f340a4bdbc59fe)
- claude/aynthor-diag: [844ac1a44c24](https://github.com/teclilla18/sonic-riders-recomp/commit/844ac1a44c24e85d643eb2ad2bb6d22899139bb1)
- claude/bat-achievements-turbulence: [5e54a0a04b28](https://github.com/teclilla18/sonic-riders-recomp/commit/5e54a0a04b28c63e88ac5cd107fa1206f3c05e6d)
- claude/bat-metal-sun: [c19fb3ad6906](https://github.com/teclilla18/sonic-riders-recomp/commit/c19fb3ad69066c6f67d93f11546771e299ba6c12)
- claude/bat-music-silver: [4cb5af913861](https://github.com/teclilla18/sonic-riders-recomp/commit/4cb5af913861533d341486bf08171b6b8943d3eb)
- claude/bat-reflections: [a315b13e75b4](https://github.com/teclilla18/sonic-riders-recomp/commit/a315b13e75b4407dcf457ca3997de5f462580461)
- claude/blaze-character: [f57cb0e23e7e](https://github.com/teclilla18/sonic-riders-recomp/commit/f57cb0e23e7e3bc8223d9ba7682085a5e7c713dd)
- claude/blend-scroll: [5d8c610a0390](https://github.com/teclilla18/sonic-riders-recomp/commit/5d8c610a03903ecde0467d125b0f8cbe68c14391)
- claude/boost-tracks: [74f28aa25b07](https://github.com/teclilla18/sonic-riders-recomp/commit/74f28aa25b0727e65f691d66431eeceb88d5b239)
- claude/borderless-106: [a504fab31246](https://github.com/teclilla18/sonic-riders-recomp/commit/a504fab312464825a486c901860fd47b2126737c)
- claude/camera-look-0142: [9b1808702f0b](https://github.com/teclilla18/sonic-riders-recomp/commit/9b1808702f0b6d6d06ac0f46adaef3021266925b)
- claude/custom-music: [fae0b704b995](https://github.com/teclilla18/sonic-riders-recomp/commit/fae0b704b99538718f0d948e54a266df2e390bd1)
- claude/dazzling-leavitt-17014b: [ebbc565c3f25](https://github.com/teclilla18/sonic-riders-recomp/commit/ebbc565c3f252cf7fb5bfe34478053a8d40bdcf9)
- claude/desync-block: [7b8f71381443](https://github.com/teclilla18/sonic-riders-recomp/commit/7b8f71381443df0869dcfe2f80c72111a87fa25e)
- claude/dhedge-flight: [b0d975a7711d](https://github.com/teclilla18/sonic-riders-recomp/commit/b0d975a7711d916fd58378e89f254ef6ec3c7296)
- claude/direct-links: [bf3fcdcc3d25](https://github.com/teclilla18/sonic-riders-recomp/commit/bf3fcdcc3d2525e0fe16de9529ab51559aafbfe7)
- claude/disc-error-message: [64df5d45b1a0](https://github.com/teclilla18/sonic-riders-recomp/commit/64df5d45b1a017664643f155cd811c3ef4c293dd)
- claude/drop-report-picture: [9d33b9c46ae0](https://github.com/teclilla18/sonic-riders-recomp/commit/9d33b9c46ae0144bd3833abc3ac27d8ab8dca253)
- claude/edition-import: [453028ec8a22](https://github.com/teclilla18/sonic-riders-recomp/commit/453028ec8a22fa548de99f8a0a4ff0847ec04365)
- claude/eight-players-b227cf: [93b52e430773](https://github.com/teclilla18/sonic-riders-recomp/commit/93b52e4307731001c6a234344326c4131f47659d)
- claude/end-menu-tie: [46b31804b274](https://github.com/teclilla18/sonic-riders-recomp/commit/46b31804b274e590fffd48a05f71ac85a49f8ee4)
- claude/fix-42-present: [e9bb993c449d](https://github.com/teclilla18/sonic-riders-recomp/commit/e9bb993c449d8d0a3ec6a76ca29af6268c539ea0)
- claude/fix-4view-track-0142: [ce7fce792526](https://github.com/teclilla18/sonic-riders-recomp/commit/ce7fce792526a8c78b16d1eb64e362937113a57f)
- claude/fps-drop-report: [90075f526800](https://github.com/teclilla18/sonic-riders-recomp/commit/90075f5268000b84dd140070b80a94455bdaaab8)
- claude/gl-fast-test: [3e2443f7de5f](https://github.com/teclilla18/sonic-riders-recomp/commit/3e2443f7de5f54223ab92176b521d91556b7c4de)
- claude/gl-fast-windows: [66883462f10b](https://github.com/teclilla18/sonic-riders-recomp/commit/66883462f10be3052584dfe0d85330e237c98cb2)
- claude/handmade-logo: [29504042d192](https://github.com/teclilla18/sonic-riders-recomp/commit/29504042d192c900858d879a8d3da3b147687812)
- claude/hang-report: [d9deb7431397](https://github.com/teclilla18/sonic-riders-recomp/commit/d9deb743139752b372f360e4db4047dc073885b4)
- claude/history-archive-split: [608c04d4958c](https://github.com/teclilla18/sonic-riders-recomp/commit/608c04d4958cbc85a82d3c2d3327109ea37af06a)
- claude/hotfix-0142: [4cbe73f173f8](https://github.com/teclilla18/sonic-riders-recomp/commit/4cbe73f173f83d048d5474ed997af3fb8d4e77cf)
- claude/hotfix-online-music: [50ac948ed357](https://github.com/teclilla18/sonic-riders-recomp/commit/50ac948ed357bf12aef4314c3f547bf4c22f5020)
- claude/ios-catchup: [861d423a083f](https://github.com/teclilla18/sonic-riders-recomp/commit/861d423a083f838f9e0aabe54b8502b0cd3cda1c)
- claude/issue42-mali: [b66cc3acade0](https://github.com/teclilla18/sonic-riders-recomp/commit/b66cc3acade033e121d88cd7dee01b61b3b723fd)
- claude/issue42-pipelog: [47e708ac40cf](https://github.com/teclilla18/sonic-riders-recomp/commit/47e708ac40cf2532e7a11d9a98cfbb72620f9d18)
- claude/lan-hitch-fix, main: [51c2e8d4a6bb](https://github.com/teclilla18/sonic-riders-recomp/commit/51c2e8d4a6bb89b6bc410e277d5aa639946510e1)
- claude/leaderboards: [33b4e69c06d4](https://github.com/teclilla18/sonic-riders-recomp/commit/33b4e69c06d4017ed6aeb674d5ed7b0a090aff9b)
- claude/leaderboards-site: [02245048b9c3](https://github.com/teclilla18/sonic-riders-recomp/commit/02245048b9c32108db8fe3a054e4cf9061341111)
- claude/limit-break-options: [70b1b86e959f](https://github.com/teclilla18/sonic-riders-recomp/commit/70b1b86e959f1f30689ee42ba4a7e2cdc70ffcf6)
- claude/linux-online: [3949f902a94a](https://github.com/teclilla18/sonic-riders-recomp/commit/3949f902a94abb6aecda5802f75709209c4c79cd)
- claude/macos-host: [987c8138b19d](https://github.com/teclilla18/sonic-riders-recomp/commit/987c8138b19dc9650ea64766c6cfdd31f2572170)
- claude/mali-perf: [fbd0d040acb8](https://github.com/teclilla18/sonic-riders-recomp/commit/fbd0d040acb8cdcfdf0cb721c4f7a2cc2439eab5)
- claude/metal-city-sun: [5edea50e2a5b](https://github.com/teclilla18/sonic-riders-recomp/commit/5edea50e2a5bca03733660a094ec4f079af3592d)
- claude/modest-chaplygin-b6d01f: [e8799defc528](https://github.com/teclilla18/sonic-riders-recomp/commit/e8799defc5287d5b83b8ed048f63a852a15e0158)
- claude/music-loader: [bb531acc78f0](https://github.com/teclilla18/sonic-riders-recomp/commit/bb531acc78f034f3bfa432e930a851f600a10620)
- claude/music-loop-fix: [0f2bb35cffe5](https://github.com/teclilla18/sonic-riders-recomp/commit/0f2bb35cffe514d037475f4b3979b741f613584b)
- claude/music-online-fix: [a48771e25755](https://github.com/teclilla18/sonic-riders-recomp/commit/a48771e257552df0a70e0ad394fcc3da1a72a080)
- claude/music-online-session: [3073e4edc442](https://github.com/teclilla18/sonic-riders-recomp/commit/3073e4edc442a68527bb4496b69d406dc70f2bbf)
- claude/net-delay: [04a1567932af](https://github.com/teclilla18/sonic-riders-recomp/commit/04a1567932af1f38dc3f6e60a4ec620d4918e25f)
- claude/next-release: [e33b762d3263](https://github.com/teclilla18/sonic-riders-recomp/commit/e33b762d326325ffd0ccd1735d53d2bf08bbf5d6)
- claude/nopc-mali-perf: [ccd09c7bf4d5](https://github.com/teclilla18/sonic-riders-recomp/commit/ccd09c7bf4d58c0a7441b7901428e33e405d8ad7)
- claude/nopc-music: [76569f23383d](https://github.com/teclilla18/sonic-riders-recomp/commit/76569f23383d307d00511e309c42ae0e67f1fba4)
- claude/nopc-online-test1: [e4822f2a32a4](https://github.com/teclilla18/sonic-riders-recomp/commit/e4822f2a32a42a80799dfb1db869fe714d7759c8)
- claude/nopc-pvr-fix: [e1afccdd4add](https://github.com/teclilla18/sonic-riders-recomp/commit/e1afccdd4addec0b86b048c3985fe141366d90b7)
- claude/nopc-release: [58839311e275](https://github.com/teclilla18/sonic-riders-recomp/commit/58839311e2755b15e0ed0865755e5bef29c3411b)
- claude/nopc-release-0142: [ac72e1817dc7](https://github.com/teclilla18/sonic-riders-recomp/commit/ac72e1817dc79fa79edc9162ba76766ff2673970)
- claude/nopc-release-0150: [3d5d64fae703](https://github.com/teclilla18/sonic-riders-recomp/commit/3d5d64fae703e70a821338714d8513915cf74d6e)
- claude/nopc-release-0152: [97ac92f55cab](https://github.com/teclilla18/sonic-riders-recomp/commit/97ac92f55caba75b070c1b364ea4e3821c8dfa40)
- claude/nopc-release-0156: [8a1708d14e41](https://github.com/teclilla18/sonic-riders-recomp/commit/8a1708d14e4142f592342c0cefb4a29752987c9a)
- claude/nopc-release-0157: [d5b20300b3f6](https://github.com/teclilla18/sonic-riders-recomp/commit/d5b20300b3f6fb34f8ce7467ac0dd54349fa005d)
- claude/nopc-release-0160: [af2ee8a7ddbd](https://github.com/teclilla18/sonic-riders-recomp/commit/af2ee8a7ddbd09d17d0589cd99ce6e7e3de5c817)
- claude/nopc-save-import: [c4c9fd61577c](https://github.com/teclilla18/sonic-riders-recomp/commit/c4c9fd61577cb761178560eb54f4c54510998f64)
- claude/nopc-shoes: [a6cb276350f1](https://github.com/teclilla18/sonic-riders-recomp/commit/a6cb276350f163024f6a30ce57dc101a90e30eba)
- claude/nopc-tester4: [b40d49690899](https://github.com/teclilla18/sonic-riders-recomp/commit/b40d49690899e2724962bf9301c50b0b45968ce5)
- claude/nopc-thor-drift: [bf9ddf8d37d1](https://github.com/teclilla18/sonic-riders-recomp/commit/bf9ddf8d37d18ef8ac4c0bb9cb549518fd670b22)
- claude/nopc-zg-phone: [1cb66c676050](https://github.com/teclilla18/sonic-riders-recomp/commit/1cb66c6760501b3958c80fd3d65977f956e8b16f)
- claude/one-tap-grind, claude/state-sync: [e718e2ca9186](https://github.com/teclilla18/sonic-riders-recomp/commit/e718e2ca9186d464eeb6341777e4628e63cba4c7)
- claude/online-accounts-plan: [7805a8846f99](https://github.com/teclilla18/sonic-riders-recomp/commit/7805a8846f99972ffaae2a340deeef1e15eb2ded)
- claude/online-balance: [ecdd995d1dfa](https://github.com/teclilla18/sonic-riders-recomp/commit/ecdd995d1dfab84c30d65e6a8c000e953bd1b0f5)
- claude/online-cpu-racers: [a6f7b4179fab](https://github.com/teclilla18/sonic-riders-recomp/commit/a6f7b4179fab9080a8c5656bac2168ab33df8f36)
- claude/online-delay: [6e483f8bb91c](https://github.com/teclilla18/sonic-riders-recomp/commit/6e483f8bb91c657f2b353b4f9492f54c7a0e67dc)
- claude/online-rear-icons: [61f6c1e37eeb](https://github.com/teclilla18/sonic-riders-recomp/commit/61f6c1e37eebe592761999e59b05e34465bbf986)
- claude/online-relay: [5819b6a0a920](https://github.com/teclilla18/sonic-riders-recomp/commit/5819b6a0a920cbc48c1d0001dc590475864e197b)
- claude/online-start-freeze: [9aa36065a992](https://github.com/teclilla18/sonic-riders-recomp/commit/9aa36065a9927e47cfe6ae0461d365c02ca60212)
- claude/overlay-on-logo: [1359e13019c6](https://github.com/teclilla18/sonic-riders-recomp/commit/1359e13019c61d0c93b31ab445c698e1bcf451f8)
- claude/p1-leaves-save-notice: [7bde9e9043cd](https://github.com/teclilla18/sonic-riders-recomp/commit/7bde9e9043cd683c07c8628e56f33f3671714ea5)
- claude/peaceful-davinci-i5b44k: [b9feaa51236c](https://github.com/teclilla18/sonic-riders-recomp/commit/b9feaa51236ca4bb7ce09d02ccda87c47277ddc0)
- claude/photo-mode-plan: [9dc9a3a862d6](https://github.com/teclilla18/sonic-riders-recomp/commit/9dc9a3a862d6ebb25ca3398938dde159160985f4)
- claude/picture-audit: [3bafd5d659cd](https://github.com/teclilla18/sonic-riders-recomp/commit/3bafd5d659cde111daf84e17858919403e1d6ab7)
- claude/powervr-async: [3541a270068d](https://github.com/teclilla18/sonic-riders-recomp/commit/3541a270068dce73c5ba9cab3ded789d08271ed2)
- claude/presets-proof: [b2554dc931e6](https://github.com/teclilla18/sonic-riders-recomp/commit/b2554dc931e6cc45336646b8688856165dc0a139)
- claude/ps5-port: [53b52e46d560](https://github.com/teclilla18/sonic-riders-recomp/commit/53b52e46d5601e8e79813e8f261d83b800555c3e)
- claude/pvr-efb-exact: [7ed55bc9776f](https://github.com/teclilla18/sonic-riders-recomp/commit/7ed55bc9776f0d6044fd560ae0f6c821b800dcbd)
- claude/pvr-first-start: [d2ae31de0ff3](https://github.com/teclilla18/sonic-riders-recomp/commit/d2ae31de0ff3157e24665dcd192cf0fb1367e8e7)
- claude/pvr-icon-atlas: [a789746a1f92](https://github.com/teclilla18/sonic-riders-recomp/commit/a789746a1f92a780a3e8c8cf3ca97ace3aee3318)
- claude/race-cheats: [a91edbd0d92d](https://github.com/teclilla18/sonic-riders-recomp/commit/a91edbd0d92d183c8c4565b215c7e4af8830aca9)
- claude/race-room-server: [5aa03fb5cec8](https://github.com/teclilla18/sonic-riders-recomp/commit/5aa03fb5cec895a93481c52b9f9e1327e43a7049)
- claude/racer-tags-wip: [748f882b38e0](https://github.com/teclilla18/sonic-riders-recomp/commit/748f882b38e03145883bc787e8f68f6cc6f6b0a9)
- claude/readme-cleanup: [1e6d83f2aab6](https://github.com/teclilla18/sonic-riders-recomp/commit/1e6d83f2aab6912c20ec77b47e4dc3ff5bd8839a)
- claude/recomplauncher-standard: [23432bd11daa](https://github.com/teclilla18/sonic-riders-recomp/commit/23432bd11daa1070a4db4029c1025b52502813e1)
- claude/reflections-keep-extra: [23deebeea02b](https://github.com/teclilla18/sonic-riders-recomp/commit/23deebeea02bcf09f6f0eaa4f80c96cccf4f5a51)
- claude/release-013: [cbe24a4ade41](https://github.com/teclilla18/sonic-riders-recomp/commit/cbe24a4ade41ea04284c21a0ddc5565c1b5c5ccf)
- claude/release-0142: [42df856f3f2c](https://github.com/teclilla18/sonic-riders-recomp/commit/42df856f3f2ce658a9b1f5b17ee39b9b239966a0)
- claude/release-0152: [874f58b09413](https://github.com/teclilla18/sonic-riders-recomp/commit/874f58b09413c89395542171d60b1b69c8f73588)
- claude/release-0156: [3ba92066951b](https://github.com/teclilla18/sonic-riders-recomp/commit/3ba92066951b147e3de376c723825b64a45fc637)
- claude/release-0157: [1dff363ef28a](https://github.com/teclilla18/sonic-riders-recomp/commit/1dff363ef28aeb07d6cc41c715a9a59b343087cb)
- claude/release-0160: [bd2983215a19](https://github.com/teclilla18/sonic-riders-recomp/commit/bd2983215a1934cebb5cc1782925e05eb7c54e5e)
- claude/release-0161: [50a23f4975bb](https://github.com/teclilla18/sonic-riders-recomp/commit/50a23f4975bbb4a14c7a4d627f4e9b5e38488eb8)
- claude/release-8p: [bc5ac20a20d8](https://github.com/teclilla18/sonic-riders-recomp/commit/bc5ac20a20d851df31555d462b0ef72c98df4fe7)
- claude/release-shadow: [aed8bf167c86](https://github.com/teclilla18/sonic-riders-recomp/commit/aed8bf167c861ec953036074b647fa698051cad8)
- claude/retroachievements: [ccea414fef2d](https://github.com/teclilla18/sonic-riders-recomp/commit/ccea414fef2d5cb081ab5cb9f38b20dbd02e41d4)
- claude/riders-accounts: [2de8186b7c54](https://github.com/teclilla18/sonic-riders-recomp/commit/2de8186b7c5454185b41404a6593779d00a49f68)
- claude/rollback-feasibility: [a36b78af07f1](https://github.com/teclilla18/sonic-riders-recomp/commit/a36b78af07f187a5dde21468ff5fb35c2face3f5)
- claude/running-shoes-unify: [e531001a36ff](https://github.com/teclilla18/sonic-riders-recomp/commit/e531001a36ff20ea0c89c51a860e6cca2fbc0833)
- claude/save-import: [4977ada5eab1](https://github.com/teclilla18/sonic-riders-recomp/commit/4977ada5eab171bf808e2faf8587d6e9d31abdd1)
- claude/shadow-bike: [8ac58124c91d](https://github.com/teclilla18/sonic-riders-recomp/commit/8ac58124c91dde2eca06b9ee0dab728b37e53cb3)
- claude/shadow-chaos: [e4e37f979542](https://github.com/teclilla18/sonic-riders-recomp/commit/e4e37f9795424398c6be72b42233ae44ba9dd26a)
- claude/shoes-card-file: [d0341e1172da](https://github.com/teclilla18/sonic-riders-recomp/commit/d0341e1172dacd74e5a0870a723efe378514f272)
- claude/silver-psychic-wave: [621fa6aa6f58](https://github.com/teclilla18/sonic-riders-recomp/commit/621fa6aa6f58b17f291ae75853c1666d6cb2b72b)
- claude/site-accounts: [405cb13db6d4](https://github.com/teclilla18/sonic-riders-recomp/commit/405cb13db6d477151ee9139ac9bf6d5cd941f29c)
- claude/sonic-shoes-anim: [52b97c562ab6](https://github.com/teclilla18/sonic-riders-recomp/commit/52b97c562ab6e2b55b49207cc11322cca6d4cd1d)
- claude/sonics-shoes: [a76e5a9d7eab](https://github.com/teclilla18/sonic-riders-recomp/commit/a76e5a9d7eabeed66ac96ab1775f03f51aa07952)
- claude/standalone-armv7: [2b488d7e7898](https://github.com/teclilla18/sonic-riders-recomp/commit/2b488d7e789835a3acfa2a56fa4835ce0215fa3b)
- claude/standalone-drop: [04191d086793](https://github.com/teclilla18/sonic-riders-recomp/commit/04191d08679323cee92270e1fc06995f50743ad5)
- claude/standalone-issue42: [2560a2d6ebd7](https://github.com/teclilla18/sonic-riders-recomp/commit/2560a2d6ebd7178eb0af35563e577f2ee7e1a23e)
- claude/standalone-rvz: [925c28e91774](https://github.com/teclilla18/sonic-riders-recomp/commit/925c28e9177449f38307a9abfcec0188fc8c24d6)
- claude/story-choice: [ff488a221db3](https://github.com/teclilla18/sonic-riders-recomp/commit/ff488a221db3689e4adfb5291fbdcb741f8f5152)
- claude/story-split: [30a605835726](https://github.com/teclilla18/sonic-riders-recomp/commit/30a60583572667f0891aa99d29f76a26ee3f14f0)
- claude/strange-wilson-b95f3c: [8424656dbe2c](https://github.com/teclilla18/sonic-riders-recomp/commit/8424656dbe2c226ab527e329c47bc4f08bc2aed2)
- claude/super-balance: [8b96281e34eb](https://github.com/teclilla18/sonic-riders-recomp/commit/8b96281e34eb8324f82337ca397b4c5442b2d3d5)
- claude/super-shadow-shoes-look: [80b02cea6cf0](https://github.com/teclilla18/sonic-riders-recomp/commit/80b02cea6cf0be33ca128b451ce4ac85c3555170)
- claude/switch2-mainline: [8330af0feee2](https://github.com/teclilla18/sonic-riders-recomp/commit/8330af0feee283cc033549e0368ea62fc500836b)
- claude/switch2-online: [8b6e04ea70bf](https://github.com/teclilla18/sonic-riders-recomp/commit/8b6e04ea70bfd4dc76bc0bca2033ee7acd72377d)
- claude/turbulence-y-3eed73: [227d3ff64375](https://github.com/teclilla18/sonic-riders-recomp/commit/227d3ff6437534839f37a3b30e054cfee5733fa4)
- claude/v0.13.6-hotfix: [f20bbf7721fd](https://github.com/teclilla18/sonic-riders-recomp/commit/f20bbf7721fd24e8c4c3639d39b4876bde0d6636)
- claude/v0.13.7: [705bc3e2d3b3](https://github.com/teclilla18/sonic-riders-recomp/commit/705bc3e2d3b36754420aaa1e7cda1a33371fb0c2)
- claude/v0157-setup-fix: [2a1501771eef](https://github.com/teclilla18/sonic-riders-recomp/commit/2a1501771eef85c988fa1efafa84d924fa447e50)
- claude/version-mismatch: [c01ba71e8b2f](https://github.com/teclilla18/sonic-riders-recomp/commit/c01ba71e8b2f4d430c1919624b6a09fa4089f2cc)
- claude/visual-pack: [17efb1e04ef3](https://github.com/teclilla18/sonic-riders-recomp/commit/17efb1e04ef3b0897c216b70bf98a9198ee2aac5)
- claude/visual-pack-taa-wip: [a85536b00483](https://github.com/teclilla18/sonic-riders-recomp/commit/a85536b0048314474c76549d0ed49ec22f2b41fc)
- claude/zg-first-ask: [5c850fd51970](https://github.com/teclilla18/sonic-riders-recomp/commit/5c850fd5197048cbf347493b88ce3afa40737d7d)
- claude/zg-track: [dae9521497fb](https://github.com/teclilla18/sonic-riders-recomp/commit/dae9521497fbde4d83b7a4427c4e4e27d1710149)
- codex/android-armv7-012: [1e99768ccd34](https://github.com/teclilla18/sonic-riders-recomp/commit/1e99768ccd34a0dd89cebe119b63d531af48f7be)
- codex/android-nopc-012: [7d4c54e63df0](https://github.com/teclilla18/sonic-riders-recomp/commit/7d4c54e63df0abf017e87989199b97722959701a)
- codex/android-nopc-012-source: [d3e84f2bcf30](https://github.com/teclilla18/sonic-riders-recomp/commit/d3e84f2bcf307c828bbad9bc6d4808c5f268b089)
- codex/android-rvz: [f8f06cbc907e](https://github.com/teclilla18/sonic-riders-recomp/commit/f8f06cbc907e1bbf4c9638caf5b35233c915abad)
- codex/installer-layout-switch2: [663e800ec2bc](https://github.com/teclilla18/sonic-riders-recomp/commit/663e800ec2bc86c5f7caadd01a978be86c2dd88d)
- codex/issue32-vulkan-legacy: [e1c79e691617](https://github.com/teclilla18/sonic-riders-recomp/commit/e1c79e691617d7cd442d22af98a1981f11abed32)
- codex/modkit: [4d738e74390b](https://github.com/teclilla18/sonic-riders-recomp/commit/4d738e74390b25b9ec919b5aa0d73468b1cdb01e)
- codex/nopc8: [528882134c4d](https://github.com/teclilla18/sonic-riders-recomp/commit/528882134c4d5eac73e8ad50cbeeced90a43d07b)
- codex/online-beta: [0f589f00b201](https://github.com/teclilla18/sonic-riders-recomp/commit/0f589f00b2019bfd01ec20c4d7dc37808adee4d8)
- codex/online-beta-switch2: [be048438925a](https://github.com/teclilla18/sonic-riders-recomp/commit/be048438925a7bba1a7877bd29e07f8704ef4fd2)
- codex/online-four: [927b32afd489](https://github.com/teclilla18/sonic-riders-recomp/commit/927b32afd489077f109fcf761ca199251d7dc6d5)
- codex/soap: [26a1132c1937](https://github.com/teclilla18/sonic-riders-recomp/commit/26a1132c1937ca54c9521cfc1891d5398a4769cc)
- codex/super-shadow: [7e7aac4b07a0](https://github.com/teclilla18/sonic-riders-recomp/commit/7e7aac4b07a08e6c5d8d11b1b54db32e13391556)
- fps-interp: [1011b5246932](https://github.com/teclilla18/sonic-riders-recomp/commit/1011b52469329e6728af72bf077e34158cff7f3e)
- gh-pages: [7c4da583c3c3](https://github.com/teclilla18/sonic-riders-recomp/commit/7c4da583c3c398131548506780eea2d70fab4bf6)
- release/switch2-alpha3: [67710d879b1f](https://github.com/teclilla18/sonic-riders-recomp/commit/67710d879b1f0f79078a82ccf17ff479f1d5cb1b)
- release/v0.8.3-fixes: [4cced8ae1484](https://github.com/teclilla18/sonic-riders-recomp/commit/4cced8ae14845506f1119c5bdee37239a809f3af)
- release/v0.8.4: [4d9b94219416](https://github.com/teclilla18/sonic-riders-recomp/commit/4d9b9421941631b5214b240dd1c3d64767ab5adb)
- v0.8.2-ios: [f4effd8a8bfd](https://github.com/teclilla18/sonic-riders-recomp/commit/f4effd8a8bfdcbce4725bc83f90db042686e61b6)
- vita: [0dc4b993dc68](https://github.com/teclilla18/sonic-riders-recomp/commit/0dc4b993dc681661c16ead1e6dc3c20f8f3b8952)

</details>

- [Issues](https://github.com/teclilla18/sonic-riders-recomp/issues): 95/95 видимых заголовков; [PR](https://github.com/teclilla18/sonic-riders-recomp/pulls): 5/5; открыты тексты 12/12 выбранных обсуждений по технической релевантности. [Releases](https://github.com/teclilla18/sonic-riders-recomp/releases): 28 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #56](https://github.com/teclilla18/sonic-riders-recomp/issues/56): Optimization improvements for MediaTek Helio G200 GPUs and Arm Mali-G57 MC2.
- [issue #32](https://github.com/teclilla18/sonic-riders-recomp/issues/32): (Android) Crash on boot: GPU driver lacks dynamic rendering (Vulkan 1.3 / VK_KHR_dynamic_rendering) on Mali-G57.
- [issue #62](https://github.com/teclilla18/sonic-riders-recomp/issues/62): Winter texture pack: course pictures and some textures do not load (Android).
- [issue #66](https://github.com/teclilla18/sonic-riders-recomp/issues/66): More performance options for weak devices (lower resolution, detail distance, effects off).
- [issue #89](https://github.com/teclilla18/sonic-riders-recomp/issues/89): Performance.
- [issue #1](https://github.com/teclilla18/sonic-riders-recomp/issues/1): Playable performance at stock Switch clocks.
- [issue #53](https://github.com/teclilla18/sonic-riders-recomp/issues/53): Misaligned Pause Menu Textures on Widescreen Mode.
- [pull #50](https://github.com/teclilla18/sonic-riders-recomp/pull/50): Raspberry Pi 4: Linux Vulkan (V3DV) backend, Cortex-A72 -O3/x28, and CPU pinning.
- [pull #41](https://github.com/teclilla18/sonic-riders-recomp/pull/41): Build the Android target on macOS.
- [pull #109](https://github.com/teclilla18/sonic-riders-recomp/pull/109): Online: a room no longer gets stuck when player 1 leaves mid-race.
- [pull #108](https://github.com/teclilla18/sonic-riders-recomp/pull/108): Chaos Emerald: 25-ring boost, 60-ring start, Limit Break in four parts.
- [pull #28](https://github.com/teclilla18/sonic-riders-recomp/pull/28): fix(switch): save screenshots as PNG instead of BMP.

</details>

- Для 12 из 12 дополнительно подтверждены имена файлов из публичного commit view; 8 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [4998b32f0c24](https://github.com/teclilla18/sonic-riders-recomp/commit/4998b32f0c24fbd06bfc7270231dc3d6832ca78d): CHANGELOG.md, NOTES.md, docs/PERF.md, runtime/src/exi.c.

[Карта охвата и методика](../coverage.md).
