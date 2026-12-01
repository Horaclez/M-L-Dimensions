#include "gba_hw.h"
#include "game_types.h"

static uint16_t s_curr_keys = 0;
static uint16_t s_prev_keys = 0;

void hw_wait_vblank(void) {
    while (REG_VCOUNT >= 160) { }
    while (REG_VCOUNT < 160) { }
}

void hw_poll_keys(void) {
    s_prev_keys = s_curr_keys;
    s_curr_keys = (uint16_t)(~REG_KEYINPUT & KEY_MASK);
}

bool hw_key_down(uint16_t key) {
    return (s_curr_keys & key) != 0;
}

bool hw_key_hit(uint16_t key) {
    return ((s_curr_keys & key) != 0) && ((s_prev_keys & key) == 0);
}

static void render_title_screen(int frame) {
    static const Direction kSpinDirs[8] = {
        DIR_DOWN, DIR_DOWN_RIGHT, DIR_RIGHT, DIR_UP_RIGHT,
        DIR_UP, DIR_UP_LEFT, DIR_LEFT, DIR_DOWN_LEFT
    };

    volatile uint16_t* sbb28 = SCREEN_BLOCK_PTR(28);
    for (int y = 0; y < 20; y++) {
        for (int x = 0; x < 30; x++) {
            uint8_t meta = (y >= 13) ? 1 : (((x + y) % 9 == 0) ? 11 : 0);
            sbb28[y * 32 + x] = (uint16_t)(meta * 4 + ((y & 1) * 2 + (x & 1)));
        }
    }
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG2HOFS = (uint16_t)(frame / 3);
    REG_BG2VOFS = 0;

    gfx_clear_ui_layer();
    gfx_draw_box(1, 1, 28, 5);
    gfx_draw_text_opaque(4, 2, "MARIO & LUIGI RPG (GBA)");
    gfx_draw_text_opaque(3, 3, "FRAGMENTOS DIMENSIONALES");

    gfx_draw_box(2, 13, 26, 6);
    gfx_draw_text_opaque(4, 14, "5 HEROES - 8 DIRECCIONES");
    gfx_draw_text_opaque(4, 15, "5 DIMENSIONES METROIDVANIA");
    if ((frame / 24) % 2 == 0) {
        gfx_draw_text_opaque(4, 17, "PULSA [START] PARA JUGAR");
    }

    gfx_hide_all_sprites();
    Direction spin = kSpinDirs[(frame / 24) & 7];
    bool hflip = (spin == DIR_LEFT || spin == DIR_DOWN_LEFT || spin == DIR_UP_LEFT);
    int step = (frame / 10) & 1;

    for (int h = 0; h < NUM_HEROES; h++) {
        int sx = 34 + h * 38;
        int sy = 76;
        gfx_set_sprite_16(h * 2, sx, sy + 20, OBJ_TILE_SHADOW, 0, false, 2);
        gfx_set_sprite_tall(h * 2 + 1, sx, sy, gfx_get_hero_pose_tile((HeroId)h, spin, step, false), h, hflip, 1);
    }
}

static void render_intro_cutscene(int timer) {
    gfx_clear_ui_layer();
    gfx_hide_all_sprites();
    gfx_draw_box(1, 2, 28, 16);
    gfx_draw_text_opaque(3, 4, "PROLOGO: EL COLAPSO ESTELAR");
    gfx_draw_text_opaque(3, 7, "VORTEXIA FRACTURO LA ESTRELLA");
    gfx_draw_text_opaque(3, 8, "NUCLEO EN 5 FRAGMENTOS QUE");
    gfx_draw_text_opaque(3, 9, "CAYERON EN 5 ERAS DISTINTAS.");
    gfx_draw_text_opaque(3, 11, "REUNE A YOSHI, PEACH Y BOWSER");
    gfx_draw_text_opaque(3, 12, "Y RESTAURA EL MULTIVERSO!");
    gfx_draw_text_opaque(4, 15, "PULSA [A] PARA CONTINUAR");

    gfx_set_sprite_32(0, 104, 116, OBJ_TILE_BOSS_BASE + ((timer / 10) & 1) * 16, 4, false, 1);
}

