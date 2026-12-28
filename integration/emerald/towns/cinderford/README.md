# Cinderford R2

Original 48 x 34 settlement, 16-pixel cells. Collision 1 = impassable, 0 = walkable. Map has revised cottage placement, garden and stall crops, board and bridge rail collision and dock edge. Actor and door coordinates are cell coordinates. Route waypoints are designed for the portable preview; the private native test uses Emerald wandering.

Native English Emerald private binary patch tested in mGBA with 16 D&D object graphics, 539 8x8 tile entries, 229 metatiles, 13 background palette banks and eight paired NPC palette banks. See verification.txt for observed coordinate traces. All 1,632 installed collision cells match authored data. Native warp/event integration for the pinned expansion build is pending. The temporary test substituted a single stock map slot and does not establish a campaign-ready native build. Private patch, preview and artwork are not included in public source.
