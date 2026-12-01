#include "gba_hw.h"
#include "game_types.h"

extern int overworld_get_pepper_boost(void);
extern void overworld_add_pepper_boost(int val);
extern void overworld_reset_pepper_boost(void);

void battle_start(WorldState* ws, HeroStats roster[NUM_HEROES], BattleState* bs, int enemy_idx) {
    (void)roster;
    ws->state = STATE_BATTLE;
    bs->enemy_idx = enemy_idx;
    bs->menu_cursor = 0;
    bs->item_cursor = 0;
    bs->active_actor = 0;
    bs->phase = BPHASE_INTRO;
    bs->timer = 36;
    bs->timing_cursor = 0;
    bs->timing_hits = 0;
    bs->timing_step = 0;
    bs->is_tandem = false;
    bs->dodge_a_ok = false;
    bs->dodge_b_ok = false;
    bs->dodge_target = 0;
    bs->last_damage = 0;
    bs->popup_timer = 0;
    bs->banner_text = "COMBATE DIMENSIONAL!";
    bs->sub_text = "PREPARATE PARA LA ACCION!";
    sfx_play_warp();
    sfx_set_bgm((ws->current_room == ROOM_VOID) ? BGM_BOSS : BGM_BATTLE);
}

static void render_battle_scene(
    const WorldState* ws,
    const HeroStats roster[NUM_HEROES],
    const EnemyEntity enemies[],
    const BattleState* bs
) {
    /* Arena de combate limpia en BG0 (suelo en mitad inferior, cielo/fondo arriba) */
    volatile uint16_t* sbb28 = SCREEN_BLOCK_PTR(28);
    for (int y = 0; y < 20; y++) {
        for (int x = 0; x < 30; x++) {
            uint8_t meta = 0;
            if (y < 6) meta = 2;        /* Muro / marco superior arena */
            else if (y >= 12) meta = 1; /* Suelo de combate */
            else meta = 0;
            int tile = meta * 4 + ((y & 1) * 2 + (x & 1));
            sbb28[y * 32 + x] = (uint16_t)tile;
        }
    }
    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;

    gfx_clear_ui_layer();
    gfx_hide_all_sprites();

    const HeroStats* h1 = &roster[ws->leader];
    const HeroStats* h2 = &roster[ws->partner];
    const EnemyEntity* en = &enemies[bs->enemy_idx];
    const TandemMove* mv = tandem_get_move(ws->leader, ws->partner);

    /* Tarjetas superiores de estado estilo Superstar Saga */
    gfx_draw_box(0, 0, 15, 5);
    gfx_draw_text_opaque(1, 1, h1->name);
    gfx_draw_hp_bar(8, 1, h1->hp, h1->max_hp);
    gfx_draw_text_opaque(1, 2, h2->name);
    gfx_draw_hp_bar(8, 2, h2->hp, h2->max_hp);
    gfx_draw_text_opaque(1, 3, "BP:");
    gfx_draw_int(4, 3, ws->team_bp);
    gfx_draw_text_opaque(6, 3, "/");
    gfx_draw_int(7, 3, ws->max_bp);
    gfx_draw_text_opaque(10, 3, "NV.");
    gfx_draw_int(13, 3, h1->level);

    gfx_draw_box(15, 0, 15, 5);
    gfx_draw_text_opaque(16, 1, en->name);
    gfx_draw_text_opaque(16, 2, "HP:");
    gfx_draw_hp_bar(19, 2, en->hp, en->max_hp);
    gfx_draw_text_opaque(16, 3, "HP:");
    gfx_draw_int(19, 3, en->hp);

    /* Posiciones y animaciones de los combatientes en la arena */
    int h1_x = 46;
    int h1_y = 74;
    int h1_z = 0;
    int h2_x = 24;
    int h2_y = 84;
    int h2_z = 0;
    int en_x = 176;
    int en_y = 76;
    bool h1_act = false;
    bool h2_act = false;

    if (bs->phase == BPHASE_PLAYER_APPROACH) {
        int prog = 20 - bs->timer;
        if (bs->is_tandem) {
            h1_x += prog * 4;
            h2_x += prog * 4;
        } else if (bs->active_actor == 0) {
            h1_x += prog * 5;
        } else {
            h2_x += prog * 5;
        }
    } else if (bs->phase == BPHASE_PLAYER_TIMING) {
        int arc = (bs->timing_cursor < 32) ? (bs->timing_cursor / 2) : ((64 - bs->timing_cursor) / 2);
        if (bs->is_tandem) {
            h1_x = 148;
            h2_x = 130;
            h1_z = arc + 6;
            h2_z = arc / 2;
            h1_act = true;
            h2_act = true;
        } else if (bs->active_actor == 0) {
            h1_x = 154;
            h1_z = arc + 6;
            h1_act = true;
        } else {
            h2_x = 154;
            h2_z = arc + 6;
            h2_act = true;
        }
    } else if (bs->phase == BPHASE_ENEMY_APPROACH) {
        int prog = 22 - bs->timer;
        en_x -= prog * 4;
    } else if (bs->phase == BPHASE_ENEMY_DODGE) {
        en_x = 64;
        if (bs->dodge_a_ok) { h1_z = 22; h1_act = true; }
        if (bs->dodge_b_ok) { h2_z = 22; h2_act = true; }
    }

    int idle_f = (bs->timer / 10) & 1;
    int oam = 0;

    /* Sombras y sprites 16x32 en postura 3/4 (DIR_DOWN_RIGHT) */
    gfx_set_sprite_16(oam++, h1_x, h1_y + 20, OBJ_TILE_SHADOW, 0, false, 2);
    gfx_set_sprite_16(oam++, h2_x, h2_y + 20, OBJ_TILE_SHADOW, 0, false, 2);
    gfx_set_sprite_tall(oam++, h1_x, h1_y - h1_z, gfx_get_hero_pose_tile(ws->leader, DIR_DOWN_RIGHT, idle_f, h1_act), ws->leader, false, 1);
    gfx_set_sprite_tall(oam++, h2_x, h2_y - h2_z, gfx_get_hero_pose_tile(ws->partner, DIR_DOWN_RIGHT, idle_f, h2_act), ws->partner, false, 1);

    if (en->is_boss) {
        gfx_set_sprite_32(oam++, en_x - 8, en_y - 4, gfx_get_enemy_tile(en->type, idle_f), 4, true, 1);
    } else {
        gfx_set_sprite_16(oam++, en_x, en_y + 20, OBJ_TILE_SHADOW, 0, false, 2);
        gfx_set_sprite_tall(oam++, en_x, en_y, gfx_get_enemy_tile(en->type, idle_f), 2, true, 1);
    }

    /* Efecto estrella de impacto */
    if (bs->popup_timer > 0) {
        gfx_set_sprite_16(oam++, bs->popup_x, bs->popup_y, OBJ_TILE_FX, 2, false, 0);
    }

    /* Panel inferior interactivo de comandos */
    gfx_draw_box(0, 14, 30, 6);

    if (bs->phase == BPHASE_MENU) {
        gfx_draw_text_opaque(2, 15, bs->menu_cursor == 0 ? ">SALTO SOLO (A/B)" : " SALTO SOLO (A/B)");
        gfx_draw_text_opaque(2, 16, bs->menu_cursor == 1 ? ">TANDEM:" : " TANDEM:");
        gfx_draw_text_opaque(10, 16, mv->move_name);
        gfx_draw_text_opaque(25, 16, "BP");
        gfx_draw_int(27, 16, mv->bp_cost);

        gfx_draw_text_opaque(2, 17, bs->menu_cursor == 2 ? ">OBJETOS CURATIVOS" : " OBJETOS CURATIVOS");
        gfx_draw_text_opaque(2, 18, bs->menu_cursor == 3 ? ">CAMBIAR DUO (L)" : " CAMBIAR DUO (L)");
    } else if (bs->phase == BPHASE_ITEM_SUBMENU) {
        gfx_draw_text_opaque(2, 15, bs->item_cursor == 0 ? ">CHAMPINON +25HP (" : " CHAMPINON +25HP (");
        gfx_draw_int(20, 15, ws->inv_mushroom); gfx_draw_text_opaque(21, 15, ")");

        gfx_draw_text_opaque(2, 16, bs->item_cursor == 1 ? ">SUPER CHAMP +55HP(" : " SUPER CHAMP +55HP(");
        gfx_draw_int(20, 16, ws->inv_super_mushroom); gfx_draw_text_opaque(21, 16, ")");

        gfx_draw_text_opaque(2, 17, bs->item_cursor == 2 ? ">JARABE +12BP (" : " JARABE +12BP (");
        gfx_draw_int(17, 17, ws->inv_syrup); gfx_draw_text_opaque(18, 17, ")");

        gfx_draw_text_opaque(2, 18, bs->item_cursor == 3 ? ">PIMIENTO +5POW (" : " PIMIENTO +5POW (");
        gfx_draw_int(19, 18, ws->inv_red_pepper); gfx_draw_text_opaque(20, 18, ")");
    } else if (bs->phase == BPHASE_PLAYER_TIMING) {
        gfx_draw_text_opaque(2, 15, bs->is_tandem ? mv->move_name : "ACTION COMMAND: SALTO!");
        gfx_draw_text_opaque(2, 16, bs->is_tandem ? mv->prompt_seq : "PULSA [A]/[B] EN EL CENTRO!");
        gfx_draw_text_opaque(2, 17, "[----------*----------]");
        int ind = 3 + (bs->timing_cursor / 3);
        if (ind > 23) ind = 23;
        gfx_draw_text_opaque(ind, 17, "V");
        gfx_draw_text_opaque(2, 18, "COMBO EXCELENTE:");
        gfx_draw_int(19, 18, bs->timing_hits);
    } else if (bs->phase == BPHASE_ENEMY_APPROACH || bs->phase == BPHASE_ENEMY_DODGE) {
        gfx_draw_text_opaque(2, 15, "ATAQUE ENEMIGO! SALTA!");
        gfx_draw_text_opaque(2, 16, "[A]: SALTA LIDER  [B]: SALTA DUO");
        if (bs->dodge_a_ok || bs->dodge_b_ok) {
            gfx_draw_text_opaque(2, 18, "SALTO PERFECTO! CONTRAATAQUE!");
        }
    } else {
        gfx_draw_text_opaque(2, 16, bs->banner_text);
        if (bs->sub_text) gfx_draw_text_opaque(2, 17, bs->sub_text);
        if (bs->last_damage > 0) {
            gfx_draw_text_opaque(2, 18, "DANO:");
            gfx_draw_int(8, 18, bs->last_damage);
        }
    }
}