static void render_dialogue_overlay(const WorldState* ws) {
    gfx_draw_box(1, 11, 28, 8);
    if (ws->dlg_speaker) {
        gfx_draw_text_opaque(3, 12, ws->dlg_speaker);
    }
    for (int i = 0; i < 4; i++) {
        if (ws->dlg_lines[i]) {
            gfx_draw_text_opaque(2, 14 + i, ws->dlg_lines[i]);
        }
    }
    gfx_draw_text_opaque(24, 17, "[A]>");
}

static void render_levelup_screen(const WorldState* ws, const HeroStats roster[NUM_HEROES]) {
    const HeroStats* h = &roster[ws->levelup_hero_idx];
    gfx_clear_ui_layer();
    gfx_hide_all_sprites();
    gfx_draw_box(2, 2, 26, 16);
    gfx_draw_text_opaque(6, 3, "SUBIDA DE NIVEL!");
    gfx_draw_text_opaque(4, 5, h->name);
    gfx_draw_text_opaque(12, 5, "NIVEL:");
    gfx_draw_int(19, 5, h->level);

    gfx_draw_text_opaque(4, 7, "HP MAX:"); gfx_draw_int(13, 7, h->max_hp);
    gfx_draw_text_opaque(4, 8, "POW:");    gfx_draw_int(13, 8, h->pow);
    gfx_draw_text_opaque(4, 9, "DEF:");    gfx_draw_int(13, 9, h->def);
    gfx_draw_text_opaque(4, 10,"SPD:");    gfx_draw_int(13, 10, h->spd);

    static const char* kStatNames[4] = { "POW +3", "DEF +3", "HP MAX +8", "SPD +3" };
    gfx_draw_text_opaque(4, 12, "RULETA BONUS:");
    gfx_draw_text_opaque(18, 12, kStatNames[ws->levelup_roulette & 3]);

    if (!ws->levelup_stopped) {
        gfx_draw_text_opaque(4, 15, "PULSA [A] PARA DETENER!");
    } else {
        gfx_draw_text_opaque(4, 15, "BONO APLICADO! [A] SEGUIR");
    }

    gfx_set_sprite_tall(0, 184, 56, gfx_get_hero_pose_tile(h->id, DIR_DOWN_RIGHT, 0, true), h->id, false, 1);
}

static void render_pause_menu(const WorldState* ws, const HeroStats roster[NUM_HEROES]) {
    gfx_clear_ui_layer();
    gfx_hide_all_sprites();
    gfx_draw_box(0, 0, 30, 20);

    gfx_draw_text_opaque(2, 1, ws->pause_tab == 0 ? "[EQUIPO]" : " EQUIPO ");
    gfx_draw_text_opaque(10,1, ws->pause_tab == 1 ? "[OBJETOS]" : " OBJETOS ");
    gfx_draw_text_opaque(19,1, ws->pause_tab == 2 ? "[INSIGNIA]" : " INSIGNIA ");

    if (ws->pause_tab == 0) {
        for (int i = 0; i < NUM_HEROES; i++) {
            int y = 4 + i * 2;
            if (roster[i].unlocked) {
                gfx_draw_text_opaque(2, y, roster[i].name);
                gfx_draw_text_opaque(9, y, "NV");
                gfx_draw_int(11, y, roster[i].level);
                gfx_draw_text_opaque(14, y, "HP");
                gfx_draw_int(16, y, roster[i].hp);
                gfx_draw_text_opaque(20, y, "PW");
                gfx_draw_int(22, y, hero_calc_pow(&roster[i]));
                gfx_draw_text_opaque(25, y, "DF");
                gfx_draw_int(27, y, hero_calc_def(&roster[i]));
            } else {
                gfx_draw_text_opaque(2, y, "??? (EXPLORA DIMENSIONES)");
            }
        }
        gfx_draw_text_opaque(2, 15, "MONEDAS:"); gfx_draw_int(11, 15, ws->coins);
        gfx_draw_text_opaque(16,15, "FRAGMENTOS:"); gfx_draw_int(27, 15, ws->total_shards);
    } else if (ws->pause_tab == 1) {
        gfx_draw_text_opaque(3, 4,  ws->pause_cursor == 0 ? ">CHAMPINON (+25 HP):" : " CHAMPINON (+25 HP):");
        gfx_draw_int(25, 4, ws->inv_mushroom);
        gfx_draw_text_opaque(3, 6,  ws->pause_cursor == 1 ? ">SUPER CHAMP (+55HP):" : " SUPER CHAMP (+55HP):");
        gfx_draw_int(25, 6, ws->inv_super_mushroom);
        gfx_draw_text_opaque(3, 8,  ws->pause_cursor == 2 ? ">JARABE (+12 BP):" : " JARABE (+12 BP):");
        gfx_draw_int(25, 8, ws->inv_syrup);
        gfx_draw_text_opaque(3, 10, ws->pause_cursor == 3 ? ">COMPRAR CHAMP ($15)" : " COMPRAR CHAMP ($15)");
        gfx_draw_text_opaque(3, 13, "MONEDAS DISPONIBLES: $");
        gfx_draw_int(25, 13, ws->coins);
        gfx_draw_text_opaque(3, 15, "[A]: USAR / COMPRAR");
    } else {
        gfx_draw_text_opaque(2, 4, "INSIGNIA LIDER:");
        gfx_draw_text_opaque(17,4, badge_get_name(roster[ws->leader].badge));
        gfx_draw_text_opaque(2, 6, badge_get_desc(roster[ws->leader].badge));
        gfx_draw_text_opaque(2, 9, "RELIQUIAS DESBLOQUEADAS:");
        for (int b = 1; b < BADGE_COUNT; b++) {
            int y = 10 + b;
            gfx_draw_text_opaque(3, y, ws->badges_owned[b] ? badge_get_name((BadgeId)b) : "--- EN COFRE OCULTO ---");
        }
    }

    gfx_draw_text_opaque(2, 18, "L/R:PESTANA  B/START:VOLVER");
}

