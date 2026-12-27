# Marches 21 • Town interiors

Apply to a fresh base. This replaces versions 01 through 20 and includes their outdoor work.
Revision 20 replaces the plain backing under the crystal ball with matching wall and floor tiles in the standard inn layouts. The original PC interaction remains.
Revision 21 preserves both backgrounds during PC activation and shutdown. Two alternate orb tiles pulse with the native PC effect and remain lit until dismissal. Only the standard inn layouts receive these replacements. PC text and menus remain unchanged. The English Emerald preview was tested on both floors in mGBA. Expansion source compilation remains unverified.
 
Revision 19 narrows inn wall shadows, grounds the scrying tables and candle stands, redraws low bookcases and raises the reception desk across the attendant. Both routes were replayed in mGBA.

Revised furniture, stonework and casks use separate top and front shading and short cast shadows. These are static tiles. The tavern has a black perimeter and three corrected furniture collisions. The inn landing has two cleared floor cells, two walkable mats and rearranged furnishings. The shop counter obscures the clerk’s feet.
The guild pillars sit on the original blocked footprints. Stone courses repeat across the maze junctions. Freestanding tables have legs and a thin lip. The inn landing has raised windows, books, chests, candles and rugs. Cask.png is transparent. Other new furniture extracts show their installed backgrounds.

The shop has mounted arms, armour, herbs, scales, grain sacks, scrolls and provisions. Arms.png, Armour.png, Grain.png and Scrolls.png are the new display modules. Earlier stock variants remain available separately. The merchandise is decorative. The revised cask, framed scrying glass and two shelves are separate PNGs in the download root. The furniture subfolder retains earlier variants. The scrying glass uses Building palette 5 and the shared PC interaction remains unchanged.
The tavern, shop and both inn levels have timber floors. Petalburg uses slate grey flagstones and Rustboro has staggered slate pavers. The timber stairs follow the original escalator profiles at each landing. The original escalator movement and animation scripts still apply.

- The Littleroot lab is dressed as the Round Chimney tavern, with a hearth, stools, dishes, casks, bottle racks and timber counters.
- Shared Shop and Pokémon Center graphics cover standard merchant rooms, inn reception and an upstairs corridor with two decorative doors.
- Petalburg Gym has a council table, training rugs, sword racks, heraldry and pillars. Rustboro Gym has stone paving and stone maze walls. Other specialised gyms are unchanged.
- The shared computer graphic becomes a scrying orb.

The installer checks the affected cells in layouts.json and preserves NPCs, warps and scripts. Guest rooms and new warps are not implemented. Visual furniture can overlap walkable tiles. The original stories, shop inventory and healing scripts still apply. Event-driven graphics may overwrite some art. Tested nine walking routes and clerk dialogue in mGBA. Temporary test NPC placements and cutscene suppression are excluded from the installer. The expansion source build remains unverified.

The download includes 31 reusable indexed PNGs in furniture. Some include matching floorboards or walls. furniture.json stores each piece as rows of hexadecimal palette indices. Index zero is transparent. These standalone pieces retain the Marches 07 colours in furniture-palette.json. Each installed interior uses its own secondary palette slot. Keep the supplied palette and tile references together.

## Source install

Use Node.js 22 or later and a disposable clean checkout of pokeemerald-expansion at 4da9230cf7c1f1d7b0d47b45783b202666fffece. Run from this folder before building graphics.

    node install.cjs check /path/to/expansion
    node install.cjs source /path/to/expansion

The installer checks original file hashes before writing. Continue with the normal PokéDnD build. Petalburg now uses 283 tiles, including 124 new graphics slots.

## Local preview

    node install.cjs gba "Emerald.gba" "Marches21.gba"

Use an unmodified English Emerald file and a new output filename. This tests the graphical replacement on the original game. The combat engine is separate.

## Art

Edit tiles.json to change the graphics. Each data key is a decimal local tile index with 64 hexadecimal palette slots in row order. The edits keys are byte offsets of 16-bit metatile words. The indexed PNG sheets in the download use one sample palette per tileset and show transparent gaps for unmodified tiles. Do not overwrite a complete source sheet with a sparse sheet.

Map previews in the download are static renders from the repacked map and graphics data. Animated doors, events, lighting and NPC layers are outside this check. Other specialist buildings and transport still need their own pass.

## Notices

The freestanding sign uses General metatile 0x003. The right wall of the Round Chimney has a cast shadow. The hanging tankard is unchanged.

In maps using the Petalburg secondary tileset, place 0x26F and 0x273 across the upper row, with 0x277 and 0x25F below them respectively. This makes a 32×32 board. Set the footprint impassable and attach a read event if needed. These tiles have a grass base. The board does not change map or event records. The download includes standalone indexed transparent PNGs for other backgrounds.
