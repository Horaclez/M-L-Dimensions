#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#define NUM_ROOMS          6   /* 0: Nexo Estelar + 1..5: Las 5 Dimensiones */
#define NUM_DIMENSIONS     5
#define NUM_HEROES         5
#define NUM_DIRECTIONS     8
#define NUM_DUOS          10
#define MAX_ENEMIES_ROOM   3
#define MAX_BLOCKS_ROOM    6
#define MAX_CHESTS_ROOM    3
#define MAP_META_W        32   /* 32 x 16 = 512 px de ancho por sala */
#define MAP_META_H        16   /* 16 x 16 = 256 px de alto por sala */

/* Tiles en OBJ VRAM (1D mapping) */
#define OBJ_TILE_HERO_BASE    0    /* 5 heroes * 10 poses * 8 tiles = 400 tiles */
#define OBJ_TILE_ENEMY_BASE   400  /* 4 enemigos * 2 frames * 8 tiles = 64 tiles */
#define OBJ_TILE_BOSS_BASE    464  /* Vortexia 32x32 * 2 frames * 16 tiles = 32 tiles */
#define OBJ_TILE_NPC_BASE     496  /* Maestro Champinon 16x32 * 2 frames = 16 tiles */
#define OBJ_TILE_SHADOW       512  /* Sombra ovalada 16x16 (4 tiles) */
#define OBJ_TILE_SHARD        516  /* Fragmento Estelar 16x16 (4 tiles) */
#define OBJ_TILE_PORTAL       520  /* Portal Dimensional 16x16 * 2 frames (8 tiles) */
#define OBJ_TILE_CHEST        528  /* Cofre cerrado/abierto 16x16 * 2 (8 tiles) */
#define OBJ_TILE_FX           536  /* Estrella impacto / Fuego / Martillo 16x16 * 2 (8 tiles) */

typedef enum {
    ROOM_HUB   = 0,  /* Nexo Estelar (Base central) */
    ROOM_SMB1  = 1,  /* Dim 1: Super Mario Bros (NES 8-bit) */
    ROOM_SMB3  = 2,  /* Dim 2: Super Mario Bros 3 (NES Teatro) */
    ROOM_SMW   = 3,  /* Dim 3: Super Mario World (SNES 16-bit) */
    ROOM_YOSHI = 4,  /* Dim 4: Yoshi's Island (Crayon Pastel) */
    ROOM_VOID  = 5   /* Dim 5: Vacio de Vortexia (Final) */
} RoomId;

typedef enum {
    DIM_SMB1  = 0,
    DIM_SMB3  = 1,
    DIM_SMW   = 2,
    DIM_YOSHI = 3,
    DIM_VOID  = 4
} DimensionId;

typedef enum {
    HERO_MARIO  = 0,
    HERO_LUIGI  = 1,
    HERO_BOWSER = 2,
    HERO_PEACH  = 3,
    HERO_YOSHI  = 4
} HeroId;

typedef enum {
    DIR_DOWN       = 0,
    DIR_UP         = 1,
    DIR_RIGHT      = 2,
    DIR_LEFT       = 3,
    DIR_DOWN_RIGHT = 4,
    DIR_DOWN_LEFT  = 5,
    DIR_UP_RIGHT   = 6,
    DIR_UP_LEFT    = 7
} Direction;

typedef enum {
    STATE_TITLE = 0,
    STATE_INTRO_CUTSCENE,
    STATE_OVERWORLD,
    STATE_DIALOGUE,
    STATE_WARP_TRANSITION,
    STATE_BATTLE,
    STATE_LEVELUP,
    STATE_PAUSE_MENU,
    STATE_VICTORY
} GameState;

typedef enum {
    BADGE_NONE = 0,
    BADGE_STAR_8BIT,     /* +1 BP al acertar Excelente */
    BADGE_HAMMER_GLOVE,  /* +4 POW */
    BADGE_SHELL_GUARD,   /* +4 DEF */
    BADGE_WING_BOOTS,    /* +4 SPD y mas dano de contraataque */
    BADGE_COUNT
} BadgeId;

typedef struct {
    HeroId id;
    const char* name;
    const char* role;
    const char* field_skill_name;
    bool unlocked;
    int level;
    int exp;
    int next_exp;
    int hp;
    int max_hp;
    int pow;
    int def;
    int spd;
    BadgeId badge;
    uint8_t pal_bank;
} HeroStats;

