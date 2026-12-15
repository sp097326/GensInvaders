# Gens Invaders
[Español](README.MD) | **English**

Second Game for the Sega Genesis 16-Bit machine. This time with the intention of learning
better sprite work before moving to something more complex. Again as GensPong this is code
derived directly from the tutorial on Ohsat page:
https://www.ohsat.com/tutorial/megalaga/megalaga-1/

He provides everything required for the code to work, including a really easy, step by step
and intuitive solution.

Again I'll be modifing and deriving code from the tutorial but the actual base is credit to 
OHSAT. This time notes and information will reside on this README.MD file instead of the
initial portion of the main.c file.

So, Gens Invaders is a simple clone of the space invaders formula with a 16-Bit Genesis
graphics flavour.

## How to build
Requirements (Windows):
* SGDK 2.11 installed at `C:\tools\SGDK` with the `GDK` environment variable pointing to it.
* Java 21 (Eclipse Temurin) on the PATH; SGDK's `rescomp.jar` and `sizebnd.jar` need it.

From the project folder:

    %GDK%\bin\make -f %GDK%\makefile.gen

The ROM ends up in `out/rom.bin` (384 KB; 393,216 bytes).

To play it, run `run.bat` from the project root (or `run.bat build` to compile first).
`run.bat build` also writes `src/version.h` with the version `V0.5.xx`, where xx is the
total number of git commits (`git rev-list --count HEAD`); the 0.5 prefix marks this
stage of the game, and the last number is not reset (V0.4.97 was the last of 0.4;
this stage starts at V0.5.98). Build after committing so the
version matches GitHub. If `version.h` is missing, the game shows `V0.5.DEV`.
It opens the ROM in BlastEm 0.6.2, installed at `C:\Tools\BlastEm\blastem-win32-0.6.2\blastem.exe`.
If BlastEm lives elsewhere on a machine, set the `BLASTEM` environment variable to the full path of `blastem.exe` and `run.bat` uses it instead of the default.
BlastEm default keys: arrows = D-pad, S = B (shoot), D = C (shield), Enter = START.
Note: the line `Error 127 (ignored)` during linking is a known SGDK/LTO quirk on Windows and
does not affect the ROM.

### Automatic build (GitHub Actions)
Every push and pull request builds the ROM with SGDK 2.11 on GitHub (workflow `.github/workflows/build.yml`).
If the build fails, the commit shows a red X in the Actions tab. If it works, the ROM is available
as the downloadable artifact `GensInvaders-rom-V0.5.xx` on the run (kept for 14 days).
See: https://github.com/sp097326/GensInvaders/actions

### Building on macOS
Requirements (macOS, Apple Silicon):
* Toolchain at `~/Desktop/retrodev/mars-sgdk211/m68k-elf`: native arm64 m68k-elf GCC 14.2 plus
  SGDK 2.11 (headers, `libmd.a`, `makefile.gen`, `rescomp.jar`, `sjasm`...), built from marsdev
  without `sudo`. Another location can be used with `GENS_GDK=/path/to/m68k-elf`.
* Java (Homebrew `openjdk`) on the PATH for `rescomp.jar` and `sizebnd.jar`.
* BlastEm 1.0 (`brew install blastem`); if it is missing, `Genesis Plus.app` is used.

From the project folder:

    ./build.sh build        # writes src/version.h (same V0.5.xx as run.bat) and compiles
    ./build.sh run          # opens out/rom.bin in BlastEm (or Genesis Plus)
    ./build.sh clean        # removes out/
    ./build.sh build run    # commands can be chained; no argument = run

The ROM builds with GCC 14 with 0 warnings and no game code changes. Do not use the older
`/opt/toolchains/mars` install for this game: it ships SGDK 2.00 and is an Intel build that
does not run on Apple Silicon.

## Code structure
Public headers live in inc/; implementation in src/. SGDK's makefile.gen already compiles every src/*.c (except boot/rom_head.c) and adds -Iinc -Isrc. Module data is static inside each .c; only shared types and accessors are exported. src/main.c is init, the starfield, and the main-loop dispatch.

* inc/config.h — shared gameplay constants (formation size, edges, bullet caps, lives, SFX ids). Tunables that change by difficulty stay in the difficulty table.
* inc/game.h — GameEntity, GameState, killGameEntity / reviveGameEntity, and GAME_VERSION (includes git-ignored src/version.h when present, otherwise V0.3.DEV).
* difficulty.c/.h — DifficultyConfig table, names, current difficulty, difficulty_config() / difficulty_cycle().
* bullets.c/.h — player and enemy bullet pools, shooting, movement and despawn.
* hud.c/.h — score / ships / difficulty lines, shield bar (ESC + 8 tiles), centered text, overlay clear.
* enemies.c/.h — two-row formation, rowsOpposite movement, volleys, palettes, win/lose descent flag.
* player.c/.h — ship sprite, movement bounds, lives, respawn and invulnerability blink.
* collision.c/.h — AABB checks; player bullets vs enemies, enemy bullets vs the player, and fatal enemy-player body contact (or a ship reaching the visible bottom).
* title.c/.h — block logo, menu, gold pulse; GAME_VERSION under the logo.
* powerups.c/.h — RapidFire capsule pickup and the Shield ability (C; duration and recharge come from the difficulty table).
* boss.c/.h — mothership on waves 10, 20, 30... (350 HP, doubles each return up to 8000; damage on the center third, full core height; Lissajous roam in the top half; attacks: 48x16 bone and 3-bullet fan; since V0.3.73 the turtle wizard is the boss of waves 10, 30, 50... and La Cookie of waves 20, 40, 60...; the turtle fires a 16x16 star and its fan is 3 16x16 shrimps since V0.5.99).
* game_state.c/.h — title / play / pause / GAME OVER / YOU WIN, joy handler, reset and end-screen text.
* src/main.c — toolchain init, starfield (drawStarfield + vertical scroll of offset) and the loop that calls game_state_update(). The starfield stayed in main.c because no background module was in the plan.

## Controls
* Title screen: UP/DOWN move the cursor between START GAME (INICIAR) and DIFFICULTY.
        LEFT/RIGHT (or START / A on DIFFICULTY) cycle EASY / NORMAL / HARD.
        START on START GAME begins the match with the chosen difficulty (default NORMAL).