static void render_victory_screen(int frame) {
    gfx_clear_ui_layer();
    gfx_hide_all_sprites();
    gfx_draw_box(2, 2, 26, 16);
    gfx_draw_text_opaque(4, 4, "ESTRELLA NUCLEO RESTAURADA!");
    gfx_draw_text_opaque(4, 6, "LOS 5 FRAGMENTOS REUNIDOS");
    gfx_draw_text_opaque(4, 8, "VORTEXIA HA SIDO DERROTADO");
    gfx_draw_text_opaque(4, 10,"Y EL MULTIVERSO ESTA A SALVO!");
    if ((frame / 24) % 2 == 0) {
        gfx_draw_text_opaque(4, 14, "PULSA [START] NUEVA PARTIDA");
    }
    for (int h = 0; h < NUM_HEROES; h++) {
        gfx_set_sprite_tall(h, 40 + h * 34, 92, gfx_get_hero_pose_tile((HeroId)h, DIR_DOWN, 0, true), h, false, 1);
    }
}

int main(void) {
    HeroStats roster[NUM_HEROES];
    EnemyEntity enemies[10];
    WorldState ws;
    BattleState bs;

    gfx_init_system();
    sfx_init();
    tandem_init_roster(roster);
    overworld_init(&ws, roster, enemies);
    sfx_set_bgm(BGM_TITLE);

    int frame = 0;

    while (1) {
        hw_wait_vblank();
        hw_poll_keys();
        sfx_update_frame();
        frame++;

        switch (ws.state) {
            case STATE_TITLE:
                render_title_screen(frame);
                if (hw_key_hit(KEY_START) || hw_key_hit(KEY_A)) {
                    ws.state = STATE_INTRO_CUTSCENE;
                    sfx_play_shard();
                }
                break;

            case STATE_INTRO_CUTSCENE:
                render_intro_cutscene(frame);
                if (hw_key_hit(KEY_A) || hw_key_hit(KEY_START)) {
                    overworld_enter_room(&ws, ROOM_HUB, 240, 128);
                    overworld_open_dialogue(&ws, "MAESTRO CHAMPINON",
                        "BIENVENIDOS MARIO Y LUIGI!",
                        "CRUZAD LOS PORTALES DEL NEXO",
                        "PARA RECUPERAR LOS FRAGMENTOS",
                        "Y RESCATAR A VUESTROS ALIADOS!");
                }
                break;

            case STATE_OVERWORLD:
                overworld_update(&ws, roster, enemies, &bs);
                break;

            case STATE_DIALOGUE:
                overworld_render(&ws, roster, enemies);
                render_dialogue_overlay(&ws);
                if (hw_key_hit(KEY_A) || hw_key_hit(KEY_B)) {
                    ws.state = STATE_OVERWORLD;
                    sfx_play_menu();
                }
                break;

            case STATE_WARP_TRANSITION:
                gfx_clear_ui_layer();
                gfx_hide_all_sprites();
                gfx_draw_box(2, 6, 26, 6);
                gfx_draw_text_opaque(5, 8, "VIAJE DIMENSIONAL...");
                gfx_draw_text_opaque(5, 10, room_get_name(ws.target_room));
                if (--ws.warp_timer <= 0) {
                    overworld_enter_room(&ws, ws.target_room, ws.dest_x, ws.dest_y);
                    ws.toast_msg = room_get_subtitle(ws.current_room);
                    ws.toast_timer = 130;
                    ws.state = STATE_OVERWORLD;
                }
                break;

            case STATE_BATTLE:
                battle_update_and_render(&ws, roster, enemies, &bs);
                break;

            case STATE_LEVELUP:
                if (!ws.levelup_stopped) {
                    if ((frame % 5) == 0) ws.levelup_roulette = (ws.levelup_roulette + 1) & 3;
                    if (hw_key_hit(KEY_A)) {
                        ws.levelup_stopped = true;
                        HeroStats* lh = &roster[ws.levelup_hero_idx];
                        int pick = ws.levelup_roulette & 3;
                        if (pick == 0) lh->pow += 3;
                        else if (pick == 1) lh->def += 3;
                        else if (pick == 2) { lh->max_hp += 8; lh->hp = lh->max_hp; }
                        else lh->spd += 3;
                        sfx_play_shard();
                    }
                } else {
                    if (hw_key_hit(KEY_A) || hw_key_hit(KEY_B)) {
                        ws.state = STATE_OVERWORLD;
                        sfx_set_bgm((ws.current_room == ROOM_HUB) ? BGM_HUB : BGM_ADVENTURE);
                    }
                }
                render_levelup_screen(&ws, roster);
                break;

            case STATE_PAUSE_MENU:
                if (hw_key_hit(KEY_L)) { ws.pause_tab = (ws.pause_tab + 2) % 3; sfx_play_menu(); }
                if (hw_key_hit(KEY_R)) { ws.pause_tab = (ws.pause_tab + 1) % 3; sfx_play_menu(); }
                if (ws.pause_tab == 1) {
                    if (hw_key_hit(KEY_UP))   { ws.pause_cursor = (ws.pause_cursor + 3) % 4; sfx_play_menu(); }
                    if (hw_key_hit(KEY_DOWN)) { ws.pause_cursor = (ws.pause_cursor + 1) % 4; sfx_play_menu(); }
                    if (hw_key_hit(KEY_A)) {
                        if (ws.pause_cursor == 0 && ws.inv_mushroom > 0) {
                            ws.inv_mushroom--;
                            for (int h = 0; h < NUM_HEROES; h++) {
                                roster[h].hp += 25;
                                if (roster[h].hp > roster[h].max_hp) roster[h].hp = roster[h].max_hp;
                            }
                            sfx_play_shard();
                        } else if (ws.pause_cursor == 1 && ws.inv_super_mushroom > 0) {
                            ws.inv_super_mushroom--;
                            for (int h = 0; h < NUM_HEROES; h++) roster[h].hp = roster[h].max_hp;
                            sfx_play_shard();
                        } else if (ws.pause_cursor == 2 && ws.inv_syrup > 0) {
                            ws.inv_syrup--;
                            ws.team_bp += 12;
                            if (ws.team_bp > ws.max_bp) ws.team_bp = ws.max_bp;
                            sfx_play_shard();
                        } else if (ws.pause_cursor == 3 && ws.coins >= 15) {
                            ws.coins -= 15;
                            ws.inv_mushroom++;
                            sfx_play_coin();
                        }
                    }
                }
                /* Atajo secreto con SELECT en pausa para desbloquear los 5 heroes si desea probar todos los duos */
                if (hw_key_hit(KEY_SELECT)) {
                    for (int h = 0; h < NUM_HEROES; h++) roster[h].unlocked = true;
                    sfx_play_shard();
                }
                if (hw_key_hit(KEY_B) || hw_key_hit(KEY_START)) {
                    ws.state = STATE_OVERWORLD;
                    sfx_play_menu();
                }
                render_pause_menu(&ws, roster);
                break;

            case STATE_VICTORY:
                render_victory_screen(frame);
                if (hw_key_hit(KEY_START)) {
                    tandem_init_roster(roster);
                    overworld_init(&ws, roster, enemies);
                    sfx_set_bgm(BGM_TITLE);
                }
                break;
        }
    }

    return 0;
}