typedef struct {
    HeroId leader;
    HeroId partner;
    const char* move_name;
    const char* desc;
    const char* prompt_seq;
    int bp_cost;
    int base_power;
    uint16_t seq_keys[3];
} TandemMove;

typedef enum {
    ETYPE_GOOMBA = 0,
    ETYPE_KOOPA  = 1,
    ETYPE_REX    = 2,
    ETYPE_SHYGUY = 3,
    ETYPE_BOSS   = 4
} EnemyType;

typedef struct {
    const char* name;
    EnemyType type;
    RoomId room;
    int hp;
    int max_hp;
    int pow;
    int def;
    int exp_reward;
    int coin_reward;
    bool is_boss;
    bool defeated;
    int map_x;
    int map_y;
    int home_x;
    int patrol_dir;
} EnemyEntity;

typedef enum {
    BLK_QUESTION = 0, /* Bloque ? golpeable saltando desde abajo */
    BLK_BOULDER  = 1, /* Roca agrietada (rompe Mario Martillo o Bowser) */
    BLK_ICE      = 2, /* Muro de hielo (derrite Bowser Aliento Fuego) */
    BLK_SWITCH   = 3  /* Orbe lejano (activa Luigi Rayo o Yoshi Lengua) */
} InteractBlockType;

typedef struct {
    bool active;
    bool used;
    InteractBlockType type;
    int meta_x;
    int meta_y;
    int bump_timer;
    int reward_type; /* 0: Monedas, 1: Champinon, 2: Jarabe, 3: Insignia, 4: Atajo */
    int reward_val;
} WorldBlock;

typedef struct {
    bool active;
    bool opened;
    int meta_x;
    int meta_y;
    int item_kind; /* 0: Super Champinon, 1: Super Jarabe, 2: Champinon Vida, 3: Insignia */
    int item_val;
} WorldChest;

typedef struct {
    int x;
    int y;
    RoomId target_room;
    int dest_x;
    int dest_y;
    const char* label;
    bool requires_all_shards;
} PortalGate;

typedef enum {
    BPHASE_INTRO = 0,
    BPHASE_MENU,
    BPHASE_ITEM_SUBMENU,
    BPHASE_PLAYER_APPROACH,
    BPHASE_PLAYER_TIMING,
    BPHASE_PLAYER_RESULT,
    BPHASE_ENEMY_APPROACH,
    BPHASE_ENEMY_DODGE,
    BPHASE_ENEMY_RESULT,
    BPHASE_VICTORY,
    BPHASE_DEFEAT
} BattlePhase;

typedef struct {
    int enemy_idx;
    int menu_cursor;      /* 0: Solo, 1: Tandem, 2: Objetos, 3: Cambiar Duo */
    int item_cursor;
    int active_actor;     /* 0: Lider (A), 1: Companero (B) */
    BattlePhase phase;
    int timer;
    int timing_cursor;    /* 0..64 */
    int timing_hits;      /* 0..3 */
    int timing_step;      /* 0..2 */
    bool is_tandem;
    bool dodge_a_ok;
    bool dodge_b_ok;
    int dodge_target;     /* 0: Lider, 1: Companero, 2: Ambos */
    int last_damage;
    int popup_x;
    int popup_y;
    int popup_timer;
    const char* banner_text;
    const char* sub_text;
} BattleState;

typedef struct {
    GameState state;
    GameState return_state;
    RoomId current_room;
    RoomId target_room;
    int dest_x;
    int dest_y;
    int warp_timer;

    HeroId leader;
    HeroId partner;
    int duo_index;

    int team_bp;
    int max_bp;
    int coins;
    int star_beans;

    /* Inventario de consumibles */
    int inv_mushroom;       /* +25 HP */
    int inv_super_mushroom; /* +55 HP */
    int inv_syrup;          /* +12 BP */
    int inv_life_shroom;    /* Revive +50% HP */
    int inv_red_pepper;     /* +5 POW temporal */
    bool badges_owned[BADGE_COUNT];

    /* Fisica en mapa (coordenadas en pixeles dentro de 512x256) */
    int player_x;
    int player_y;
    int player_z;
    int player_vz;
    int partner_x;
    int partner_y;
    int partner_z;
    int partner_vz;
    Direction facing;
    Direction partner_facing;
    int anim_frame;
    int field_action_timer;
    int cam_x;
    int cam_y;

    /* Progreso de historia y Metroidvania */
    int story_stage; /* 0: Intro hecha, 1: Hablo con Maestro, 2: Yoshi rescatado, etc. */
    bool shards_collected[NUM_DIMENSIONS];
    int total_shards;
    int defeated_count;

    /* Sistema de dialogos */
    const char* dlg_speaker;
    const char* dlg_lines[4];
    int dlg_page;
    int dlg_total_pages;

    /* Subida de nivel */
    int levelup_hero_idx;
    int levelup_roulette;
    bool levelup_stopped;
    int levelup_bonus;

    /* Pausa / Inventario */
    int pause_tab;    /* 0: Equipo/Stats, 1: Objetos, 2: Insignias, 3: Mapa/Guia */
    int pause_cursor;

    const char* toast_msg;
    int toast_timer;
} WorldState;

