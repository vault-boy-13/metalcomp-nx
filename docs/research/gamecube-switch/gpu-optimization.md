# GPU: измерения по работам и копиям

[GPU frontend](graphics-techniques.md) · [расход памяти](memory-optimization.md) · [источники](coverage.md#deep-technical-audit).

| Кейс | Профильная находка | Когда не переносить |
|---|---|---|
| [MKDD](projects/mkdd-nx.md) | Same-course GL→deko 42→53 screen FPS handheld 1,5×, CPU render 5–9→~2,5 ms. 15 EFB copies 9,35→5,4 ms группой: фильтр zero weights/copy resolution, прямая выдача кадра 14,60 против 16,56 ms with final copy. | Перед экономией проверить, что CPU/next draw не читает эту копию, deko 2D format у них фактически не активировался. 59,9 и 4× в других сценариях; часть «GPU» была ожиданием на 128-draw boundary. |
| [LM](projects/lm-nx.md) | 1016→634 draws at diagnostic split-depth off, real correct merge two targets 34,4→23,8 GPU ms. EFB readback removal −3,8 ms GPU только where no CPU value observed. | Нельзя отключать alpha ordering, intermediate quantization, redraw/peek consumers, hazards либо подразумевать одинаковый gain на других сценах. Active-target six-bit feedback стоил +11 ms. |
| [Heroes](projects/sonic-heroes-nx.md) | 17 shader keys покрыли сцену, 19,9→4,37 ms GPU; 6 fake WRITE locks shadows removed, 1 real CPU-written distortion remains. | Clock BIOS/app 384, sys-clk неизвестен; stable catalogue 60 не следует. Нельзя опускать реальный dependency. |
| [MP2](projects/metroid-prime-2-nx.md) | Repeated state skips 19,5→23,2, renderer alone insufficient. Native map GPU line expansion → 60 vs 23,7 for map, not all gameplay. | Naive CPU expansion was slower at fewer draws. Measure render work, not time at GPU submit. |
| [F-Zero](projects/f-zero-gx-nx.md) · [SSX](projects/ssx-on-tour-nx.md) · [Rebel Strike](projects/rebel-strike-nx.md) | EFB1 60 tested vs EFB2 35–47 busy (F-Zero); same SSX selected race 31,0→32,9 when scale 2→1,5; 16:9 in Rebel gave +14% draws in Linux Ralltiir, not just pixels. | Distinguish EFB internal / output / magnification / camera-frustum visibility. Lowering scale doesn't fix a CPU-flat base. |
| [Cachalote](projects/cachalote.md) · [FBK](projects/falsebound-kingdom-nx.md) | Dynamic resolution driven by GPU work with safe EFB clear transitions; 0.21 FBK corrected GPU-only DRS, no new hardware result. | Prefer GPU timing, cooldown/hysteresis, current pixel scale, vsync and sensitivity to transitions. Never lower quality solely from FPS when CPU bound. |

No independent comparison tested NVIDIA hardware on this task. Author timings may include GPU idle, CPU wait and diagnostic overhead; compare units/workload precisely. Cut before decode for provably pure objects, batch coherent commands, specialize shader programs and lower unnecessary render target copies, not remove core gameplay. Baseline fixed output and quality; shaders cold vs warm recorded independently.
