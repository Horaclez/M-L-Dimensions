#include "gba_hw.h"
#include "game_types.h"

static const TandemMove kTandemMoves[NUM_DUOS] = {
    { HERO_MARIO,  HERO_LUIGI,  "SALTO TANDEM",    "LUIGI IMPULSA A MARIO EN PICADA", "A-B-A", 4, 24, { KEY_A, KEY_B, KEY_A } },
    { HERO_MARIO,  HERO_BOWSER, "ALIENTO METEORO", "MARTILLAZO AL CAPARAZON IGNEO",   "B-A-B", 6, 36, { KEY_B, KEY_A, KEY_B } },
    { HERO_MARIO,  HERO_PEACH,  "VALS REAL",       "ONDA DE CORAZONES Y MARTILLO",    "B-A-A", 5, 30, { KEY_B, KEY_A, KEY_A } },
    { HERO_MARIO,  HERO_YOSHI,  "BATEO DE HUEVO",  "MARIO BATEA UN HUEVO EXPLOSIVO",  "B-A-B", 5, 32, { KEY_B, KEY_A, KEY_B } },
    { HERO_LUIGI,  HERO_BOWSER, "CATAPULTA CAOS",  "BOWSER LANZA A LUIGI COMO RAYO",  "A-B-A", 6, 35, { KEY_A, KEY_B, KEY_A } },
    { HERO_LUIGI,  HERO_PEACH,  "TORMENTA RAYO",   "SOMBRILLA CARGADA CON TRUENOS",   "B-A-B", 5, 31, { KEY_B, KEY_A, KEY_B } },
    { HERO_LUIGI,  HERO_YOSHI,  "REBOTE PASTEL",   "SALTO ELASTICO CON LENGUETAZO",    "A-B-B", 4, 28, { KEY_A, KEY_B, KEY_B } },
    { HERO_BOWSER, HERO_PEACH,  "ESCUDO MAGICO",   "CAPARAZON CON AURA DE ESTRELLAS", "B-A-A", 7, 40, { KEY_B, KEY_A, KEY_A } },
    { HERO_BOWSER, HERO_YOSHI,  "BOMBA JURASICA",  "LLUVIA DE HUEVOS Y LLAMARADAS",   "A-B-A", 6, 37, { KEY_A, KEY_B, KEY_A } },
    { HERO_PEACH,  HERO_YOSHI,  "LLUVIA ESTELAR",  "DESTELLOS DE CRAYON Y ESTRELLAS", "A-B-A", 5, 33, { KEY_A, KEY_B, KEY_A } }
};

void tandem_init_roster(HeroStats roster[NUM_HEROES]) {
    roster[HERO_MARIO]  = (HeroStats){ HERO_MARIO,  "MARIO",  "EQUILIBRADO", "MARTILLO (ROMPE ROCAS)",   true,  1, 0, 30, 40, 40, 14, 10, 12, BADGE_NONE, 0 };
    roster[HERO_LUIGI]  = (HeroStats){ HERO_LUIGI,  "LUIGI",  "SALTO/RAYO",  "RAYO (ACTIVA ORBES)",      true,  1, 0, 30, 44, 44, 12, 12, 11, BADGE_NONE, 1 };
    roster[HERO_YOSHI]  = (HeroStats){ HERO_YOSHI,  "YOSHI",  "VELOZ/HUEVO", "LENGUA (ALCANZA LEJOS)",   false, 2, 0, 45, 48, 48, 16, 10, 16, BADGE_NONE, 4 };
    roster[HERO_PEACH]  = (HeroStats){ HERO_PEACH,  "PEACH",  "MAGIA/CURA",  "SOMBRILLA (PLANEA BRECHAS)",false, 3, 0, 60, 50, 50, 17, 13, 15, BADGE_NONE, 3 };
    roster[HERO_BOWSER] = (HeroStats){ HERO_BOWSER, "BOWSER", "TANQUE/FUEGO","FUEGO (DERRITE HIELO)",    false, 4, 0, 80, 72, 72, 22, 16, 10, BADGE_NONE, 2 };
}

