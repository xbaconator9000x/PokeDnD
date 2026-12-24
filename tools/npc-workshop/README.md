# PokéDnD NPC workshop

From tools/npc-workshop, use Node 20+ and run `node bundle.cjs /path/to/maps` with your local library.json. Open PokeDnD-NPC-Workshop.html in a modern browser. Keep the art, generated HTML, headers, maps and exports private. For a minimal test in a clean checkout run `node fixture.cjs && node bundle.cjs` instead. The fixture only provides coloured shapes. The Android workflow builds this fixture in a temporary directory and checks a WebView placement across reload.

Maps are PNG files with 16 px tiles and simple filenames containing letters, digits, spaces, hyphens or underscores. The filename identifies the map. Omit the directory for the practice field.

Choose a look, adjust colours and select **Save & place**. Pick a map, set facing and tap a tile for the feet. Tap occupied feet to select, then tap a free tile to move. Use Done to deselect. Remove affects one placement. Deleting a roster member removes every placement of that NPC. Reusing a roster name updates every instance. Placements snap to tiles, without terrain or wall checks.

Local storage belongs to the browser and file location. Save map JSON for a portable backup per map. Select the same map and open its JSON to restore. The map JSON includes placed sprites and recipes but requires the matching background and bank. The map PNG is flattened. JSON coordinates start at zero in the top left. The 32 px sprite origin is (16x − 8, 16y − 16). Directions are south, north, west, east. See npc-runtime.mjs for web rendering.

## GBA hardware demo

Export **GBA scene** and save the header privately as gba/npc_scene.h. From the repository root with devkitARM installed run `make -C gba workshop`. Load gba/build/workshop.gba. Move the D-pad cursor over a character's feet to inspect its name. Start goes to the normal tactical demo. L + Select returns to the scene. This target uses a static RGB555 background with a separate actor index. It does not install Emerald object events. The default build remains independent.

For the full private bank, install @napi-rs/canvas and run `node ui.cjs` after bundling to exercise placements, map restore and sprite exports with simulated DOM controls.
