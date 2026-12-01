#include "gba_hw.h"
#include "game_types.h"

/* Metatiles 16x16:
 *  0: Suelo hierba/textura   1: Camino tierra/piedra   2: Muro ladrillo 3D (solido)
 *  3: Agua / Abismo          4: Bloque '?'             5: Bloque usado
 *  6: Roca agrietada         7: Muro de hielo          8: Orbe interruptor
 *  9: Puente energetico     10: Pilar templo (solido) 11: Flores decorativas
 * 12: Pedestal portal
 */

static uint8_t s_room_map[MAP_META_H][MAP_META_W];
static WorldBlock s_blocks[NUM_ROOMS][MAX_BLOCKS_ROOM];
static WorldChest s_chests[NUM_ROOMS][MAX_CHESTS_ROOM];
static PortalGate s_portals[NUM_ROOMS][5];
static int s_portal_count[NUM_ROOMS];
static int s_room_enemy_indices[NUM_ROOMS][MAX_ENEMIES_ROOM];
static int s_room_enemy_count[NUM_ROOMS];
static bool s_bridge_active[NUM_ROOMS];
static bool s_has_npc[NUM_ROOMS];
static int s_npc_x[NUM_ROOMS];
static int s_npc_y[NUM_ROOMS];
static bool s_has_shard[NUM_ROOMS];
static int s_shard_x[NUM_ROOMS];
static int s_shard_y[NUM_ROOMS];
static int s_red_pepper_boost = 0;

int overworld_get_pepper_boost(void) {
    return s_red_pepper_boost;
}

void overworld_add_pepper_boost(int val) {
    s_red_pepper_boost += val;
}

void overworld_reset_pepper_boost(void) {
    s_red_pepper_boost = 0;
}

static void fill_map_rect(int x0, int y0, int w, int h, uint8_t meta) {
    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            if (x >= 0 && x < MAP_META_W && y >= 0 && y < MAP_META_H) {
                s_room_map[y][x] = meta;
            }
        }
    }
}

static void build_room_layout(RoomId room, const WorldState* ws) {
    fill_map_rect(0, 0, MAP_META_W, MAP_META_H, 0);
    /* Bordes exteriores de muro 3D */
    fill_map_rect(0, 0, MAP_META_W, 2, 2);
    fill_map_rect(0, MAP_META_H - 1, MAP_META_W, 1, 2);
    fill_map_rect(0, 0, 1, MAP_META_H, 2);
    fill_map_rect(MAP_META_W - 1, 0, 1, MAP_META_H, 2);

    if (room == ROOM_HUB) {
        /* Nexo Estelar: Plaza central con camino dorado y 5 pedestales de portal */
        fill_map_rect(4, 5, 24, 7, 1);
        fill_map_rect(13, 3, 6, 11, 1);
        /* Pilares ornamentales */
        s_room_map[3][6] = 10;  s_room_map[3][25] = 10;
        s_room_map[12][6] = 10; s_room_map[12][25] = 10;
        /* Flores estelares */
        s_room_map[4][4] = 11;  s_room_map[4][27] = 11;
        s_room_map[13][4] = 11; s_room_map[13][27] = 11;
        /* Pedestales para los 5 portales */
        s_room_map[3][5]  = 12; /* Dim 1 */
        s_room_map[3][10] = 12; /* Dim 2 */
        s_room_map[3][21] = 12; /* Dim 3 */
        s_room_map[3][26] = 12; /* Dim 4 */
        s_room_map[2][15] = 12; /* Dim 5 Vortexia */
        s_room_map[2][16] = 12;
    } else if (room == ROOM_SMB1) {
        /* Dim 1: Pradera 8-Bit Clasica con rio, puente de orbe y cueva de roca */
        fill_map_rect(2, 7, 11, 3, 1);
        fill_map_rect(13, 2, 3, 13, 3); /* Rio central */
        if (s_bridge_active[ROOM_SMB1]) {
            fill_map_rect(13, 7, 3, 3, 9); /* Puente energetico */
        }
        fill_map_rect(16, 7, 13, 3, 1);
        /* Muro superior con camara secreta bloqueada por roca */
        fill_map_rect(5, 2, 6, 3, 2);
        fill_map_rect(6, 3, 4, 2, 1);
        s_room_map[5][8] = 1; /* Entrada camara secreta */
        /* Altar del Fragmento 1 al este */
        fill_map_rect(25, 6, 4, 5, 1);
        s_room_map[8][27] = 12;
        s_room_map[13][3] = 12; /* Portal regreso Nexo */
        s_room_map[12][5] = 11; s_room_map[11][22] = 11;
    } else if (room == ROOM_SMB3) {
        /* Dim 2: Escenario Teatral NES con foso teatral y camara de hielo de Bowser */
        fill_map_rect(2, 7, 9, 3, 1);
        fill_map_rect(11, 3, 4, 11, 3); /* Foso teatral (Peach planea o puente) */
        if (s_bridge_active[ROOM_SMB3]) {
            fill_map_rect(11, 7, 4, 3, 9);
        }
        fill_map_rect(15, 7, 14, 3, 1);
        fill_map_rect(20, 2, 9, 5, 2);
        fill_map_rect(21, 3, 7, 3, 1);
        s_room_map[6][24] = 1; /* Camara de Bowser y Fragmento 2 */
        s_room_map[4][26] = 12;
        s_room_map[13][3] = 12;
        s_room_map[4][4] = 10; s_room_map[4][9] = 10;
    } else if (room == ROOM_SMW) {
        /* Dim 3: Colinas Dinosaurio 16-Bit con lago y altar de Peach */
        fill_map_rect(2, 8, 10, 3, 1);
        fill_map_rect(12, 2, 4, 13, 3);
        if (s_bridge_active[ROOM_SMW]) {
            fill_map_rect(12, 8, 4, 3, 9);
        }
        fill_map_rect(16, 8, 13, 3, 1);
        fill_map_rect(23, 4, 5, 4, 1);
        s_room_map[5][25] = 12; /* Altar de Peach y Fragmento 3 */
        s_room_map[13][3] = 12;
        s_room_map[5][5] = 11; s_room_map[12][19] = 11;
    } else if (room == ROOM_YOSHI) {
        /* Dim 4: Isla Pastel de Crayon (aqui rescatas a Yoshi primero!) */
        fill_map_rect(2, 7, 26, 3, 1);
        fill_map_rect(12, 4, 8, 9, 1);
        s_room_map[5][9] = 11;  s_room_map[5][22] = 11;
        s_room_map[12][8] = 11; s_room_map[12][23] = 11;
        s_room_map[8][25] = 12; /* Altar de Yoshi y Fragmento 4 */
        s_room_map[13][3] = 12;
    } else {
        /* Dim 5: Vacio de Vortexia (Fortaleza final) */
        fill_map_rect(2, 7, 26, 3, 1);
        fill_map_rect(18, 4, 10, 9, 1);
        s_room_map[4][19] = 10; s_room_map[12][19] = 10;
        s_room_map[4][26] = 10; s_room_map[12][26] = 10;
        s_room_map[8][26] = 12; /* Nucleo Estelar final */
        s_room_map[13][3] = 12;
    }

    /* Aplicar bloques interactivos activos de la sala */
    for (int i = 0; i < MAX_BLOCKS_ROOM; i++) {
        WorldBlock* b = &s_blocks[room][i];
        if (!b->active) continue;
        if (b->type == BLK_QUESTION) {
            s_room_map[b->meta_y][b->meta_x] = b->used ? 5 : 4;
        } else if (b->type == BLK_BOULDER) {
            if (!b->used) s_room_map[b->meta_y][b->meta_x] = 6;
        } else if (b->type == BLK_ICE) {
            if (!b->used) s_room_map[b->meta_y][b->meta_x] = 7;
        } else if (b->type == BLK_SWITCH) {
            s_room_map[b->meta_y][b->meta_x] = 8;
        }
    }

    /* Sincronizar mapa hardware BG0 (64x32 tiles en SBB 28 y 29) */
    volatile uint16_t* sbb28 = SCREEN_BLOCK_PTR(28);
    volatile uint16_t* sbb29 = SCREEN_BLOCK_PTR(29);
    for (int my = 0; my < MAP_META_H; my++) {
        for (int mx = 0; mx < MAP_META_W; mx++) {
            uint8_t meta = s_room_map[my][mx];
            int base_tile = meta * 4;
            int tx = mx * 2;
            int ty = my * 2;
            volatile uint16_t* sbb = (tx < 32) ? sbb28 : sbb29;
            int lx = tx & 31;

            sbb[(ty + 0) * 32 + lx + 0] = (uint16_t)(base_tile + 0);
            sbb[(ty + 0) * 32 + lx + 1] = (uint16_t)(base_tile + 1);
            sbb[(ty + 1) * 32 + lx + 0] = (uint16_t)(base_tile + 2);
            sbb[(ty + 1) * 32 + lx + 1] = (uint16_t)(base_tile + 3);
        }
    }
    (void)ws;
}

