#include <genesis.h>
#include <resources.h>
#include "bullets.h"
#include "difficulty.h"

static GameEntity bullets[MAX_BULLETS];
static GameEntity enemyBullets[MAX_ENEMY_BULLETS];
static u16 bulletsOnScreen = 0;
static u16 enemyBulletsOnScreen = 0;
static u16 shotTicker = 0;
static u16 shotByPlayer = 0;
static u16 maxPlayerBullets = MAX_PLAYER_BULLETS;
static GameEntity chargedBullet;
static GameEntity bones[MAX_BOSS_BONES];
static GameEntity stars[MAX_BOSS_STARS];
static GameEntity shrimps[MAX_BOSS_SHRIMP];
/* Hidden owner of the 8-tile block with both shrimp frames (spin). */
static Sprite* shrimpTiles = NULL;
static u8 shrimpSpin[MAX_BOSS_SHRIMP];   /* 0..3 */
static u8 shrimpSpinTick[MAX_BOSS_SHRIMP];

/* Bone colours into the free PAL1 slots 7-9 (see config.h). Called at init
 * and again on every spawn, so nothing that reloads PAL1 can leave the
 * bone with the wrong colours. */
static void loadBonePal(TransferMethod tm) {
    PAL_setColors(16 + BOSS_BONE_PAL_FIRST,
                  bossbone.palette->data + BOSS_BONE_PAL_FIRST,
                  BOSS_BONE_PAL_COUNT, tm);
}

/* Turtle star colours into PAL1 slots 10-11, same idea as the bone. */
static void loadStarPal(TransferMethod tm) {
    PAL_setColors(16 + BOSS_STAR_PAL_FIRST,
                  bossstar.palette->data + BOSS_STAR_PAL_FIRST,
                  BOSS_STAR_PAL_COUNT, tm);
}

/* Turtle fan shrimp colours into PAL1 slots 12-15. */
static void loadShrimpPal(TransferMethod tm) {
    PAL_setColors(16 + BOSS_SHRIMP_PAL_FIRST,
                  bossshrimp.palette->data + BOSS_SHRIMP_PAL_FIRST,
                  BOSS_SHRIMP_PAL_COUNT, tm);
}

/* Activate a pooled shot only when it has a sprite. Returns 0 if the
 * slot cannot be shown, so the caller must not bump on-screen counts. */
static u16 armShot(GameEntity* e) {
    if (e->sprite == NULL) return 0;
    reviveGameEntity(e);
    if (e->health == 0) return 0;
    SPR_setPosition(e->sprite, e->x, e->y);
    return 1;
}

/* Bones, stars and shrimps (all boss attacks) are always cleared together. */
static void killBones(void) {
    u16 i;
    for (i = 0; i < MAX_BOSS_BONES; i++) {
        killGameEntity(&bones[i]);
    }
    for (i = 0; i < MAX_BOSS_STARS; i++) {
        killGameEntity(&stars[i]);
    }
    for (i = 0; i < MAX_BOSS_SHRIMP; i++) {
        killGameEntity(&shrimps[i]);
    }
}

