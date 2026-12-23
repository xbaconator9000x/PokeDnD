"""Install temporary player skins in a fresh field-replay checkout."""
from pathlib import Path
from struct import unpack

root = Path('upstream/src')
info = root / 'data/object_events/object_event_graphics_info.h'
src = info.read_text()
for avatar in ('Brendan', 'May'):
    a = src.index('gObjectEventGraphicsInfo_' + avatar + 'Normal = {')
    b = src.index('};', a)
    block = src[a:b]
    assert '.width = 16,' in block and '.size = 512,' in block
    src = src[:a] + block.replace('.width = 16,', '.width = 64,').replace('.height = 32,', '.height = 64,').replace('.size = 512,', '.size = 2048,').replace('16x32', '64x64') + src[b:]
info.write_text(src)

def words(data):
    return '{' + ','.join(map(str,unpack('<%dH' % (len(data)//2), data))) + '}'
tiles, palettes = [], []
import base64, zlib
for part in range(9):
    raw = zlib.decompress(base64.b64decode(Path(f'walk/tiles{part}.b64').read_bytes()))
    assert len(raw) == 8 * 18464
    for offset in range(0, len(raw), 18464):
        block = raw[offset:offset+18464]
        tiles.append('{' + ','.join(words(block[i:i+2048]) for i in range(0,18432,2048)) + '}')
        palettes.append(words(block[18432:]))
data = 'static const u16 sWalkTiles[72][9][1024] ALIGNED(4) = {' + ',\n'.join(tiles) + '};\n'
data += 'static const u16 sWalkPals[72][16] ALIGNED(4) = {' + ','.join(palettes) + '};\n'
data += """
EWRAM_DATA volatile u8 gWalkSkin = 0;
EWRAM_DATA volatile u32 gWalkPos = 0;

static void WalkPreview(void)
{
    u32 skin = gWalkSkin % 72;
    struct ObjectEvent *player;
    struct Sprite *sprite;
    u32 index;
    if (gPlayerAvatar.objectEventId >= OBJECT_EVENTS_COUNT || gPlayerAvatar.spriteId >= MAX_SPRITES)
        return;
    player = &gObjectEvents[gPlayerAvatar.objectEventId];
    sprite = &gSprites[gPlayerAvatar.spriteId];
    if (!sprite->anims || !player->active || !sprite->inUse || !player->isPlayer)
        return;
    index = sprite->anims[sprite->animNum][sprite->animCmdIndex].frame.imageValue;
    if (index >= 9)
        index = 0;
    RequestSpriteCopy((const u8 *)sWalkTiles[skin][index], (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * 32, 2048);
    LoadPalette(sWalkPals[skin], OBJ_PLTT_ID(sprite->oam.paletteNum), 32);
    gWalkPos = ((u32)player->currentCoords.x << 16) | (u16)player->currentCoords.y;
}

"""
source = root / 'overworld.c'
text = source.read_text()
anchor = 'static void OverworldBasic(void)\n{'
assert text.count(anchor) == 1
text = text.replace(anchor, data + anchor).replace('    AnimateSprites();\n    CameraUpdate();','    AnimateSprites();\n    WalkPreview();\n    CameraUpdate();',1)
assert '    WalkPreview();' in text
source.write_text(text)
