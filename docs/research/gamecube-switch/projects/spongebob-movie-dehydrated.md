# The SpongeBob SquarePants Movie · Dehydrated

[aidp2/tssm-ports](https://github.com/aidp2/tssm-ports) · [закреплённое дерево 306afee0b99644960ee8b57a7825bdaa64eb56bf](https://github.com/aidp2/tssm-ports/tree/306afee0b99644960ee8b57a7825bdaa64eb56bf)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (106 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и ветки

Это исходная семейная декомпиляция GameCube в C/C++, не Rust AOT выше. Ground truth Switch — ветка switch @ 306afee, не общий PC HEAD из v0.9.10. CMake unity wad TUs/portable RenderWare via librw, devkitA64, SDL3 from prefix, FFmpeg video, OpenGL3/Mesa/EGL. Из оригинала остаются игра и playback contracts; assets владельца не поставляются. Xbox extras optional, не меняют исходную платформу основного случая. Coop-switch отдельно историческая до объединения с 0.9.9. [README.md](https://github.com/aidp2/tssm-ports/blob/306afee0b99644960ee8b57a7825bdaa64eb56bf/README.md#L40-L58) [CMakeLists.txt](https://github.com/aidp2/tssm-ports/blob/306afee0b99644960ee8b57a7825bdaa64eb56bf/CMakeLists.txt#L1-L28) [docs/SWITCH.md](https://github.com/aidp2/tssm-ports/blob/306afee0b99644960ee8b57a7825bdaa64eb56bf/docs/SWITCH.md#L320-L342) [tools/switch/build_port.sh](https://github.com/aidp2/tssm-ports/blob/306afee0b99644960ee8b57a7825bdaa64eb56bf/tools/switch/build_port.sh)

## Graphics/timing и ограничения

Full RenderWare replacement graphics выше GX API; нет native TEV-lifter/external deko backend, device state from GL. EFB-like effects отдельно описаны (temporal/blend/water, alternate Xbox effects), не переносятся как эквивалент Xbox/NX. [docs/RENDERING.md](https://github.com/aidp2/tssm-ports/blob/306afee0b99644960ee8b57a7825bdaa64eb56bf/docs/RENDERING.md) [docs/PACING.md](https://github.com/aidp2/tssm-ports/blob/306afee0b99644960ee8b57a7825bdaa64eb56bf/docs/PACING.md): cap, game step, VI/flip раздельно, PAL/NTSC различают; desktop 59,94/119,88 pacing тест частично эмулирован, не Switch FPS. [fe80db41077e](https://github.com/aidp2/tssm-ports/commit/fe80db41077e7b9bb71fa1a45dc8a725b8f43438) normalise frame times after HOME, [fbeceb62e75b](https://github.com/aidp2/tssm-ports/commit/fbeceb62e75be6a8a65f1bc4bf96e273f80243ae) long-frame co-op sync, не аппаратный GPU speedup. Девять heads: ранние co-op, desktop/mobile/3DS и Switch отдельно; release label не гарантирует native device frame pacing. У Switch Guide перечислены уровни 60, но не clocks/scene logs/p95 и нет подтверждённого 60 всей игры.

Для Metalcomp переносимы тесты двоякого game clock/present, validation of re-entering after HOME и menu/main media pacing; неподходящие GLES/Mesa и optional extras не донор.

## Проверенная публичная история

- Git: 9 advertised heads (9 с прочитанным commit record), 8 tags, 903 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 585 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- 3ds: [86479dad35e9](https://github.com/aidp2/tssm-ports/commit/86479dad35e93497c41fedfefe4534ad8f5dad78)
- android: [4a829ac60856](https://github.com/aidp2/tssm-ports/commit/4a829ac60856fed8600aff78b9600a44f9b25c37)
- coop: [e72c16180244](https://github.com/aidp2/tssm-ports/commit/e72c161802449cd8671a00356f66fa23f4911b04)
- coop-android: [ecad931bb90b](https://github.com/aidp2/tssm-ports/commit/ecad931bb90b3907b1d6186c1fb146291702bf98)
- coop-switch: [b094c8d7e881](https://github.com/aidp2/tssm-ports/commit/b094c8d7e881c0c909a39fb5b437dfef983f63e4)
- linux: [29dcb22339da](https://github.com/aidp2/tssm-ports/commit/29dcb22339da62a6639ce543ca6337b354807246)
- mac: [28e0415ee796](https://github.com/aidp2/tssm-ports/commit/28e0415ee796f78e3840dad6e574c85b53cbdc61)
- pc: [23ff390374cb](https://github.com/aidp2/tssm-ports/commit/23ff390374cb2350488d430e58054ef6d44b70d4)
- switch: [306afee0b996](https://github.com/aidp2/tssm-ports/commit/306afee0b99644960ee8b57a7825bdaa64eb56bf)

</details>

- [Issues](https://github.com/aidp2/tssm-ports/issues): 4/4 видимых заголовков; [PR](https://github.com/aidp2/tssm-ports/pulls): 0/0; открыты тексты 4/4 выбранных обсуждений по технической релевантности. [Releases](https://github.com/aidp2/tssm-ports/releases): 8 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #4](https://github.com/aidp2/tssm-ports/issues/4): Game crashes during bungee challenge.
- [issue #1](https://github.com/aidp2/tssm-ports/issues/1): It doesn't seem to work with the german PS2 version. Could you please make it work with the german version 🙏..
- [issue #2](https://github.com/aidp2/tssm-ports/issues/2): Damage clouds don't work properly above 30fps.
- [issue #3](https://github.com/aidp2/tssm-ports/issues/3): coop mod.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 1 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