void bullets_init(void) {
    u16 i;
    GameEntity* bullt = bullets;
    for (i = 0; i < MAX_BULLETS; i++)
    {
        bullt->x = 0;
        bullt->y = -10;
        bullt->w = 8;
        bullt->h = 8;
        bullt->health = 0;
        bullt->sprite = addGameSprite(&bullet, 0, -10, TILE_ATTR(PAL1, 0, FALSE, FALSE));
        if (bullt->sprite != NULL) SPR_setVisibility(bullt->sprite, HIDDEN);
        sprintf(bullt->name, "Bu%d",i);
        bullt++;
    }
    bullt = enemyBullets;
    for (i = 0; i < MAX_ENEMY_BULLETS; i++)
    {
        bullt->x = 0;
        bullt->y = -10;
        bullt->w = 8;
        bullt->h = 8;
        bullt->health = 0;
        bullt->sprite = addGameSprite(&bullet, 0, -10, TILE_ATTR(PAL1, 0, FALSE, FALSE));
        if (bullt->sprite != NULL) SPR_setVisibility(bullt->sprite, HIDDEN);
        sprintf(bullt->name, "EB%d", i);
        bullt++;
    }
    /* One 24x24 piercing bolt (3x3 tiles, 1 hardware sprite). Dedicated
     * slot so it never fights the RapidFire cap or the 8x8 pool. */
    chargedBullet.x = 0;
    chargedBullet.y = -40;
    chargedBullet.w = CHARGED_BULLET_SIZE;
    chargedBullet.h = CHARGED_BULLET_SIZE;
    chargedBullet.health = 0;
    chargedBullet.vely = CHARGED_BULLET_SPEED;
    chargedBullet.sprite = addGameSprite(&bulletc, 0, -40, TILE_ATTR(PAL1, 1, FALSE, FALSE));
    if (chargedBullet.sprite != NULL) SPR_setVisibility(chargedBullet.sprite, HIDDEN);
    sprintf(chargedBullet.name, "ChB");
    /* Boss bones: 48x16 = 6x2 tiles, 2 hardware sprites each (32+16 wide),
     * 12 VRAM tiles each. PAL1 so the boss hit tint (PAL2) never reaches it. */
    for (i = 0; i < MAX_BOSS_BONES; i++) {
        bones[i].x = 0;
        bones[i].y = -BOSS_BONE_H;
        bones[i].w = BOSS_BONE_W;
        bones[i].h = BOSS_BONE_H;
        bones[i].velx = 0;
        bones[i].vely = 1;
        bones[i].health = 0;
        bones[i].sprite = addGameSprite(&bossbone, 0, -BOSS_BONE_H, TILE_ATTR(PAL1, 0, FALSE, FALSE));
        if (bones[i].sprite != NULL) SPR_setVisibility(bones[i].sprite, HIDDEN);
        sprintf(bones[i].name, "Bn%d", i);
    }
    loadBonePal(DMA);
    /* Turtle stars: 16x16 = 2x2 tiles, 1 hardware sprite and 4 VRAM tiles
     * each. PAL1 like the bone, so the boss hit tint never reaches them. */
    for (i = 0; i < MAX_BOSS_STARS; i++) {
        stars[i].x = 0;
        stars[i].y = -BOSS_STAR_H;
        stars[i].w = BOSS_STAR_W;
        stars[i].h = BOSS_STAR_H;
        stars[i].velx = 0;
        stars[i].vely = 1;
        stars[i].health = 0;
        stars[i].sprite = addGameSprite(&bossstar, 0, -BOSS_STAR_H, TILE_ATTR(PAL1, 0, FALSE, FALSE));
        if (stars[i].sprite != NULL) SPR_setVisibility(stars[i].sprite, HIDDEN);
        sprintf(stars[i].name, "St%d", i);
    }
    loadStarPal(DMA);
    /* Turtle fan shrimps: 16x16 = 2x2 tiles, 1 hardware sprite and 4 VRAM
     * tiles each. PAL1 like the star, so the boss hit tint never reaches them. */
    for (i = 0; i < MAX_BOSS_SHRIMP; i++) {
        shrimps[i].x = 0;
        shrimps[i].y = -BOSS_SHRIMP_H;
        shrimps[i].w = BOSS_SHRIMP_W;
        shrimps[i].h = BOSS_SHRIMP_H;
        shrimps[i].velx = 0;
        shrimps[i].vely = 1;
        shrimps[i].health = 0;
        /* No VRAM of its own and no tile upload: it shows the shared block. */
        shrimps[i].sprite = SPR_addSpriteEx(&bossshrimp, 0, -BOSS_SHRIMP_H,
                                            TILE_ATTR(PAL1, 0, FALSE, FALSE), 0);
        if (shrimps[i].sprite != NULL) SPR_setVisibility(shrimps[i].sprite, HIDDEN);
        sprintf(shrimps[i].name, "Sh%d", i);
    }
    loadShrimpPal(DMA);
    /* Spin tile block: 32x16 = 4x2 tiles = 8 VRAM tiles, kept off-screen
     * but VISIBLE so its tiles are (re)uploaded after a defrag. AUTO VRAM,
     * AUTO tile upload. */
    shrimpTiles = addGameSprite(&shrimptiles, 0, -64, TILE_ATTR(PAL1, 0, FALSE, FALSE));
}

/* Point one shrimp at spin step `step` of the shared block. RAM only:
 * the SAT is rebuilt by SPR_update, no VDP access here. */
static void applyShrimpSpin(u16 i) {
    Sprite* spr = shrimps[i].sprite;
    u16 step = shrimpSpin[i] & 3;
    u16 base, flip;

    if (spr == NULL || shrimpTiles == NULL) return;
    base = shrimpTiles->attribut & TILE_INDEX_MASK;
    if (step & 1) base += BOSS_SHRIMP_FRAME_TILES;
    flip = (step >= 2) ? TRUE : FALSE;
    spr->attribut = (spr->attribut & TILE_ATTR_MASK & ~(TILE_ATTR_HFLIP_MASK | TILE_ATTR_VFLIP_MASK))
                  | (flip ? (TILE_ATTR_HFLIP_MASK | TILE_ATTR_VFLIP_MASK) : 0)
                  | base;
}