const TandemMove* tandem_get_move(HeroId leader, HeroId partner) {
    for (int i = 0; i < NUM_DUOS; i++) {
        if ((kTandemMoves[i].leader == leader && kTandemMoves[i].partner == partner) ||
            (kTandemMoves[i].leader == partner && kTandemMoves[i].partner == leader)) {
            return &kTandemMoves[i];
        }
    }
    return &kTandemMoves[0];
}

void tandem_cycle_unlocked_duo(WorldState* ws, const HeroStats roster[NUM_HEROES]) {
    /* Busca el siguiente par de heroes desbloqueados */
    int start = (ws->duo_index + 1) % NUM_DUOS;
    for (int offset = 0; offset < NUM_DUOS; offset++) {
        int idx = (start + offset) % NUM_DUOS;
        HeroId l = kTandemMoves[idx].leader;
        HeroId p = kTandemMoves[idx].partner;
        if (roster[l].unlocked && roster[p].unlocked) {
            /* Si el mismo par ya estaba activo, alterna lider <-> companero */
            if (idx == ws->duo_index) {
                HeroId tmp = ws->leader;
                ws->leader = ws->partner;
                ws->partner = tmp;
            } else {
                ws->duo_index = idx;
                ws->leader = l;
                ws->partner = p;
            }
            return;
        }
    }
    /* Si solo hay 2 heroes, intercambia lider y companero */
    HeroId tmp = ws->leader;
    ws->leader = ws->partner;
    ws->partner = tmp;
}

const char* room_get_name(RoomId room) {
    switch (room) {
        case ROOM_HUB:   return "NEXO ESTELAR";
        case ROOM_SMB1:  return "DIM 1: MARIO BROS 8B";
        case ROOM_SMB3:  return "DIM 2: MARIO 3 TEATRO";
        case ROOM_SMW:   return "DIM 3: MARIO WORLD 16B";
        case ROOM_YOSHI: return "DIM 4: YOSHI CRAYON";
        case ROOM_VOID:  return "DIM 5: VACIO VORTEXIA";
        default:         return "ZONA DESCONOCIDA";
    }
}

const char* room_get_subtitle(RoomId room) {
    switch (room) {
        case ROOM_HUB:   return "BASE CENTRAL DE PORTALES";
        case ROOM_SMB1:  return "PRADERA 8-BIT CLASICA";
        case ROOM_SMB3:  return "ESCENARIO TEATRAL NES";
        case ROOM_SMW:   return "COLINAS DINOSAURIO 16B";
        case ROOM_YOSHI: return "ISLA PASTEL DE CRAYON";
        case ROOM_VOID:  return "FORTALEZA DE VORTEXIA";
        default:         return "";
    }
}

const char* badge_get_name(BadgeId badge) {
    switch (badge) {
        case BADGE_STAR_8BIT:    return "INSIGNIA 8-BIT";
        case BADGE_HAMMER_GLOVE: return "GUANTE MARTILLO";
        case BADGE_SHELL_GUARD:  return "ESCUDO CAPARAZON";
        case BADGE_WING_BOOTS:   return "BOTAS ALADAS";
        default:                 return "NINGUNA";
    }
}

const char* badge_get_desc(BadgeId badge) {
    switch (badge) {
        case BADGE_STAR_8BIT:    return "+1 BP AL DAR EXCELENTE";
        case BADGE_HAMMER_GLOVE: return "AUMENTA +4 POW";
        case BADGE_SHELL_GUARD:  return "AUMENTA +4 DEF";
        case BADGE_WING_BOOTS:   return "+4 SPD Y CONTRAATAQUE";
        default:                 return "SIN EFECTO EQUIPADO";
    }
}

int hero_calc_pow(const HeroStats* h) {
    return h->pow + (h->badge == BADGE_HAMMER_GLOVE ? 4 : 0);
}

int hero_calc_def(const HeroStats* h) {
    return h->def + (h->badge == BADGE_SHELL_GUARD ? 4 : 0);
}

int hero_calc_spd(const HeroStats* h) {
    return h->spd + (h->badge == BADGE_WING_BOOTS ? 4 : 0);
}
