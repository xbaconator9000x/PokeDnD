# PokéDnD • Marches tileset 01

Eight indexed Emerald tilesets, 410 written 8×8 character slots and 258 distinct pixel patterns. Mirrored pieces and repeated pieces share designs. These replacements affect town architecture, the Oldale and Littleroot buildings, three contest halls, signs, banners, household fittings and the starting lab.

## Applying to PokéDnD

Use Node.js 22 or later. Run from this directory with a clean copy of pokeemerald-expansion at 4da9230cf7c1f1d7b0d47b45783b202666fffece. The source command writes to that checkout. Use a disposable checkout and run once before building graphics.

    node install.cjs check /path/to/expansion
    node install.cjs source /path/to/expansion

Continue with the normal PokéDnD build. The installer validates the original indexed images and metatiles, edits the existing pixel indices, and increases the Petalburg graphics count from 159 to 237. No new palettes are allocated. Map layout, collision, warp and event records are unchanged.

## Local Emerald preview

    node install.cjs gba "Emerald.gba" "Marches.gba"

Supply an unmodified English Emerald file. The tool checks its SHA-256, relocates the eight graphics streams into unused space, verifies decompression, and creates a new file. The output is a visual preview with the original gameplay. It does not include the PokéDnD combat engine.

## Editing

tiles.json contains one entry per tileset. Each data key is a decimal local tile number. Each value is 64 hexadecimal pixel indices ordered from top left, 8 per row. The edits keys are byte offsets in metatiles.bin and the values are little-endian 16-bit tile references. The installer reads tiles.json. Reference sheets use 16 tiles per row with unedited slots left transparent. Each uses one representative palette. The game selects the actual palette and flip flags per 8×8 tile. Avoid importing the entire sparse sheet over a base tileset.

## Coverage and testing

The two output paths were compared for every changed tile and metatile word. Static map previews use the patched Emerald data, with no NPC, weather, script, animation or time-of-day layers. The new art has not been playtested in an emulator. Some animated doors, screens and event-driven graphics can still show the old art. Some text and interactions will describe the old buildings.

Remaining work includes city-specific high rises, ports, ships, industrial sites, transport, specialty interiors and battle facilities. Terrain, forests and water retain their original art.