void bullets_reset(void) {
    u16 i;
    for (i = 0; i < MAX_BULLETS; i++) {
        killGameEntity(&bullets[i]);
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        killGameEntity(&enemyBullets[i]);
    }
    killGameEntity(&chargedBullet);
    killBones();
    bulletsOnScreen = 0;
    shotByPlayer = 0;
    enemyBulletsOnScreen = 0;
    shotTicker = 0;
}

void bullets_hideAll(void) {
    u16 i;
    for (i = 0; i < MAX_BULLETS; i++) {
        killGameEntity(&bullets[i]);
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        killGameEntity(&enemyBullets[i]);
    }
    killGameEntity(&chargedBullet);
    killBones();
    bulletsOnScreen = 0;
    shotByPlayer = 0;
    enemyBulletsOnScreen = 0;
}

void bullets_clearEnemy(void) {
    u16 i;
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        killGameEntity(&enemyBullets[i]);
    }
    killBones();
    enemyBulletsOnScreen = 0;
    shotTicker = 0;
}

void bullets_update(void) {
    u16 i = 0;
    GameEntity *bllt;
    for (i = 0; i < MAX_BULLETS; i++)
    {
        bllt = &bullets[i];
        if (bllt->health > 0) {
            if (bllt->sprite == NULL) {
                bllt->health = 0;
                bulletsOnScreen--;
                shotByPlayer--;
            } else {
                bllt->y += bllt->vely;
                if (bllt->y + bllt->h < 0) {
                    killGameEntity(bllt);
                    bulletsOnScreen--;
                    shotByPlayer--;
                } else {
                    SPR_setPosition(bllt->sprite, bllt->x, bllt->y);
                }
            }
        }
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++)
    {
        bllt = &enemyBullets[i];
        if (bllt->health > 0) {
            if (bllt->sprite == NULL) {
                bllt->health = 0;
                enemyBulletsOnScreen--;
            } else {
                bllt->x += bllt->velx;
                bllt->y += bllt->vely;
                if (bllt->y > BOTTOM_EDGE || bllt->x < LEFT_EDGE - 8 || bllt->x > RIGHT_EDGE) {
                    killGameEntity(bllt);
                    enemyBulletsOnScreen--;
                } else {
                    SPR_setPosition(bllt->sprite, bllt->x, bllt->y);
                }
            }
        }
    }
    for (i = 0; i < MAX_BOSS_BONES; i++)
    {
        bllt = &bones[i];
        if (bllt->health > 0) {
            if (bllt->sprite == NULL) {
                bllt->health = 0;
            } else {
                bllt->y += bllt->vely;
                if (bllt->y > BOTTOM_EDGE) {
                    killGameEntity(bllt);
                } else {
                    SPR_setPosition(bllt->sprite, bllt->x, bllt->y);
                }
            }
        }
    }
    for (i = 0; i < MAX_BOSS_STARS; i++)
    {
        bllt = &stars[i];
        if (bllt->health > 0) {
            if (bllt->sprite == NULL) {
                bllt->health = 0;
            } else {
                bllt->y += bllt->vely;
                if (bllt->y > BOTTOM_EDGE) {
                    killGameEntity(bllt);
                } else {
                    SPR_setPosition(bllt->sprite, bllt->x, bllt->y);
                }
            }
        }
    }
    for (i = 0; i < MAX_BOSS_SHRIMP; i++)
    {
        bllt = &shrimps[i];
        if (bllt->health > 0) {
            if (bllt->sprite == NULL) {
                bllt->health = 0;
            } else {
                bllt->x += bllt->velx;
                bllt->y += bllt->vely;
                if (bllt->y > BOTTOM_EDGE || bllt->x < LEFT_EDGE - BOSS_SHRIMP_W || bllt->x > RIGHT_EDGE) {
                    killGameEntity(bllt);
                } else {
                    if (++shrimpSpinTick[i] >= BOSS_SHRIMP_SPIN_FRAMES) {
                        shrimpSpinTick[i] = 0;
                        shrimpSpin[i] = (shrimpSpin[i] + 1) & 3;
                    }
                    SPR_setPosition(bllt->sprite, bllt->x, bllt->y);
                }
            }
        }
    }
    /* Re-point every shrimp at the shared block each frame: a VRAM defrag
     * (boss sprite allocation) may have moved it. Dead shrimps are
     * hidden, so setting their attribut is harmless. */
    if (shrimpTiles != NULL) {
        for (i = 0; i < MAX_BOSS_SHRIMP; i++) applyShrimpSpin(i);
    }
    if (chargedBullet.health > 0) {
        if (chargedBullet.sprite == NULL) {
            chargedBullet.health = 0;
        } else {
            chargedBullet.y += chargedBullet.vely;
            if (chargedBullet.y + chargedBullet.h < 0) {
                killGameEntity(&chargedBullet);
            } else {
                SPR_setPosition(chargedBullet.sprite, chargedBullet.x, chargedBullet.y);
            }
        }
    }
}

