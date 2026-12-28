# İskele

**An independent OpenTTD fork with day and night lighting, seasonal trees and wind.**

Watch the light change around the clock tower. All three frames come from the same running game on an Apple Silicon Mac, with the camera fixed in place.

| Night | Dawn | Day |
| --- | --- | --- |
| [![Town and clock tower in moonlight](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/night.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/night.webp) | [![Warm light over the same clock tower](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/dawn.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/dawn.webp) | [![Town and grove in daylight](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/day.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/day.webp) |

**Development preview** · [Lighting changes](https://github.com/productdevbook/iskele/pull/1) · [OpenTTD 4K graphics project](https://github.com/productdevbook/openttd-4k)

## Street comparison

| Earlier town | Updated streets |
| --- | --- |
| [![Town with grass verges](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/town.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/town.webp) | [![Limestone lane markings, wider houses and paved doorsteps](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/street.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/street.webp) |

The two screenshots show the same town on a Mac. With Sokak (MKS2) active, grass verges beside houses use the pack’s paved surface. Road ownership, traffic rules and building placement stay the same. The updated artwork adds dashed limestone markings, wider façades and stone doorsteps. Konak and Mahalle cover all 110 standard town tile IDs across the four climates.

## Towns and controls

| A three-platform station beside the town | Game Options in Turkish |
| --- | --- |
| [![Town with timber houses and a glazed railway station](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/station.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/station.webp) | [![General options including lighting and tree season](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/options.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/options.webp) |

Click the **date** at the bottom of the map to switch lighting or preview a season. A sun, sunset or crescent next to the date shows the current light. The same controls are available under **Game Options → General**. These settings are local and do not advance the game calendar.

The station and town screenshot uses separate graphics packs, including Konak for all 31 standard temperate town building types, Sokak for roads and stops, and Gar for conventional rail stations and depots. The engine does not install these packs. The interface colours, caption details and settings layout work without them.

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

## Seasonal trees and wind

| Spring | Summer | Autumn | Winter |
| --- | --- | --- | --- |
| [![Koru trees in spring](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/season1.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/season1.webp) | [![Koru trees in summer](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/season2.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/season2.webp) | [![Koru trees in autumn](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/season3.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/season3.webp) | [![Koru trees in winter](https://raw.githubusercontent.com/productdevbook/iskele/main/.github/iskele/season4.webp)](https://github.com/productdevbook/iskele/blob/main/.github/iskele/season4.webp) |

The **Bosphorus | Koru** NewGRF is an optional graphics pack. If you have `koru.grf`, place it in your [NewGRF directory](https://github.com/productdevbook/iskele/blob/main/docs/directory_structure.md), enable one edition of Koru in NewGRF Settings and start a **temperate** game in this fork. The engine runs without Koru.

Search Settings for **Tree season** or use the in-game console. The selection is local to your client and leaves the simulation date unchanged.

| Console command | Tree appearance |
| --- | --- |
| `setting gui.tree_season 0` | Follow the calendar (default) |
| `setting gui.tree_season 1` | Spring |
| `setting gui.tree_season 2` | Summer |
| `setting gui.tree_season 3` | Autumn |
| `setting gui.tree_season 4` | Winter |

In calendar mode, trees change in groups on the 1st, 8th, 15th and 22nd of March, June, September and December. Dead trees retain their original sprites.

### Compatibility and quick test

- **MKT3** includes 456 seasonal sprites and 912 wind sprites. Mature trees have 12 frames per season, including a resting frame.
- **MKT2** supports static seasons when its seasonal set contains 456 sprites. Earlier packs with only 76 seasonal sprites use their ordinary tree graphics.
- Other climates and tree sprites supplied by a different pack keep their usual appearance.

To check MKT3, find a group of mature deciduous trees, select **Autumn**, enable **Full animation** and unpause at normal zoom or closer. Watch for gusts separated by calm periods and leaves drifting to the ground. Zoom out beyond normal or turn off **Full animation** to see the static autumn foliage. Switch to **Winter** to compare bare branches with evergreen crowns, then select **Follow calendar** to resume seasonal changes.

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
