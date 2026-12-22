# Oldale animation review

Each entry has one south-facing idle, a contact pose and two alternating steps. The first 64 catalog entries correspond to 2080-byte records in the base64, zlib-compressed roster.b64. Each record holds four 512-byte GBA 4bpp frames in that order followed by a shared BGR555 palette. The last 24 records are inventory icons, each with 288 bytes of tiles and 32 bytes of palette. The eight additional directional actors come from build.cjs.

The mGBA test walks from (10,10) to (10,12) in Oldale and uses the Fighter attack against the Goblin. The recorder omits the wait for the combat menu. Both step frames, endpoint, attack pose, return to idle and optional effect are checked separately. This verifies playback, not anatomy or species rules. Water creatures use the same dry test path for comparison.