void overworld_open_dialogue(WorldState* ws, const char* speaker, const char* l0, const char* l1, const char* l2, const char* l3) {
    ws->dlg_speaker = speaker;
    ws->dlg_lines[0] = l0;
    ws->dlg_lines[1] = l1;
    ws->dlg_lines[2] = l2;
    ws->dlg_lines[3] = l3;
    int pages = 0;
    for (int i = 0; i < 4; i++) {
        if (ws->dlg_lines[i] != 0 && ws->dlg_lines[i][0] != '\0') pages++;
    }
    ws->dlg_total_pages = (pages > 0) ? pages : 1;
    ws->dlg_page = 0;
    ws->state = STATE_DIALOGUE;
    sfx_play_menu();
}

void overworld_enter_room(WorldState* ws, RoomId room, int spawn_x, int spawn_y) {
    ws->current_room = room;
    ws->player_x = spawn_x;
    ws->player_y = spawn_y;
    ws->player_z = 0;
    ws->player_vz = 0;
    ws->partner_x = spawn_x - 16;
    ws->partner_y = spawn_y;
    ws->partner_z = 0;
    ws->partner_vz = 0;

    gfx_apply_room_theme(room);
    build_room_layout(room, ws);

    if (room == ROOM_HUB) sfx_set_bgm(BGM_HUB);
    else if (room == ROOM_VOID) sfx_set_bgm(BGM_BOSS);
    else sfx_set_bgm(BGM_ADVENTURE);
}