* D-pad left/right: move the ship (during play).
* B: shoot (hold ~1 s for the charged piercing shot; a short tap is the normal 8x8).
* RapidFire: collect a falling "R" capsule dropped by destroyed enemies (10% chance, pity after 10 kills; every defeated boss always drops one; 10 s on EASY, 8 s on NORMAL/HARD). The ship turns red and an RF bar in the bottom-right corner shows the time left. Picking up another refreshes the timer. Button A no longer toggles it.
* Capsules (since V0.4.79): when an enemy drops a capsule its type is random, 1/3 each: orange "R" = RapidFire, blue "E" = full shield (ESC) recharge, green "I" = full boost (IMP) recharge. Caught while the shield or a dash is in use, it is ready as soon as that ends, with no recharge. If the bar is already full, "E" or "I" gives bonus points instead (5 ships: 50/100/150 on EASY/NORMAL/HARD, `CAPSULE_FULL_BONUS`). Bosses always drop "R". Weights in `inc/config.h` (`CAPSULE_WEIGHT_*`).
* Boss: waves 10, 20, 30... replace the two rows with a mothership. 350 HP on the first visit, doubling each return up to 8000 (wave 60+). After each boss the formation difficulty drops and climbs again (10-wave cycles: wave 11 plays like wave 4). Waves 11 to 19 add a staggered third row of 4 ships. The glowing center third (full body height) takes damage (30/20/10 on EASY/NORMAL/HARD; the charged shot deals 3x); a core hit tints the ship red and plays a tick, a wing hit only sparks. Attacks: a 48x16 bone that falls straight down from the belly (40x8 hitbox, so a graze does not kill; falls slower than bullets, by 2 px/frame; at most 2 on screen; the shield does NOT stop it, you have to dodge) and a fan of 3 diagonal bullets aimed at you (the shield does stop these). It roams the top half of the screen (Lissajous, speed scales with difficulty) and never enters the player half. A JEFE bar on row 2 shows remaining HP. The sprite is a placeholder. Since V0.3.73 the bosses alternate: the turtle wizard on waves 10, 30, 50... and La Cookie on waves 20, 40, 60... (HP follows the appearance number: turtle 350 on wave 10, Cookie 700 on wave 20). The turtle (64x64): instead of the bone it casts a 16x16 star from its wand (10x10 hitbox, same rules as the bone: falls 2 px/frame slower than bullets, at most 2, the shield does not stop it), the fan comes from its head (slower than La Cookie's: 5 px/frame) and since V0.5.99 it is 3 16x16 shrimps (10x10 hitbox, the shield does stop them) instead of 8x8 bullets and only a head-width column (x 27-36, down to the bottom of the sprite) takes damage (V0.4.92). It patrols left-right at a constant speed (2/3/4 px/frame) at a fixed height and, every 2.4-4.8 s at random (NORMAL), warns (shakes and blinks yellow ~0.33 s) and dives straight down at 6/7/8 px/frame: touching you costs a life (the shield does not stop it), then it leaves through the bottom, re-enters from the top at a random column and returns to its height. It does not fire while diving.
* Easter egg (title screen): UP, UP, DOWN, DOWN, LEFT, RIGHT, B, A unlocks OLEADA INICIAL (1-99). Enter it with the cursor on INICIAR so LEFT/RIGHT do not change difficulty. Starting at wave 2+ is practice and is not saved to the TOP 5. The unlock lasts until reset (not stored in SRAM). On BlastEm the B button is S and A is A.
* A + LEFT / RIGHT: boost (dash) to dodge: the ship moves about 3 ship widths (48 px) in ~0.13 s that way. It recharges in the same time as the shield (10 / 20 / 30 s on EASY / NORMAL / HARD); the IMP bar at the bottom centre shows the recharge (green = ready). No invulnerability. A alone does nothing during play; on the title menu and the initials entry A works as before.
* C: activate the shield if it is charged. Duration and recharge depend on
        difficulty: EASY 5 s / 10 s, NORMAL 3 s / 20 s, HARD 2 s / 30 s.
        Starts ready at the beginning of a match. Not usable while exploding, dead,
        paused, or recharging. On BlastEm the default key for C is D.
        The HUD shows ESC and a bar on the right of line 2: blue draining while
        active, dark red filling while recharging, green (brief blue blink) when ready.
* START: during play, pause / resume (the pause screen shows the game version and the
        current difficulty). After GAME OVER or YOU WIN, returns to the title screen
        with the last difficulty preselected.
* You get 3 ships; after a bullet hit the ship respawns and blinks for ~2 s (can't be hit by bullets).
* Rules: a bullet hit costs one life. An enemy ship touching the player is always
        GAME OVER after the explosion, even with lives or a shield left (the shield
        still blocks bullets, except the boss bone). If invaders slip past without touching and reach the
        bottom of the screen, that is also GAME OVER, so the match cannot stall.

## Change log
Detailed changes live in `CHANGELOG.md`. The June 2026 repair session is documented in
`gensinvaders-session-log.html`.

NOTES SECTION
-- OK, I really abandoned this for quite a while, I'll try to get something done before the
    en of the month, can't promise to much, guess I bit a little more than I can chew...
-- AFTER QUITE A WHILE I finally found the time to do somehting. Little surprise though...
    since version 1.80 of the SGDK several things are not working or playinly breaking
    compilation. I'll try to see If I can sort through it but my lack of C knowledge coupled
    with my lack of Genesis (68000 CPU, VDP and Sound) knowledge make turn this into an 
    excersice on futility. Fixed at least one problem though....
-- Moving along with more code, for some reason it's really slow. I don't know if it's my code
    or something to do with the computer setup.
-- Once again my time is not proportional to the speed of the SDGK development and alas here
    we are in version 2.0 for the SGDK. Code seems to work as it is, still haven't unraveled
    the sound problem and the sprite animation issues.
-- Nov 2026: back at it with help from Bimo. Updated to SGDK 2.11, the game builds cleanly
    again and now has an actual ending (GAME OVER / YOU WIN) with restart.

CODER: 
*   AMH - MANZANAS
INITIAL_DATE: 
*   07/16/2021
LAST_MODIFY_DATE:
*   11/18/2026

HISTORY:
*       16/07/21 - Created template and helloworld type code.
*   	21/06/23 - Added space bkgnd and initial user sprite.
*       22/06/23 - Added enemies, enemies sprites and enemies initial animation, implemented basic 
                joy handler and player positioning, implemented bullets and it's animation.
*       23/06/23 - Added collision detection routines and collition result as such.
*       28/06/23 - Added enemy fire, collision for both enemy and player
*       30/06/23 - Added sounds -- btw not working *, also changed emulator
*       06/07/23 - Added code to trigger powerup code, still on the works, checking working funcionallity and 
                VDP to PAL code translation.
*       21/08/23 - Added code for an intro song, still trying to debug why sfx won't play
*       22/08/23 - Changed rom header information to show gamename
*       26/06/26 - Repair session: fixed powerup toggle/RapidFire/palette crash, powerup auto-expire,
                updated sega.s boot stub, WAV driver changed to XGM. Builds again.
*       10/11/26 - SGDK 2.11 + Java 21 toolchain. Added game states (GAME OVER / YOU WIN) and restart
                with START, fixed enemy bullet not freed on player hit, interrupts never re-enabled,
                player name overflow; removed global i, renamed handleCollisions. Added CHANGELOG.md.
                Later: intro trimmed to 5 s, explosion on its own PCM channel, ROM header renamed to
                GENS INVADERS, run.bat to launch BlastEm. Then: 3 lives with respawn and blinking
                invulnerability, starfield background drawn once, enemies move as a formation.
                Pause screen on START showing the game version (V0.1.xx = git commit count).
*       12/11/26 - Formation steps down 8 px on each edge bounce; GAME OVER if it reaches
                the player's row. START still resets the formation to Y = 32.
*       12/11/26 - Difficulty menu (EASY / NORMAL / HARD) and a dedicated enemy bullet pool
                so two distinct enemies can fire at once. Tuning is data-driven
                (difficultyTable). After GAME OVER / YOU WIN, START returns to the menu.
*       12/11/26 - Retuned difficulties: the table now also has shotInterval, enemySpeed
                and bulletSpeed. EASY fires regularly every 90 frames; NORMAL is unchanged;
                HARD moves and fires twice as fast (step 16, interval 60, speed 2).
*       12/11/26 - Title screen with a large blocky GENS / INVADERS logo (solid tiles on
                plane A, with shadow and a gold color pulse) and a 2-option menu:
                START GAME (INICIAR) and DIFFICULTY. The version is shown under the logo.
*       12/11/26 - Second row of 7 enemies (14 total), one formation; bottom row uses a
                tinted palette and is worth 10 points, top row 20. Firing prefers the
                lowest living ship in each column.
*       12/11/26 - On HARD, rows move in opposite directions and bounce independently
                (rowsOpposite flag; set it to 1 on NORMAL to enable it there too). A row
                will not step down if it would come within 24 px of the row below.
*       12/11/26 - Opposite-row movement enabled on NORMAL as well (rowsOpposite=1);
                EASY still moves as a single formation.
*       12/11/26 - Refactor of src/main.c into modules (config/game headers,
                difficulty, bullets, hud, enemies, player, collision, title,
                powerups, game_state). No gameplay changes. main.c is init
                and dispatch; the starfield stays there.
*       12/11/26 - NORMAL fireChance set to 10 so every 120-frame volley
                actually fires (2 shots, cap 2). EASY and HARD unchanged.
*       12/11/26 - Enemy volleys pick random distinct columns and avoid
                repeating the previous volley columns when others remain.
                RNG is re-seeded when START begins a match (title frame
                count + vtimer + getTick()). Difficulty table unchanged.
*       12/11/26 - Player explosion on hit: 6-frame 16x16 sheet
                (flash, fireball, debris, fade) at the ship position
                for 48 frames (~0.8 s). Input and enemy fire freeze
                during it; then respawn or GAME OVER as before. Brief
                starfield shake and PAL1 flash.
*       12/11/26 - Shield ability on button C (B is shoot, A is still
                RapidFire). 5 s blue/white bubble around the ship
                (blocks enemy bullets), then 30 s recharge. Starts
                charged. HUD shows ESC: LISTO / ON n / ns. Recharge
                state is kept on death; a new match starts ready.
*       12/11/26 - Shield duration and recharge now follow the difficulty
                table: EASY 5 s / 10 s, NORMAL 3 s / 20 s, HARD 2 s / 30 s.
                Seconds are converted to frames with IS_PAL_SYSTEM
                (x60 NTSC, x50 PAL). The HUD still shows remaining seconds.
*       12/11/26 - Version prefix raised to 0.2. The last number is still
                the total git commit count (this release is V0.2.42).
                Fallback label is V0.2.DEV. Tagged v0.2.42.
*       12/11/26 - Shield HUD is now a short ESC label plus an 8-tile bar
                (64 steps) on the right of line 2: blue emptying while
                active, dark red filling while recharging, green when
                ready (brief blue blink when the recharge finishes).
*       12/11/26 - GAME OVER on invasion is now a body collision with the
                player (explosion, then GAME OVER, even with lives left).
                Reaching the player's row without touching is no longer
                enough. If a ship slips past and hits the visible bottom,
                the same fatal explosion applies.
*       12/11/26 - Enemy ships play a distinct 6-frame 16x16 burst
                 (compact white/yellow flash, green sparks flying out)
                 for 24 frames (~0.4 s) when destroyed. Drawn with PAL3
                 so it stays different from the player's orange/red
                 fireball. A pool of 6 simultaneous bursts; the ship
                 vanishes at once and the explosion takes its place.
                 On a crash into the player, both explode before GAME OVER.
*       13/11/26 - Endless waves: clearing both rows no longer ends the
                 match. A brief OLEADA N banner (~1.5 s) plays and two
                 new rows spawn at the top. Score, lives and the shield
                 state are kept. Each wave scales movement and fire rate
                 from the difficulty's base values, with caps. Version
                 prefix raised to 0.3; the last number is still the
                 total commit count (this release is V0.3.46). Fallback
                 is V0.3.DEV. Tagged v0.3.46.
*       13/11/26 - TOP 5 high-score table saved in cartridge SRAM.
                 After GAME OVER, a qualifying score (beats 5th place)
                 asks for 3 arcade initials, then the table is shown
                 under the GAME OVER text (rank, initials, score, wave,
                 difficulty letter F/N/D). One shared table. Also
                 reachable from the title menu (PUNTAJES). Tagged v0.3.47.
*       13/11/26 - Extra life every 1000 points (1000, 2000, 3000...),
                 cap of 9 ships so the HUD stays one digit. A blinking
                 "+1 NAVE" appears for ~1 s and a short two-note 1UP
                 jingle plays on PCM channel 4. Same threshold on all
                 difficulties; resets each match. Tagged v0.3.48.
*       13/11/26 - Points per destroyed ship now follow the difficulty
                 table: EASY 10, NORMAL 20, HARD 30 (both rows). A full
                 wave is worth 140 / 280 / 420. Extra lives stay every
                 1000 points. Tagged v0.3.49.
*       13/11/26 - Lives are now up to 9 miniature ships on the right of
                 the HUD (plane tiles, not sprites). The "+1 NAVE" banner
                 stays solid and readable for ~1 s; the new icon blinks.
                 Tagged v0.3.50.
*       13/11/26 - Life icons moved to the bottom-left corner (row 27,
                 just below the shield). "+1 NAVE" sits next to them;
                 the top-right of the HUD is clear again. Tagged v0.3.51.
*       13/11/26 - Short between-wave warp: faster stars, engine flame,
                 ship lifts a little, then the next two rows slide in
                 from the top under the OLEADA N banner (~2.5 s).
                 Tagged v0.3.52.
*       13/11/26 - Shield hum lasts for the whole active duration
                 (2 s sample on CH1, retriggered on EASY/NORMAL). The
                 old 0.16 s blip was just too short. Tagged v0.3.53.
*       13/11/26 - Charged shot: hold B ~1 s, release a 24x24 piercing
                 bolt. A short tap still fires the normal 8x8 shot.
                 Tagged v0.3.54.
*       13/11/26 - Charged-shot release sound is louder and lower
                 (a bass boom, distinct from the normal laser).
                 Tagged v0.3.55.
*       13/11/26 - RapidFire is now a falling "R" capsule, not a debug
                 A-button toggle. 10% drop (pity after 10 kills), 10 s
                 on EASY and 8 s on NORMAL/HARD, RF bar at the bottom
                 right. Tagged v0.3.56.
*       13/11/26 - Mothership boss every 10 waves. 500 HP on wave 10,
                 doubling each return up to 8000 (wave 50+). Only the
                 center core takes damage. Tagged v0.3.57.
*       13/11/26 - Title-screen code (UUDDLRLRBA) unlocks a start-wave
                 selector (1-99). Practice runs from wave 2+ are not
                 saved to the TOP 5. Tagged v0.3.58.
*       13/11/26 - Boss core hitbox enlarged to the center third and
                 full body height, with a white flash and hit tick on
                 a core hit and a spark on a wing hit. The mothership
                 now roams the top half of the screen (Lissajous).
                 Tagged v0.3.59.
*       13/11/26 - A charged shot no longer skips the boss fight.
                 On a boss wave the hidden formation already has 0
                 ships left; that count must not clear the wave.
                 The mothership now leaves only when its HP hits 0
                 (explosion, bonus, then warp). Tagged v0.3.60.
*       16/11/26 - macOS build: build.sh (build / clean / run, same
                 version stamp as run.bat) with a native arm64 m68k-elf
                 GCC 14.2 + SGDK 2.11 toolchain in
                 ~/Desktop/retrodev/mars-sgdk211 and BlastEm 1.0 from
                 Homebrew. No game code changes. Tagged v0.3.61.
*       18/11/26 - README unified: README.MD is now entirely in Spanish
                 and README.en.md is the English version, with a
                 language switcher at the top of both.
*       18/11/26 - New temporary boss sprite (64x56, 2 frames, own palette
                 in PAL2, red hit tint, 24x40 core) and a second attack:
                 a 3-bullet fan aimed at the player, random above 50% HP
                 and alternating with the normal volley at 50% or less.
                 V0.3.66.
*       19/11/26 - The boss fires a 48x16 bone (Alberto's sprite, PAL1
                 colours 7-9) instead of the bullet volley: 40x8 hitbox,
                 falls 1 px/frame slower than bullets, at most 2 on screen
                 and the shield does not stop it. The fan is unchanged.
                 V0.3.67.
*       19/11/26 - Slower bone after Alberto's playtest: it falls 2 px/frame
                 slower than bullets (was 1), 3-5 px/frame. V0.3.68.
*       19/11/26 - Difficulty review: gentler ramp (steps every 4 waves,
                 slower interval decrease), La Cookie at 350 HP and
                 10-wave cycles (wave 11 plays like wave 4, wave 21 like
                 wave 7). V0.3.69.
*       19/11/26 - Waves 11-19: staggered third row of 4 ships (columns
                 0, 2, 4, 6; 18 ships total). ENEMY_ROWS 3, per-wave
                 layout via enemies_rowMaskForWave. V0.3.70.
*       23/11/26 - Second boss on wave 20: the turtle wizard (64x64,
                 own PAL2 palette, 24x36 shell core, floats ±2 px). It
                 casts a 16x16 star from its wand (PAL1 colours 10-11,
                 10x10 hitbox) instead of the bone, and the fan from its
                 head. Waves 10 and 30 are unchanged. V0.3.71.
*       23/11/26 - The turtle patrols left-right at a fixed height (no
                 Lissajous, no bob) and every 3-6 s at random (NORMAL)
                 dives after a 0.6 s warning: contact costs a life, the
                 shield does not stop it, it exits at the bottom and
                 comes back from the top. V0.3.72.
*       23/11/26 - Bosses swapped: turtle on wave 10 (350 HP), Cookie on
                 wave 20, then they alternate (odd turtle, even Cookie).
                 20-frame warning (was 36), dive at 5/6/7 px/frame (was
                 3/4/5) and re-entry from the top at a random column.
                 V0.3.73.
*       23/11/26 - Faster turtle: patrol 2/3/4 px/frame (was 1/2/3),
                 dive 6/7/8 (was 5/6/7) and ~20% shorter dive interval
                 (NORMAL 2.4-4.8 s). V0.3.74.
*       23/11/26 - Turtle fan at 65% speed: 8 -> 5 px/frame on all
                 three difficulties (BOSS2_FAN_SPEED_PCT). La Cookie
                 unchanged. V0.3.75.
*       23/11/26 - Boost with A + left/right: 48 px in 8 frames,
                 recharge same as the shield (10/20/30 s), afterimage
                 and IMP bar on the bottom row. No invulnerability.
                 V0.3.76.
*       23/11/26 - More visible boost trail: 2 blue ghost ships (12 and
                 24 px behind) every frame, lingering 6 frames after the
                 dash. Version moves to 0.4. V0.4.77.
*       23/11/26 - Bosses (turtle and La Cookie) drop an RF capsule at
                 their centre instead of granting RapidFire directly;
                 it always spawns and survives the warp. V0.4.78.
*       23/11/26 - New capsules: "E" (refills the shield) and "I"
                 (refills the boost) next to "R"; 1/3 each when a
                 capsule drops. Bosses: always "R". V0.4.79.
*       23/11/26 - "E" or "I" on a full bar gives bonus points
                 (5 ships: 50/100/150) with "+N" below. V0.4.80.
*       23/11/26 - RapidFire and an active shield no longer run down
                 during the between-wave warp; recharges still do.
                 V0.4.81.
*       23/11/26 - Staggered difficulty ramp: each wave raises only one
                 thing (NORMAL: speed at 5, volley at 6, bullet at 7,
                 step at 8). V0.4.82.
*       23/11/26 - Formation speed in quarter pixels: +0.25 px/frame
                 per wave (NORMAL 1.0 at 4, 1.25 at 5, 2.0 at 8, 3.0
                 at 12). V0.4.83.
*       23/11/26 - Full third row (7 ships, 21 total) from wave 21 on
                 every non-boss wave. V0.4.84.
*       23/11/26 - EASY/NORMAL: bullets reach 7 at level 13 (was 11);
                 wave 25 no longer raises bullet speed right after the
                 4-shot volley. V0.4.85.
*       25/11/26 - More robust boss transition (64x64 VRAM reserved at
                 boot) and NULL sprite checks. If the boss sprite cannot
                 be reserved, the wave is skipped. V0.4.86.
*       25/11/26 - Input (menu, START, pause, initials, shooting) is
                 applied in the main loop, not during VBlank. V0.4.87.
*       25/11/26 - The HUD updates once per frame: dirty fields and a
                 main-loop flush, without clearing whole rows. V0.4.88.
*       25/11/26 - Enemy explosions play their SFX at most once per
                 frame (the visual bursts are unchanged). V0.4.89.
*       25/11/26 - Defrag no longer drops the pinned boss VRAM block;
                 the turtle and La Cookie keep their tiles. V0.4.90.
*       27/11/26 - The dash grants invulnerability while it lasts
                 (bullets, bones, stars and the turtle's body).
                 Invasion is still fatal. V0.4.91.
*       27/11/26 - The turtle takes damage in a column as wide as its
                 head (x 27-36), so a normal shot entering from below
                 counts. The rest of the shell stays armour. V0.4.92.
*       30/11/26 - La Cookie's legs take damage: 24x46 core
                 (x 20-43, y 8-53). The rockets stay armour. V0.4.93.
*       30/11/26 - La Cookie's core reaches the sprite bottom (24x48,
                 x 20-43, y 8-55): a rising shot first touches y 53-55,
                 which used to count as armour. Cheat: permanent
                 DISPARO RAPIDO in the code menu. V0.4.94.
*       30/11/26 - Audit point 5: 247 of 420 sprite tiles in use
                 (173 free), worst-case DMA about 91% of 7200 bytes.
                 Tile sharing was not applied; there is headroom.
                 V0.4.95.
*       30/11/26 - Pause no longer overlaps the wave banner (or JEFE).
                 The starfield still scrolls while paused. V0.4.96.
*       30/11/26 - Audit point 6: `title_clear` no longer clears twice;
                 the README now says 384 KB (it used to say 256 KB).
                 `Intro.wav` (8.5 MB) stays in the repo and is not in
                 the ROM. V0.4.97.
*       30/11/26 - Move to the 0.5 stage: the version is V0.5.xx, xx is
                 still the total commit count (this is V0.5.98). The 0.4
                 audit is closed. Intro.wav stays; at 1.0.xx review again
                 whether to remove it.
*       08/12/26 - The turtle's fan is now 3 16x16 shrimps (new sprite
                 by Alberto, PAL1 12-15, 10x10 hitbox) instead of 8x8
                 bullets. Same speed and logic; La Cookie and the star
                 do not change. V0.5.99.
*       08/12/26 - The shrimps spin in 4 steps (0°, 90°, 180°, 270°)
                 every 4 frames. One shared 8-tile block holds both
                 frames: 263 -> 255 sprite tiles. V0.5.100.

TODO:
*       At the 1.0.xx release, review again whether to remove `res/music/Intro.wav` from the repo (8.5 MB master; the build uses `intro_short.wav`; do not rewrite git history).
*       Compose a real intro (XGM track or a proper short jingle); the current one is a trimmed placeholder
*       Start a list of where to take the base "game" to make something better, here's some ideas:
        - [Done 12/11/26] Add more enemies, control a second row.
        - Change sprites, use a different one for enemies, maybe 2.
          The per-row EnemyRowType is ready: drop a 16x16 sheet in res/tiles/ and
          point the row's spriteDef at it in resources.res / enemies.c. The bottom
          row already uses a different palette as a stand-in.
        - [Done 12/11/26] Add an explosion sprite for the player when hit by enemy fire.
        - [Done 12/11/26] Can two enemies fire at once?
        - Difficulty values are data-driven (difficultyTable in difficulty.c): step down, max
          enemy bullets, shots per volley, fire chance, shot interval, enemy speed,
          bullet speed, rowsOpposite, and shield duration / recharge (seconds)
          can be tuned there without changing the movement or fire code. On in
          NORMAL and HARD; set EASY's rowsOpposite to 1 to enable it there too.
          Shield times: EASY 5 s / 10 s, NORMAL 3 s / 20 s, HARD 2 s / 30 s.
        - [Done 12/11/26] Title screen with a 2-option menu: START GAME and DIFFICULTY (EASY / NORMAL / HARD).
          Large blocky GENS / INVADERS logo drawn with solid tiles on plane A.
        - [Done 12/11/26] Shield power-up (button C). Duration and recharge follow
          the difficulty table (EASY 5 s / 10 s, NORMAL 3 s / 20 s, HARD 2 s / 30 s).
          Ready at the start of a match. HUD shows ESC plus a bar (blue / dark red / green).
        - [Done 13/11/26] RapidFire is a capsule pickup (not a debug
          A-button toggle). 10% drop, pity after 10 kills, 10 s on EASY
          and 8 s on NORMAL/HARD, with an RF timer bar.
        - More powerups: ship speed up? a bomb?
        - [Done 12/11/26] Formation steps down on each turn (classic invaders). GAME OVER if an enemy ship collides with the player, or reaches the visible bottom after slipping past.
        - [Done 12/11/26] Distinct explosion animation when an enemy ship
          is destroyed (and when one crashes into the player). Smaller and
          faster than the player's (~0.4 s, green/yellow sparks, pool of 6).
        - [Done 13/11/26] Endless waves: clearing a pair of rows spawns
          the next wave a bit faster (movement and fire rate), with caps
          per difficulty. The match no longer ends with YOU WIN.
        - [Done 13/11/26] TOP 5 high-score table in SRAM, initials entry
          after GAME OVER, and a PUNTAJES option on the title screen.
        - [Done 13/11/26] Extra life every 1000 points, cap 9, with a
          short 1UP jingle and a "+1 NAVE" banner.
        - [Done 13/11/26] Points per enemy depend on difficulty
          (EASY 10, NORMAL 20, HARD 30); both rows use the same value.
        - [Done 13/11/26] HUD lives are miniature ships (up to 9) and
          the "+1 NAVE" banner is a solid, readable plane-A message.
        - [Done 13/11/26] Life icons sit in the bottom-left corner,
          with the "+1 NAVE" banner beside them.
        - [Done 13/11/26] Between-wave transition: starfield warp,
          engine flame, and the next formation sliding in from the top.
        - [Done 13/11/26] Shield sound lasts for the whole active
          duration (2 s hum on CH1, not a 0.16 s blip).
        - [Done 13/11/26] Charged shot (hold B ~1 s) fires a piercing
          24x24 bolt; taps still shoot the normal 8x8 bullet.
        - [Done 13/11/26] Charged-shot release SFX is a louder, deeper boom.
        - [Done 13/11/26] RapidFire is a capsule pickup (not a debug
          A-button toggle). 10% drop, pity after 10 kills, 10 s on EASY
          and 8 s on NORMAL/HARD, with an RF timer bar.
        - [Done 13/11/26] Mothership boss on waves 10, 20, 30... with
          500 HP on the first visit, doubling each return up to 8000.
          Damage only on the center core.
        - [Done 13/11/26] Title-screen easter egg: UUDDLRLRBA unlocks a
          start-wave selector (1-99). Runs that start at wave 2+ are
          practice and are not written to the TOP 5.
        - [Done 13/11/26] Boss damage feedback and top-half 2D roam:
          larger core hitbox, white flash + hit tick on a core hit,
          spark on a wing hit, Lissajous movement that never enters
          the bottom half.
        - [Done 13/11/26] Charged shot no longer ends a boss wave:
          enemiesLeft is already 0 with the rows hidden, so that
          count is ignored until the mothership's HP reaches 0.
        - [Done 16/11/26] Build on macOS too: ./build.sh build|clean|run
          with SGDK 2.11 and a native Apple Silicon m68k-elf GCC 14.2.

## Work log - 10/11/2026 (with Bimo)
Everything below was done on Nov 10, 2026 (up to V0.1.16). Details per change are in `CHANGELOG.md`.

**Toolchain and build**
* Moved to SGDK 2.11 and installed Java 21 (Eclipse Temurin), needed by `rescomp`; the project compiles with no warnings.
* `run.bat` launches the ROM in BlastEm 0.6.2; `run.bat build` writes `src/version.h` (V0.1.xx, xx = git commit count), compiles and launches.
* Fixed `run.bat build` reusing a stale `main.o`, which made the pause screen show `V0.1.DEV`.
* `.gitignore` now ignores `out/`, `src/boot/sega.s`, `src/boot/*.bak` and `src/version.h`; `src/boot/rom_head.c` is tracked.

**Gameplay**
* Game states: playing, paused, GAME OVER and YOU WIN; START restarts after the game ends.
* 3 ships: after a hit the ship respawns and blinks for about 2 seconds, without taking damage.
* Enemies move as a formation: when one reaches an edge, all of them turn around together (they no longer overlap).
* Pause screen on START showing "PAUSED", "GENS INVADERS V0.1.xx" and "PRESS START".
* HUD shows score, enemies left and ships left.

**Graphics and sound**
* Starfield background (the commented-out code) now works; it is drawn once instead of every frame, which fixed the slowdown.
* Intro trimmed to a 5 second placeholder with fade (`music/intro_short.wav`); the original `Intro.wav` is kept.
* Player explosion plays on its own PCM channel so the laser no longer cuts it off.
* ROM header shows "GENS INVADERS" instead of the SGDK "SAMPLE PROGRAM".

**Bug fixes and cleanup**
* Enemy bullet not freed when it hit the player; interrupts never re-enabled; player name buffer overflow.
* Removed unused globals (`i`, `thex`, `they`, `val`) and renamed the collision routine to `handleCollisions`.

## Work log - 12/11/2026 (with Bimo)
Everything below was done on Nov 12, 2026. Details per change are in `CHANGELOG.md`.

**Gameplay**
* Formation descent (README TODO #7): when any living enemy reaches an edge, the whole group turns around and steps down 8 pixels (`ENEMY_STEP_DOWN`).
* GAME OVER if any living enemy's sprite reaches the player's row (the bottom of the sprite meets `PLAYER_START_Y`). Uses the existing `showEndScreen(STATE_GAME_OVER)` path.
* Restart with START still resets the formation to Y = 32 via `placeEnemies()` and restores `enemyDir`.
* Enemy bullets and collisions are unchanged; they keep using the updated positions.

**Difficulty and enemy fire (later on Nov 12)**
* Data-driven difficulty table (`DifficultyConfig difficultyTable`): EASY (no descent, 1 enemy bullet), NORMAL (8 px step, up to 2 bullets, two enemies fire together), HARD (16 px step, two fire together, up to 4 bullets on screen). `fireChance` is in the table for later tuning.
* Dedicated enemy bullet pool (`enemyBullets`, 4 sprites). Each bullet collides with the player on its own and is freed on hit, off-screen, or reset. Player bullets stay in their own pool. Lives, respawn and invulnerability are unchanged.
* Pre-game menu "SELECT DIFFICULTY": UP/DOWN to choose, START to confirm (default NORMAL). After GAME OVER or YOU WIN, START returns to that menu with the last choice preselected. Current difficulty is shown on the HUD (`DIFF:`) and on the pause screen.
* The standalone SELECT DIFFICULTY menu was later replaced by the title screen (see below).

**Difficulty retune (later still on Nov 12)**
* Root cause of HARD feeling like NORMAL: `currentDiff` was applied correctly, but HARD shared the 120-frame fire interval and 1 px horizontal speed, and the 4-bullet cap almost never filled because bullets left the screen in ~38 frames. No frame-drop evidence.
* The table now also has `shotInterval`, `enemySpeed` and `bulletSpeed`.
* EASY: fires every 90 frames with `fireChance` 10 (1 bullet). NORMAL: unchanged (120, 2 shots, cap 2, step 8, speed 1, bullet 5). HARD: interval 60, cap 4, step 16, horizontal speed 2, bullet speed 6.

**Title screen (later still on Nov 12)**
* Replaced the standalone SELECT DIFFICULTY menu with a title screen (`STATE_TITLE`).
* Large two-row logo, GENS (5x5 blocks) over INVADERS (4x5 blocks), drawn as solid 8x8 tiles on plane A with a drop shadow, so it stays within the 20-sprites-per-scanline limit. The fill color pulses gold/orange. `V0.1.xx` is shown under the logo. The starfield keeps scrolling on plane B; game sprites are hidden.
* Menu: START GAME (INICIAR) and DIFFICULTY: EASY/NORMAL/HARD. UP/DOWN move the cursor; LEFT/RIGHT (and START or A on DIFFICULTY) cycle the level; START on START GAME begins the match. After GAME OVER / YOU WIN, START returns here with the last difficulty preselected.

**Second enemy row (later still on Nov 12)**
* Two rows of 7 (14 ships) move, bounce and step down as one formation. GAME OVER uses the lowest living enemy; YOU WIN when both rows are cleared. Volleys pick the bottom-most living ship in each column.
* Per-row `EnemyRowType` (sprite, palette, points). For now both rows reuse `ship`; the bottom row is tinted green/yellow on PAL3 and is worth 10 points, the top row 20. A different 16x16 graphic later is just a new `SPRITE` in `resources.res` and a pointer change — same size has no extra performance cost.
* Sprite budget: 14 enemies + 1 player + 6 player bullets + 4 enemy bullets = 25 software sprites. In hardware sprites (16x16 = 4 cells, 8x8 = 1): 14*4 + 4 + 6 + 4 = 70 of 80. Per scanline, one full row uses 14 of 20 (rows are 24 px apart so they do not share a line).

**Opposite rows on HARD (later still on Nov 12)**
* New `rowsOpposite` flag in the difficulty table: 0 on EASY and NORMAL (both rows still move as one formation), 1 on HARD. Set NORMAL's flag to 1 to enable the same behavior there.
* On HARD, the top row starts right and the bottom row starts left (shifted to the right so it is not already on the left edge). Each row bounces on its own living ships and only that row steps down. A row will not drop if it would come within 24 px of the next living row below; it just reverses. If the bottom row is gone, the top row can descend freely. GAME OVER still uses the lowest living enemy.

**Opposite rows on NORMAL too (later still on Nov 12)**
* NORMAL now also has `rowsOpposite=1`. Its other values are unchanged (step 8, speed 1, interval 120, cap 2). EASY stays 0 (both rows move together). HARD is unchanged.

**Modular refactor (later still on Nov 12)**
* Split src/main.c (1226 lines at V0.1.25) into modules with no behavior change. Public headers in inc/; SGDK already compiles every src/*.c and includes -Iinc.
* New modules: `config.h` / `game.h`, `difficulty`, `bullets`, `hud`, `enemies`, `player`, `collision`, `title`, `powerups`, `game_state`. `main.c` is now init + starfield + loop dispatch (~91 lines).
* GAME_VERSION is included from game.h so title and pause still show V0.1.xx. After header changes, delete out/src/*.o before rebuilding.
* Not moved: starfield (drawStarfield and offset scroll) stays in main.c (no background module was planned).

**NORMAL always fires its volley (later still on Nov 12)**
* After the refactor Alberto noticed that on NORMAL the ships barely seemed to shoot. A diff against V0.1.25 showed no regression: same ticker, pool, getters and table. NORMAL had `fireChance` 8, so about 1 in 5 volleys was skipped and two misses in a row meant 4-6 seconds with no bullets (EASY and HARD already fire every attempt).
* `fireChance` on NORMAL is now 10: every 120-frame volley (~2 s) fires two shots, still capped at 2. Interval, speed, step, cap and `rowsOpposite` are unchanged. EASY and HARD are unchanged.

**More varied enemy shooters (later still on Nov 12)**
* On NORMAL the volley rate was correct (2 ships every ~2 s) but it was almost always the same ships.
* Root causes: SGDK only auto-seeds `random()` on the first button of the session (often a menu tap right after boot, with a similar tick); `random() % n` used the low bits of the 16-bit xorshift and could clump columns; the picker did not avoid the previous volley columns.
* START that begins a match now calls `setRandomSeed` with a title-screen frame counter, `vtimer` and `getTick()`. Each volley still fires the bottom-most living ship in a column, but columns are chosen at random, stay distinct within the volley, and skip the previous volley columns when other eligible ones exist. Uses high bits of `random()` (`randRange`). Applies to all difficulties; table values are unchanged.

**Player explosion (later still on Nov 12)**
* New 6-frame 16x16 indexed sheet `res/tiles/imgexplosion.bmp` (96x16, color 0 transparent, same PAL1 as `space.bmp`: white flash, expanding orange/red fireball, debris, fade). `SPRITE explosion` in `resources.res` (2x2, FAST, anim speed 0; frames are advanced by hand so it does not loop).
* On hit the player ship is hidden and the explosion plays at that position for 48 frames (~0.8 s, 8 ticks per visual frame). Input is already blocked while health is 0; pause is also blocked. Enemy fire and the shot ticker are skipped (`player_isExploding`); enemies and bullets already on screen keep moving. A short decaying horizontal shake on the starfield (BG_B) and a 4-frame flash of PAL1 color 2 to white, then restored.
* If lives remain, the remaining `RESPAWN_DELAY` (42 frames) runs after the explosion so total dead time stays ~90 frames, then the usual blinking invulnerability. If no lives are left, GAME OVER waits until the explosion finishes (`player_update` returns 1). Logic lives in the player module. Hardware-sprite budget stays at 70: the 16x16 explosion (4 cells) replaces the hidden ship.

**Shield power-up (later still on Nov 12)**
* Button C activates a shield (B is already shoot, A is still the RapidFire toggle). It starts charged at the beginning of a match, lasts 5 s, then recharges for 30 s and cannot be retriggered until then. NTSC uses 300 / 1800 frames; on PAL, `IS_PAL_SYSTEM` selects 250 / 1500 so the wall-clock time stays 5 s / 30 s. The project had no PAL timing before this.
* While active, a 32x32 4-frame pulsing blue/white bubble (`res/tiles/imgshield.bmp`, same PAL1, color 0 transparent) follows the ship. Enemy bullets that touch the 32x32 box are destroyed and do no damage. This game has no ship-vs-enemy body collision, so the shield only has to stop bullets. Short PCM blips play on channel 1 when the shield goes up and when the recharge finishes.
* Cannot be used during the player explosion, while dead, while paused, or during recharge. The timer only ticks in STATE_PLAYING, so pause freezes it. On life loss the recharge (or LISTO) state is kept; a bullet cannot kill the player while the shield is up, so in practice the recharge just keeps running through the explosion and respawn. `powerups_reset` on a new match sets it back to ready. HUD field on the right of line 2: `ESC: LISTO`, `ESC: ON n`, or `ESC: ns`, redrawn with the score line so the layout stays intact.
* One extra hardware sprite (32x32 = 1 VDP sprite, 16 tiles). Real sprite count is about 27 of 80. The earlier "70" budget counted each 16x16 ship as 4 sprites; this ability adds one real VDP sprite, not 16.

**Shield times by difficulty (later still on Nov 12)**
* After playtesting, 5 s of shield felt too long. Duration and recharge moved into the difficulty table (`shieldDurationSec` / `shieldRechargeSec`): EASY 5 s / 10 s, NORMAL 3 s / 20 s, HARD 2 s / 30 s.
* `powerups` still converts those seconds to frames with `IS_PAL_SYSTEM` (x60 NTSC, x50 PAL) at reset, so the wall-clock time is the same on both systems. The HUD continues to show remaining seconds (`ESC: ON n`, `ESC: ns`). The fixed `SHIELD_DURATION_*` / `SHIELD_RECHARGE_*` macros were removed from `config.h`.

**Version 0.2 (later still on Nov 12)**
* The version prefix is now 0.2. The last number is still the total commit count (`git rev-list --count HEAD`), not a count from a 0.2 base tag, so this release is V0.2.42 (the next commit after V0.1.41). The fallback without `src/version.h` is `V0.2.DEV`. Annotated tag `v0.2.42`.
* `run.bat build` writes `V0.2.xx` to `src/version.h` with Python so `echo` no longer leaves a trailing space, and it deletes every `out/src/*.o` before compiling because several modules include the version through `game.h`.

**Shield HUD bar (later still on Nov 12)**
* Replaced the numeric shield HUD (`ESC: LISTO` / `ESC: ON n` / `ESC: ns`) with a short `ESC` label and an 8-tile bar (64 levels, eighth-block tiles) on the right of line 2, leaving SCORE and DIFF untouched.
* While the shield is up the bar is blue (PAL1) and drains with the time left. During recharge it fills in dark red (PAL1). When it is ready it is full and green (PAL3 color 1, the same green as the bottom enemy row) and flashes blue for about half a second when the recharge finishes, along with the existing ready SFX.
* Plane A is only rewritten when the level, state or blink phase changes. The tiles are generated in code and loaded at `TILE_USER_INDEX + 2` (title still uses the first two user tiles). No new palette or BMP; fill colors already exist in PAL1 / PAL3. The empty part of the bar is a black track (palette index 4).

**Invasion GAME OVER on body contact (later still on Nov 12)**
* The match no longer ends just because a living enemy reaches the player's row (`PLAYER_START_Y`) without touching the ship. `collision` now tests enemy-player body overlap: that is always GAME OVER after the player's explosion (`player_hitFatal`), even if lives remain. Classic invasion: you do not just lose one ship.
* The shield and post-respawn invulnerability do not protect against that contact (they still stop enemy bullets).
* If a ship steps past the player's height without overlapping in X, the formation keeps marching. When any living enemy reaches the visible bottom (`y + h >= BOTTOM_EDGE`, 224), the same fatal explosion and GAME OVER apply, so the game cannot stall with invaders sitting below the gun. They do not bounce or freeze.

**Enemy explosions (later still on Nov 12)**
* New 6-frame 16x16 indexed sheet `res/tiles/imgenemyexp.bmp` (96x16, color 0 transparent, same palette as `space.bmp`). The burst is smaller than the player's fireball: a tight white/yellow flash, then green sparks that fly outward and fade. `SPRITE enemyexp` in `resources.res` (2x2, FAST, anim speed 0; frames are advanced by hand). Drawn with PAL3 during play (green/yellow/white) so it stays clearly different from the player's PAL1 orange/red/white explosion.
* Duration is 24 frames (~0.4 s at 60 Hz, 4 ticks per visual frame). The enemy ship is hidden immediately (`killGameEntity`) and the burst plays at that `x,y`. Explosions are independent sprites: they do not collide and they do not affect formation movement.
* Pool of 6 (`MAX_ENEMY_EXPLOSIONS` in `inc/explosions.h` / `src/explosions.c`). If all slots are busy, the oldest (lowest remaining timer) is reused. Each burst is 1 VDP sprite (16x16). Peak hardware count is about 33 of 80 (14 enemies + player + player explosion + shield + 6 player bullets + 4 enemy bullets + 6 enemy bursts). Dead ships are already hidden, so a scanline holds bursts rather than a full live row and stays under the 20-sprite limit.
* Hooked from `collision`: a player bullet that kills a ship spawns a burst, then the existing score / YOU WIN path. A body crash into the player (or a landing at `BOTTOM_EDGE`) spawns a burst on every overlapping (or landed) ship, kills them without awarding score or YOU WIN, and then `player_hitFatal` so both explosions play before GAME OVER. The enemy burst can finish under the YOU WIN / GAME OVER text; pause freezes it like the other timers.
* Optional short high pop SFX (`res/sounds/enemyexp.wav`, PCM id 69, ~0.10 s) on channel 3 at moderate priority, so it can play at the same time as the player's explosion on channel 2 during an invasion crash.

**Endless waves and version 0.3 (13/11/2026)**
* Clearing both rows no longer shows YOU WIN. The game stays in STATE_PLAYING, shows a centered `OLEADA N` banner for about 1.5 s (90 NTSC frames / 75 PAL), then respawns two rows at `ENEMY_START_Y`. Score, lives, RapidFire and the shield (including mid-recharge) are kept. Enemy bullets and the volley ticker are cleared; player bullets and any enemy explosions already playing continue. The player can still move, shoot and use the shield during the banner; pause freezes the timer and redraws the banner on resume.
* Wave 1 is an exact copy of the existing difficulty table. Later waves scale a runtime `DifficultyConfig` (`difficulty_beginMatch` / `difficulty_nextWave` in `difficulty.c`). Per-difficulty increments and caps:
  * EASY: interval 90 down by 10 to a floor of 45; speed 1 to 3 every 3 waves; volley/cap stay 1 until wave 4, then 2 (never more); bullet speed 5 to 7 every 3 waves; no descent (stepDown stays 0).
  * NORMAL: interval 120 to 40; speed 1 to 3 every 3 waves; volley and bullet cap grow from 2 to 4 every 3 waves; bullet speed 5 to 7; stepDown 8 to 16 (+4 every 4 waves). Rows still move in opposite directions; column picking is unchanged.
  * HARD: interval 60 to 30; speed 2 to 3 every 3 waves; volley 2 to 4 every 2 waves (the bullet cap is already 4); bullet speed 6 to 7; stepDown 16 to 20 (+4 every 5 waves).
  The enemy bullet pool stays at 4, so the hardware-sprite budget does not grow with the wave number.
* The HUD shows `OLEADA n` on line 2 at column 16, after `DIFF:` and before the `ESC` bar (fits even with 3-digit waves). The pause screen also shows the wave.
* Version prefix is now 0.3. The last number is still the total commit count (`git rev-list --count HEAD`), not a count from a 0.3 base tag, so this release is V0.3.46. Fallback without `src/version.h` is `V0.3.DEV`. `run.bat build` writes `V0.3.xx`. Annotated tag `v0.3.46`. GAME OVER rules are unchanged; the shield still only stops bullets.

**TOP 5 high scores (13/11/2026)**
* One shared table of 5 entries is stored in cartridge SRAM (magic `GIHS`, format 1, 16-bit checksum). Each row keeps 3 initials, the score, the wave reached and a difficulty letter (F/N/D). A single table with a difficulty column was preferred over three separate lists, so scores from Easy, Normal and Hard can be compared at a glance. If the SRAM block is missing or fails the checksum, defaults are written: GEN 1000, INV 800, UDL 600, AMH 400, BIM 200 (wave 1).
* After GAME OVER, a score that beats the current 5th place (ties stay out) opens a 3-letter initials entry: up/down cycle A-Z, space and `.`; left/right move the cursor; A or START confirm. The table is then drawn under `GAME OVER` (rows 12-16) with a blinking `>` on the new row, and `PRESS START` still returns to the title. A score that does not qualify skips the entry prompt and just shows the table. The player explosion still finishes before this screen.
* The title menu has a third option, `PUNTAJES (TOP 5)`. START or A opens the table under the logo; START or B returns to the menu.
* The ROM header already declared SRAM (`RA`, 0xF820, 0x200000-0x20FFFF) in `rom_head.c`; a comment was added. In BlastEm the file is `%LOCALAPPDATA%\blastem\rom\save.sram` because the ROM is launched as `out\rom.bin`. Deleting that file and relaunching restores the defaults.

**Extra life every 1000 points (13/11/2026)**
* A ship is awarded at 1000, 2000, 3000... (`EXTRA_LIFE_SCORE` in `config.h`, same on all difficulties). If one kill crosses more than one threshold, every crossed mark is counted. Lives are capped at 9 (`LIVES_CAP`) so `SHIPS: n` on the HUD stays one digit; past the cap no ship is added but the next threshold still advances (no queued 1UPs). Starting lives stay at 3 (`MAX_LIVES`). The counter resets in `player_reset` at the start of a match.
* On a grant, `SHIPS` is updated immediately and a blinking `+1 NAVE` (or `+n NAVE`) appears for about 1 s (60 NTSC / 50 PAL frames) on row 2, under the HUD and clear of the wave banner. A short two-note ding (`res/sounds/oneup.wav`, PCM id 70, ~0.22 s) plays on channel 4 so it does not cut the laser (CH3) or the player explosion (CH2).
* No award on the GAME OVER / initials screens (score no longer increases there). A 1UP earned during the death explosion of the last ship from a bullet cancels the pending GAME OVER and the player respawns. An invasion or bottom-edge fatal hit still ends the match even if a threshold is crossed while the explosion plays; the threshold advances but no ship is added.

**Points per ship by difficulty (13/11/2026)**
* The only score source remains a player bullet destroying an enemy (no wave bonus; an invasion crash still awards nothing). Previously both difficulties used a fixed per-row split: top row 20, bottom row 10, so a full wave of 14 was always 210 points.
* Points now come from `enemyPoints` in the difficulty table, the same for every ship: EASY 10, NORMAL 20, HARD 30. A cleared wave is worth 140 / 280 / 420. Extra lives stay at every 1000 points on all difficulties, so the first 1UP arrives around wave 8 on EASY (7 waves = 980), wave 4 on NORMAL (3 waves = 840) and wave 3 on HARD (2 waves = 840).
* The shared TOP 5 table is unchanged, including the placeholder entries. Hard scores will climb faster than Easy ones; the difficulty letter (F/N/D) still shows which run it was.

**HUD ship icons and readable 1UP banner (13/11/2026)**
* The "+1 NAVE" glitch was not the 20-sprite-per-scanline limit. The banner was already plane-A text on row 2 (above the enemies, which start at Y=32). Two things made it hard to read: `hud_updateExtraLife` cleared and redrew the whole row every frame during active display, which produced flickering horizontal lines on the VDP, and the text used low priority, so player bullets climbing off the top punched holes in it. The 8-on/8-off blink also left the message invisible half of the ~1 s window.
* The banner is now drawn once, stays solid for the same ~1 s (60 NTSC / 50 PAL frames), and uses high-priority plane-A tiles (`VDP_setTextPriority`) so sprites pass behind it. Tiles are only touched when the banner appears or disappears.
* `SHIPS: n` is gone. Up to 9 miniature 8x8 ships (a downscaled silhouette of the player ship, PAL1, plane A, not sprites) sit in the top-right corner, columns 31-39, left-aligned so a new life appears to the right of the ones already there. All 9 fit, so there is no "x9" overflow form. They update when a life is lost or gained. During the 1UP banner the newly awarded icon blinks; the others stay solid. `SCORE` and `LEFT` remain on the left of row 0, with a gap before the icons.

**Life icons moved to the bottom-left (13/11/2026)**
* The nine 8x8 ship icons left the top-right of row 0 (the top HUD was already busy with SCORE, LEFT, DIFF, OLEADA and the ESC bar) and now sit at the bottom-left of the visible plane: row 27, pixels 216-223, columns 0-8, still left-aligned so a new life appears to the right. They remain high-priority plane-A tiles, not sprites.
* That row is just below the 32px shield (which ends at Y=216) and does not overlap the player ship (Y=192-207, only moves horizontally), so `PLAYER_START_Y` was left at 192. Enemy bullets and a late invasion in that corner pass behind the icons. Explosions stay at the ship's Y and do not cover the row.
* The solid `+1 NAVE` banner moved to the same row, starting at column 10, just after the nine icon slots, so the top of the screen is no longer used for it. Clearing the banner does not wipe the icons. The newly awarded icon still blinks while the banner is up. `SCORE` / `LEFT` once again use the full width of row 0.

**Between-wave warp animation (13/11/2026)**
* Clearing a wave no longer jumps straight to the next formation after a 1.5 s banner. There is now a ~2.5 s transition (150 NTSC / 125 PAL frames) with `OLEADA N` on screen the whole time. Enemy bullets are cleared; score, lives, the shield (including its timers) and RapidFire are kept. Player bullets already in the air can finish; new shots, RapidFire toggles and a fresh shield are blocked. Horizontal movement and pause still work. The 1UP banner and life icons are unchanged (the 8x8 flame sits at Y=208-215, just above the icons on row 27).
* The ship rises 8 pixels and an 8x8 two-frame exhaust flame (`res/tiles/imgflame.bmp`, PAL1, one hardware sprite) flickers under the hull. The starfield step ramps from 2 to 14 and back down. For the first ~1.25 s the next two rows wait fully above the screen; in the last 1.25 s they slide into their home slots (80 px) as the stars slow and the flame goes out. Wave 1 still starts in place, with no warp.
* Sprite budget: one extra 8x8 sprite (35 allocated, still well under 80). The flame does not share a scanline with the 16x16 ship and only overlaps the bottom of the shield if it is already on, so the 20-sprites-per-line limit is not a concern.

**Shield hum while active (13/11/2026)**
* The activation sound seemed to cut off, but nothing was stealing its channel. `shield_on.wav` is only 0.16 s; shots (CH3), explosions (CH2) and the 1UP jingle (CH4) already use other PCM channels. A new 2 s hum (`res/sounds/shield_hum.wav`, PCM id 71) plays on CH1 (the existing shield channel) for the whole time the shield is up: 2 s on HARD (one play), 3 s on NORMAL and 5 s on EASY (the sample is retriggered when it ends). It starts with the original activation attack so the press still has a punch, then sits under the action as a quieter drone.
* The hum is stopped when the shield timer ends, on pause, on death, on GAME OVER and on the title screen. If the shield is still active after unpausing or after a respawn, it starts again. During the between-wave warp the shield stays up, so the hum stays too. The "shield ready" ding remains on CH1 and only plays after the hum has stopped. The unused short `SFX_SHIELD_ON` sample is still in the ROM but is no longer started on its own.

**Charged shot (13/11/2026)**
* Fire now happens on button release so a hold can charge. A short tap (under ~1 s, 60 NTSC / 50 PAL frames) still fires the usual 8x8 shot and uses the RapidFire cap (3 or 6). Holding B for about a second arms a charged shot: an orange 16x16 aura appears around the ship, then blinks white when ready and a short lock-on ding plays on CH4 (priority 10, below the 1UP jingle; it never uses CH1, so it cannot cut the shield hum). Releasing then fires a 24x24 bolt (3x the normal shot, one 3x3 hardware sprite, slightly faster at -4 px/frame) that pierces every enemy it touches, awarding the usual per-ship points, until it leaves the screen.
* Only one charged bolt can be on screen; it has its own slot and does not count against the RapidFire cap. If one is still flying, a charged release falls back to a normal shot so the button is never a dead input. The charge is cancelled (no shot) when a wave-warp starts, on death, and on the title / GAME OVER screens. After pause, if B was released while paused, the charge is dropped without firing. RapidFire is unchanged: it only raises the small-bullet cap; charging works the same with it on or off.
**Charged-shot boom (13/11/2026)**
* The charged-shot release sample was thinner and higher than the normal laser (peak 16249, RMS 6733, attack around 1.8 kHz). It is now a ~0.32 s bass boom (sweep about 280 Hz down to 70 Hz) with a short click so it still reads as a shot. Peak 20000, just under the player explosion (20814) and louder than the laser (17972); RMS about 9600, close to the laser, so it stays present without clipping. Still played on CH3, so it cannot cut the shield hum on CH1. The charge-ready ding is slightly fuller (added a lower harmonic) but remains quieter than the boom and the 1UP jingle.

**RapidFire capsule (13/11/2026)**
* The A-button RapidFire toggle was a leftover debug mode (6 bullets, red tint, 100 frames, unlimited use). It is now a real pickup. Destroyed enemies have a 10% chance (1 in 10) to drop an 8x8 blinking "R" capsule that falls at 1 px/frame. At most one capsule is on screen; after 10 kills without a drop the next one is guaranteed. The last ship of a wave never drops one, because the between-wave warp would clear it immediately. Touching the capsule grants RapidFire; if it leaves the bottom of the screen it disappears.
* Duration is 10 s on EASY and 8 s on NORMAL and HARD (same wall-clock time on PAL, from the difficulty table). Picking up another capsule while it is active refreshes the timer. A bottom-right "RF" label and red 8-tile bar (plane A, high priority, same tiles as the shield recharge bar) show the time left. The ship body (PAL1 colour 2) turns red for the effect. Button A is free during play (it is still used on the title menu and name entry).
* The effect persists across waves and keeps ticking during the warp, so leftover time is waiting when shooting returns. A capsule still falling is cleared on warp, death, GAME OVER and the title screen. The effect itself ends on death (you have to pick up another after a respawn). The pickup blip plays on CH4 (priority 11, below the 1UP jingle) and cannot cut the shield hum on CH1. Charged shot is unchanged and still ignores the RapidFire cap. The capsule is a single 8x8 hardware sprite at low priority, so the life icons and RF bar stay readable if it falls through that corner.
**Mothership boss (13/11/2026)**
* Waves 10, 20, 30... replace the two enemy rows with a 64x24 mothership (placeholder art in `res/tiles/imgboss.bmp`, two frames, two hardware sprites). It slides in during the usual warp, under an "OLEADA N" + "JEFE" banner, and patrols horizontally at Y=40. Only the 16x16 glowing core takes damage; a normal shot that hits a wing is blocked with no damage, and the charged bolt flies through the hull and damages the core once per pass (3x a normal hit). On death the ship explodes, points are awarded, RapidFire is granted or refreshed, and the next regular wave starts (since V0.4.78 it drops an RF capsule to catch instead, see below).
* HP starts at 500 on wave 10 and doubles each return (1000, 2000, 4000) up to a cap of 8000 from wave 50 onward. The cap fits in a u16 and the 16-tile bar uses 32-bit math (`hp * 128 / max`), so there is no overflow. Core damage is 30 / 20 / 10 on EASY / NORMAL / HARD; movement and fire also scale (speed 1/2/3, 1/2/4 shots every 90/60/40 frames). Base points are 500 / 1000 / 1500 times the appearance number. A "JEFE" label and bar sit on HUD row 2 (blue, then red under 25%). The sprite is a placeholder for Alberto to replace later. Hit ticks play on CH4 (they cannot cut the shield hum); the death boom is on CH2.
**Start-wave easter egg (13/11/2026)**
* On the title screen (not on the TOP 5 view), entering UP, UP, DOWN, DOWN, LEFT, RIGHT, B, A unlocks a fourth menu line, `OLEADA INICIAL: NN` (1-99, wraps). The menu still moves while the code is entered; the sequence is tracked in parallel. A wrong button or a ~2 s gap (120 NTSC / 100 PAL frames) resets it; a stray UP after a mistake can start a new attempt. Completing the code on A does not also cycle difficulty or open PUNTAJES. A 1UP jingle plays and "TRUCO ACTIVADO" appears briefly under the logo. The unlock is RAM-only and lasts until power-off or reset; it is not saved in SRAM. Tip: enter it with the cursor on INICIAR so LEFT/RIGHT do not change the difficulty.
* START on INICIAR or on the wave line begins the match at that wave, with the usual per-wave scaling and, on 10/20/30..., the mothership already in place (no warp, like wave 1) and the HP that visit should have. Starting at wave 1, even after unlocking, is a normal run and can go into the TOP 5. Starting at wave 2 or later is a practice run: it does not qualify for the table (no initials prompt), the pause screen shows PRACTICA, and GAME OVER says the score is not saved. That keeps the official leaderboard clean without punishing someone who only unlocked the selector and then played from wave 1.


**Boss hitbox, feedback and top-half roam (13/11/2026)**
* The first mothership build only damaged a 16x16 core inset 4 px from the top, while the painted glow was wider, so shots at the obvious weak point often counted as a wing hit: the bullet vanished, HP did not drop, the JEFE bar did not move, and there was no flash or tick. That is why it felt like the boss took no damage. The weak zone is now the center third of the hull and the full 24 px body height (24x24 at offset 20,0). A core hit whites out the mothership for a few frames (PAL2 only, so the player ship is not bleached) and always plays the hit tick, including with the charged bolt. A wing hit spawns a spark and still deals no damage. The JEFE bar is force-redrawn on every HP change.
* Horizontal-only patrol at Y=40 is gone. After the enter animation the mothership follows a smooth Lissajous path across the top half of the screen (Y 28-88, so the hull never crosses mid-screen into the player area). Speed scales with difficulty (`bossSpeed` 1/2/3). Volleys are still fired from the underside and the HP bar stays on HUD row 2.

**Charged shot no longer skips the boss (13/11/2026)**
* On a boss wave the two rows are hidden and `enemiesLeft` is 0 for the whole fight. The charged-bolt path treated "bolt in flight and no ships left" as a wave clear, so releasing a charged shot (even a miss) returned `COLLISION_WIN`, hid the mothership without the defeat explosion or bonus, and jumped to the next wave. Normal shots did not trip it because they only checked the count after an actual kill. The formation-clear check is now ignored while the boss is active or the current wave is a boss wave; `game_state` also refuses to start the next wave if the mothership is still up. The fight ends only when boss HP reaches 0, through the usual explosion, points, RapidFire grant (since V0.4.78, the RF capsule it drops) and warp. Regular waves are unchanged.

## Work log - 16/11/2026 (with Bimo)
Everything below was done on Nov 16, 2026 (V0.3.61). Details are in `CHANGELOG.md`.

**macOS build (16/11/2026)**
* New `build.sh` at the repo root, the macOS/Linux counterpart of `run.bat`. `./build.sh build` writes `src/version.h` byte for byte like `run.bat` (`#define GAME_VERSION "V0.3.xx"` + CRLF, xx = `git rev-list --count HEAD`, at least 2 digits), deletes `out/src/*.o` because several modules include the version through `game.h`, and runs SGDK 2.11's `makefile.gen`. `./build.sh clean` runs makefile.gen's clean and `./build.sh run` opens `out/rom.bin`. With no argument it only runs the ROM, like `run.bat`; commands can be chained (`./build.sh clean build run`).
* Toolchain: Alberto's MacBook Pro (Apple Silicon) had marsdev installed in `/opt/toolchains/mars`, but that install is an Intel build (GCC 13.1, SGDK 2.00) linked against Homebrew libraries in `/usr/local`, so its compiler does not run there. marsdev's own arm64 rebuild of m68k-elf GCC 14.2.0 + binutils did work, so it was copied to `~/Desktop/retrodev/mars-sgdk211/m68k-elf` together with SGDK 2.11 (tag v2.11). `libmd.a` and `libmd_debug.a` were built there with 0 warnings; `bintos`, `xgmtool`, `sjasm` and `convsym` were compiled natively, and the SGDK jars were copied. `common.mk` is SGDK 2.11's with absolute paths to the `m68k-elf-*` tools and the GCC 14.2 LTO plugin / libgcc. Everything lives in user folders; no `sudo` was needed and the old `/opt` install was left untouched. `GENS_GDK` overrides the path.
* Emulator: BlastEm 1.0.0 from Homebrew (`brew install blastem`, native arm64). `run` falls back to `open -a "Genesis Plus"` if BlastEm is not installed.
* Result: GCC 14 builds the game with 0 warnings and no game code changes; `out/rom.bin` is 384 KB and shows V0.3.61.

## Work log - 18/11/2026 (with Bimo)
Everything below was done on Nov 18, 2026. Details are in `CHANGELOG.md`.

**Documentation (18/11/2026)**
* `README.MD` mixed English and Spanish. It is now entirely in Spanish, and this file, `README.en.md`, is the complete English version with the same structure. GitHub has no built-in language toggle for READMEs, so both files start with a switcher line (`Español | English`) that links to the other one.
* Content, commands, paths, identifiers, versions and dates are unchanged. A few characters that an earlier edit had turned into control characters in the code-structure list (`bullets.c`, `enemies.c`, `title.c`, `boot/rom_head.c`, `reviveGameEntity`, `rowsOpposite`) were restored.

**Boss: new sprite and second attack (18/11/2026)**
* Temporary art from Alberto: `res/tiles/imgboss.png`, 64x56 with 2 frames (the rocket flames flicker). It loads its own palette into PAL2 during the boss wave and the background palette is restored afterwards. A core hit tints the body red, because a white flash did not show on the cream body.
* Hitbox: only the central body (24x40 at offset 20,8; 24x48 down to the sprite bottom since V0.4.94) takes damage; the rockets block shots. The vertical roam was reduced (Y 28 to 56) because the sprite is more than twice as tall.
* Second attack: a fan of 3 diagonal bullets aimed toward the player. Above 50% HP it is picked at random (1 in 4 volleys); at 50% or less it always alternates with the normal volley. Enemy bullets now have horizontal speed (`bullets_shootEnemyXYV`). Tuning lives in BOSS_FAN_* in inc/config.h.
* To do: dedicated sprites for the boss shots.

## Work log - 19/11/2026 (with Bimo)
Everything below was done on Nov 19, 2026 (V0.3.67). Details are in `CHANGELOG.md`.

**Boss: the bone replaces the volley (19/11/2026)**
* The row of 8x8 bullets the boss spread under its belly is now a single 48x16 bone (`res/tiles/imgbone.png`, Alberto's art) that falls straight down, centred under the boss (x = boss.x + 8, the same width the volley covered). The 3-bullet fan and the way the two attacks alternate are unchanged.
* 40x8 hitbox centred in the art (offset 4,4): grazing the edge of the bone does not destroy the ship.
* It falls 1 px/frame slower than the wave's enemy bullets (minimum 1), because a solid bar has no gaps. At most 2 bones are on screen at once.
* The shield does NOT stop the bone (Alberto's call): it passes through and, if the 40x8 hitbox touches the ship, it costs a life. Normal bullets and the fan are still stopped by the shield. Player shots do not affect it.
* Palette: the bone uses PAL1 with its colours in the free slots 7-9 (the background only uses 0-6), so it shows its real colours and the boss red hit tint (PAL2 colours 1-3) does not touch it.
* It is cleared with the enemy bullets on wave change, boss death, GAME OVER and reset. Each bone uses 2 hardware sprites and 12 VRAM tiles.
* To do: the sprite still reads "BONE"; it will be swapped for the final art at the same size.

**Slower bone (19/11/2026, V0.3.68)**
* Alberto playtested it and asked to lower its speed. `BOSS_BONE_SLOWER` goes from 1 to 2: the bone falls at `bulletSpeed - 2` px/frame (minimum 1), i.e. 3-5 px/frame with bullets at 5-7 (was 4-6). Hitbox, 2-bone cap and shield behaviour are unchanged.

**Difficulty review (19/11/2026, V0.3.69)**
* Alberto found it hard to reach wave 10 and had not beaten La Cookie: on NORMAL everything stepped up every 3 waves and was maxed by wave 9 (speed 3, 4 shots every 40 frames, bullet 7, step 16).
* Gentler ramp on all three difficulties: speed, volley, bullet cap and bullet speed step up every 4 waves (HARD: volley every 3 instead of 2); the interval drops 5 / 6 / 3 frames per wave on EASY / NORMAL / HARD (was 10); descent steps up every 5 waves on NORMAL and every 6 on HARD. On NORMAL wave 9 now plays like the old wave 6-7 (3 / 4 / 72 / 7 / 12).
* La Cookie starts at 350 HP (was 500) and still doubles: 350, 700, 1400, 2800, 5600 and 8000 from wave 60.
* 10-wave cycles: the formation uses an effective wave `pos + 3 * cycle` (capped at 40), so the difficulty drops after each boss: wave 11 plays like wave 4, wave 21 like wave 7, wave 31 like wave 10. The boss, its HP, the OLEADA text and the TOP 5 use the real wave. The NORMAL table for waves 1-12 is in `CHANGELOG.md` and in a comment in `src/difficulty.c`.
* To do: wave 11 variants (rows moving together or a third row).

**Staggered third row on waves 11-19 (19/11/2026, V0.3.70)**
* Sprite budget check: the game reserves 48 of 80 hardware sprites and 197 of 420 VRAM tiles; each row sits on its own scanlines (24 px spacing), so another row does not worsen the 20-sprites-per-line limit. With the third row: 55 of 80 and 225 tiles.
* For wave 11 Alberto chose a staggered row of 4 ships aligned with columns 0, 2, 4 and 6, so the per-column firing logic is unchanged. It runs from wave 11 to 19; waves 1-9, boss waves and 21+ keep 2 rows (the full third row for wave 21 comes later).
* `ENEMY_ROWS` is now 3 and `enemies_rowMaskForWave(wave, row)` sets which columns each row has per wave. Ships outside the layout stay hidden with health 0 and do not count on the HUD or toward clearing the wave.
* The formation slides in during the warp from 104 px above (`ENEMY_WARP_ENTER`) so the third row is not already visible; the boss still uses 80.
* Impact: 18 ships instead of 14; the bottom row starts 24 px closer, so the invasion arrives a couple of steps sooner (speed is 1 on wave 11). The bullet cap is unchanged.

**Second boss: the turtle wizard on wave 20 (23/11/2026, V0.3.71)**
* Alberto's sprite: a top-down turtle wizard (green shell, blue robe with stars, wand). It came as a 64x64 RGBA PNG with 8 colours and was converted to a 16-colour indexed `res/tiles/imgboss2.png` (colour 0 transparent) with the art untouched. It is the wave 20 boss, the counterpart of La Cookie: same HP and difficulty logic as the second appearance (700 HP, same damage, speed, interval and points).
* `boss.c` now describes each boss with a `BossKind` struct (sprite, size, damage zone, roam limit, attack muzzles, flash frame and bob). La Cookie keeps its previous values; the turtle uses the `BOSS2_*` constants in `inc/config.h`. The same sprite gets its definition swapped when the wave starts (`SPR_setDefinition`), so no extra VRAM is held outside the fight.
* Damage zone (V0.4.92): a column as wide as the head (x 27-36, `BOSS2_HEAD_OX`/`BOSS2_HEAD_W`, measured on the PNG; eyes at 29 and 34) from the top of the core down to the bottom of the sprite, so a normal shot that enters under the head still counts. Wand, limbs and the rest of the shell only spark. The red hit flash tints palette colours 1-3 (shell and limb greens).
* Main attack: a 16x16 star (`res/tiles/imgstar.png`, the turtle's two yellows) from the wand tip (x + 50, y + 20). Same rules as the bone: falls at `bulletSpeed - 2` px/frame (minimum 1), at most 2 on screen, the shield does not stop it. 10x10 hitbox, centred. It uses PAL1 colours 10-11, right after the bone's 7-9. The 3-bullet fan comes from the head (x + 28, y + 48).
* Animation: one frame for now, with a ±2 px floating bob (64-frame cycle) on top of the Lissajous roam, which goes down to y = 48 so the 64 px sprite stays in the top half. If a second frame is added to the PNG (128x64, two 8x8-tile frames), it animates on its own every 16 frames.
* To test it: title code (UP, UP, DOWN, DOWN, LEFT, RIGHT, B, A) and OLEADA INICIAL 20.

**The turtle patrols and dives (23/11/2026, V0.3.72)**
* Alberto changed the movement: no Lissajous roam and no bob. It patrols left-right at `bossSpeed` px/frame (1/2/3) at y = 32 (`BOSS2_HOME_Y`) and bounces at the edges.
* Dive: a random timer (EASY 240-420 frames, NORMAL 180-360, HARD 150-270) triggers a 36-frame warning (it stops, shakes 1 px and the shell blinks yellow). Then it drops straight down at 2 + `bossSpeed` px/frame (3/4/5), leaves through the bottom, re-enters just above the screen and descends at 2 px/frame back to y = 32. The sprite is fully off screen at both ends, so the jump is not visible.
* Contact: a 28x42 box (offset 18,8; shell and head) against the ship during the dive and the return. It costs a life via `player_hit`, like a bullet; the shield does not stop it (`BOSS2_DIVE_SHIELD_BLOCKS` 0) and respawn invulnerability does protect.
* It does not fire while warning, diving or returning. The core still takes damage during the dive. La Cookie is unchanged.

**Turtle on wave 10, faster dive and random re-entry (23/11/2026, V0.3.73)**
* Alberto playtested it: it works well but feels easier than La Cookie, so the order is swapped. Odd appearances (waves 10, 30, 50...) are the turtle and even ones (20, 40, 60...) La Cookie (`BOSS2_ON_ODD` in `inc/config.h`). HP follows the appearance number: turtle 350 on wave 10, Cookie 700 on wave 20, turtle 1400 on wave 30.
* The dive was easy to dodge: the warning drops from 36 to 20 frames (~0.33 s) and the dive goes from 3/4/5 to 5/6/7 px/frame (EASY/NORMAL/HARD). On NORMAL there are ~38 frames from the warning to the body reaching the ship; the ship needs ~11 to clear the 28 px box, so it is dodgeable if you react to the blink.
* After leaving the bottom it re-enters from the top at a random column (x 0-256) instead of the one it left from, descends to y = 32 and resumes patrolling.

**Faster turtle (23/11/2026, V0.3.74)**
* Alberto still finds it much easier than La Cookie. Patrol at `bossSpeed + 1` = 2/3/4 px/frame (`BOSS2_PATROL_EXTRA`), dive at 6/7/8 px/frame (`BOSS2_DIVE_SPEED_BASE` 5) and ~20% shorter intervals: EASY 192-336 frames, NORMAL 144-288, HARD 120-216.
* On NORMAL there are ~36 frames from the start of the warning to the body reaching the ship (was ~38); the ship needs ~11 to clear the 28 px box.

**Slower turtle fan (23/11/2026, V0.3.75)**
* Alberto found the 3-bullet fan was by far the attack that killed him most. The turtle's fan now falls at 65% of `bulletSpeed + 1` (`BOSS2_FAN_SPEED_PCT`, minimum 1): on its waves the bullet speed is already at its cap of 7, so the fan goes from 8 to 5 px/frame on EASY, NORMAL and HARD.
* Sideways speed is unchanged, so the fan opens a little wider with wider gaps between bullets. La Cookie is unchanged.

**Boost with A + left/right (23/11/2026, V0.3.76)**
* Alberto's idea for button A, which had no use during play. A + LEFT or A + RIGHT (either order) starts a boost: 8 frames at 6 px/frame = 48 px, about 3 ship widths, clamped to the screen edge. The d-pad is ignored while it lasts.
* Recharge: the difficulty's `shieldRechargeSec` (10 / 20 / 30 s), on its own timer; using the shield does not spend it and vice versa. A hit mid-dash still starts the recharge.
* No invulnerability (design call): it moves you out of the way of a bullet, the fan or the turtle's dive, not through them.
* Afterimage: a second ship sprite 16 px behind, shown every other frame during the dash (58 of 80 hardware sprites). Replaced in V0.4.77 (see below).
* HUD: "IMP" + an 8-tile bar on row 27, columns 18-28, between the lives/"+1 NAVE" and the RF bar; same colours as the shield bar (green ready, blue in use, red recharging, blink when ready). The "+1 NAVE" text now only clears columns 10-17.
* Not available during the between-wave warp. Title, menu, wave code and initials entry are unchanged.

**More visible boost trail and version 0.4 (23/11/2026, V0.4.77)**
* Alberto found the trail hard to see. It is now 2 ghost ships drawn every frame where the ship was 2 and 4 frames ago (12 and 24 px behind at boost speed). After the dash they stay 6 frames (`BOOST_TRAIL_LINGER`) and slide back into the ship; a hit clears them at once.
* Ghost palette on PAL0 colours 1-4 (the font only uses 0 and 15): shield-like blues instead of the ship's blue/orange/white/black. 59 of 80 hardware sprites.
* The version prefix moves to 0.4 (`run.bat` and `build.sh` write `V0.4.xx`); the last number is still the total commit count, so this is V0.4.77 (tag `v0.4.77`). The turtle is unchanged.

**Bosses drop the RF capsule (23/11/2026, V0.4.78)**
* Alberto noticed RapidFire switched on by itself after beating the turtle. It was by design since the first mothership (La Cookie too), but it felt like catching a capsule he never touched. Every boss now drops an "R" capsule at its centre that has to be caught.
* No 10% roll and no one-on-screen limit: it always spawns (replacing another if any). Clamped to the screen and to Y 28-112, so a turtle killed mid-dive still drops it in the top half.
* It survives the warp into the next wave and can be caught during the warp; losing a life first clears it, like any capsule.

**Shield and boost capsules (23/11/2026, V0.4.79)**
* Alberto's idea: besides "R", capsules can drop that instantly refill the shield and boost bars. The chance of a capsule is unchanged (10%, pity after 10 dry kills, one on screen); only the type is rolled, 1/3 each (`CAPSULE_WEIGHT_RAPID/SHIELD/BOOST` in `inc/config.h`; 0 disables a type).
* Orange/white "R": RapidFire as before. Blue/white "E" (like the shield bubble): the shield recharge finishes at once, with the usual ready sound and blink. Green/white "I" (the IMP bar's ready green): the boost recharge finishes at once and the bar blinks.
* Caught with the shield up or mid-dash, the refill is queued: when that use ends the bar is ready with no recharge. If the bar was already ready, nothing extra happens.
* Same 8x8 sprite (1 hardware sprite, 1 VRAM tile): `imgcapsule.bmp` now has 3 animation rows (R, E, I) of 2 frames; "I" uses PAL3 for its green. Bosses still always drop "R".

**Bonus points for an E/I capsule on a full bar (23/11/2026, V0.4.80)**
* Alberto's idea: instead of wasting an "E" or "I" when its bar is already full (shield or boost ready, not in use), catching it gives bonus points: 5 ships' worth at the current difficulty (`CAPSULE_FULL_BONUS` 5 in `inc/config.h`): 50 on EASY, 100 on NORMAL, 150 on HARD.
* Feedback: the charged-shot ready ding plays instead of the pickup sound, and "+N" shows on the bottom row in the "+1 NAVE" slot for ~1 s. The points count toward the extra ship every 1000; if they complete one, "+1 NAVE" is shown instead.
* With the shield up or mid-dash the queued refill is kept (no points), as in V0.4.79.

**RapidFire and shield frozen during the warp (23/11/2026, V0.4.81)**
* Alberto noticed an "R" caught right as the wave ended was used up during the ~2.5 s warp animation, where you cannot shoot. RapidFire time no longer runs during the warp (including the one into a boss wave) and the RF bar resumes when the wave starts.
* An active shield is frozen in the warp too (there is no enemy fire). Shield and boost recharges keep running as before.

**Staggered difficulty ramp (23/11/2026, V0.4.82)**
* Alberto felt a big jump from wave 4 to 5: on NORMAL the formation speed (1 -> 2, which also doubles the descent rate), the volley and bullet cap (2 -> 3) and the bullet speed (5 -> 6) all rose together, and the step at wave 6.
* Each stat now has its own first-raise wave and then rises every 4, so no wave raises more than one thing. NORMAL (speed / volley / interval / bullet / step): 4 = 1/2/102/5/8, 5 = 2/2/96/5/8, 6 = 2/3/90/5/8, 7 = 2/3/84/6/8, 8 = 2/3/78/6/12, 9 = 3/3/72/6/12.
* EASY: speed at 5 and 9, volley 2 at 6, bullet at 7 and 11. HARD: volley at 4 and 8, speed at 5, bullet at 6, step at 7. Caps are unchanged, just reached later in the cycles.

**Gradual formation speed (23/11/2026, V0.4.83)**
* Wave 5 still felt like a jump because speed went from 1 to 2 px/frame. Speed is now in quarter pixels and rises +0.25 per wave: NORMAL and EASY 1.0 up to 4, 1.25 at 5, 1.5 at 6, 1.75 at 7, 2.0 at 8 and 3.0 at 12; HARD 2.0 at 1 and 3.0 at 5.
* `enemies.c` uses a shared sub-pixel accumulator: each frame moves the whole pixels, the same for every ship, so the formation stays aligned and bounces are unchanged. The V0.4.82 staggered ramp (volley, bullet, step) is kept.

**Full third row from wave 21 (23/11/2026, V0.4.84)**
* From wave 21, on every non-boss wave (21-29, 31-39...), the third row has all 7 ships: 21 in total. Waves 1-9 keep 2 rows and 11-19 the staggered row of 4 (`FULL_ROW3_FIRST_WAVE` in `inc/config.h`).
* No hardware cost: all 21 ships have been allocated since V0.3.70 and each row has its own scanlines. Firing, the HUD count, wave clear and capsules use the same per-row masks.
* Wave 21 plays like cycle level 7 (speed 1.75) but with 21 ships; the bottom row sits at the same height as the staggered one, so the invasion arrives as early as on 11-19.

**Second bullet-speed raise later (23/11/2026, V0.4.85)**
* Alberto felt a jump from wave 24 to 25: 25 raised bullets from 6 to 7 right after the 4-shot volley (24) and before the 16 px step (26), with the third row firing closer.
* On EASY and NORMAL bullet speed now rises at levels 7 and 13 (was 7 and 11). NORMAL: 24 volley 4, 25 formation speed only, 26 step 16, 27 bullet 7. Waves 1-10 and HARD are unchanged; waves 18-19 keep bullet 6.

**More robust boss transition and NULL sprites (25/11/2026, V0.4.86)**
* Audit of v0.4.85, priority 1: if VRAM allocation failed when switching from La Cookie to the turtle, SGDK 2.11 had already freed the old block and the Cookie fallback did not re-allocate tiles, but the boss was activated anyway.
* The boss sprite is reserved at boot with the turtle's 64x64 size and that block is kept when switching to La Cookie. If there is still no sprite, the boss is not activated and the wave is skipped.
* Every `SPR_addSprite` is checked; an entity without a sprite is never left alive, colliding or dealing damage. `BOSS_FORCE_ALLOC_FAIL` (left at 0) can force the failure path for testing.

**Input moved out of VBlank (25/11/2026, V0.4.87)**
* SGDK's JOY handler ran in VBlank with interrupts disabled, and START could reset the match and swap the boss sprite there. That handler is no longer installed.
* Each frame the main loop reads the pad and computes edges (the same test SGDK used). The menu, START, pause, TOP 5 initials and ship controls are applied there, still sampled once per VBlank so presses are neither lost nor fired twice.

**Dirty HUD, one flush per frame (25/11/2026, V0.4.88)**
* Every kill redrew the whole HUD (rows 0-1 and the bars). A charged shot that hit several ships repeated that work in the same frame, and the boss bar ignored its per-tile cache.
* Events now only mark dirty fields and `hud_flush` paints once per frame, only what changed, overwriting fixed-width fields. The look (score, LEFT, 1UP, wave, bars) is unchanged; a full redraw is kept for start, reset and returning from the title.

**One explosion PCM per frame (25/11/2026, V0.4.89)**
* Audit of v0.4.85, priority 4: several explosions in the same frame (a charged shot, or the three bursts on boss death) sent multiple PCM events to CH3.
* The visual bursts are unchanged. The pop is requested with a flag and played once per frame in `explosions_update`. `SFX_BOSS_DIE` stays on CH2 at priority 15; the other SFX channels are untouched.

**Boss VRAM and defrag (25/11/2026, V0.4.90)**
* Regression from V0.4.86: `SPR_defragVRAM` during the definition swap, with the boss block already pinned (AUTO off), dropped that reservation. Other sprites reused the tiles and the turtle looked corrupted on wave 10.
* `game_defragVRAM` re-reserves the 64-tile budget and pins the block again. A failed swap still skips the wave, and the NULL sprite checks stay in place.

**Dash invulnerability (27/11/2026, V0.4.91)**
* The dash (A + left/right) now protects while it lasts, like the post-respawn blink: bullets, bones, stars and the turtle's body deal no damage. Speed, duration and recharge are unchanged.
* Invasion (overlapping a living formation ship, or one reaching the bottom) is still GAME OVER: the shield, the blink and the dash do not protect against it.

**Turtle head-width damage column (27/11/2026, V0.4.92)**
* A normal shot could not damage the turtle: it first hit the head and legs (y 44-63), outside the 24x36 shell core, and that counted as armour. The charged bolt still reached the core because it pierces.
* Damage is now a column as wide as the head (x 27-36, 10 px). The rest of the shell stays armour. La Cookie has a similar issue at the feet (y 48-55) and was left unchanged.

**La Cookie legs (30/11/2026, V0.4.93)**
* The core ended at y 47, so a normal shot first hit the feet (y 48-53), which counted as armour. `BOSS_CORE_H` is now 46: damage in x 20-43, y 8-53, body and legs. The rockets still only spark.


**La Cookie core and rapid-fire cheat (30/11/2026, V0.4.94)**
* Real reason the legs took no damage: the normal shot rises 3 px per frame and is resolved on the first frame it touches the boss box, always at its bottom edge (y 53-55). The core ended at y 53, so 2 in 3 shots were armour. `BOSS_CORE_H` is now 48 (y 8-55) and a `_Static_assert` checks it reaches the sprite bottom.
* Cheat: after UP UP DOWN DOWN LEFT RIGHT B A on the title, the `DISPARO RAPIDO: SI/NO` option (LEFT, RIGHT or A to toggle, START to play) keeps RapidFire on for the whole run, even after losing a life. It counts as practice: no TOP 5 entry.

**Audit point 5: VRAM and DMA (30/11/2026, V0.4.95)**
* Measured before any code change: 247 of 420 sprite-engine tiles are reserved at boot (and in every scene), 173 free. The boss block is 50 tiles (turtle `maxNumTile` 50, Cookie 44), not 64. NTSC DMA worst case is about 6590 of 7200 bytes (~91%), mostly because the 21 enemies auto-animate and upload 2688 bytes every 6 frames. Sharing patterns would save about 103 tiles and ~2560 bytes of DMA, but the code was left alone: there is headroom, and this kind of VRAM change already caused the V0.4.90 regression.

**Pause and wave banner (30/11/2026, V0.4.96)**
* Pausing just as a wave ended drew "PAUSED" on top of "OLEADA N", leaving leftovers such as "OPAUSED3"; a boss intro also left "JEFE". The overlay (rows 10-22) is now cleared before the pause menu is drawn, and on resume the banner returns if the warp is still running. The starfield still scrolls while paused (vertical scroll only, no extra memory), as Alberto asked, to help avoid CRT burn-in.

**Audit point 6: cleanup (30/11/2026, V0.4.97)**
* `title_clear` wiped plane A twice (`VDP_clearTileMapRect`, then 28 rows of `VDP_clearText`). A single plane-A clear is enough (the logo and the menu both live there).
* The README claimed the ROM was 256 KB; current `out/rom.bin` is 384 KB (393,216 bytes).
* `res/music/Intro.wav` (8,857,980 bytes, about 8.5 MB) is the 30 s master. The build uses `intro_short.wav` (220,578 bytes; 70,144 in the ROM). It was left in the repo and git history was not rewritten: it may still be needed for a real intro (still in the TODO list). Options: keep it, move it to Git LFS, or drop it from the repo and keep it on Drive or as a release asset.

**0.5 stage (30/11/2026, V0.5.98)**
* After closing the 0.4 audit (points 5 and 6), the version prefix moves to 0.5. The last number is still the total commit count, so this is V0.5.98 (the last of the previous stage was V0.4.97). `run.bat` and `build.sh` write `V0.5.xx`; if `version.h` is missing, the fallback is `V0.5.DEV`.
* `Intro.wav` stays in the repo as the master. A TODO notes that at 1.0.xx we should review again whether to remove it.

**Turtle fan with shrimps (08/12/2026, V0.5.99)**
* Alberto drew a 16x16 shrimp (`res/tiles/imgshrimp.png`, `bossshrimp` in `res/resources.res`) and it is now the turtle's second attack: the 3 diagonal bullets of the fan are shrimps instead of the 8x8 bullet. The main-shot star and La Cookie's fan do not change.
* 16-colour indexed PNG: 0 transparent and the 4 colours at indices 12-15 (eye, dark orange, sand, orange), so they land in PAL1 after the background slots (0-6), the bone (7-9) and the star (10-11) without touching them. `bullets.c` reloads them on every shot (`loadShrimpPal`).
* Own pool of 4 shrimps (`MAX_BOSS_SHRIMP`, the same cap of 4 enemy bullets they replace), 4 VRAM tiles each: 247 -> 263 of 420 sprite tiles. Every `SPR_addSprite` is checked for NULL. They are cleared together with the bone and the star.
* 10x10 hitbox centred on the 16x16 art (`BOSS_SHRIMP_HIT_*`). The shield still stops them, like the 8x8 bullets before. They are centred on the old fan muzzle (4 px each way).
* The art faces up, so it is flipped vertically (it falls head first) and horizontally when moving right. Speed (65 %), spread, frequency and the 50 % HP alternation are unchanged.
* To test it: title code (UP, UP, DOWN, DOWN, LEFT, RIGHT, B, A) and START WAVE 10 or 30.

**4-step shrimp spin (08/12/2026, V0.5.100)**
* Alberto tested V0.5.99, liked the shrimps and asked for them to spin. The Mega Drive cannot rotate sprites, so the spin uses frames: 0°, 90°, 180° and 270°, one step every 4 frames (`BOSS_SHRIMP_SPIN_FRAMES`). Only one new frame is needed, the 90° one (exact rotation); 180° and 270° are the same frames flipped H+V.
* `res/tiles/imgshrimp_spin.png` (32x16): original on the left, rotated 90° clockwise on the right, same indices 12-15. `shrimptiles` in `res/resources.res`, single 4x2-tile cell, `opt NONE`: tiles 0-3 = 0°, tiles 4-7 = 90°.
* A hidden off-screen sprite owns the 8-tile block (AUTO VRAM, so defrag re-homes it). The 4 shrimps reserve no VRAM and upload no tiles: every frame they point at tile 0 or 4 of the block and set the flips. Result: 263 -> 255 of 420 sprite tiles, no DMA on frame changes, and 1 extra hardware sprite (hidden).
* The fixed orientation from V0.5.99 is removed. 10x10 hitbox, speed and logic unchanged; the star and La Cookie's fan do not change either.