/* Subsistema Grafico (src/graphics_data.c) */
void gfx_init_system(void);
void gfx_apply_room_theme(RoomId room);
void gfx_clear_ui_layer(void);
void gfx_draw_text(int tx, int ty, const char* str);
void gfx_draw_text_opaque(int tx, int ty, const char* str);
void gfx_draw_int(int tx, int ty, int val);
void gfx_draw_box(int tx, int ty, int w, int h);
void gfx_draw_hp_bar(int tx, int ty, int cur, int max);
void gfx_hide_all_sprites(void);
void gfx_set_sprite_tall(int oam_idx, int x, int y, int tile_id, int pal_bank, bool hflip, int prio);
void gfx_set_sprite_16(int oam_idx, int x, int y, int tile_id, int pal_bank, bool hflip, int prio);
void gfx_set_sprite_32(int oam_idx, int x, int y, int tile_id, int pal_bank, bool hflip, int prio);
int  gfx_get_hero_pose_tile(HeroId hero, Direction dir, int frame, bool action_pose);
int  gfx_get_enemy_tile(EnemyType type, int frame);

/* Subsistema de Heroes y Duos Tandem (src/tandem_system.c) */
void tandem_init_roster(HeroStats roster[NUM_HEROES]);
const TandemMove* tandem_get_move(HeroId leader, HeroId partner);
void tandem_cycle_unlocked_duo(WorldState* ws, const HeroStats roster[NUM_HEROES]);
const char* room_get_name(RoomId room);
const char* room_get_subtitle(RoomId room);
const char* badge_get_name(BadgeId badge);
const char* badge_get_desc(BadgeId badge);
int hero_calc_pow(const HeroStats* h);
int hero_calc_def(const HeroStats* h);
int hero_calc_spd(const HeroStats* h);

/* Subsistema de Audio PSG 4 Canales (src/sound.c) */
typedef enum {
    BGM_NONE = 0,
    BGM_TITLE,
    BGM_HUB,
    BGM_ADVENTURE,
    BGM_BATTLE,
    BGM_BOSS,
    BGM_VICTORY
} BgmTrack;

void sfx_init(void);
void sfx_set_bgm(BgmTrack track);
void sfx_update_frame(void);
void sfx_play_jump(void);
void sfx_play_hammer(void);
void sfx_play_hit(bool excellent);
void sfx_play_coin(void);
void sfx_play_warp(void);
void sfx_play_shard(void);
void sfx_play_menu(void);

/* Subsistema de Exploracion Metroidvania (src/overworld.c) */
void overworld_init(WorldState* ws, HeroStats roster[NUM_HEROES], EnemyEntity enemies[]);
void overworld_enter_room(WorldState* ws, RoomId room, int spawn_x, int spawn_y);
void overworld_render(const WorldState* ws, const HeroStats roster[NUM_HEROES], const EnemyEntity enemies[]);
void overworld_update(WorldState* ws, HeroStats roster[NUM_HEROES], EnemyEntity enemies[], BattleState* bs);
void overworld_open_dialogue(WorldState* ws, const char* speaker, const char* l0, const char* l1, const char* l2, const char* l3);

/* Subsistema de Batalla Superstar Saga (src/battle_engine.c) */
void battle_start(WorldState* ws, HeroStats roster[NUM_HEROES], BattleState* bs, int enemy_idx);
void battle_update_and_render(WorldState* ws, HeroStats roster[NUM_HEROES], EnemyEntity enemies[], BattleState* bs);

#endif /* GAME_TYPES_H */