void overworld_init(WorldState* ws, HeroStats roster[NUM_HEROES], EnemyEntity enemies[]) {
    ws->state = STATE_TITLE;
    ws->return_state = STATE_OVERWORLD;
    ws->current_room = ROOM_HUB;
    ws->target_room = ROOM_HUB;
    ws->dest_x = 240;
    ws->dest_y = 128;
    ws->warp_timer = 0;

    ws->duo_index = 0;
    ws->leader = HERO_MARIO;
    ws->partner = HERO_LUIGI;

    ws->team_bp = 20;
    ws->max_bp = 20;
    ws->coins = 35;
    ws->star_beans = 0;

    ws->inv_mushroom = 3;
    ws->inv_super_mushroom = 1;
    ws->inv_syrup = 2;
    ws->inv_life_shroom = 1;
    ws->inv_red_pepper = 1;
    for (int b = 0; b < BADGE_COUNT; b++) ws->badges_owned[b] = false;
    s_red_pepper_boost = 0;

    ws->facing = DIR_DOWN;
    ws->partner_facing = DIR_DOWN;
    ws->anim_frame = 0;
    ws->field_action_timer = 0;
    ws->story_stage = 0;
    for (int i = 0; i < NUM_DIMENSIONS; i++) ws->shards_collected[i] = false;
    ws->total_shards = 0;
    ws->defeated_count = 0;
    ws->toast_msg = "A/B:SALTAR  R:HABILIDAD  L:DUO";
    ws->toast_timer = 210;

    for (int r = 0; r < NUM_ROOMS; r++) {
        s_bridge_active[r] = false;
        s_has_npc[r] = false;
        s_has_shard[r] = false;
        s_portal_count[r] = 0;
        s_room_enemy_count[r] = 0;
        for (int i = 0; i < MAX_BLOCKS_ROOM; i++) s_blocks[r][i].active = false;
        for (int i = 0; i < MAX_CHESTS_ROOM; i++) s_chests[r][i].active = false;
    }

    /* ---------------- CONFIGURACION DE SALAS Y PORTALES ---------------- */
    /* Nexo Estelar (ROOM_HUB) */
    s_has_npc[ROOM_HUB] = true;
    s_npc_x[ROOM_HUB] = 248;
    s_npc_y[ROOM_HUB] = 104;

    s_portals[ROOM_HUB][0] = (PortalGate){  80,  48, ROOM_SMB1,  48, 120, "PORTAL DIM 1: SMB1", false };
    s_portals[ROOM_HUB][1] = (PortalGate){ 160,  48, ROOM_SMB3,  48, 120, "PORTAL DIM 2: SMB3", false };
    s_portals[ROOM_HUB][2] = (PortalGate){ 336,  48, ROOM_SMW,   48, 132, "PORTAL DIM 3: SMW",  false };
    s_portals[ROOM_HUB][3] = (PortalGate){ 416,  48, ROOM_YOSHI, 48, 120, "PORTAL DIM 4: YOSHI",false };
    s_portals[ROOM_HUB][4] = (PortalGate){ 248,  32, ROOM_VOID,  48, 120, "PORTAL VORTEXIA",    true  };
    s_portal_count[ROOM_HUB] = 5;

    /* Bloques en Nexo Estelar (Tienda de objetos y Cafe Polvo Estelar) */
    s_blocks[ROOM_HUB][0] = (WorldBlock){ true, false, BLK_QUESTION, 10, 8, 0, 1, 1 }; /* Champinon gratis */
    s_blocks[ROOM_HUB][1] = (WorldBlock){ true, false, BLK_QUESTION, 21, 8, 0, 2, 1 }; /* Jarabe gratis */

    /* Dim 1: SMB1 */
    s_portals[ROOM_SMB1][0] = (PortalGate){ 48, 208, ROOM_HUB, 80, 72, "VOLVER AL NEXO", false };
    s_portal_count[ROOM_SMB1] = 1;
    s_has_shard[ROOM_SMB1] = true; s_shard_x[ROOM_SMB1] = 432; s_shard_y[ROOM_SMB1] = 128;
    s_blocks[ROOM_SMB1][0] = (WorldBlock){ true, false, BLK_QUESTION, 6,  6, 0, 0, 15 };
    s_blocks[ROOM_SMB1][1] = (WorldBlock){ true, false, BLK_BOULDER,  8,  5, 0, 4, 0 }; /* Roca rompible Mario */
    s_blocks[ROOM_SMB1][2] = (WorldBlock){ true, false, BLK_SWITCH,  16,  5, 0, 4, 0 }; /* Orbe activa puente! */
    s_chests[ROOM_SMB1][0] = (WorldChest){ true, false, 7, 3, 3, BADGE_STAR_8BIT };

    /* Dim 2: SMB3 */
    s_portals[ROOM_SMB3][0] = (PortalGate){ 48, 208, ROOM_HUB, 160, 72, "VOLVER AL NEXO", false };
    s_portal_count[ROOM_SMB3] = 1;
    s_has_shard[ROOM_SMB3] = true; s_shard_x[ROOM_SMB3] = 416; s_shard_y[ROOM_SMB3] = 64;
    s_blocks[ROOM_SMB3][0] = (WorldBlock){ true, false, BLK_QUESTION, 7,  6, 0, 2, 1 };
    s_blocks[ROOM_SMB3][1] = (WorldBlock){ true, false, BLK_SWITCH,  15,  5, 0, 4, 0 }; /* Orbe / Peach */
    s_blocks[ROOM_SMB3][2] = (WorldBlock){ true, false, BLK_ICE,     24,  6, 0, 4, 0 }; /* Hielo / Puente */
    s_chests[ROOM_SMB3][0] = (WorldChest){ true, false, 22, 3, 3, BADGE_SHELL_GUARD };

    /* Dim 3: SMW */
    s_portals[ROOM_SMW][0] = (PortalGate){ 48, 208, ROOM_HUB, 336, 72, "VOLVER AL NEXO", false };
    s_portal_count[ROOM_SMW] = 1;
    s_has_shard[ROOM_SMW] = true; s_shard_x[ROOM_SMW] = 400; s_shard_y[ROOM_SMW] = 80;
    s_blocks[ROOM_SMW][0] = (WorldBlock){ true, false, BLK_QUESTION, 8,  7, 0, 0, 20 };
    s_blocks[ROOM_SMW][1] = (WorldBlock){ true, false, BLK_SWITCH,  16,  6, 0, 4, 0 }; /* Lengua Yoshi / Rayo */
    s_chests[ROOM_SMW][0] = (WorldChest){ true, false, 26, 4, 3, BADGE_WING_BOOTS };

    /* Dim 4: Yoshi's Island (Donde rescatas a Yoshi!) */
    s_portals[ROOM_YOSHI][0] = (PortalGate){ 48, 208, ROOM_HUB, 416, 72, "VOLVER AL NEXO", false };
    s_portal_count[ROOM_YOSHI] = 1;
    s_has_shard[ROOM_YOSHI] = true; s_shard_x[ROOM_YOSHI] = 400; s_shard_y[ROOM_YOSHI] = 128;
    s_blocks[ROOM_YOSHI][0] = (WorldBlock){ true, false, BLK_QUESTION, 7, 6, 0, 1, 1 };
    s_blocks[ROOM_YOSHI][1] = (WorldBlock){ true, false, BLK_BOULDER, 15, 7, 0, 4, 0 }; /* Roca que rompe Mario */
    s_chests[ROOM_YOSHI][0] = (WorldChest){ true, false, 15, 4, 3, BADGE_HAMMER_GLOVE };

    /* Dim 5: Vacio de Vortexia */
    s_portals[ROOM_VOID][0] = (PortalGate){ 48, 208, ROOM_HUB, 248, 64, "VOLVER AL NEXO", false };
    s_portal_count[ROOM_VOID] = 1;
    s_has_shard[ROOM_VOID] = true; s_shard_x[ROOM_VOID] = 416; s_shard_y[ROOM_VOID] = 128;
    s_blocks[ROOM_VOID][0] = (WorldBlock){ true, false, BLK_BOULDER, 12, 8, 0, 4, 0 };
    s_blocks[ROOM_VOID][1] = (WorldBlock){ true, false, BLK_ICE,     17, 8, 0, 4, 0 };

    /* ---------------- ENEMIGOS POR DIMENSION ---------------- */
    enemies[0] = (EnemyEntity){ "GOOMBA 8-BIT",   ETYPE_GOOMBA, ROOM_SMB1,  30, 30, 10, 3, 16, 12, false, false, 144, 112, 144, 1 };
    enemies[1] = (EnemyEntity){ "GOOMBA GUARDIA", ETYPE_GOOMBA, ROOM_SMB1,  36, 36, 12, 4, 20, 15, false, false, 320, 112, 320,-1 };
    s_room_enemy_indices[ROOM_SMB1][0] = 0;
    s_room_enemy_indices[ROOM_SMB1][1] = 1;
    s_room_enemy_count[ROOM_SMB1] = 2;

    enemies[2] = (EnemyEntity){ "SHY GUY CRAYON", ETYPE_SHYGUY, ROOM_YOSHI, 38, 38, 13, 5, 22, 18, false, false, 180, 112, 180, 1 };
    enemies[3] = (EnemyEntity){ "BANDIDO PASTEL", ETYPE_SHYGUY, ROOM_YOSHI, 44, 44, 15, 6, 26, 20, false, false, 310, 112, 310,-1 };
    s_room_enemy_indices[ROOM_YOSHI][0] = 2;
    s_room_enemy_indices[ROOM_YOSHI][1] = 3;
    s_room_enemy_count[ROOM_YOSHI] = 2;

    enemies[4] = (EnemyEntity){ "REX 16-BIT",     ETYPE_REX,    ROOM_SMW,   52, 52, 17, 7, 32, 25, false, false, 140, 128, 140, 1 };
    enemies[5] = (EnemyEntity){ "REX ELITE",      ETYPE_REX,    ROOM_SMW,   60, 60, 19, 8, 38, 30, false, false, 310, 128, 310,-1 };
    s_room_enemy_indices[ROOM_SMW][0] = 4;
    s_room_enemy_indices[ROOM_SMW][1] = 5;
    s_room_enemy_count[ROOM_SMW] = 2;

    enemies[6] = (EnemyEntity){ "KOOPALING",      ETYPE_KOOPA,  ROOM_SMB3,  64, 64, 20, 9, 42, 35, false, false, 120, 112, 120, 1 };
    enemies[7] = (EnemyEntity){ "GENERAL KOOPA",  ETYPE_KOOPA,  ROOM_SMB3,  72, 72, 22, 10,48, 40, false, false, 300, 112, 300,-1 };
    s_room_enemy_indices[ROOM_SMB3][0] = 6;
    s_room_enemy_indices[ROOM_SMB3][1] = 7;
    s_room_enemy_count[ROOM_SMB3] = 2;

    enemies[8] = (EnemyEntity){ "VORTEXIA JEFE",  ETYPE_BOSS,   ROOM_VOID, 135,135, 26, 12,100,100, true,  false, 352, 112, 352,-1 };
    s_room_enemy_indices[ROOM_VOID][0] = 8;
    s_room_enemy_count[ROOM_VOID] = 1;

    (void)roster;
}

