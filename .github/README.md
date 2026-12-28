# İskele

**An independent OpenTTD fork with a day and night cycle.**

## The classic town

These Mac screenshots show the same town with [OpenGFX2 High Def 0.8.1](https://github.com/OpenTTD/OpenGFX2/releases/tag/0.8.1) and no active NewGRFs. Compare the roofs, trees and roads as the light changes. The camera stays in place.

| Day | Twilight | Night |
| --- | --- | --- |
| [![Town at day](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/classic-day.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/classic-day.webp) | [![Town at twilight](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/classic-twilight.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/classic-twilight.webp) | [![Town at night](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/classic-night.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/classic-night.webp) |

Click the **date** at the bottom of the map to choose the lighting, or open **Game Options → General**. For a similar view, start a temperate game with seed 2345 and enter `zoomto 0` and `scrollto instant 56 81` in the console. Map generation also depends on the game version and world settings.

[Classic 4K launcher for macOS](https://github.com/productdevbook/openttd-4k)

## High-resolution rendering

[View the 4K town](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/classic-4k.png) · [View the 5K landscape](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/classic-5k.png) · [See the per-climate sprite inventory](https://github.com/productdevbook/iskele/tree/main/.github/iskele/coverage)

The renderer uses supplied high-resolution artwork first. When a larger image is missing, it repeats complete pixels including transparency and company colours. To try the optional edge treatment, search for **Refine missing zoom levels** in **Game Options → Advanced**.

On Retina Macs the resolution menu shows the actual rendering dimensions. Vehicle lists account for the separate parts of trains and helicopters. Narrow toolbars split into two pages to keep all 30 commands accessible.

### Thin lines at 4× zoom

| Pixel replication | Optional edge refinement |
| --- | --- |
| [![Stadium with stepped pitch markings](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/stadium-pixels.png)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/stadium-pixels.png) | [![Same stadium with diagonal lines reconstructed](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/stadium-strokes.png)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/stadium-strokes.png) |

These Mac captures show the same pitch with OpenGFX2 High Def 0.8.1. All four ground tiles supply only the normal zoom. Use `setting gui.refine_sprite_edges 1` to try the filter or `setting gui.refine_sprite_edges 0` for the default pixel replication. The filter follows narrow strokes and contrasting surface boundaries when the sprite enters the cache. A second pass uses local colour and diagonal continuity to treat unprocessed RGB patches. [Compare the first pass alone](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/stadium-lines.png). It leaves ambiguous intersections and tile boundaries alone, so steps can remain around the centre circle.

## Try the lighting

Build the `main` branch using the [OpenTTD build instructions](https://github.com/productdevbook/iskele/blob/main/COMPILING.md). Start a game with a 32-bit graphics renderer and search Settings for **Landscape lighting**. You can also use the in-game console.

| Console command | View |
| --- | --- |
| `setting gui.day_night 0` | Daylight, the default |
| `setting gui.day_night 1` | A full cycle every 4,096 simulation ticks, about two minutes at normal speed |
| `setting gui.day_night 2` | Twilight |
| `setting gui.day_night 3` | Night |

Pausing the game freezes the cycle. The setting affects your view and leaves the simulation and save format unchanged. Labels and controls stay readable. Some animated colours, especially water, can remain bright. Individual buildings do not have night lighting yet.

## Optional tree animation

Seasonal foliage and wind require compatible graphics in a temperate game. The base set keeps its usual trees. The lighting controls work independently.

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
