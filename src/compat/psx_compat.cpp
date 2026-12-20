#include "psx_compat.h"

/* Parent table for the RTTI-free dynamic_cast replacement.
 * Indexed by PsxTypeIdEnum. */
const int psxParentOf[] = {
    PT_NONE,            /* 0  PT_NONE */
    PT_NONE,            /* PT_GAMEOBJECT */
    PT_GAMEOBJECT,      /* PT_BRICK */
    PT_BRICK,           /* PT_BREAKABLEBRICK */
    PT_BRICK,           /* PT_QUESTIONBRICK */
    PT_BRICK,           /* PT_INTROGROUND */
    PT_GAMEOBJECT,      /* PT_GOOMBA */
    PT_GAMEOBJECT,      /* PT_KOOPAS */
    PT_GAMEOBJECT,      /* PT_BLOCK */
    PT_GAMEOBJECT,      /* PT_MUSICALBRICK */
    PT_GAMEOBJECT,      /* PT_SWITCH */
    PT_GAMEOBJECT,      /* PT_PLANT */
    PT_GAMEOBJECT,      /* PT_FIREPLANT */
    PT_GAMEOBJECT,      /* PT_COIN */
    PT_GAMEOBJECT,      /* PT_LEAF */
    PT_GAMEOBJECT,      /* PT_MUSHROOM */
    PT_GAMEOBJECT,      /* PT_BOOMERANGBROTHER */
    PT_GAMEOBJECT,      /* PT_BOOMERANG */
    PT_GAMEOBJECT,      /* PT_FIREBULLET */
    PT_GAMEOBJECT,      /* PT_PLANTBULLET */
    PT_GAMEOBJECT,      /* PT_SCORE */
    PT_GAMEOBJECT,      /* PT_PIECE */
    PT_GAMEOBJECT,      /* PT_CARD */
    PT_GAMEOBJECT,      /* PT_TINYGOOMBA */
    PT_GAMEOBJECT,      /* PT_WORLDMAPOBJECT */
    PT_GAMEOBJECT,      /* PT_PORTAL */
    PT_GAMEOBJECT,      /* PT_MARIO */
    PT_GAMEOBJECT,      /* PT_TANOOKI */
    PT_GAMEOBJECT,      /* PT_ABYSS */
    PT_GAMEOBJECT,      /* PT_WORLDPLAYER */
    PT_NONE,            /* PT_SCENE */
    PT_SCENE,           /* PT_PLAYSCENE */
    PT_SCENE,           /* PT_INTROSCENE */
    PT_SCENE            /* PT_WORLDSCENE */
};