void battle_update_and_render(
    WorldState* ws,
    HeroStats roster[NUM_HEROES],
    EnemyEntity enemies[],
    BattleState* bs
) {
    HeroStats* h1 = &roster[ws->leader];
    HeroStats* h2 = &roster[ws->partner];
    EnemyEntity* en = &enemies[bs->enemy_idx];
    const TandemMove* mv = tandem_get_move(ws->leader, ws->partner);

    if (bs->popup_timer > 0) bs->popup_timer--;

    switch (bs->phase) {
        case BPHASE_INTRO:
            if (--bs->timer <= 0) {
                bs->phase = BPHASE_MENU;
            }
            break;

        case BPHASE_MENU:
            if (hw_key_hit(KEY_UP))   { bs->menu_cursor = (bs->menu_cursor + 3) % 4; sfx_play_menu(); }
            if (hw_key_hit(KEY_DOWN)) { bs->menu_cursor = (bs->menu_cursor + 1) % 4; sfx_play_menu(); }

            if (hw_key_hit(KEY_A) || hw_key_hit(KEY_B)) {
                if (bs->menu_cursor == 0) {
                    bs->is_tandem = false;
                    bs->active_actor = hw_key_hit(KEY_B) ? 1 : 0;
                    bs->phase = BPHASE_PLAYER_APPROACH;
                    bs->timer = 20;
                    sfx_play_jump();
                } else if (bs->menu_cursor == 1) {
                    if (ws->team_bp >= mv->bp_cost) {
                        ws->team_bp -= mv->bp_cost;
                        bs->is_tandem = true;
                        bs->phase = BPHASE_PLAYER_APPROACH;
                        bs->timer = 20;
                        sfx_play_jump();
                    } else {
                        bs->banner_text = "BP INSUFICIENTE!";
                        bs->sub_text = "USA UN JARABE O ATACA SOLO";
                        bs->last_damage = 0;
                        bs->timer = 45;
                        bs->phase = BPHASE_PLAYER_RESULT;
                    }
                } else if (bs->menu_cursor == 2) {
                    bs->item_cursor = 0;
                    bs->phase = BPHASE_ITEM_SUBMENU;
                    sfx_play_menu();
                } else if (bs->menu_cursor == 3) {
                    tandem_cycle_unlocked_duo(ws, roster);
                    sfx_play_menu();
                }
            }
            break;

        case BPHASE_ITEM_SUBMENU:
            if (hw_key_hit(KEY_UP))   { bs->item_cursor = (bs->item_cursor + 3) % 4; sfx_play_menu(); }
            if (hw_key_hit(KEY_DOWN)) { bs->item_cursor = (bs->item_cursor + 1) % 4; sfx_play_menu(); }
            if (hw_key_hit(KEY_B))    { bs->phase = BPHASE_MENU; sfx_play_menu(); break; }

            if (hw_key_hit(KEY_A)) {
                bool used = false;
                if (bs->item_cursor == 0 && ws->inv_mushroom > 0) {
                    ws->inv_mushroom--;
                    h1->hp += 25; if (h1->hp > h1->max_hp) h1->hp = h1->max_hp;
                    h2->hp += 25; if (h2->hp > h2->max_hp) h2->hp = h2->max_hp;
                    bs->banner_text = "CHAMPINON USADO!";
                    bs->sub_text = "+25 HP PARA EL DUO!";
                    used = true;
                } else if (bs->item_cursor == 1 && ws->inv_super_mushroom > 0) {
                    ws->inv_super_mushroom--;
                    h1->hp = h1->max_hp;
                    h2->hp = h2->max_hp;
                    bs->banner_text = "SUPER CHAMPINON!";
                    bs->sub_text = "HP RESTAURADO AL MAXIMO!";
                    used = true;
                } else if (bs->item_cursor == 2 && ws->inv_syrup > 0) {
                    ws->inv_syrup--;
                    ws->team_bp += 12;
                    if (ws->team_bp > ws->max_bp) ws->team_bp = ws->max_bp;
                    bs->banner_text = "JARABE DULCE USADO!";
                    bs->sub_text = "+12 BP RECUPERADOS!";
                    used = true;
                } else if (bs->item_cursor == 3 && ws->inv_red_pepper > 0) {
                    ws->inv_red_pepper--;
                    overworld_add_pepper_boost(5);
                    bs->banner_text = "PIMIENTO ROJO PICANTE!";
                    bs->sub_text = "+5 POW EN ESTE COMBATE!";
                    used = true;
                }

                if (used) {
                    sfx_play_shard();
                    bs->last_damage = 0;
                    bs->timer = 50;
                    bs->phase = BPHASE_PLAYER_RESULT;
                }
            }
            break;

        case BPHASE_PLAYER_APPROACH:
            if (--bs->timer <= 0) {
                bs->timing_cursor = 0;
                bs->timing_hits = 0;
                bs->timing_step = 0;
                bs->phase = BPHASE_PLAYER_TIMING;
            }
            break;

        case BPHASE_PLAYER_TIMING: {
            bs->timing_cursor += 2;
            uint16_t expected = bs->is_tandem
                ? mv->seq_keys[bs->timing_step]
                : (bs->active_actor == 0 ? KEY_A : KEY_B);

            if (hw_key_hit(expected)) {
                if (bs->timing_cursor >= 18 && bs->timing_cursor <= 46) {
                    bs->timing_hits++;
                    bs->popup_x = 172;
                    bs->popup_y = 76;
                    bs->popup_timer = 16;
                    sfx_play_hit(true);
                } else {
                    sfx_play_hit(false);
                }
                bs->timing_step++;
                bs->timing_cursor = 0;
            }

            int max_steps = bs->is_tandem ? 3 : 2;
            if (bs->timing_cursor > 64) {
                bs->timing_step++;
                bs->timing_cursor = 0;
            }

            if (bs->timing_step >= max_steps) {
                int p1 = hero_calc_pow(h1) + overworld_get_pepper_boost();
                int p2 = hero_calc_pow(h2) + overworld_get_pepper_boost();
                int raw = bs->is_tandem
                    ? ((p1 + p2) / 2 + mv->base_power + bs->timing_hits * 8)
                    : ((bs->active_actor == 0 ? p1 : p2) + 6 + bs->timing_hits * 7);
                int dmg = raw - (en->def / 2);
                if (dmg < 4) dmg = 4;

                en->hp -= dmg;
                if (en->hp < 0) en->hp = 0;
                bs->last_damage = dmg;

                if (bs->timing_hits >= max_steps) {
                    bs->banner_text = "EXCELENTE!! GOLPE DEVASTADOR!";
                    if (h1->badge == BADGE_STAR_8BIT || h2->badge == BADGE_STAR_8BIT) {
                        if (ws->team_bp < ws->max_bp) ws->team_bp++;
                        bs->sub_text = "INSIGNIA 8-BIT: +1 BP!";
                    } else {
                        bs->sub_text = "SINCRONIZACION PERFECTA!";
                    }
                } else if (bs->timing_hits > 0) {
                    bs->banner_text = "GENIAL! BUEN COMBO!";
                    bs->sub_text = "IMPACTO CRITICO!";
                } else {
                    bs->banner_text = "ATAQUE COMPLETADO!";
                    bs->sub_text = "PULSA JUSTO EN EL CENTRO [*]";
                }

                bs->timer = 65;
                bs->phase = BPHASE_PLAYER_RESULT;
            }
            break;
        }

        case BPHASE_PLAYER_RESULT:
            if (--bs->timer <= 0) {
                if (en->hp <= 0) {
                    en->defeated = true;
                    ws->defeated_count++;
                    ws->coins += en->coin_reward;
                    h1->exp += en->exp_reward;
                    h2->exp += en->exp_reward;
                    overworld_reset_pepper_boost();

                    bs->banner_text = "VICTORIA! ENEMIGO VENCIDO!";
                    bs->sub_text = "+EXP Y MONEDAS GANADAS!";
                    bs->last_damage = 0;
                    bs->timer = 70;
                    bs->phase = BPHASE_VICTORY;
                    sfx_play_shard();
                } else {
                    bs->timer = 22;
                    bs->dodge_a_ok = false;
                    bs->dodge_b_ok = false;
                    bs->phase = BPHASE_ENEMY_APPROACH;
                }
            }
            break;

        case BPHASE_ENEMY_APPROACH:
            if (--bs->timer <= 0) {
                bs->timer = 44;
                bs->phase = BPHASE_ENEMY_DODGE;
            }
            break;

        case BPHASE_ENEMY_DODGE:
            if (hw_key_hit(KEY_A) && !bs->dodge_a_ok) {
                bs->dodge_a_ok = true;
                sfx_play_jump();
            }
            if (hw_key_hit(KEY_B) && !bs->dodge_b_ok) {
                bs->dodge_b_ok = true;
                sfx_play_jump();
            }

            if (--bs->timer <= 0) {
                if (bs->dodge_a_ok && bs->dodge_b_ok) {
                    int counter = 8 + ((h1->badge == BADGE_WING_BOOTS || h2->badge == BADGE_WING_BOOTS) ? 6 : 0);
                    en->hp -= counter;
                    if (en->hp < 0) en->hp = 0;
                    bs->banner_text = "ESQUIVA Y PISOTON CONTRAATAQUE!";
                    bs->sub_text = "EL ENEMIGO RECIBE DANO!";
                    bs->last_damage = counter;
                    bs->popup_x = 64;
                    bs->popup_y = 76;
                    bs->popup_timer = 16;
                    sfx_play_hit(true);
                } else {
                    int edmg = en->pow - (hero_calc_def(h1) / 2);
                    if (edmg < 3) edmg = 3;
                    if (!bs->dodge_a_ok) {
                        h1->hp -= edmg;
                        if (h1->hp < 1) {
                            if (ws->inv_life_shroom > 0) {
                                ws->inv_life_shroom--;
                                h1->hp = h1->max_hp / 2;
                            } else {
                                h1->hp = 1;
                            }
                        }
                    }
                    if (!bs->dodge_b_ok) {
                        h2->hp -= (edmg - 1 > 2 ? edmg - 1 : 2);
                        if (h2->hp < 1) h2->hp = 1;
                    }
                    bs->banner_text = "IMPACTO RECIBIDO!";
                    bs->sub_text = "PULSA [A] Y [B] PARA SALTAR!";
                    bs->last_damage = edmg;
                    sfx_play_hit(false);
                }
                bs->timer = 60;
                bs->phase = BPHASE_ENEMY_RESULT;
            }
            break;

        case BPHASE_ENEMY_RESULT:
            if (--bs->timer <= 0) {
                if (en->hp <= 0) {
                    en->defeated = true;
                    ws->coins += en->coin_reward;
                    h1->exp += en->exp_reward;
                    h2->exp += en->exp_reward;
                    overworld_reset_pepper_boost();
                    bs->banner_text = "VICTORIA POR CONTRAATAQUE!";
                    bs->sub_text = "+EXP Y MONEDAS!";
                    bs->timer = 65;
                    bs->phase = BPHASE_VICTORY;
                } else {
                    bs->phase = BPHASE_MENU;
                }
            }
            break;

        case BPHASE_VICTORY:
        case BPHASE_DEFEAT:
            if (--bs->timer <= 0) {
                /* Verificar si el lider o companero subieron de nivel */
                for (int check = 0; check < 2; check++) {
                    int hid = (check == 0) ? (int)ws->leader : (int)ws->partner;
                    if (roster[hid].exp >= roster[hid].next_exp) {
                        roster[hid].exp -= roster[hid].next_exp;
                        roster[hid].level++;
                        roster[hid].next_exp += 25;
                        roster[hid].max_hp += 8;
                        roster[hid].hp = roster[hid].max_hp;
                        roster[hid].pow += 3;
                        roster[hid].def += 2;
                        roster[hid].spd += 2;
                        ws->max_bp += 3;
                        ws->team_bp = ws->max_bp;

                        ws->levelup_hero_idx = hid;
                        ws->levelup_roulette = 0;
                        ws->levelup_stopped = false;
                        ws->levelup_bonus = 2;
                        ws->state = STATE_LEVELUP;
                        sfx_play_shard();
                        return;
                    }
                }

                ws->state = STATE_OVERWORLD;
                ws->toast_msg = "VICTORIA! +EXP Y MONEDAS!";
                ws->toast_timer = 120;
                sfx_set_bgm((ws->current_room == ROOM_HUB) ? BGM_HUB : BGM_ADVENTURE);
                return;
            }
            break;
    }

    render_battle_scene(ws, roster, enemies, bs);
}
