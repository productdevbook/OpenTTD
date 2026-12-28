# Classic graphics coverage

İskele uses the original colours and geometry supplied by the selected base set. A 4K monitor displays 3840 × 2160 pixels. A 4× sprite has four times the width and height of a normal sprite. Those measurements describe different things.

## OpenGFX2 High Def 0.8.1 on macOS

An instrumented build loaded each climate with seed 2345, a 32-bit renderer, maximum sprite resolution and no active NewGRFs. It decoded each normal sprite slot after the base set and its extra graphics had loaded. The four lists include shared IDs, inactive variants, effects and controls. They are inventories of slots, not counts of distinct buildings or vehicle models. Font, map generation and recolour entries were excluded.

| Climate and slot list | Normal slots | Supplied 4× | Enlarged from 2× | Enlarged from 1× | Output pixels checked |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Temperate](temperate.csv) | 10,921 | 6,970 | 540 | 3,411 | 59,365,056 |
| [Arctic](arctic.csv) | 10,921 | 6,966 | 540 | 3,415 | 59,425,456 |
| [Tropical](tropic.csv) | 10,921 | 6,928 | 540 | 3,453 | 59,376,256 |
| [Toyland](toyland.csv) | 10,921 | 6,829 | 540 | 3,552 | 61,749,088 |

The checker compared each enlarged pixel against the source pixel at its integer-scaled coordinates before padding, encoding or applying lighting. All 239,915,856 comparisons matched across red, green, blue, alpha and remap channels. This check covers integer enlargement only. Downsampling, native artwork at different zoom levels and display scaling can look different. Colours can also change with animation, company liveries and lighting.

The temperate set provided 4× artwork for 20 of the 1,112 standard vehicle slots. The remaining 320 rail, 576 road, 32 ship and 164 aircraft or rotor slots were enlarged. Slots may share artwork across models.

## Reading the CSV files

Each row lists the runtime sprite ID, base vehicle group, eligibility for optional edge processing, available zoom levels, dimensions of the resulting 4× canvas and whether the option was enabled. A value of 1 in a native column means the loader found that zoom in the chosen source. An ID outside the standard vehicle ranges is labelled Other. The CSV files contain no artwork.

## Optional edge processing

With refinement enabled, an instrumented cache scan compared the 2× and 4× buffers immediately before and after the line and surface filter. It changed 281 normal slots in temperate, 281 in arctic, 293 in tropical and 355 in Toyland. These are counts of changed slots, not a quality score. The four stadium ground tiles (1479–1482) were among them. The filter uses the same local tests for every eligible slot.

### Contours and textures

The second pass checks the four samples around each RGB pixel junction. It skips transparency, recolour masks, indexed sprites, straight boundaries and patches already changed by the first pass. Where a diagonal continues into neighbouring pixels, it estimates how much of each output pixel the edge covers. In low-contrast textures it applies half the bilinear correction to reduce visible blocks.

An additional scan compared the buffers immediately before and after this second pass. It changed 381 slots in temperate, 369 in arctic, 369 in tropical and 383 in Toyland. These sets can overlap with the first-pass counts. No alpha or remap channel changes were detected. A tile has no access to the artwork of its neighbours, so a curve crossing a tile boundary may retain steps.

## Settings and tests

Use **Game Options → Advanced** and search for **Refine missing zoom levels**. The default is off. To reset it from the console, use `setting gui.refine_sprite_edges 0`. Use `setting gui.sprite_zoom_min 0` to allow the highest available source resolution. A source resolution limit of 1× deliberately suppresses higher variants.

The optional setting applies to generated zooms for known map and vehicle IDs. For narrow strokes it blends opaque RGB samples according to coverage and selects whole palette colours for indexed graphics. It protects transparency, colour remapping and animated palette entries. It leaves supplied zooms available. Changing it clears the sprite cache. Saves and multiplayer simulation are unaffected.

The test suite includes exact replication at six integer scales, checks for protected colours and tests of vehicle bounds, rotors, multihead trains, toolbars and tooltip positions. Run `openttd_test` from the build directory.

[OpenGFX2](https://github.com/OpenTTD/OpenGFX2/releases/tag/0.8.1) artwork is credited to its contributors. The [4K](../classic-4k.png) and [5K](../classic-5k.png) PNGs are full-size map exports. They do not measure display refresh rate or live performance.
