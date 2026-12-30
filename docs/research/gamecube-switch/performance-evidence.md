# Сводка производительности: сопоставимые и несопоставимые данные

Срез 29.12.2026 UTC. [CSS-01…24 в карте](coverage.md) прочитаны как указатели/вторичные наблюдения; первичные репозитории и версии прямо связаны в каждом отчёте. В этой работе **не было собственной сборки, игры или замера Switch**. Тип доказательства: A — авторский narrow before/after или числовой trace; B — авторский FPS без полного паспорта; C — описание, goal or no comparable FPS; X — не доказанный отдельный порт. A не означает независимое воспроизведение и не доказывает всю игру.

| Проект | Что можно цитировать с условиями, не больше |
|---|---|
| [LM-NX](projects/lm-nx.md), CSS-14 · A | Foyer 30, bedroom ~26,5→29,4 avg PGO+LTO, 1% low 21,5. Handheld автора 1020/460,8/1331,2. Dock 1020/768/1600, 1080p foyer 30, GPU 30,46 ms. Независимое V1 «работает» без чисел. |
| [MKDD](projects/mkdd-nx.md), CSS-15 · A | Same-course handheld 1,5× GL42→deko53 screen. Позже 59,9 и 4× dock в иных сценах; ~59,0 новых кадров в 8 гонках, 2P 55–57 at 1,5×, 4P AUTO ≤30. Earlier readout 60 vs 37–59 actual work. |
| [PSOPlus](projects/psoplus-nx.md), CSS-10 · A | v1.2.0 VR Temple 27,6→30,1 and GP35,4→18,3 with verified cull, author route incl boss stock30. Older Episode II 23,8–30 stock CPU1020→29,2–30 CPU1428; newer docs 1224 advice. Not same build. |
| [Rogue Leader](projects/rogue-leader-nx.md), CSS-09 · B | 16 authored mission means 58,9–59,9 (Hoth59,7/Yavin59,1), handheld 1280×720 wide HD textures, excludes loads/pauses, actual clocks unknown. Dock 1080p dips. |
| [Rebel Strike](projects/rebel-strike-nx.md), CSS-02 · A | 28 Dec 720p handheld CPU1785/GPU460, pack: five scenes avg60, Triumph24, Ralltiir28/17 in heavy. Same earlier 68 s 720p route FIFO fast 37,8 vs 32,4; p95/hardware stock unknown. |
| [SSX On Tour](projects/ssx-on-tour-nx.md) · A | Replay 29,3 unpaced, slowest tenth seconds 23, 45% seconds <30; separate test 31,0→32,9 at scale2→1,5. Normal frequencies author, specific readback unreported. |
| [F-Zero GX](projects/f-zero-gx-nx.md), CSS-07 · B | EFB1,4:3 Auto author stock: 60 game/present on tried circuits; EFB2 busy 35–47, machine setting ~50. Not all scenes; latest tag not the historical CSS run. |
| [FBK](projects/falsebound-kingdom-nx.md) · A | 0.20.0 1080p 2× MSAA 29,97 avg normal; Turbo heavy 14–20, clocks unknown, 0.21 DRS no rerun. |
| [Sonic Riders](projects/sonic-riders-nx.md), CSS-16 · A | Author stock races 30; light 60. OC 1785/1152/2133 demo 58,1/56,4 fps, 77/385 steps >16,7 ms, never claim 60 sustained. |
| [Sonic Heroes](projects/sonic-heroes-nx.md) · A | OLED handheld app GPU384, effective sys-clk unverified, Seaside Hill 0→17 shader keys: 30→59,4; GPU19,9→4,37 ms. 1,5× OC report and dock shadow test separate. |
| [MP2](projects/metroid-prime-2-nx.md), CSS-13 · A | Old map 23,7→GPU-native map60 in 3 s windows; CPU batch ~18,8. No matched full gameplay FPS+clock or 0.5.1 cold test. |
| [Sunshine](projects/super-mario-sunshine-nx.md), CSS-17 · A | 2× Plaza ~27 at handheld 307,2/1331,2 vs60 at boost 768/1600, CPU1020 both. 60 at 1×/2× dock stock or handheld boost, mod/tester distinction; independent 30 different config. |
| [SwitchWaker](projects/switchwaker.md), CSS-19 · A | 30 sim, opt-in 60 interpolated presents; WW 1020/460 under report against OpenGL ES, worker about 14,5–19,7→1,5–2,1 ms and lower GPU in observed route. 1080p dock output no stable 60 sim. |
| [SFA](projects/star-fox-adventures-nx.md), CSS-11 · B | Author near60 handheld stock some scenes, dock heavy. Actual stock clocks/scene durations/p95 no trace. Cache DB seconds are startup, not rate. |
| [Twin Snakes](projects/twin-snakes-nx.md), NGC-11 · B | WIP authored 19–20 presented in selected game at PAL 50 Hz, effects absent, clocks unknown, no release. |
| [Fire Emblem](projects/fire-emblem-por-nx.md), CSS-04 · B | Mostly60 author stock tested early/parts to chapter12, load dips; large spells 30 blended to 60. 720/1080 outputs not internal test controls. |
| [Scooby](projects/scooby-doo-no100f-nx.md), NGC-14 · A | 12×600 frames: 31,55 ms old/new on Mystic Manor, CPU1020/GPU384/EMC1331,2 readback, dense f001 dock **scene** 48,19 ms. 0.1.2 no repeat timing. |
| [Harvest Moon](projects/harvest-moon-magical-melody-nx.md), CSS-08 · C | 720p/30 official description, v0.2.0 reports steadier and leak fixed, no paired timing or all-game coverage. |
| [Kirby Air Ride](projects/kirby-air-ride-nx.md), CSS-01 · C | Smooth author Switch Lite, no exact FPS/clock/resolution. v0.1.2 thread startup correctness, not rate. |
| [MK Deadly Alliance](projects/mortal-kombat-deadly-alliance-nx.md), CSS-05 · C | Menu/fights author smooth, 1785 CPU default, cap/stock need unknown. v0.5 two-player distinct. |
| [MK Deception](projects/mortal-kombat-deception-nx.md), CSS-06 · B | Arcade 59,8 avg ten minutes GPU460,8; CPU/RAM called stock, no readback tail, not 307,2 or full modes. |
| [Party Board](projects/mario-party-4-nx.md), CSS-12 · B | Preview ~60 boards/minigames in one device; 0.4 THP 37/45→60 for two movie screens, handheld profile 460,8, full 61 not measured. |
| [Animal Crossing](projects/animal-crossing-gcnx.md), CSS-18 · B | Beta 60 claimed handheld requested 460, DRS busy 432–540p vs cap720, cold ≈1 min. Don't apply to all configs/current 1.0.2. |
| [Alek](projects/twilight-princess-alek.md), CSS-20 · A | Older median30 Quality not comparable with 1.2.x. v1.2.1 720p handheld 2017 original, stock CPU, Fancy interpolation, mod off. Balanced GPU384 Hyrule Field 58,7 avg/Performance GPU460,8, GPU stages13 vs9 ms bounds. |
| [Strikers](projects/super-mario-strikers-nx.md), CSS-21 · C | NVK release and high rates claims, no comparable Switch route. Vita 20→60 not Switch. |
| [souldbminerr](projects/dusklight-souldbminerr.md), CSS-22 · C | Thread title 720p30 stock/2×, author says NXVK/Vulkan. Video mild OC (RAM1600/GPU460), reports 30–40; no matched A/B, not deko. |
| [HayatoG](projects/dusklight-hayatog.md), CSS-24 · B | v1.4.1-opt ~40–50 at 720p optimized settings, lower res target 60 interpolated/30 physics; exact clocks unknown, later Boost+ 1785/921/1600 separate. |
| [Melee](projects/melee-nx.md), CSS-23 · B | 55,4 reported at 4 chars/720p and author stock in old NVK; reports high load even after OC. New deko source not same benchmark. |
| [ROTK](projects/return-of-the-king-nx.md), NGC-16 · C | First release and graphics/decoder validation without comparable combat FPS/mode/clocks. |
| [TTT](projects/two-towers-nx.md), NGC-17 · B | Front-end ~60/Bink ~30, hardware movie/menu/select. Not evidence of any battle rate. |
| [SpongeBob Rust](projects/spongebob-movie-recomp.md), NGC-18 · C | README 60 claim, no matched clock/route trace, old change log includes other platforms. |
| [Dehydrated](projects/spongebob-movie-dehydrated.md) · C | PC 59,94/pacing experiments are not Switch perf. Build/functional status only for exact native port. |
| [True Crime NYC](projects/true-crime-nyc-nx.md) · B | 10–20 first mission heavy, output1280×720, default internal768×720, no clock/test pairing, not whole city. |
| [Splinter Cell](projects/splinter-cell-gc-nx.md), CSS-03 · C | First level/renderer functional claims, no FPS/clocks. |
| [Melee NetPlay](projects/melee-nx-netplay.md) · C | 60 OC Erista goal, <0,5 ms experimental rollback snapshots not render FPS. |
| [Harry Potter](projects/harry-potter-gc-recomp-nx.md) · X/А | Azkaban 17min Switch median29,4 (25–28 heavy), Chamber early40–60 clocks n/d, Goblet gameplay Mac only. On-device hybrid, not D baseline. |
| [Cachalote](projects/cachalote.md) · X/В | Author anonymised selection handheld 1020/307/1331 at1×, usual60, CPU3–13/GPU1–6, race start43–57; renderer and concrete game ID not tied to row. |
| [SwitchWaker UA](projects/switchwaker-ua.md) · X | Same source HEAD, no isolated UA variant benchmark. |
| [Finding Nemo](projects/finding-nemo-nx.md) · X / [dusk 404](projects/dusklight-givethesourceplox.md) · X | No accessible implementation evidence; no FPS. |

## Следующее будущее сравнение для D

При 60 deadline 16,67 ms, при 30 — 33,33; переписать сценарий в точный trace, не делать несколько базовых прогонов без причины. Паспорт: console Erista/Mariko, internal/EFB/scale & output, dock, actual CPU/GPU/EMC, cold/warm, same scene/save/camera route, clock/pacing/cap, build IDs of ELF/NRO, game vs present vs interpolations, CPU/GP/render and GPU timings excluding wait, draw/geometry/copy counts, mean/p95/p99 and misses. Никакая строка этой таблицы не является обещанным FPS Metalcomp.
