#include "gba_hw.h"
#include "game_types.h"

/* Periodos exactos PSG GBA: x = 2048 - (131072 / freq_Hz) */
#define N_REST 0
#define N_C3   1046
#define N_D3   1156
#define N_E3   1252
#define N_F3   1297
#define N_G3   1380
#define N_A3   1452
#define N_B3   1518
#define N_C4   1547
#define N_D4   1602
#define N_E4   1650
#define N_F4   1673
#define N_G4   1714
#define N_A4   1750
#define N_B4   1783
#define N_C5   1798
#define N_D5   1825
#define N_E5   1849
#define N_F5   1860
#define N_G5   1881
#define N_A5   1899

static BgmTrack s_track = BGM_NONE;
static int s_tick = 0;
static int s_step = 0;
static int s_sfx_lock = 0;

/* Tema alegre estilo Superstar Saga (32 pasos) */
static const uint16_t kAdvLead[32] = {
    N_E5, N_REST, N_E5, N_C5, N_E5, N_G5, N_REST, N_G4,
    N_C5, N_REST, N_G4, N_E4, N_A4, N_B4, N_A4, N_G4,
    N_E5, N_G5, N_A5, N_F5, N_G5, N_E5, N_C5, N_D5,
    N_B4, N_REST, N_C5, N_E5, N_G5, N_E5, N_C5, N_REST
};
static const uint16_t kAdvBass[32] = {
    N_C3, N_G3, N_E3, N_G3, N_C3, N_G3, N_E3, N_G3,
    N_F3, N_C4, N_A3, N_C4, N_G3, N_D4, N_B3, N_D4,
    N_C3, N_G3, N_F3, N_C4, N_E3, N_B3, N_A3, N_E4,
    N_G3, N_D4, N_G3, N_B3, N_C4, N_G3, N_C3, N_REST
};

/* Tema de Batalla energetico (32 pasos) */
static const uint16_t kBatLead[32] = {
    N_A4, N_C5, N_E5, N_A5, N_G5, N_E5, N_C5, N_E5,
    N_F5, N_A5, N_G5, N_F5, N_E5, N_D5, N_C5, N_B4,
    N_A4, N_C5, N_E5, N_A5, N_G5, N_E5, N_D5, N_C5,
    N_D5, N_F5, N_E5, N_D5, N_C5, N_B4, N_A4, N_E5
};
static const uint16_t kBatBass[32] = {
    N_A3, N_A3, N_E4, N_A3, N_A3, N_A3, N_E4, N_A3,
    N_F3, N_F3, N_C4, N_F3, N_G3, N_G3, N_D4, N_G3,
    N_A3, N_A3, N_E4, N_A3, N_C4, N_C4, N_G4, N_C4,
    N_D3, N_D3, N_A3, N_D3, N_E3, N_E3, N_B3, N_E3
};

/* Tema Jefe Vortexia (32 pasos) */
static const uint16_t kBossLead[32] = {
    N_E4, N_F4, N_G4, N_E4, N_B4, N_A4, N_G4, N_F4,
    N_E4, N_G4, N_B4, N_E5, N_D5, N_C5, N_B4, N_A4,
    N_G4, N_A4, N_B4, N_G4, N_E5, N_D5, N_C5, N_B4,
    N_A4, N_G4, N_F4, N_E4, N_F4, N_G4, N_A4, N_B4
};

void sfx_init(void) {
    REG_SOUNDCNT_X = 0x0080; /* Maestro encendido */
    REG_SOUNDCNT_L = 0xBB77; /* Canales 1, 2 y 4 activos en L/R */
    REG_SOUNDCNT_H = 0x0002; /* PSG 100% */
    s_track = BGM_NONE;
    s_tick = 0;
    s_step = 0;
    s_sfx_lock = 0;
}

void sfx_set_bgm(BgmTrack track) {
    if (s_track == track) return;
    s_track = track;
    s_tick = 0;
    s_step = 0;
}

void sfx_update_frame(void) {
    if (s_sfx_lock > 0) s_sfx_lock--;
    if (s_track == BGM_NONE) return;

    int step_frames = 9;
    if (s_track == BGM_BATTLE || s_track == BGM_BOSS) step_frames = 7;
    if (s_track == BGM_HUB || s_track == BGM_TITLE) step_frames = 11;

    s_tick++;
    if (s_tick < step_frames) return;
    s_tick = 0;

    int idx = s_step & 31;
    s_step++;

    uint16_t lead = N_REST;
    uint16_t bass = N_REST;

    if (s_track == BGM_BATTLE) {
        lead = kBatLead[idx];
        bass = kBatBass[idx];
    } else if (s_track == BGM_BOSS) {
        lead = kBossLead[idx];
        bass = kBatBass[idx];
    } else if (s_track == BGM_VICTORY) {
        lead = kAdvLead[(idx * 2) & 31];
        bass = kAdvBass[idx];
    } else {
        lead = kAdvLead[idx];
        bass = kAdvBass[idx];
    }

    if (s_sfx_lock == 0 && lead != N_REST) {
        REG_SOUND1CNT_L = 0x0000;
        REG_SOUND1CNT_H = 0x6180; /* Duty 50%, volumen suave */
        REG_SOUND1CNT_X = 0x8000 | lead;
    }

    if (bass != N_REST) {
        REG_SOUND2CNT_L = 0x5180; /* Duty 25%, bajo */
        REG_SOUND2CNT_H = 0x8000 | bass;
    }

    /* Percusion suave en canal 4 en tiempos pares */
    if ((idx & 1) == 0) {
        REG_SOUND4CNT_L = 0x4100;
        REG_SOUND4CNT_H = 0x8000 | ((idx & 2) ? 0x0034 : 0x0052);
    }
}

void sfx_play_jump(void) {
    s_sfx_lock = 10;
    REG_SOUND1CNT_L = 0x0056;
    REG_SOUND1CNT_H = 0xF180;
    REG_SOUND1CNT_X = 0x8000 | 1420;
}

void sfx_play_hammer(void) {
    s_sfx_lock = 12;
    REG_SOUND1CNT_L = 0x002C;
    REG_SOUND1CNT_H = 0xF280;
    REG_SOUND1CNT_X = 0x8000 | 1120;
}

void sfx_play_hit(bool excellent) {
    s_sfx_lock = 14;
    REG_SOUND1CNT_L = excellent ? 0x0037 : 0x001C;
    REG_SOUND1CNT_H = 0xF280;
    REG_SOUND1CNT_X = 0x8000 | (excellent ? 1780 : 1240);
}

void sfx_play_coin(void) {
    s_sfx_lock = 12;
    REG_SOUND1CNT_L = 0x0017;
    REG_SOUND1CNT_H = 0xF280;
    REG_SOUND1CNT_X = 0x8000 | N_E5;
}

void sfx_play_warp(void) {
    s_sfx_lock = 18;
    REG_SOUND1CNT_L = 0x0074;
    REG_SOUND1CNT_H = 0xF440;
    REG_SOUND1CNT_X = 0x8000 | 960;
}

void sfx_play_shard(void) {
    s_sfx_lock = 22;
    REG_SOUND1CNT_L = 0x0047;
    REG_SOUND1CNT_H = 0xF780;
    REG_SOUND1CNT_X = 0x8000 | N_G5;
}

void sfx_play_menu(void) {
    s_sfx_lock = 6;
    REG_SOUND1CNT_L = 0x0000;
    REG_SOUND1CNT_H = 0xA180;
    REG_SOUND1CNT_X = 0x8000 | N_C5;
}