static Direction dir_from_delta(int dx, int dy, Direction fallback) {
    if (dx > 0 && dy == 0) return DIR_RIGHT;
    if (dx < 0 && dy == 0) return DIR_LEFT;
    if (dx == 0 && dy > 0) return DIR_DOWN;
    if (dx == 0 && dy < 0) return DIR_UP;
    if (dx > 0 && dy > 0)  return DIR_DOWN_RIGHT;
    if (dx < 0 && dy > 0)  return DIR_DOWN_LEFT;
    if (dx > 0 && dy < 0)  return DIR_UP_RIGHT;
    if (dx < 0 && dy < 0)  return DIR_UP_LEFT;
    return fallback;
}

static bool is_dir_left_mirrored(Direction dir) {
    return (dir == DIR_LEFT || dir == DIR_DOWN_LEFT || dir == DIR_UP_LEFT);
}

static bool is_meta_blocked(uint8_t meta, bool can_float) {
    if (meta == 2 || meta == 4 || meta == 5 || meta == 6 || meta == 7 || meta == 8 || meta == 10) {
        return true;
    }
    if (meta == 3 && !can_float) return true;
    return false;
}

static bool can_walk_at(int px, int py, bool can_float) {
    /* Caja de colision en los pies del personaje 16x32 */
    int pts[4][2] = {
        { px + 3,  py + 22 },
        { px + 12, py + 22 },
        { px + 3,  py + 30 },
        { px + 12, py + 30 }
    };
    for (int i = 0; i < 4; i++) {
        int mx = pts[i][0] / 16;
        int my = pts[i][1] / 16;
        if (mx < 0 || mx >= MAP_META_W || my < 0 || my >= MAP_META_H) return false;
        if (is_meta_blocked(s_room_map[my][mx], can_float)) return false;
    }
    return true;
}

