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
hits, colors, offsets = [], [], []
for part in range(8):
    raw = zlib.decompress(base64.b64decode(Path(f'walk/hits{part}.b64').read_bytes()))
    assert len(raw) == 32 * 2082
    for i in range(0,len(raw),2082):
        hits.append(words(raw[i:i+2048]))
        colors.append(words(raw[i+2048:i+2080]))
        offsets.append('{%d,%d}' % unpack('bb', raw[i+2080:i+2082]))
data += 'static const u16 sContact[256][1024] ALIGNED(4) = {' + ',\n'.join(hits) + '};\n'
data += 'static const u16 sHitColors[256][16] ALIGNED(4) = {' + ','.join(colors) + '};\n'
data += 'static const s8 sOffsets[256][2] = {' + ','.join(offsets) + '};\n'
data += """
EWRAM_DATA volatile u32 gContactTest = 0;
EWRAM_DATA static u8 sContactTimer = 0;
EWRAM_DATA static u8 sContactDir = 0;
EWRAM_DATA static s8 sContactX = 0;
EWRAM_DATA static s8 sContactY = 0;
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
    sContactX = sContactY = 0;
    if (skin < 64 && (gMain.newKeys & R_BUTTON) && !sContactTimer)
    {
        sContactTimer = 12;
        sContactDir = player->facingDirection == DIR_WEST ? 1 : player->facingDirection == DIR_NORTH ? 2 : player->facingDirection == DIR_EAST ? 3 : 0;
    }
    if (sContactTimer && skin < 64)
    {
        u32 id = skin * 4 + sContactDir;
        u32 art = sContactDir == 3 ? id - 2 : id;
        RequestSpriteCopy((const u8 *)sContact[art], (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * 32, 2048);
        LoadPalette(sHitColors[art], OBJ_PLTT_ID(sprite->oam.paletteNum), 32);
        sContactX = sOffsets[id][0];
        sContactY = sOffsets[id][1];
        sprite->x2 += sContactX;
        sprite->y2 += sContactY;
        sContactTimer--;
        gContactTest = (sContactDir + 1) | (skin << 8);
    }
    else
    {
        RequestSpriteCopy((const u8 *)sWalkTiles[skin][index], (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * 32, 2048);
        LoadPalette(sWalkPals[skin], OBJ_PLTT_ID(sprite->oam.paletteNum), 32);
        gContactTest = 0;
    }
    UpdateSpritePaletteWithWeather(sprite->oam.paletteNum, TRUE);
    gWalkPos = ((u32)player->currentCoords.x << 16) | (u16)player->currentCoords.y;
}

"""
source = root / 'overworld.c'
text = source.read_text()
anchor = 'static void OverworldBasic(void)\n{'
assert text.count(anchor) == 1
text = text.replace(anchor, data + anchor).replace('    AnimateSprites();\n    CameraUpdate();','    AnimateSprites();\n    WalkPreview();\n    CameraUpdate();',1)
assert '    WalkPreview();' in text
a = text.index(anchor)
text = text[:a] + text[a:].replace('    BuildOamBuffer();', '''    BuildOamBuffer();
    if (gPlayerAvatar.spriteId < MAX_SPRITES)
    {
        gSprites[gPlayerAvatar.spriteId].x2 -= sContactX;
        gSprites[gPlayerAvatar.spriteId].y2 -= sContactY;
        sContactX = sContactY = 0;
    }''',1)
text = text.replace('EWRAM_DATA static u8 sHoursOverride', 'EWRAM_DATA volatile u8 gCaptureHour = 0;\nEWRAM_DATA static u8 sHoursOverride')
text = text.replace('hours = sHoursOverride ?', 'hours = gCaptureHour ? gCaptureHour : sHoursOverride ?').replace('minutes = sHoursOverride ?', 'minutes = (gCaptureHour || sHoursOverride) ?')
source.write_text(text)
