# PokéDnD • Player creator

Open PokeDnD-Creator.html in a browser. No installation or network connection is needed. Choose a race, body type, outfit, head details and colours. Export a ZIP and reload player.json later to continue editing. The catalogue combines 188 distinct listing names from https://www.dndbeyond.com/species with 23 additional appearance choices. Duplicate names across books are grouped. A source label identifies a reference, not every publication. Partner content is included. These are visual presets, without rules or character stats.

The character art uses a shared humanoid animation rig. Related options can share faces, hairstyles and silhouettes. Nonhuman anatomy is stylised. For example the centaur is represented by a compact side haunch and tail. The creator does not simulate arbitrary body plans. The two extra outfits are Commoner and Traveller. Hair colours include crests or secondary fur when applicable.

## Sprite files

- front.png is a full-body 64×64 front sprite.
- sheet.png has four rows in south, north, west, east order. Each row has idle, step A, step B and one attack pose. Walk in order 0, 1, 0, 2. Play the attack for 12 ticks and return to idle. The 32×32 field frames use a bottom-centre anchor.
- Every individual PNG has a matching tiled GBA 4bpp file. player.gbapal is the shared 16-entry BGR555 palette, with transparent index zero.
- walk.4bpp has nine field frames in Emerald order. East uses hardware mirroring. Keep attack effects separate and apply the field weather and time palette when rendering.
- player.json holds the character selections. The colour values are six hex digits. The class and appearance indices use the order in the creator.

## Developer build

Run node build.cjs to build the offline page and CommonJS renderer using Node 22+. Run node demo.cjs to make the 16-character test banks. Run node demo.cjs /path/to/player.json to substitute a custom character into slot zero. The replay filenames stay fixed. Custom settings must be from this creator version. The replay pads the 32px frames to the existing 64px field harness. See the Oldale player creator workflow on the test branch for the pinned game build and emulator commands. The in-game harness previews movement only. The browser creator is separate from the game's new-game menu.

Run node bank.cjs --replace in a fresh directory with the build output to regenerate all standard preset ZIPs under bank/. It overwrites the generated packs there. The index maps paths to races, body types and outfits. The two examples in the creator are also supplied separately. The pale Orc uses a custom skin and hair choice.

The atlas uses indexed colour roles encoded in hex. Entries 0–47 are front heads, 48–63 are outfits, 64–111 are profiles and 112–159 are back views. The same palette roles are used for front and field art.