static void use_field_skill(WorldState* ws, HeroStats roster[NUM_HEROES]) {
    ws->field_action_timer = 18;
    int fx = ws->player_x + 8;
    int fy = ws->player_y + 24;
    if (ws->facing == DIR_RIGHT || ws->facing == DIR_DOWN_RIGHT || ws->facing == DIR_UP_RIGHT) fx += 16;
    if (ws->facing == DIR_LEFT  || ws->facing == DIR_DOWN_LEFT  || ws->facing == DIR_UP_LEFT)  fx -= 16;
    if (ws->facing == DIR_DOWN  || ws->facing == DIR_DOWN_RIGHT || ws->facing == DIR_DOWN_LEFT) fy += 14;
    if (ws->facing == DIR_UP    || ws->facing == DIR_UP_RIGHT   || ws->facing == DIR_UP_LEFT)   fy -= 14;

    int target_mx = fx / 16;
    int target_my = fy / 16;
    RoomId r = ws->current_room;
    bool changed = false;

    if (ws->leader == HERO_MARIO) {
        sfx_play_hammer();
        ws->toast_msg = "MARIO: MARTILLAZO!";
        ws->toast_timer = 75;
        for (int i = 0; i < MAX_BLOCKS_ROOM; i++) {
            WorldBlock* b = &s_blocks[r][i];
            if (b->active && !b->used && b->type == BLK_BOULDER &&
                b->meta_x == target_mx && b->meta_y == target_my) {
                b->used = true;
                changed = true;
                ws->toast_msg = "ROCA DESTROZADA!";
                sfx_play_hit(true);
            }
        }
    } else if (ws->leader == HERO_LUIGI) {
        sfx_play_shard();
        ws->toast_msg = "LUIGI: PULSO DE RAYO!";
        ws->toast_timer = 75;
        for (int i = 0; i < MAX_BLOCKS_ROOM; i++) {
            WorldBlock* b = &s_blocks[r][i];
            if (b->active && b->type == BLK_SWITCH) {
                int dx = (b->meta_x * 16) - ws->player_x;
                int dy = (b->meta_y * 16) - ws->player_y;
                if (dx > -64 && dx < 64 && dy > -64 && dy < 64) {
                    b->used = true;
                    s_bridge_active[r] = true;
                    changed = true;
                    ws->toast_msg = "ORBE ACTIVADO! PUENTE LISTO!";
                }
            }
        }
    } else if (ws->leader == HERO_BOWSER) {
        sfx_play_hammer();
        ws->toast_msg = "BOWSER: ALIENTO DE FUEGO!";
        ws->toast_timer = 75;
        for (int i = 0; i < MAX_BLOCKS_ROOM; i++) {
            WorldBlock* b = &s_blocks[r][i];
            if (b->active && !b->used && (b->type == BLK_ICE || b->type == BLK_BOULDER) &&
                b->meta_x == target_mx && b->meta_y == target_my) {
                b->used = true;
                changed = true;
                ws->toast_msg = "OBSTACULO DERRETIDO!";
                sfx_play_hit(true);
            }
        }
    } else if (ws->leader == HERO_PEACH) {
        sfx_play_jump();
        ws->player_vz = 4;
        ws->toast_msg = "PEACH: PLANEO SOMBRILLA!";
        ws->toast_timer = 75;
    } else if (ws->leader == HERO_YOSHI) {
        sfx_play_jump();
        ws->toast_msg = "YOSHI: LENGUETAZO!";
        ws->toast_timer = 75;
        for (int i = 0; i < MAX_BLOCKS_ROOM; i++) {
            WorldBlock* b = &s_blocks[r][i];
            if (b->active && b->type == BLK_SWITCH) {
                int dx = (b->meta_x * 16) - ws->player_x;
                int dy = (b->meta_y * 16) - ws->player_y;
                if (dx > -80 && dx < 80 && dy > -80 && dy < 80) {
                    b->used = true;
                    s_bridge_active[r] = true;
                    changed = true;
                    ws->toast_msg = "YOSHI ACTIVO EL ORBE LEJANO!";
                    sfx_play_shard();
                }
            }
        }
    }

    if (changed) {
        build_room_layout(r, ws);
    }
    (void)roster;
}

