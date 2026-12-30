# Harry Potter · Azkaban NX, Chamber NX и generic GC Recomp NX

[danillovsky/gc-recomp-nx](https://github.com/danillovsky/gc-recomp-nx) · [закреплённое дерево ba3aae49cb44396427da8c01fbc60b5dda57ac1a](https://github.com/danillovsky/gc-recomp-nx/tree/ba3aae49cb44396427da8c01fbc60b5dda57ac1a)

**Статус:** Пограничная технология / эксперимент: не маршруты desktop AOT Metalcomp.
 Использовано исходное локальное подмножество (54 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и три отдельных порога

GEKKO PPC→ARM64 emitter gekko-recomp + Starlet GX/OpenGL ES, specific patches pinned (gekko d9e63cc, Starlet 417a87a), собственные runner Azkaban GAZE69 и Chamber GHSE69. Mac ARM64 frontend строит/проверяет host; штатный NRO переводит PPC на первом запуске, cache GCBE и relocation в executable libnx JIT memory. Это не интерпретация каждой инструкции в play, но **не разрешённый desktop AOT путь Metalcomp**. Верхний CMake DolRecomp smoke лишь отдельный proof, не production toolchain. SDL2, EGL/GLES, separate game/GX/GL cores и per-thread allocator. [README.md](https://github.com/danillovsky/gc-recomp-nx/blob/ba3aae49cb44396427da8c01fbc60b5dda57ac1a/README.md#L53-L85) [README.md](https://github.com/danillovsky/gc-recomp-nx/blob/ba3aae49cb44396427da8c01fbc60b5dda57ac1a/README.md#L115-L122) [docs/LABORATORIO.md](https://github.com/danillovsky/gc-recomp-nx/blob/ba3aae49cb44396427da8c01fbc60b5dda57ac1a/docs/LABORATORIO.md#L21-L60) [CMakeLists.txt](https://github.com/danillovsky/gc-recomp-nx/blob/ba3aae49cb44396427da8c01fbc60b5dda57ac1a/CMakeLists.txt) [tools/gcbe_function.py](https://github.com/danillovsky/gc-recomp-nx/blob/ba3aae49cb44396427da8c01fbc60b5dda57ac1a/tools/gcbe_function.py)

- Azkaban на Switch 1: автор 17 мин, mediana 29,4 FPS, 25–28 при >1000 draws/frame; clocks не указан. Chamber: 40–60 в раннем 3D с camera-based wide, не все сцены. Goblet GH4E69: 600 s generic Mac run с gameplay, при отдельных тяжёлых 3D 10–13; Switch build/transfer не доказал gameplay. [docs/PROGRESS.md](https://github.com/danillovsky/gc-recomp-nx/blob/ba3aae49cb44396427da8c01fbc60b5dda57ac1a/docs/PROGRESS.md#L85-L104)
- [fa2129e0c7d2](https://github.com/danillovsky/gc-recomp-nx/commit/fa2129e0c7d2a12026478e00350bf32c4ae5c9db), [1699005e2db7](https://github.com/danillovsky/gc-recomp-nx/commit/1699005e2db721bfaa189c504d2283b903be8ebd), [5ab1eabfba6b](https://github.com/danillovsky/gc-recomp-nx/commit/5ab1eabfba6b8917c8c1215fff4be3dee3147b13) chronology HD textures, render-scale, actual camera, disabled array vertex/map format; no separate Switch gains. PC ANGLE Vulkan over SwiftShader 17–27 at 3,6 cores in test, **software host bottleneck** not comparison to GX/deko on console.
- [f1cd5cf84218](https://github.com/danillovsky/gc-recomp-nx/commit/f1cd5cf8421846775a48010cf93866ee186ac381), [docs/PROGRESS.md](https://github.com/danillovsky/gc-recomp-nx/blob/ba3aae49cb44396427da8c01fbc60b5dda57ac1a/docs/PROGRESS.md#L39-L72) generic discovery of long-lived registers and missing function, cache analysis key fix; cancelled experiments reused stale translation, results discarded. Same .gcbe byte-identical for two pinned ports after generic changes. No JIT/GL runtime for Metalcomp; can borrow instrumentation of native bytes/function and change stamp invalidation. DRS current tests not generalised across all games, 640×480–960×720 Mac observation not a Switch result.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 8 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 8 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [ba3aae49cb44](https://github.com/danillovsky/gc-recomp-nx/commit/ba3aae49cb44396427da8c01fbc60b5dda57ac1a)

</details>

- [Issues](https://github.com/danillovsky/gc-recomp-nx/issues): 0/0 видимых заголовков; [PR](https://github.com/danillovsky/gc-recomp-nx/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/danillovsky/gc-recomp-nx/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [fa2129e0c7d2](https://github.com/danillovsky/gc-recomp-nx/commit/fa2129e0c7d2a12026478e00350bf32c4ae5c9db): README.md, ROADMAP.md.
- [f1cd5cf84218](https://github.com/danillovsky/gc-recomp-nx/commit/f1cd5cf8421846775a48010cf93866ee186ac381): README.md, ROADMAP.md.
- [1699005e2db7](https://github.com/danillovsky/gc-recomp-nx/commit/1699005e2db721bfaa189c504d2283b903be8ebd): docs/PROGRESS.md, ports/gaze69/main.cpp.

[Карта охвата и методика](../coverage.md).
