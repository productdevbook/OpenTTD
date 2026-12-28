# İskele

**An independent OpenTTD fork with a day and night cycle for familiar towns.**

Watch the light change around the clock tower. All three frames come from the same running game on an Apple Silicon Mac, with the camera fixed in place.

| Night | Dawn | Day |
| --- | --- | --- |
| [![Town and clock tower in moonlight](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/night.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/night.webp) | [![Warm light over the same clock tower](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/dawn.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/dawn.webp) | [![Town and grove in daylight](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/day.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/day.webp) |

**Development preview** · [Lighting changes](https://github.com/productdevbook/iskele/pull/1) · [OpenTTD 4K graphics project](https://github.com/productdevbook/openttd-4k)

## Try the lighting

Build the `main` branch using the [OpenTTD build instructions](https://github.com/productdevbook/iskele/blob/main/COMPILING.md). Start a game with a 32-bit graphics renderer and search Settings for **Landscape lighting**. You can also use the in-game console.

| Console command | View |
| --- | --- |
| `setting gui.day_night 0` | Daylight, the default |
| `setting gui.day_night 1` | A full cycle every 4,096 simulation ticks, about two minutes at normal speed |
| `setting gui.day_night 2` | Twilight |
| `setting gui.day_night 3` | Night |

Pausing the game freezes the cycle. The setting affects your view and leaves the simulation and save format unchanged. Labels and controls stay readable. Some animated colours, especially water, can remain bright. Individual buildings do not have night lighting yet.

The screenshots use OpenGFX2 High Def 0.8.1 with the Meadow, Bosphorus and Koru graphics packs. Those optional graphics are separate from this engine repository. You can try lighting without them.

## Contributing to İskele

[Report a bug or suggest a feature](https://github.com/productdevbook/iskele/issues/new/choose) or [open a pull request](https://github.com/productdevbook/iskele/compare). Everyone is welcome to contribute. Target `productdevbook/iskele` on `main`. Maintainers review and merge changes manually. See the [contribution guide](https://github.com/productdevbook/iskele/blob/main/.github/CONTRIBUTING.md).

## Following OpenTTD

| Branch | Purpose |
| --- | --- |
| [main](https://github.com/productdevbook/iskele/tree/main) | İskele development, including reviewed upstream updates and local features |
| [master](https://github.com/productdevbook/iskele/tree/master) | A clean tracking branch for [OpenTTD/master](https://github.com/OpenTTD/OpenTTD/tree/master) |
| `feature/*` | Work in progress for this fork |

[Check for updates and prepare an integration PR](https://github.com/productdevbook/iskele/blob/main/.github/iskele/UPDATES.md). Upstream releases do not automatically replace an installed build. There is no packaged İskele release yet.

## Credits and licence

İskele is an unofficial fork of [OpenTTD](https://github.com/OpenTTD/OpenTTD). The engine is distributed under [GNU GPL version 2](https://github.com/productdevbook/iskele/blob/main/COPYING.md), with the [third-party exceptions listed by OpenTTD](https://github.com/productdevbook/iskele/blob/main/README.md#30-licensing). See the [original project guide](https://github.com/productdevbook/iskele/blob/main/README.md) and [credits](https://github.com/productdevbook/iskele/blob/main/CREDITS.md). The graphics shown include work by the [OpenGFX2 contributors](https://github.com/OpenTTD/OpenGFX2/tree/0.8.1).

Keep fork-specific changes in this repository. Please respect the [upstream contribution policy](https://github.com/OpenTTD/OpenTTD/blob/master/AGENTS.md).