void bullets_shootPlayer(GameEntity shooter) {
    GameEntity* bullet;
    u16 i;

    if (shotByPlayer >= maxPlayerBullets) {
        return;
    }
    if (bulletsOnScreen >= MAX_BULLETS) {
        return;
    }
    for (i = 0; i < MAX_BULLETS; i++) {
        bullet = &bullets[i];
        if (bullet->health == 0) {
            bullet->x = shooter.x + 4;
            bullet->y = shooter.y;
            bullet->vely = -3;
            if (!armShot(bullet)) break;
            XGM_startPlayPCM(SFX_LASER, 9, SOUND_PCM_CH3);
            bulletsOnScreen++;
            shotByPlayer++;
            break;
        }
    }
}

u16 bullets_shootCharged(GameEntity shooter) {
    if (chargedBullet.health > 0) {
        return 0;
    }
    /* Center the 24x24 bolt on the 16x16 ship. */
    chargedBullet.x = shooter.x - 4;
    chargedBullet.y = shooter.y - 4;
    chargedBullet.vely = CHARGED_BULLET_SPEED;
    if (!armShot(&chargedBullet)) return 0;
    XGM_startPlayPCM(SFX_CHARGE_SHOT, 11, SOUND_PCM_CH3);
    return 1;
}

u16 bullets_chargedActive(void) {
    return (chargedBullet.health > 0) ? 1 : 0;
}

GameEntity* bullets_charged(void) {
    return &chargedBullet;
}

void bullets_shootEnemy(GameEntity* shooter) {
    GameEntity* bullet;
    u16 i;
    const DifficultyConfig* cfg = difficulty_config();

    if (enemyBulletsOnScreen >= cfg->maxEnemyBullets) {
        return;
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        bullet = &enemyBullets[i];
        if (bullet->health == 0) {
            bullet->x = shooter->x + 4;
            bullet->y = shooter->y;
            bullet->velx = 0;
            bullet->vely = cfg->bulletSpeed;
            if (!armShot(bullet)) break;
            enemyBulletsOnScreen++;
            break;
        }
    }
}

void bullets_shootEnemyXY(s16 x, s16 y) {
    GameEntity* bullet;
    u16 i;
    const DifficultyConfig* cfg = difficulty_config();

    if (enemyBulletsOnScreen >= MAX_ENEMY_BULLETS) {
        return;
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        bullet = &enemyBullets[i];
        if (bullet->health == 0) {
            bullet->x = x;
            bullet->y = y;
            bullet->velx = 0;
            bullet->vely = cfg->bulletSpeed;
            if (!armShot(bullet)) break;
            enemyBulletsOnScreen++;
            break;
        }
    }
}

/* Boss fan shot: explicit muzzle and velocity (diagonal bullets).
 * Returns 1 if a free slot was found. */
u16 bullets_shootEnemyXYV(s16 x, s16 y, s16 vx, s16 vy) {
    GameEntity* bullet;
    u16 i;

    if (enemyBulletsOnScreen >= MAX_ENEMY_BULLETS) {
        return 0;
    }
    for (i = 0; i < MAX_ENEMY_BULLETS; i++) {
        bullet = &enemyBullets[i];
        if (bullet->health == 0) {
            bullet->x = x;
            bullet->y = y;
            bullet->velx = vx;
            bullet->vely = vy;
            if (!armShot(bullet)) return 0;
            enemyBulletsOnScreen++;
            return 1;
        }
    }
    return 0;
}

