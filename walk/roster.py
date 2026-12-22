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
    src = src[:a] + block.replace('.width = 16,', '.width = 32,').replace('16x32', '32x32') + src[b:]
info.write_text(src)

skins = 'bandit goblin orc skeleton cultist hobgoblin frost_orc revenant'.split()
fields = [('south',0),('south',1),('south',7),('south',8)]
import base64, zlib
raw = zlib.decompress(base64.b64decode(Path('walk/roster.b64').read_bytes()))
assert len(raw) == 64*2080+24*320
def words(data):
    return '{' + ','.join(map(str,unpack('<%dH' % (len(data)//2), data))) + '}'
tiles, palettes = [], []
for n in range(64):
    block = raw[n*2080:(n+1)*2080]
    tiles.append('{' + words(block[:512]) + ',' + words(block[512:1024]) + ',' + words(block[1024:1536]) + ',' + words(block[1536:2048]) + '}')
    palettes.append(words(block[2048:]))
for skin in skins:
    frames = [next((Path('walk')/skin/d).glob(f'{i}_*.4bpp')) for d,i in fields]
    assert all(f.stat().st_size == 512 for f in frames)
    tiles.append('{' + ','.join(words(f.read_bytes()) for f in frames) + '}')
    palettes.append(words(frames[0].with_suffix('.gbapal').read_bytes()))
data = 'static const u16 sWalkTiles[72][4][256] ALIGNED(4) = {' + ',\n'.join(tiles) + '};\n'
data += 'static const u16 sWalkPals[72][16] ALIGNED(4) = {' + ','.join(palettes) + '};\n'
# The existing NPC uses a 16x32 OBJ. Retain only the central two tiles per row.
gob = next(Path("walk/goblin/north").glob("0_*.4bpp")).read_bytes()
data += 'static const u16 sTargetTiles[128] ALIGNED(4) = ' + words(b''.join(gob[j+32:j+96] for j in range(0,512,128))) + ';\n'
data += """
EWRAM_DATA volatile u8 gWalkSkin = 0;
EWRAM_DATA volatile u32 gWalkPos = 0;

EWRAM_DATA volatile u32 gSwingClock = 0;
EWRAM_DATA volatile u32 gSwingWitness = 0;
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
    index = index == 3 ? 2 : index == 4 ? 3 : 0;
    if (index == 2) gSwingWitness |= 16;
    if (index == 3) gSwingWitness |= 32;
    if (gSwingClock)
    {
        index = 1;
        gSwingWitness |= 2;
        if (++gSwingClock > 12)
            gSwingClock = 0;
    }
    else if (gSwingWitness & 2)
        gSwingWitness |= 128;
    for (u32 j = 0; j < OBJECT_EVENTS_COUNT; ++j)
    {
        struct ObjectEvent *foe = &gObjectEvents[j];
        if (foe->active && foe->localId == 6 && foe->spriteId < MAX_SPRITES && foe->graphicsId == OBJ_EVENT_GFX_BUG_CATCHER)
        {
            struct Sprite *target = &gSprites[foe->spriteId];
            u32 pal = IndexOfSpritePaletteTag(0x6D71);
            if (pal >= 16)
                pal = AllocSpritePalette(0x6D71);
            if (pal >= 16)
                continue;
            target->oam.paletteNum = pal;
            RequestSpriteCopy((const u8 *)sTargetTiles, (u8 *)OBJ_VRAM0 + target->oam.tileNum * 32, 256);
            LoadPalette(sWalkPals[65], OBJ_PLTT_ID(target->oam.paletteNum), 32);
        }
    }
    RequestSpriteCopy((const u8 *)sWalkTiles[skin][index], (u8 *)OBJ_VRAM0 + sprite->oam.tileNum * 32, 512);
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

import json
path = root.parent / 'data/maps/OldaleTown/map.json'
m = json.loads(path.read_text())
goblin = m['object_events'][5]
assert goblin['graphics_id'] == 'OBJ_EVENT_GFX_BUG_CATCHER'
rocket = m['object_events'][4]
assert rocket['graphics_id'] == 'OBJ_EVENT_GFX_ROCKET_M'
rocket.update(x=9, y=12)
goblin.update(x=10, y=13, movement_type='MOVEMENT_TYPE_FACE_UP')
path.write_text(json.dumps(m, indent=2))
actor = root / 'pokednd_overworld.c'
code = actor.read_text()
anchor = '\n            gPokeDnDFgAttacks++;'
assert code.count(anchor) == 1
code = code.replace('static void TickImpact(void)', 'extern volatile u32 gSwingClock;\nextern volatile u32 gSwingWitness;\nstatic void TickImpact(void)')
code = code.replace(anchor, anchor + """
            gSwingClock = 1;
            gSwingWitness = (gSwingWitness & 48) | (sTactical.attack.hit ? 1 : 0);""")
code = code.replace('extern volatile u32 gSwingClock;', 'extern volatile u8 gWalkSkin;\nextern volatile u32 gSwingClock;')
# The second bank selects the optional native hitsplat for a second capture.
gate = """        if (sFighterGoblin && gSwingClock)
        {
            if (gSwingClock == 4 && (gWalkSkin >= 72) && sTactical.attack.hit && !sMoveFxFrame && !sMoveFxOwns)
            {
                int wx, wy;
                const D20Unit *target = &sBattle.units[sUnits.enemy];
                if (d20_field_to_world(&sProjection, target->x, target->y, &wx, &wy))
                {
                    s16 x, y;
                    SetSpritePosToMapCoords(wx, wy, &x, &y);
                    sMoveFxPositioned = TRUE;
                    LoadMoveFxArt(sDashImpactArt, sizeof(sDashImpactArt), gBattleAnimSpritePal_NewImpact);
                    AddMoveFxSprite(FALSE, x + 8, y + 1, 0, FALSE);
                    if (sMoveFxCount)
                        gSwingWitness |= 4;
                    else
                        ReleaseMoveFxArt();
                    sMoveFxPositioned = FALSE;
                }
            }
            if (gSwingClock == 9 && (gSwingWitness & 4))
                ReleaseMoveFxArt();
        }
        else
            HandleTactical(newKeys);"""
assert code.count('        HandleTactical(newKeys);') == 1
code = code.replace('        HandleTactical(newKeys);', gate)
actor.write_text(code)

# Walk two open tiles south before starting the original encounter.
ng = root / 'new_game.c'
s = ng.read_text()
warp = 'MAP_NUM(MAP_OLDALE_TOWN), WARP_ID_NONE, 10, 12);'
assert s.count(warp) == 1
ng.write_text(s.replace(warp,warp.replace('10, 12','10, 10')))