static void render_overworld(const WorldState* ws, const HeroStats roster[NUM_HEROES], const EnemyEntity enemies[]) {
    /* Actualizar scroll suave de camara (BG0 y parallax BG2) */
    REG_BG0HOFS = (uint16_t)ws->cam_x;
    REG_BG0VOFS = (uint16_t)ws->cam_y;
    REG_BG2HOFS = (uint16_t)(ws->cam_x / 2);
    REG_BG2VOFS = (uint16_t)(ws->cam_y / 3);

    gfx_clear_ui_layer();
    /* HUD superior compacto estilo Superstar Saga */
    gfx_draw_box(0, 0, 30, 3);
    gfx_draw_text_opaque(1, 1, room_get_name(ws->current_room));
    gfx_draw_text_opaque(21, 1, "FR:");
    gfx_draw_int(24, 1, ws->total_shards);
    gfx_draw_text_opaque(25, 1, "/5");
    gfx_draw_text_opaque(27, 1, "$");
    gfx_draw_int(28, 1, ws->coins > 99 ? 99 : ws->coins);

    /* Barra inferior contextual */
    gfx_draw_box(0, 16, 30, 4);
    gfx_draw_text_opaque(1, 17, roster[ws->leader].name);
    gfx_draw_text_opaque(8, 17, "HP:");
    gfx_draw_int(11, 17, roster[ws->leader].hp);
    gfx_draw_text_opaque(15, 17, roster[ws->partner].name);
    gfx_draw_text_opaque(22, 17, "HP:");
    gfx_draw_int(25, 17, roster[ws->partner].hp);

    if (ws->toast_timer > 0 && ws->toast_msg) {
        gfx_draw_text_opaque(1, 18, ws->toast_msg);
    } else {
        gfx_draw_text_opaque(1, 18, "A:SALTO R:HAB L:DUO START:MENU");
    }

    gfx_hide_all_sprites();
    int oam = 0;
    RoomId r = ws->current_room;

    /* 1. Portales Dimensionales animados */
    int pframe = (ws->anim_frame / 14) & 1;
    for (int i = 0; i < s_portal_count[r]; i++) {
        int sx = s_portals[r][i].x - ws->cam_x;
        int sy = s_portals[r][i].y - ws->cam_y;
        gfx_set_sprite_16(oam++, sx, sy, OBJ_TILE_PORTAL + pframe * 4, 3, false, 2);
    }

    /* 2. Fragmento de Poder si aun no ha sido recogido en esta dimension */
    if (s_has_shard[r] && r >= ROOM_SMB1 && r <= ROOM_VOID) {
        int dim_idx = (int)r - 1;
        if (!ws->shards_collected[dim_idx]) {
            int bob = ((ws->anim_frame / 10) & 1) ? -2 : 0;
            int sx = s_shard_x[r] - ws->cam_x;
            int sy = s_shard_y[r] - ws->cam_y + bob;
            gfx_set_sprite_16(oam++, sx, sy, OBJ_TILE_SHARD, 2, false, 2);
        }
    }

    /* 3. Cofres del tesoro */
    for (int i = 0; i < MAX_CHESTS_ROOM; i++) {
        if (!s_chests[r][i].active) continue;
        int sx = s_chests[r][i].meta_x * 16 - ws->cam_x;
        int sy = s_chests[r][i].meta_y * 16 - ws->cam_y;
        int tile = OBJ_TILE_CHEST + (s_chests[r][i].opened ? 4 : 0);
        gfx_set_sprite_16(oam++, sx, sy, tile, 2, false, 2);
    }

    /* 4. NPC Maestro Champinon en Nexo Estelar */
    if (s_has_npc[r]) {
        int sx = s_npc_x[r] - ws->cam_x;
        int sy = s_npc_y[r] - ws->cam_y;
        int nframe = (ws->anim_frame / 20) & 1;
        gfx_set_sprite_16(oam++, sx, sy + 20, OBJ_TILE_SHADOW, 0, false, 2);
        gfx_set_sprite_tall(oam++, sx, sy, OBJ_TILE_NPC_BASE + nframe * 8, 0, false, 1);
    }

    /* 5. Enemigos patrullando la sala */
    for (int i = 0; i < s_room_enemy_count[r]; i++) {
        int idx = s_room_enemy_indices[r][i];
        const EnemyEntity* en = &enemies[idx];
        if (en->defeated) continue;
        int sx = en->map_x - ws->cam_x;
        int sy = en->map_y - ws->cam_y;
        int eframe = (ws->anim_frame / 12) & 1;
        bool flip = (en->patrol_dir < 0);
        if (en->is_boss) {
            gfx_set_sprite_32(oam++, sx - 8, sy, gfx_get_enemy_tile(en->type, eframe), 4, flip, 1);
        } else {
            gfx_set_sprite_16(oam++, sx, sy + 20, OBJ_TILE_SHADOW, 0, false, 2);
            gfx_set_sprite_tall(oam++, sx, sy, gfx_get_enemy_tile(en->type, eframe), 2, flip, 1);
        }
    }

    /* 6. Lider y Companero con sombras en el suelo y ordenamiento Y */
    int walk_f = (ws->anim_frame / 8) & 1;
    bool l_act = (ws->player_z > 0 || ws->field_action_timer > 0);
    bool p_act = (ws->partner_z > 0);

    int l_tile = gfx_get_hero_pose_tile(ws->leader, ws->facing, walk_f, l_act);
    int p_tile = gfx_get_hero_pose_tile(ws->partner, ws->partner_facing, walk_f, p_act);

    int lx = ws->player_x - ws->cam_x;
    int ly = ws->player_y - ws->cam_y;
    int px = ws->partner_x - ws->cam_x;
    int py = ws->partner_y - ws->cam_y;

    /* Sombras en el suelo */
    gfx_set_sprite_16(oam++, lx, ly + 20, OBJ_TILE_SHADOW, 0, false, 2);
    gfx_set_sprite_16(oam++, px, py + 20, OBJ_TILE_SHADOW, 0, false, 2);

    if (ws->player_y >= ws->partner_y) {
        gfx_set_sprite_tall(oam++, lx, ly - ws->player_z, l_tile, ws->leader, is_dir_left_mirrored(ws->facing), 1);
        gfx_set_sprite_tall(oam++, px, py - ws->partner_z, p_tile, ws->partner, is_dir_left_mirrored(ws->partner_facing), 1);
    } else {
        gfx_set_sprite_tall(oam++, px, py - ws->partner_z, p_tile, ws->partner, is_dir_left_mirrored(ws->partner_facing), 1);
        gfx_set_sprite_tall(oam++, lx, ly - ws->player_z, l_tile, ws->leader, is_dir_left_mirrored(ws->facing), 1);
    }

    /* 7. Efecto visual de habilidad de campo (Martillo / Rayo / Fuego) */
    if (ws->field_action_timer > 0) {
        int fx = lx + (is_dir_left_mirrored(ws->facing) ? -14 : 14);
        int fy = ly + 10;
        int fxt = OBJ_TILE_FX + ((ws->field_action_timer / 4) & 1) * 4;
        gfx_set_sprite_16(oam++, fx, fy, fxt, 2, false, 0);
    }
}

