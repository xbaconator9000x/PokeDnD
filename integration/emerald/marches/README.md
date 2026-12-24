# Marches 04 • Overworld perspective

Apply this version directly to a fresh base. It supersedes Marches 01 through 03. Retained pieces come from the base game. Oldale cottages use timber walls and straight-sided thatch with stepped eave shadows. The Littleroot lab exterior becomes the Round Chimney tavern with a hanging tankard sign. The lab interior and story events remain in place. Interior changes are carried forward from 01.

## Source install

Use Node.js 22 or later and a disposable clean checkout of pokeemerald-expansion at 4da9230cf7c1f1d7b0d47b45783b202666fffece. Run from this folder before building graphics.

    node install.cjs check /path/to/expansion
    node install.cjs source /path/to/expansion

The installer checks original file hashes before writing. Continue with the normal PokéDnD build. Petalburg now uses 267 tiles, including 108 new graphics slots.

## Local preview

    node install.cjs gba "Emerald.gba" "Marches02.gba"

Use an unmodified English Emerald file and a new output filename. This tests the graphical replacement on the original game. The combat engine is separate.

## Art

Edit tiles.json to change the graphics. Each data key is a decimal local tile index with 64 hexadecimal palette slots in row order. The edits keys are byte offsets of 16-bit metatile words. The indexed PNG sheets in the download use one sample palette per tileset and show transparent gaps for unmodified tiles. Do not overwrite a complete source sheet with a sparse sheet.

Map previews in the download are static renders from the repacked map and graphics data. Animated doors, events, lighting and NPC layers are outside this check. Other specialist buildings and transport still need their own pass.