u16 bullets_shootBone(s16 x, s16 y) {
    const DifficultyConfig* cfg = difficulty_config();
    s16 vy = (s16)cfg->bulletSpeed - BOSS_BONE_SLOWER;
    u16 i;

    if (vy < 1) vy = 1;
    for (i = 0; i < MAX_BOSS_BONES; i++) {
        GameEntity* b = &bones[i];
        if (b->health == 0) {
            b->x = x;
            b->y = y;
            b->velx = 0;
            b->vely = vy;
            loadBonePal(DMA);
            if (!armShot(b)) return 0;
            return 1;
        }
    }
    return 0;
}

GameEntity* bullets_boneAt(u16 i) {
    return &bones[i];
}

void bullets_boneHitbox(GameEntity* bone, GameEntity* out) {
    out->x = bone->x + BOSS_BONE_HIT_OX;
    out->y = bone->y + BOSS_BONE_HIT_OY;
    out->w = BOSS_BONE_HIT_W;
    out->h = BOSS_BONE_HIT_H;
}

void bullets_despawnBone(GameEntity* b) {
    killGameEntity(b);
}

u16 bullets_shootStar(s16 x, s16 y) {
    const DifficultyConfig* cfg = difficulty_config();
    s16 vy = (s16)cfg->bulletSpeed - BOSS_STAR_SLOWER;
    u16 i;

    if (vy < 1) vy = 1;
    for (i = 0; i < MAX_BOSS_STARS; i++) {
        GameEntity* st = &stars[i];
        if (st->health == 0) {
            st->x = x;
            st->y = y;
            st->velx = 0;
            st->vely = vy;
            loadStarPal(DMA);
            if (!armShot(st)) return 0;
            return 1;
        }
    }
    return 0;
}

GameEntity* bullets_starAt(u16 i) {
    return &stars[i];
}

void bullets_starHitbox(GameEntity* star, GameEntity* out) {
    out->x = star->x + BOSS_STAR_HIT_OX;
    out->y = star->y + BOSS_STAR_HIT_OY;
    out->w = BOSS_STAR_HIT_W;
    out->h = BOSS_STAR_HIT_H;
}

void bullets_despawnStar(GameEntity* st) {
    killGameEntity(st);
}

/* Turtle fan: one shrimp. Starts at spin step 0 (the PNG orientation) and
 * spins clockwise one step every BOSS_SHRIMP_SPIN_FRAMES frames.
 * Returns 1 if a free slot was found and the sprite is live. */
u16 bullets_shootShrimp(s16 x, s16 y, s16 vx, s16 vy) {
    u16 i;

    for (i = 0; i < MAX_BOSS_SHRIMP; i++) {
        GameEntity* sh = &shrimps[i];
        if (sh->health == 0) {
            if (sh->sprite == NULL) return 0;
            sh->x = x;
            sh->y = y;
            sh->velx = vx;
            sh->vely = vy;
            loadShrimpPal(DMA);
            shrimpSpin[i] = 0;
            shrimpSpinTick[i] = 0;
            applyShrimpSpin(i);
            if (!armShot(sh)) return 0;
            return 1;
        }
    }
    return 0;
}

GameEntity* bullets_shrimpAt(u16 i) {
    return &shrimps[i];
}

void bullets_shrimpHitbox(GameEntity* shrimp, GameEntity* out) {
    out->x = shrimp->x + BOSS_SHRIMP_HIT_OX;
    out->y = shrimp->y + BOSS_SHRIMP_HIT_OY;
    out->w = BOSS_SHRIMP_HIT_W;
    out->h = BOSS_SHRIMP_HIT_H;
}

void bullets_despawnShrimp(GameEntity* sh) {
    killGameEntity(sh);
}

void bullets_tickShot(void) {
    shotTicker++;
}

void bullets_clearShotTicker(void) {
    shotTicker = 0;
}

u16 bullets_shotTicker(void) {
    return shotTicker;
}

u16 bullets_enemyOnScreen(void) {
    return enemyBulletsOnScreen;
}

void bullets_setMaxPlayer(u16 n) {
    maxPlayerBullets = n;
}

u16 bullets_maxPlayer(void) {
    return maxPlayerBullets;
}

GameEntity* bullets_playerAt(u16 i) {
    return &bullets[i];
}

GameEntity* bullets_enemyAt(u16 i) {
    return &enemyBullets[i];
}

void bullets_despawnPlayer(GameEntity* b) {
    killGameEntity(b);
    bulletsOnScreen--;
    shotByPlayer--;
}

void bullets_despawnEnemy(GameEntity* b) {
    killGameEntity(b);
    enemyBulletsOnScreen--;
}