void overworld_update(WorldState* ws, HeroStats roster[NUM_HEROES], EnemyEntity enemies[], BattleState* bs) {
    if (ws->toast_timer > 0) ws->toast_timer--;
    if (ws->field_action_timer > 0) ws->field_action_timer--;
    ws->anim_frame++;

    RoomId r = ws->current_room;

    /* Abrir menu de pausa / equipo / inventario / insignias con START */
    if (hw_key_hit(KEY_START)) {
        ws->pause_tab = 0;
        ws->pause_cursor = 0;
        ws->state = STATE_PAUSE_MENU;
        sfx_play_menu();
        return;
    }

    /* Rotar duo / lider activo con L */
    if (hw_key_hit(KEY_L)) {
        tandem_cycle_unlocked_duo(ws, roster);
        ws->toast_msg = roster[ws->leader].field_skill_name;
        ws->toast_timer = 110;
        sfx_play_menu();
    }

    /* Habilidad de campo del lider con R */
    if (hw_key_hit(KEY_R)) {
        use_field_skill(ws, roster);
    }

    /* Salto del Lider (A) y del Companero (B) estilo Superstar Saga! */
    if (hw_key_hit(KEY_A)) {
        /* Primero verificar si habla con NPC o abre cofre cercano */
        if (s_has_npc[r]) {
            int dx = ws->player_x - s_npc_x[r];
            int dy = ws->player_y - s_npc_y[r];
            if (dx > -24 && dx < 24 && dy > -24 && dy < 24) {
                for (int h = 0; h < NUM_HEROES; h++) roster[h].hp = roster[h].max_hp;
                ws->team_bp = ws->max_bp;
                if (ws->total_shards == 0) {
                    overworld_open_dialogue(ws, "MAESTRO CHAMPINON",
                        "HP Y BP RESTAURADOS! CRUZA LOS",
                        "PORTALES PARA REUNIR LOS 5",
                        "FRAGMENTOS Y RESCATAR A YOSHI,",
                        "PEACH Y BOWSER DE VORTEXIA!");
                } else if (ws->total_shards < 4) {
                    overworld_open_dialogue(ws, "MAESTRO CHAMPINON",
                        "GRAN AVANCE! USA [L] PARA ROTAR",
                        "HEROE Y [R] PARA SU HABILIDAD:",
                        "MARTILLO, RAYO, LENGUA, PLANEO",
                        "O FUEGO EN ZONAS ANTERIORES!");
                } else {
                    overworld_open_dialogue(ws, "MAESTRO CHAMPINON",
                        "LOS 4 FRAGMENTOS BRILLAN! EL",
                        "PORTAL SUPERIOR DEL VACIO DE",
                        "VORTEXIA ESTA ABIERTO! VE A",
                        "RESTAURAR LA ESTRELLA NUCLEO!");
                }
                return;
            }
        }

        for (int i = 0; i < MAX_CHESTS_ROOM; i++) {
            WorldChest* c = &s_chests[r][i];
            if (c->active && !c->opened) {
                int dx = ws->player_x - (c->meta_x * 16);
                int dy = ws->player_y - (c->meta_y * 16);
                if (dx > -22 && dx < 22 && dy > -22 && dy < 22) {
                    c->opened = true;
                    sfx_play_shard();
                    if (c->item_kind == 3) {
                        BadgeId bg = (BadgeId)c->item_val;
                        ws->badges_owned[bg] = true;
                        roster[ws->leader].badge = bg;
                        ws->toast_msg = badge_get_name(bg);
                        ws->toast_timer = 150;
                        overworld_open_dialogue(ws, "TESORO DIMENSIONAL",
                            "OBTUVISTE UNA RELIQUIA EQUIPABLE!",
                            badge_get_name(bg),
                            badge_get_desc(bg),
                            "EQUIPADA AUTOMATICAMENTE AL LIDER!");
                    }
                    return;
                }
            }
        }

        if (ws->player_z == 0) {
            ws->player_vz = 6;
            sfx_play_jump();
        }
    }

    if (hw_key_hit(KEY_B) && ws->partner_z == 0) {
        ws->partner_vz = 6;
        sfx_play_jump();
    }

    /* Fisica vertical de salto y golpeo de bloques '?' desde abajo */
    if (ws->player_z > 0 || ws->player_vz != 0) {
        ws->player_z += ws->player_vz;
        if ((ws->anim_frame & 1) == 0) {
            /* Peach planea suavemente si mantiene A en el aire */
            if (ws->leader == HERO_PEACH && hw_key_down(KEY_A) && ws->player_vz < 0) {
                ws->player_vz = -1;
            } else {
                ws->player_vz -= 1;
            }
        }
        /* Golpear bloque '?' cercano al saltar */
        if (ws->player_vz > 0) {
            int hx = (ws->player_x + 8) / 16;
            int hy = (ws->player_y + 12) / 16;
            for (int i = 0; i < MAX_BLOCKS_ROOM; i++) {
                WorldBlock* b = &s_blocks[r][i];
                if (b->active && !b->used && b->type == BLK_QUESTION &&
                    b->meta_x == hx && b->meta_y == hy) {
                    b->used = true;
                    build_room_layout(r, ws);
                    sfx_play_coin();
                    if (b->reward_type == 0) {
                        ws->coins += b->reward_val;
                        ws->toast_msg = "+MONEDAS ESTELARES!";
                    } else if (b->reward_type == 1) {
                        ws->inv_mushroom++;
                        ws->toast_msg = "OBTUVISTE UN CHAMPINON!";
                    } else if (b->reward_type == 2) {
                        ws->inv_syrup++;
                        ws->toast_msg = "OBTUVISTE UN JARABE BP!";
                    }
                    ws->toast_timer = 110;
                }
            }
        }
        if (ws->player_z <= 0) {
            ws->player_z = 0;
            ws->player_vz = 0;
        }
    }

    if (ws->partner_z > 0 || ws->partner_vz != 0) {
        ws->partner_z += ws->partner_vz;
        if ((ws->anim_frame & 1) == 0) ws->partner_vz -= 1;
        if (ws->partner_z <= 0) {
            ws->partner_z = 0;
            ws->partner_vz = 0;
        }
    }

    /* Movimiento en 8 direcciones */
    int dx = 0;
    int dy = 0;
    if (hw_key_down(KEY_LEFT))  dx -= 2;
    if (hw_key_down(KEY_RIGHT)) dx += 2;
    if (hw_key_down(KEY_UP))    dy -= 2;
    if (hw_key_down(KEY_DOWN))  dy += 2;

    bool can_float = (ws->leader == HERO_PEACH && ws->player_z > 0);
    if (dx != 0 || dy != 0) {
        ws->facing = dir_from_delta(dx, dy, ws->facing);
        if (can_walk_at(ws->player_x + dx, ws->player_y, can_float)) ws->player_x += dx;
        if (can_walk_at(ws->player_x, ws->player_y + dy, can_float)) ws->player_y += dy;

        /* El companero sigue con suavidad detras del lider */
        int tx = ws->player_x - (dx * 8);
        int ty = ws->player_y - (dy * 8);
        int pdx = 0;
        int pdy = 0;
        if (ws->partner_x < tx - 2) { ws->partner_x += 2; pdx = 1; }
        else if (ws->partner_x > tx + 2) { ws->partner_x -= 2; pdx = -1; }
        if (ws->partner_y < ty - 2) { ws->partner_y += 2; pdy = 1; }
        else if (ws->partner_y > ty + 2) { ws->partner_y -= 2; pdy = -1; }
        if (pdx != 0 || pdy != 0) {
            ws->partner_facing = dir_from_delta(pdx, pdy, ws->facing);
        }
    }

    /* Actualizar camara centrada en el lider dentro de 512x256 */
    ws->cam_x = ws->player_x + 8 - (SCREEN_WIDTH / 2);
    ws->cam_y = ws->player_y + 16 - (SCREEN_HEIGHT / 2);
    if (ws->cam_x < 0) ws->cam_x = 0;
    if (ws->cam_y < 0) ws->cam_y = 0;
    if (ws->cam_x > 512 - SCREEN_WIDTH) ws->cam_x = 512 - SCREEN_WIDTH;
    if (ws->cam_y > 256 - SCREEN_HEIGHT) ws->cam_y = 256 - SCREEN_HEIGHT;

    /* Recoleccion de Fragmento Dimensional y Rescate de Heroes! */
    if (s_has_shard[r] && r >= ROOM_SMB1 && r <= ROOM_VOID) {
        int dim_idx = (int)r - 1;
        if (!ws->shards_collected[dim_idx]) {
            int sdx = ws->player_x - s_shard_x[r];
            int sdy = (ws->player_y + 12) - s_shard_y[r];
            if (sdx > -16 && sdx < 16 && sdy > -16 && sdy < 16) {
                ws->shards_collected[dim_idx] = true;
                ws->total_shards++;
                ws->team_bp = ws->max_bp;
                sfx_play_shard();

                if (r == ROOM_YOSHI && !roster[HERO_YOSHI].unlocked) {
                    roster[HERO_YOSHI].unlocked = true;
                    ws->partner = HERO_YOSHI;
                    overworld_open_dialogue(ws, "YOSHI RESCATADO!",
                        "YOSHI SE UNE AL EQUIPO!",
                        "FRAGMENTO DE CRAYON OBTENIDO!",
                        "USA [L] PARA PONER A YOSHI LIDER",
                        "Y [R] PARA SU LENGUA EXTENSIBLE!");
                    return;
                } else if (r == ROOM_SMW && !roster[HERO_PEACH].unlocked) {
                    roster[HERO_PEACH].unlocked = true;
                    ws->partner = HERO_PEACH;
                    overworld_open_dialogue(ws, "PRINCESA PEACH RESCATADA!",
                        "PEACH SE UNE AL EQUIPO!",
                        "FRAGMENTO DE 16-BIT OBTENIDO!",
                        "CON PEACH DE LIDER MANTEN [A]",
                        "EN EL AIRE PARA PLANEAR BRECHAS!");
                    return;
                } else if (r == ROOM_SMB3 && !roster[HERO_BOWSER].unlocked) {
                    roster[HERO_BOWSER].unlocked = true;
                    ws->partner = HERO_BOWSER;
                    overworld_open_dialogue(ws, "BOWSER RESCATADO!",
                        "BOWSER SE UNE AL EQUIPO!",
                        "FRAGMENTO TEATRAL OBTENIDO!",
                        "USA [R] CON BOWSER PARA DERRETIR",
                        "MUROS DE HIELO EN TODO EL MUNDO!");
                    return;
                } else if (ws->total_shards >= NUM_DIMENSIONS) {
                    ws->state = STATE_VICTORY;
                    sfx_set_bgm(BGM_VICTORY);
                    return;
                } else {
                    overworld_open_dialogue(ws, "FRAGMENTO ESTELAR!",
                        "HAS RECUPERADO UN FRAGMENTO DE",
                        "LA ESTRELLA NUCLEO! BP RESTAURADO",
                        "AL MAXIMO! VUELVE AL PORTAL",
                        "INFERIOR PARA IR AL NEXO!");
                    return;
                }
            }
        }
    }

    /* Portales Dimensionales */
    for (int i = 0; i < s_portal_count[r]; i++) {
        const PortalGate* pg = &s_portals[r][i];
        int pdx = ws->player_x - pg->x;
        int pdy = (ws->player_y + 14) - pg->y;
        if (pdx > -14 && pdx < 14 && pdy > -14 && pdy < 14) {
            if (pg->requires_all_shards && ws->total_shards < 4) {
                ws->player_y += 14;
                overworld_open_dialogue(ws, "SELLO DE VORTEXIA",
                    "ESTE PORTAL EXIGE 4 FRAGMENTOS",
                    "DIMENSIONALES PARA ROMPER EL",
                    "SELLO! EXPLORA LAS 4 DIMENSIONES",
                    "DEL NEXO ESTELAR PRIMERO!");
                return;
            }
            ws->target_room = pg->target_room;
            ws->dest_x = pg->dest_x;
            ws->dest_y = pg->dest_y;
            ws->warp_timer = 32;
            ws->state = STATE_WARP_TRANSITION;
            sfx_play_warp();
            return;
        }
    }

    /* Patrulla y colision con enemigos */
    for (int i = 0; i < s_room_enemy_count[r]; i++) {
        int idx = s_room_enemy_indices[r][i];
        EnemyEntity* en = &enemies[idx];
        if (en->defeated) continue;

        if (!en->is_boss) {
            en->map_x += en->patrol_dir;
            if (en->map_x > en->home_x + 28) en->patrol_dir = -1;
            if (en->map_x < en->home_x - 28) en->patrol_dir = 1;
        }

        int edx = ws->player_x - en->map_x;
        int edy = ws->player_y - en->map_y;
        if (edx > -14 && edx < 14 && edy > -16 && edy < 16) {
            battle_start(ws, roster, bs, idx);
            return;
        }
    }

    render_overworld(ws, roster, enemies);
}
