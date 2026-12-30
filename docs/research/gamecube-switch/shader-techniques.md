# GX/TEV шейдеры, compiler cache и прогрев

[Граница графики](graphics-techniques.md) · [Сводка FPS](performance-evidence.md).

## Два разных API pipeline

1. **Aurora-derived.** GX BP/CP/XF, texture/color/alpha/indirect/depth policy → WGSL → Tint GLSL → uam DKSH; key includes stage, binding/attribute layout, translator/compiler revision and build identity. [LM](projects/lm-nx.md) no Dawn device, [MP2](projects/metroid-prime-2-nx.md), [Melee](projects/melee-nx.md), [SFA](projects/star-fox-adventures-nx.md), [Rogue/Rebel](projects/rogue-leader-nx.md) adapt object/lifetime boundary. Binding 15 for immediates in those bridges is a chosen contract, not universal deko register.
2. **GX GLSL generators.** [Riders/Heroes](projects/sonic-riders-nx.md), [MKDD](projects/mkdd-nx.md), [F-Zero](projects/f-zero-gx-nx.md), [FE](projects/fire-emblem-por-nx.md) preserve TEV shape separate from values; generic correctness fallback, specialization for known stable structures in local capture. Check named shaders/depth/alpha/indirect and GPU memory allocation. [Sunshine](projects/super-mario-sunshine-nx.md) preserves GL shader-generation contract through dkgl/uam; not required GL runtime. Runtime uam in forks is explicitly ported/built as library; upstream [deko3d](https://github.com/devkitPro/deko3d/tree/373bfd43d8b2d805fa2eb7d406dbb823032df958) does not magically compile GLSL.

## Key count, miss and evidence

| Пример | Что доказано |
|---|---|
| [Heroes](projects/sonic-heroes-nx.md) | 17 distinct keys cover 31743 requests in one early scene; 30→59,4, GPU 19,9→4,37 ms. Cold no keys and prepared keys not the same workload phase. |
| [LM](projects/lm-nx.md) | 6110 pipeline requests but 2028–2051 compiled shader entries, 772–778 s console with 3 prep threads; web worker build ~20 s on one host, warm read ~3,6 s reference. Distinguish requests, keys, stages, unique DKSH byte strings. |
| [SFA](projects/star-fox-adventures-nx.md) | 1328 compiled shaders and 10319 pipeline recipes; external compiler-ID blob plus in-memory recipes (prior merge cost ~32/6 s). Different compiler rejects binary, may use recipe and rebuild not reinterpret stale DKSH. |
| [MP2](projects/metroid-prime-2-nx.md) | Cold unseen Agon area new keys, 515275 skipped draws, 203 pipelines, freeze ~20 s; first pass that skips missing shader is not visually valid 60. Worker affinity + min queue integration and cache coverage are separate changes. |
| [Rebel Strike](projects/rebel-strike-nx.md) | Shader pack reduces discovery stalls, but first unknown mission can still 10–25; request trace and startup ~3 s are separate outcomes, warmed route alone does not demonstrate start. |
| [MKDD](projects/mkdd-nx.md) · [Melee](projects/melee-nx.md) | MKDD parallel compile startup regression with existing glprog.bin is Windows AMD; deliberately remove that unsupported cache in that context, not delete NX shader default. Melee old NVK and current deko sample seeded/unseeded are separate. |

**Correctness first.** [Riders](projects/sonic-riders-nx.md) found vector-indexing miscompile/spills and excluded pattern in shader source; [FE](projects/fire-emblem-por-nx.md) notes suspected TEXS pairing but not universal result; [MP2](projects/metroid-prime-2-nx.md) needs buffer robustness, cache-check can't stand in for bounds. Same source WGSL/GLSL compiled is not shader equivalence without matching alpha/TEV rounding.
**For Metalcomp:** local own scene recipe collection, precompile fixed shaders, use warmed and deliberately missing/invalid cache as separate functional cases, report stable post-warm rather than hiding stutter; disk format version/hash/lineage, bounded enrollment and write-once/journal safety. No donor binary caches or proprietary assets.
