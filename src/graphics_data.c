#include "gba_hw.h"
#include "game_types.h"

/* =========================================================================
 * HARDWARE TILE & SPRITE ENGINE (GBA MODE 0)
 * - BG0 (CBB 0, SBB 28..29): Mapa 64x32 tiles (32x16 metatiles de 16x16 px)
 * - BG1 (CBB 1, SBB 30):     Capa fija de UI, ventanas 9-slice y texto
 * - BG2 (CBB 2, SBB 31):     Fondo parallax lejano (nubes / colinas / grietas)
 * - OBJ VRAM (1D):           Sprites 16x32, 32x32 y 16x16 en 8 direcciones
 * ========================================================================= */

static void write_tile_4bpp(volatile uint32_t* cbb, int tile_idx, const uint8_t rows[8][8]) {
    volatile uint32_t* dst = cbb + (tile_idx * 8);
    for (int y = 0; y < 8; y++) {
        uint32_t packed = 0;
        for (int x = 0; x < 8; x++) {
            packed |= ((uint32_t)(rows[y][x] & 0xF)) << (x * 4);
        }
        dst[y] = packed;
    }
}

static void write_sprite_16x16(volatile uint32_t* obj_vram, int base_tile, const uint8_t px[16][16]) {
    for (int ty = 0; ty < 2; ty++) {
        for (int tx = 0; tx < 2; tx++) {
            uint8_t sub[8][8];
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    sub[y][x] = px[ty * 8 + y][tx * 8 + x];
            write_tile_4bpp(obj_vram, base_tile + ty * 2 + tx, sub);
        }
    }
}

static void write_sprite_16x32(volatile uint32_t* obj_vram, int base_tile, const uint8_t px[32][16]) {
    for (int ty = 0; ty < 4; ty++) {
        for (int tx = 0; tx < 2; tx++) {
            uint8_t sub[8][8];
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    sub[y][x] = px[ty * 8 + y][tx * 8 + x];
            write_tile_4bpp(obj_vram, base_tile + ty * 2 + tx, sub);
        }
    }
}

static void write_sprite_32x32(volatile uint32_t* obj_vram, int base_tile, const uint8_t px[32][32]) {
    for (int ty = 0; ty < 4; ty++) {
        for (int tx = 0; tx < 4; tx++) {
            uint8_t sub[8][8];
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    sub[y][x] = px[ty * 8 + y][tx * 8 + x];
            write_tile_4bpp(obj_vram, base_tile + ty * 4 + tx, sub);
        }
    }
}

/* Fuente bitmap 5x7 nitida para ASCII 32..95 */
static const uint8_t kFont5x7[64][7] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* '!' */
    {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00}, /* '"' */
    {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00}, /* '#' */
    {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, /* '$' */
    {0x19,0x19,0x02,0x04,0x08,0x13,0x13}, /* '%' */
    {0x08,0x14,0x14,0x08,0x15,0x12,0x0D}, /* '&' */
    {0x04,0x04,0x00,0x00,0x00,0x00,0x00}, /* ''' */
    {0x02,0x04,0x08,0x08,0x08,0x04,0x02}, /* '(' */
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08}, /* ')' */
    {0x00,0x0A,0x04,0x1F,0x04,0x0A,0x00}, /* '*' */
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, /* '+' */
    {0x00,0x00,0x00,0x00,0x04,0x04,0x08}, /* ',' */
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, /* '-' */
    {0x00,0x00,0x00,0x00,0x00,0x06,0x06}, /* '.' */
    {0x01,0x01,0x02,0x04,0x08,0x10,0x10}, /* '/' */
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* '0' */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* '1' */
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, /* '2' */
    {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, /* '3' */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* '4' */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* '5' */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* '6' */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* '7' */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* '8' */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* '9' */
    {0x00,0x06,0x06,0x00,0x06,0x06,0x00}, /* ':' */
    {0x00,0x06,0x06,0x00,0x06,0x04,0x08}, /* ';' */
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, /* '<' */
    {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, /* '=' */
    {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, /* '>' */
    {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, /* '?' */
    {0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}, /* '@' */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* 'A' */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* 'B' */
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* 'C' */
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, /* 'D' */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* 'E' */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* 'F' */
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* 'G' */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* 'H' */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* 'I' */
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, /* 'J' */
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* 'K' */
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* 'L' */
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* 'M' */
    {0x11,0x11,0x19,0x15,0x13,0x11,0x11}, /* 'N' */
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* 'O' */
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* 'P' */
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* 'Q' */
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* 'R' */
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* 'S' */
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* 'T' */
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* 'U' */
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* 'V' */
    {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, /* 'W' */
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* 'X' */
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* 'Y' */
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* 'Z' */
    {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, /* '[' */
    {0x10,0x10,0x08,0x04,0x02,0x01,0x01}, /* '\' */
    {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, /* ']' */
    {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, /* '^' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}  /* '_' */
};

/* Construye fuente opaca (tiles 0..63), fuente transparente (tiles 80..143)
 * y marco RPG 9-slice estilo Superstar Saga (tiles 64..75) en CBB 1 */
static void build_ui_tiles(void) {
    volatile uint32_t* cbb1 = CHAR_BLOCK_PTR(1);
    uint8_t glyph[8][8];

    for (int opaque = 0; opaque <= 1; opaque++) {
        int base = opaque ? 0 : 80;
        uint8_t bg_idx = opaque ? 13 : 0;

        for (int ch = 0; ch < 64; ch++) {
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    glyph[y][x] = bg_idx;

            for (int y = 0; y < 7; y++) {
                uint8_t row = kFont5x7[ch][y];
                for (int x = 0; x < 5; x++) {
                    if (row & (1 << (4 - x))) {
                        if (y + 1 < 8) glyph[y + 1][x + 1] = 14;
                        if (x + 2 < 8) glyph[y][x + 2] = 14;
                    }
                }
            }
            for (int y = 0; y < 7; y++) {
                uint8_t row = kFont5x7[ch][y];
                for (int x = 0; x < 5; x++) {
                    if (row & (1 << (4 - x))) {
                        glyph[y][x + 1] = 15;
                    }
                }
            }
            write_tile_4bpp(cbb1, base + ch, glyph);
        }
    }

    /* Marco 9-slice estilo Mario & Luigi: Superstar Saga (tiles 64..72)
     * 64: TL, 65: Top, 66: TR, 67: Left, 68: Fill, 69: Right, 70: BL, 71: Bottom, 72: BR */
    for (int piece = 0; piece < 9; piece++) {
        int py_zone = piece / 3; /* 0: top, 1: mid, 2: bot */
        int px_zone = piece % 3; /* 0: left, 1: mid, 2: right */
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                uint8_t c = 13; /* Interior azul marino solido */

                bool is_top    = (py_zone == 0 && y < 4);
                bool is_bottom = (py_zone == 2 && y >= 4);
                bool is_left   = (px_zone == 0 && x < 4);
                bool is_right  = (px_zone == 2 && x >= 4);

                if (is_top || is_bottom || is_left || is_right) {
                    c = 11; /* Borde crema dorado */
                    if ((py_zone == 0 && y == 0) || (py_zone == 2 && y == 7) ||
                        (px_zone == 0 && x == 0) || (px_zone == 2 && x == 7)) {
                        c = 4; /* Contorno oscuro exterior */
                    } else if ((py_zone == 0 && y == 3) || (py_zone == 2 && y == 4) ||
                               (px_zone == 0 && x == 3) || (px_zone == 2 && x == 4)) {
                        c = 12; /* Bisel interior */
                    }
                }

                /* Esquinas redondeadas limpias */
                if (py_zone == 0 && px_zone == 0 && x + y < 2) c = 0;
                if (py_zone == 0 && px_zone == 2 && (7 - x) + y < 2) c = 0;
                if (py_zone == 2 && px_zone == 0 && x + (7 - y) < 2) c = 0;
                if (py_zone == 2 && px_zone == 2 && (7 - x) + (7 - y) < 2) c = 0;

                glyph[y][x] = c;
            }
        }
        write_tile_4bpp(cbb1, 64 + piece, glyph);
    }

    /* Barra de HP/BP (73: vacia, 74: llena verde/oro, 75: llena roja) */
    for (int b = 0; b < 3; b++) {
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                if (y == 2 || y == 5) glyph[y][x] = 11;
                else if (y == 3 || y == 4) glyph[y][x] = (b == 0) ? 4 : ((b == 1) ? 7 : 8);
                else glyph[y][x] = 13;
            }
        }
        write_tile_4bpp(cbb1, 73 + b, glyph);
    }
}

/* =========================================================================
 * METATILES DE ENTORNO 16x16 (14 tipos x 4 tiles = tiles 0..55 en CBB 0)
 * ========================================================================= */
static void write_metatile_16(int meta_id, const uint8_t px[16][16]) {
    volatile uint32_t* cbb0 = CHAR_BLOCK_PTR(0);
    int base = meta_id * 4;
    for (int ty = 0; ty < 2; ty++) {
        for (int tx = 0; tx < 2; tx++) {
            uint8_t sub[8][8];
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    sub[y][x] = px[ty * 8 + y][tx * 8 + x];
            write_tile_4bpp(cbb0, base + ty * 2 + tx, sub);
        }
    }
}

static void build_environment_metatiles(RoomId room) {
    uint8_t m[16][16];

    /* 0: Suelo principal con detalle organico por dimension */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            uint8_t c = 1;
            if (room == ROOM_SMB3) {
                c = (((x / 8) + (y / 8)) % 2 == 0) ? 1 : 2;
            } else if (room == ROOM_YOSHI) {
                c = ((x * 5 + y * 3) % 7 == 0) ? 2 : 1;
            } else if (room == ROOM_VOID) {
                c = ((x == 0 && y % 4 == 0) || (y == 0 && x % 4 == 0)) ? 2 : 1;
            } else {
                /* Brizna de cesped / textura */
                if ((y == 4 && (x == 3 || x == 4)) || (y == 11 && (x == 10 || x == 11)) ||
                    (y == 3 && x == 4) || (y == 10 && x == 11)) {
                    c = 2;
                }
            }
            m[y][x] = c;
        }
    }
    write_metatile_16(0, m);

    /* 1: Camino de tierra / piedra */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            uint8_t c = 3;
            if ((x == 2 && y == 3) || (x == 12 && y == 11) || (x == 7 && y == 13)) c = 2;
            if (x == 0 || y == 0) c = 2;
            m[y][x] = c;
        }
    }
    write_metatile_16(1, m);

    /* 2: Muro de ladrillo / piedra 3D con bisel y mortero */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            bool mortar = (y == 0 || y == 7 || y == 8 || y == 15 ||
                           (y < 8 && (x == 0 || x == 7 || x == 8 || x == 15)) ||
                           (y >= 8 && (x == 3 || x == 4 || x == 11 || x == 12)));
            bool highlight = (y == 1 || y == 9 ||
                              (y < 7 && (x == 1 || x == 9)) ||
                              (y > 8 && y < 15 && (x == 5 || x == 13)));
            m[y][x] = mortar ? 4 : (highlight ? 6 : 5);
        }
    }
    write_metatile_16(2, m);

    /* 3: Agua / Abismo dimensional */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            bool wave = ((y == 3 || y == 11) && ((x + y) % 5 < 2));
            m[y][x] = wave ? 9 : 10;
        }
    }
    write_metatile_16(3, m);

    /* 4: Bloque '?' dorado clasico */
    static const uint8_t kQPattern[16][16] = {
        {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4},
        {4,6,6,6,6,6,6,6,6,6,6,6,6,6,6,4},
        {4,6,4,7,7,7,7,7,7,7,7,7,7,4,8,4},
        {4,6,7,7,7,6,6,6,6,6,7,7,7,7,8,4},
        {4,6,7,7,6,6,4,4,4,6,6,7,7,7,8,4},
        {4,6,7,7,6,4,8,8,8,4,6,7,7,7,8,4},
        {4,6,7,7,7,7,7,7,6,4,6,7,7,7,8,4},
        {4,6,7,7,7,7,6,6,4,8,7,7,7,7,8,4},
        {4,6,7,7,7,7,6,4,8,7,7,7,7,7,8,4},
        {4,6,7,7,7,7,6,4,8,7,7,7,7,7,8,4},
        {4,6,7,7,7,7,7,7,7,7,7,7,7,7,8,4},
        {4,6,7,7,7,7,6,6,4,7,7,7,7,7,8,4},
        {4,6,7,7,7,7,6,4,8,7,7,7,7,7,8,4},
        {4,6,4,7,7,7,7,7,7,7,7,7,7,4,8,4},
        {4,8,8,8,8,8,8,8,8,8,8,8,8,8,8,4},
        {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4}
    };
    write_metatile_16(4, kQPattern);

    /* 5: Bloque usado metalico */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            if (x == 0 || y == 0 || x == 15 || y == 15) m[y][x] = 4;
            else if (x == 1 || y == 1) m[y][x] = 3;
            else if ((x == 3 || x == 12) && (y == 3 || y == 12)) m[y][x] = 4;
            else m[y][x] = 8;
        }
    }
    write_metatile_16(5, m);

    /* 6: Roca agrietada (rompible con Martillo de Mario / Bowser) */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int dx = x - 7;
            int dy = y - 8;
            int d2 = dx * dx + dy * dy;
            if (d2 > 54) m[y][x] = 1;
            else if (d2 > 42) m[y][x] = 4;
            else if ((x == y && x > 4 && x < 12) || (x + y == 15 && x > 5 && x < 11)) m[y][x] = 4;
            else if (y < 6 && x < 9) m[y][x] = 6;
            else m[y][x] = 8;
        }
    }
    write_metatile_16(6, m);

    /* 7: Muro de hielo cristalino (derretible con Fuego de Bowser) */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            if (x == 0 || y == 0 || x == 15 || y == 15) m[y][x] = 4;
            else if ((x + y == 5) || (x + y == 6) || (x + y == 14)) m[y][x] = 15;
            else if (x < 8 && y < 8) m[y][x] = 9;
            else m[y][x] = 10;
        }
    }
    write_metatile_16(7, m);

    /* 8: Orbe Interruptor (activable con Rayo Luigi / Lengua Yoshi) */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int dx = x - 7;
            int dy = y - 7;
            int d2 = dx * dx + dy * dy;
            if (d2 > 48) m[y][x] = 10;
            else if (d2 > 34) m[y][x] = 4;
            else if (d2 <= 6) m[y][x] = 15;
            else m[y][x] = 7;
        }
    }
    write_metatile_16(8, m);

    /* 9: Puente energetico activado */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            if (y == 0 || y == 15) m[y][x] = 4;
            else if (y == 1 || y == 14) m[y][x] = 7;
            else if (x == 0 || x == 8) m[y][x] = 8;
            else m[y][x] = 6;
        }
    }
    write_metatile_16(9, m);

    /* 10: Pilar / Columna Dimensional */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            if (x < 2 || x > 13) m[y][x] = 1;
            else if (x == 2 || x == 13 || y == 0 || y == 15) m[y][x] = 4;
            else if (x == 5 || x == 10) m[y][x] = 8;
            else if (x < 6) m[y][x] = 15;
            else m[y][x] = 11;
        }
    }
    write_metatile_16(10, m);

    /* 11: Flores / Estrellas decorativas sobre suelo */
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            m[y][x] = 1;
    m[4][5] = 7; m[5][4] = 7; m[5][6] = 7; m[6][5] = 7; m[5][5] = 15;
    m[10][11] = 6; m[11][10] = 6; m[11][12] = 6; m[12][11] = 6; m[11][11] = 15;
    write_metatile_16(11, m);

    /* 12: Pedestal de Portal / Fragmento */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int dx = x - 7;
            int dy = y - 7;
            int d2 = dx * dx + dy * dy;
            if (d2 > 56) m[y][x] = 3;
            else if (d2 > 42) m[y][x] = 4;
            else if (d2 > 22) m[y][x] = 9;
            else m[y][x] = 15;
        }
    }
    write_metatile_16(12, m);
}

/* Fondo Parallax BG2 (CBB 2, SBB 31): Nubes y silueta de colinas */
static void build_parallax_backdrop(void) {
    volatile uint32_t* cbb2 = CHAR_BLOCK_PTR(2);
    volatile uint16_t* sbb31 = SCREEN_BLOCK_PTR(31);
    uint8_t t[8][8];

    /* Tile 0: Cielo transparente (usa BG_PALETTE[0]) */
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            t[y][x] = 0;
    write_tile_4bpp(cbb2, 0, t);

    /* Tile 1: Nube suave */
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            int dx = x - 3;
            int dy = y - 4;
            t[y][x] = (dx * dx + dy * dy <= 10) ? 15 : 0;
        }
    }
    write_tile_4bpp(cbb2, 1, t);

    /* Tile 2: Colina lejana */
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            t[y][x] = (y >= 2) ? 2 : 0;
        }
    }
    write_tile_4bpp(cbb2, 2, t);

    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            uint16_t tid = 0;
            if ((y == 3 || y == 6) && ((x + y * 3) % 7 == 0)) tid = 1;
            else if (y >= 12 && y <= 18) tid = 2;
            sbb31[y * 32 + x] = tid;
        }
    }
}

/* =========================================================================
 * GENERADOR DE PIXEL ART 16x32 PARA LOS 5 HEROES EN 8 DIRECCIONES
 * Indices de paleta por banco de heroe:
 *  0: Transparente
 *  1: Color primario traje/cuerpo (Mario Rojo, Luigi Verde, Bowser Naranja, Peach Rosa, Yoshi Verde)
 *  2: Sombra del color primario
 *  3: Color secundario (Overol Azul, Caparazon Verde, Vestido Oscuro, Montura Roja)
 *  4: Contorno oscuro / Bigote / Ojos (#080810)
 *  5: Piel / Hocico claro
 *  6: Sombra de piel
 *  7: Blanco puro (guantes, ojos, emblema, pinchos)
 *  8: Dorado / Botones / Corona / Cuernos
 *  9: Marron botas / cabello / madera martillo
 * ========================================================================= */
static void put_px(uint8_t px[32][16], int x, int y, uint8_t c) {
    if (x >= 0 && x < 16 && y >= 0 && y < 32) px[y][x] = c;
}

static void fill_rect(uint8_t px[32][16], int x0, int y0, int w, int h, uint8_t c) {
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++)
            put_px(px, x, y, c);
}

static void add_dark_outline_32(uint8_t px[32][16], uint8_t out_c) {
    uint8_t copy[32][16];
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 16; x++)
            copy[y][x] = px[y][x];

    for (int y = 1; y < 31; y++) {
        for (int x = 1; x < 15; x++) {
            if (copy[y][x] != 0) continue;
            if (copy[y - 1][x] != 0 || copy[y + 1][x] != 0 ||
                copy[y][x - 1] != 0 || copy[y][x + 1] != 0) {
                px[y][x] = out_c;
            }
        }
    }
}

/* Poses canonicas (6 base, las izquierdas usan HFLIP de hardware):
 * 0: DOWN, 1: UP, 2: RIGHT (side), 3: DOWN_RIGHT (3/4 front), 4: UP_RIGHT (3/4 back), 5: ACTION */
static void render_hero_pose_16x32(uint8_t px[32][16], HeroId hero, int pose, int frame, DimensionId dim) {
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 16; x++)
            px[y][x] = 0;

    int step = (frame & 1);
    int bob = (pose == 5) ? -2 : (step ? -1 : 0);
    int top = (hero == HERO_LUIGI) ? 2 : ((hero == HERO_BOWSER) ? 2 : 4);
    top += bob;

    bool is_back = (pose == 1 || pose == 4);
    bool is_pure_back = (pose == 1);
    bool is_side = (pose == 2);
    bool is_diag_front = (pose == 3 || pose == 5);

    if (hero == HERO_MARIO || hero == HERO_LUIGI) {
        /* 1. Gorra caracteristica con visera y emblema blanco */
        fill_rect(px, 4, top, 8, 3, 1);
        fill_rect(px, 5, top, 6, 1, 1);
        if (pose == 0) {
            fill_rect(px, 3, top + 3, 10, 2, 2); /* Visera frontal */
            fill_rect(px, 7, top + 1, 2, 2, 7);  /* Emblema */
        } else if (is_diag_front) {
            fill_rect(px, 4, top + 3, 10, 2, 2); /* Visera 3/4 derecha */
            fill_rect(px, 9, top + 1, 2, 2, 7);
        } else if (is_side) {
            fill_rect(px, 5, top + 3, 9, 2, 2);  /* Visera perfil derecha */
            fill_rect(px, 10, top + 1, 2, 2, 7);
        } else if (pose == 4) {
            fill_rect(px, 5, top + 3, 9, 1, 2);
        }

        /* 2. Cabeza, cabello y rostro */
        int head_y = top + 5;
        int head_h = (hero == HERO_LUIGI) ? 7 : 6;
        if (is_pure_back) {
            fill_rect(px, 4, head_y, 8, head_h, 9); /* Cabello castano atras */
            put_px(px, 3, head_y + 2, 5); /* Orejas */
            put_px(px, 12, head_y + 2, 5);
        } else if (pose == 4) {
            fill_rect(px, 4, head_y, 6, head_h, 9);
            fill_rect(px, 10, head_y, 2, head_h, 5);
            put_px(px, 11, head_y + 2, 4); /* Ojo en 3/4 espalda */
        } else {
            fill_rect(px, 4, head_y, 8, head_h, 5);
            fill_rect(px, 4, head_y + head_h - 1, 8, 1, 6); /* Sombra barbilla */
            if (pose == 0) {
                fill_rect(px, 4, head_y, 1, 3, 9);  /* Patillas */
                fill_rect(px, 11, head_y, 1, 3, 9);
                fill_rect(px, 6, head_y + 1, 1, 2, 4); /* Ojo izq */
                fill_rect(px, 9, head_y + 1, 1, 2, 4); /* Ojo der */
                fill_rect(px, 7, head_y + 2, 2, 2, 6); /* Nariz */
                fill_rect(px, 5, head_y + 4, 6, 1, 4); /* Bigote */
            } else if (is_diag_front) {
                fill_rect(px, 4, head_y, 2, 4, 9);  /* Cabello trasero */
                fill_rect(px, 8, head_y + 1, 1, 2, 4); /* Ojo izq */
                fill_rect(px, 11, head_y + 1, 1, 2, 4);/* Ojo der */
                fill_rect(px, 12, head_y + 2, 2, 2, 5);/* Nariz */
                fill_rect(px, 8, head_y + 4, 5, 1, 4); /* Bigote */
            } else { /* Perfil derecho */
                fill_rect(px, 4, head_y, 3, 4, 9);
                fill_rect(px, 10, head_y + 1, 1, 2, 4);
                fill_rect(px, 12, head_y + 2, 2, 2, 5);
                fill_rect(px, 9, head_y + 4, 4, 1, 4);
            }
        }

        /* 3. Torso (camisa + overol azul + botones dorados) y brazos con guantes blancos */
        int body_y = head_y + head_h;
        fill_rect(px, 4, body_y, 8, 7, 1); /* Camisa roja/verde */
        fill_rect(px, 5, body_y + 1, 6, 6, 3); /* Pechera overol */
        if (!is_back) {
            put_px(px, 6, body_y + 2, 8); /* Boton dorado */
            if (!is_side) put_px(px, 9, body_y + 2, 8);
        } else {
            fill_rect(px, 5, body_y, 1, 3, 3); /* Tirantes espalda */
            fill_rect(px, 10, body_y, 1, 3, 3);
        }

        /* Brazos y guantes blancos */
        if (pose == 5) {
            fill_rect(px, 11, body_y - 4, 2, 5, 1);
            fill_rect(px, 11, body_y - 6, 3, 3, 7); /* Puno en alto! */
            fill_rect(px, 2, body_y + 1, 2, 3, 7);
        } else if (is_side) {
            int swing = step ? 2 : -1;
            fill_rect(px, 6 + swing, body_y + 1, 3, 4, 1);
            fill_rect(px, 6 + swing, body_y + 4, 3, 3, 7);
        } else {
            fill_rect(px, 2, body_y + 1 + step, 2, 3, 1);
            fill_rect(px, 2, body_y + 4 + step, 2, 2, 7);
            fill_rect(px, 12, body_y + 1 + (1 - step), 2, 3, 1);
            fill_rect(px, 12, body_y + 4 + (1 - step), 2, 2, 7);
        }

        /* 4. Piernas y botas marrones animadas */
        int leg_y = body_y + 7;
        if (pose == 5) {
            fill_rect(px, 4, leg_y, 3, 3, 3);
            fill_rect(px, 3, leg_y + 2, 4, 2, 9);
            fill_rect(px, 9, leg_y - 1, 3, 3, 3);
            fill_rect(px, 9, leg_y + 1, 4, 2, 9);
        } else if (is_side || is_diag_front) {
            int s1 = step ? -2 : 2;
            int s2 = step ? 2 : -2;
            fill_rect(px, 5 + s1, leg_y, 3, 3, 3);
            fill_rect(px, 5 + s1, leg_y + 3, 4, 2, 9);
            fill_rect(px, 8 + s2, leg_y, 3, 3, 3);
            fill_rect(px, 8 + s2, leg_y + 3, 4, 2, 9);
        } else {
            fill_rect(px, 4, leg_y, 3, 3 - step, 3);
            fill_rect(px, 4, leg_y + 3 - step, 3, 2, 9);
            fill_rect(px, 9, leg_y, 3, 2 + step, 3);
            fill_rect(px, 9, leg_y + 2 + step, 3, 2, 9);
        }
    } else if (hero == HERO_BOWSER) {
        /* BOWSER: Cresta roja, cuernos, hocico, caparazon con pinchos y peto dorado */
        fill_rect(px, 5, top, 5, 3, 1);     /* Cresta roja */
        put_px(px, 3, top + 2, 8);          /* Cuerno izq */
        put_px(px, 11, top + 2, 8);         /* Cuerno der */
        int hy = top + 3;
        if (is_pure_back) {
            fill_rect(px, 4, hy, 8, 5, 3);
        } else {
            fill_rect(px, 4, hy, 8, 5, 3);
            if (!is_back) {
                fill_rect(px, 5, hy + 2, 7, 3, 5); /* Hocico */
                put_px(px, 6, hy + 1, 7);
                put_px(px, 9, hy + 1, 7);
                put_px(px, 6, hy + 4, 7); /* Colmillos */
                put_px(px, 10, hy + 4, 7);
            }
        }
        int by = hy + 5;
        if (is_back) {
            /* Gran caparazon verde con borde blanco y pinchos */
            fill_rect(px, 2, by, 12, 12, 3);
            fill_rect(px, 3, by + 1, 10, 10, 2);
            fill_rect(px, 5, by + 3, 2, 2, 7);
            fill_rect(px, 9, by + 3, 2, 2, 7);
            fill_rect(px, 5, by + 7, 2, 2, 7);
            fill_rect(px, 9, by + 7, 2, 2, 7);
        } else {
            if (is_side || is_diag_front) {
                fill_rect(px, 2, by, 5, 11, 3); /* Caparazon en la espalda */
                put_px(px, 1, by + 2, 7);      /* Pinchos */
                put_px(px, 1, by + 6, 7);
            }
            fill_rect(px, 5, by, 7, 11, 8);     /* Peto ventral dorado */
            fill_rect(px, 2, by + 2, 3, 5, 1);  /* Brazos */
            fill_rect(px, 11, by + 2, 3, 5, 1);
            put_px(px, 12, by + 4, 7);          /* Brazalete con pinchos */
        }
        int ly = by + 11;
        fill_rect(px, 3, ly, 4, 4, 1);
        fill_rect(px, 9, ly, 4, 4, 1);
        put_px(px, 3, ly + 3, 7); /* Garras */
        put_px(px, 12, ly + 3, 7);
    } else if (hero == HERO_PEACH) {
        /* PEACH: Corona dorada, cabello rubio largo, vestido rosa real */
        fill_rect(px, 6, top, 4, 2, 8);     /* Corona */
        int hy = top + 2;
        if (is_pure_back) {
            fill_rect(px, 4, hy, 8, 10, 8); /* Cabello rubio largo por la espalda */
        } else {
            fill_rect(px, 4, hy, 8, 6, 8);
            fill_rect(px, 5, hy + 1, 6, 5, 5);
            if (!is_back) {
                put_px(px, 6, hy + 2, 4);
                put_px(px, 9, hy + 2, 4);
            }
        }
        int by = hy + 6;
        fill_rect(px, 5, by, 6, 5, 1);
        if (!is_back) put_px(px, 8, by + 2, 3); /* Broche azul */
        fill_rect(px, 3, by + 1, 2, 4, 7);      /* Guantes largos blancos */
        fill_rect(px, 11, by + 1, 2, 4, 7);
        int sy = by + 5;
        fill_rect(px, 4, sy, 8, 4, 1);          /* Falda amplia */
        fill_rect(px, 3, sy + 4, 10, 4, 2);     /* Vuelo inferior del vestido */
        fill_rect(px, 3, sy + 7, 10, 1, 8);     /* Ribete dorado */
    } else {
        /* YOSHI: Hocico prominente, ojos grandes, espinas dorsales, montura roja, botas */
        int hy = top + 1;
        fill_rect(px, 5, hy, 5, 4, 1);
        if (!is_pure_back) {
            int sx = is_side ? 9 : (is_diag_front ? 8 : 6);
            fill_rect(px, sx, hy + 2, 5, 4, 1); /* Hocico */
            put_px(px, sx + 2, hy + 3, 2);
            put_px(px, 7, hy + 1, 7);
            put_px(px, 8, hy + 1, 4);
        }
        /* Espinas dorsales naranjas */
        if (is_back || is_side || is_diag_front) {
            int bx = is_pure_back ? 7 : 3;
            put_px(px, bx, hy + 2, 8);
            put_px(px, bx, hy + 5, 8);
        }
        int by = hy + 6;
        fill_rect(px, 5, by, 6, 7, 1);
        if (!is_back) fill_rect(px, 7, by + 1, 3, 5, 7); /* Pecho blanco */
        if (is_back || is_side) fill_rect(px, 3, by + 1, 3, 3, 3); /* Montura roja */
        int ly = by + 7;
        fill_rect(px, 4 + step, ly, 3, 4, 8); /* Botas naranjas */
        fill_rect(px, 9 - step, ly, 3, 4, 8);
    }

    if (dim != DIM_SMB1) {
        add_dark_outline_32(px, 4);
    }
}

/* Enemigos 16x32 (4 tipos x 2 frames) + Vortexia Boss 32x32 + NPC Maestro Champinon */
static void render_enemy_16x32(uint8_t px[32][16], EnemyType type, int frame) {
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 16; x++)
            px[y][x] = 0;

    int step = frame & 1;
    if (type == ETYPE_GOOMBA) {
        fill_rect(px, 4, 12, 8, 3, 1);
        fill_rect(px, 2, 15, 12, 6, 1);
        fill_rect(px, 5, 16, 2, 3, 7); /* Ojos */
        fill_rect(px, 9, 16, 2, 3, 7);
        put_px(px, 5, 17, 4);
        put_px(px, 10, 17, 4);
        fill_rect(px, 5, 21, 6, 4, 5); /* Tallo */
        fill_rect(px, 3 + step, 25, 4, 3, 9);
        fill_rect(px, 9 - step, 25, 4, 3, 9);
    } else if (type == ETYPE_KOOPA) {
        fill_rect(px, 5, 6, 6, 6, 8);  /* Cabeza amarilla */
        put_px(px, 6, 8, 4);
        fill_rect(px, 4, 12, 8, 11, 3); /* Caparazon verde */
        fill_rect(px, 5, 13, 6, 9, 7);  /* Borde blanco */
        fill_rect(px, 6, 14, 4, 7, 3);
        fill_rect(px, 4 + step, 23, 3, 5, 8);
        fill_rect(px, 9 - step, 23, 3, 5, 8);
    } else if (type == ETYPE_REX) {
        fill_rect(px, 4, 5, 7, 7, 1);
        put_px(px, 6, 7, 7);
        put_px(px, 6, 8, 4);
        fill_rect(px, 11, 10, 3, 4, 7); /* Alita */
        fill_rect(px, 4, 12, 8, 11, 1);
        fill_rect(px, 4, 14, 3, 7, 8);  /* Panza */
        fill_rect(px, 4 + step, 23, 3, 5, 1);
        fill_rect(px, 9 - step, 23, 3, 5, 1);
    } else { /* ETYPE_SHYGUY */
        fill_rect(px, 4, 8, 8, 15, 1);  /* Tunica roja */
        fill_rect(px, 4, 10, 6, 6, 7);  /* Mascara blanca */
        put_px(px, 5, 12, 4);
        put_px(px, 8, 12, 4);
        fill_rect(px, 4 + step, 23, 3, 4, 9);
        fill_rect(px, 9 - step, 23, 3, 4, 9);
    }
    add_dark_outline_32(px, 4);
}

static void render_vortexia_boss_32x32(uint8_t px[32][32], int frame) {
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++)
            px[y][x] = 0;

    int float_y = (frame & 1) ? 1 : 0;
    /* Cuernos oscuros y corona dimensional */
    for (int i = 0; i < 6; i++) {
        px[2 + i + float_y][8 - i] = 8;
        px[2 + i + float_y][9 - i] = 8;
        px[2 + i + float_y][23 + i] = 8;
        px[2 + i + float_y][22 + i] = 8;
    }
    /* Capucha y capa flotante violeta/carmesi */
    for (int y = 6 + float_y; y < 28 + float_y; y++) {
        int half_w = 5 + (y - 6) / 2;
        if (half_w > 13) half_w = 13;
        for (int x = 16 - half_w; x < 16 + half_w; x++) {
            px[y][x] = ((x + y) % 5 == 0) ? 2 : 1;
        }
    }
    /* Rostro sombrio y ojos brillantes */
    for (int y = 9 + float_y; y < 15 + float_y; y++)
        for (int x = 11; x < 21; x++)
            px[y][x] = 4;
    px[11 + float_y][13] = 7; px[11 + float_y][14] = 8;
    px[11 + float_y][17] = 8; px[11 + float_y][18] = 7;

    /* Orbe Nucleo fracturado en el pecho */
    for (int y = 18 + float_y; y < 23 + float_y; y++)
        for (int x = 13; x < 19; x++)
            px[y][x] = ((x == 15 || x == 16) && (y == 20 + float_y)) ? 7 : 8;
}

static void render_npc_toad_16x32(uint8_t px[32][16], int frame) {
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 16; x++)
            px[y][x] = 0;

    int bob = frame & 1;
    /* Sombrero champinon blanco con lunares dorados/rojos */
    fill_rect(px, 3, 5 + bob, 10, 6, 7);
    fill_rect(px, 2, 7 + bob, 12, 3, 7);
    fill_rect(px, 4, 6 + bob, 2, 2, 1);
    fill_rect(px, 10, 6 + bob, 2, 2, 1);
    /* Rostro */
    fill_rect(px, 5, 11 + bob, 6, 5, 5);
    put_px(px, 6, 12 + bob, 4);
    put_px(px, 9, 12 + bob, 4);
    fill_rect(px, 6, 14 + bob, 4, 1, 7); /* Bigote sabio */
    /* Chaleco azul real */
    fill_rect(px, 4, 16 + bob, 8, 7, 3);
    fill_rect(px, 6, 16 + bob, 4, 7, 7);
    fill_rect(px, 4, 23, 3, 4, 9);
    fill_rect(px, 9, 23, 3, 4, 9);
    add_dark_outline_32(px, 4);
}

static void build_all_sprites(DimensionId dim) {
    volatile uint32_t* obj_vram = (volatile uint32_t*)OBJ_VRAM_BASE;
    uint8_t px32[32][16];
    uint8_t boss32[32][32];
    uint8_t px16[16][16];

    /* 5 Heroes x 10 poses/frames = 50 sprites (tiles 0..399) */
    for (int h = 0; h < NUM_HEROES; h++) {
        int slot_base = h * 10;
        /* Poses 0..3 (DOWN, UP, RIGHT, DOWN_RIGHT) x 2 frames */
        for (int p = 0; p < 4; p++) {
            for (int f = 0; f < 2; f++) {
                render_hero_pose_16x32(px32, (HeroId)h, p, f, dim);
                write_sprite_16x32(obj_vram, (slot_base + p * 2 + f) * 8, px32);
            }
        }
        /* Pose 4 (UP_RIGHT) + Pose 5 (ACTION) */
        render_hero_pose_16x32(px32, (HeroId)h, 4, 0, dim);
        write_sprite_16x32(obj_vram, (slot_base + 8) * 8, px32);
        render_hero_pose_16x32(px32, (HeroId)h, 5, 0, dim);
        write_sprite_16x32(obj_vram, (slot_base + 9) * 8, px32);
    }

    /* 4 Enemigos x 2 frames (tiles 400..463) */
    for (int e = 0; e < 4; e++) {
        for (int f = 0; f < 2; f++) {
            render_enemy_16x32(px32, (EnemyType)e, f);
            write_sprite_16x32(obj_vram, OBJ_TILE_ENEMY_BASE + (e * 2 + f) * 8, px32);
        }
    }

    /* Vortexia Boss 32x32 x 2 frames (tiles 464..495) */
    for (int f = 0; f < 2; f++) {
        render_vortexia_boss_32x32(boss32, f);
        write_sprite_32x32(obj_vram, OBJ_TILE_BOSS_BASE + f * 16, boss32);
    }

    /* NPC Maestro Champinon x 2 frames (tiles 496..511) */
    for (int f = 0; f < 2; f++) {
        render_npc_toad_16x32(px32, f);
        write_sprite_16x32(obj_vram, OBJ_TILE_NPC_BASE + f * 8, px32);
    }

    /* Sombra ovalada 16x16 (OBJ_TILE_SHADOW = 512) */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int dx = x - 7;
            int dy = (y - 11) * 2;
            px16[y][x] = (dx * dx + dy * dy <= 28) ? 4 : 0;
        }
    }
    write_sprite_16x16(obj_vram, OBJ_TILE_SHADOW, px16);

    /* Fragmento Estelar 16x16 (OBJ_TILE_SHARD = 516) */
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int d = (x > 7 ? x - 7 : 7 - x) + (y > 7 ? y - 7 : 7 - y);
            if (d <= 2) px16[y][x] = 7;
            else if (d <= 5) px16[y][x] = 8;
            else if (d == 6) px16[y][x] = 4;
            else px16[y][x] = 0;
        }
    }
    write_sprite_16x16(obj_vram, OBJ_TILE_SHARD, px16);

    /* Portal Dimensional animado 2 frames (OBJ_TILE_PORTAL = 520) */
    for (int f = 0; f < 2; f++) {
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 16; x++) {
                int dx = x - 7;
                int dy = y - 7;
                int d2 = dx * dx + dy * dy;
                if (d2 > 49) px16[y][x] = 0;
                else if (d2 > 36) px16[y][x] = 4;
                else if (((x + y + f * 2) % 4) == 0) px16[y][x] = 7;
                else px16[y][x] = (d2 <= 12) ? 8 : 3;
            }
        }
        write_sprite_16x16(obj_vram, OBJ_TILE_PORTAL + f * 4, px16);
    }

    /* Cofre cerrado y abierto (OBJ_TILE_CHEST = 528) */
    for (int open = 0; open < 2; open++) {
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 16; x++) {
                if (y < 3 || x < 1 || x > 14) px16[y][x] = 0;
                else if (y == 3 || y == 15 || x == 1 || x == 14) px16[y][x] = 4;
                else if (y == 8 && !open) px16[y][x] = 4;
                else if (y >= 7 && y <= 9 && x >= 6 && x <= 9 && !open) px16[y][x] = 8;
                else if (open && y >= 5 && y <= 8) px16[y][x] = 4;
                else px16[y][x] = 1;
            }
        }
        write_sprite_16x16(obj_vram, OBJ_TILE_CHEST + open * 4, px16);
    }

    /* Efecto de Impacto / Martillo / Fuego (OBJ_TILE_FX = 536) */
    for (int f = 0; f < 2; f++) {
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 16; x++) {
                int dx = x - 7;
                int dy = y - 7;
                int d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
                if (d <= (f == 0 ? 4 : 6)) px16[y][x] = (d <= 2) ? 7 : 8;
                else px16[y][x] = 0;
            }
        }
        write_sprite_16x16(obj_vram, OBJ_TILE_FX + f * 4, px16);
    }
}

int gfx_get_hero_pose_tile(HeroId hero, Direction dir, int frame, bool action_pose) {
    int h = ((int)hero >= 0 && (int)hero < NUM_HEROES) ? (int)hero : 0;
    int slot_base = h * 10;
    if (action_pose) return (slot_base + 9) * 8;

    int f = frame & 1;
    switch (dir) {
        case DIR_DOWN:       return (slot_base + 0 + f) * 8;
        case DIR_UP:         return (slot_base + 2 + f) * 8;
        case DIR_RIGHT:
        case DIR_LEFT:       return (slot_base + 4 + f) * 8;
        case DIR_DOWN_RIGHT:
        case DIR_DOWN_LEFT:  return (slot_base + 6 + f) * 8;
        case DIR_UP_RIGHT:
        case DIR_UP_LEFT:    return (slot_base + 8) * 8;
        default:             return (slot_base + 0) * 8;
    }
}

int gfx_get_enemy_tile(EnemyType type, int frame) {
    int f = frame & 1;
    if (type == ETYPE_BOSS) return OBJ_TILE_BOSS_BASE + f * 16;
    int idx = (int)type;
    if (idx < 0 || idx > 3) idx = 0;
    return OBJ_TILE_ENEMY_BASE + (idx * 2 + f) * 8;
}

void gfx_apply_room_theme(RoomId room) {
    /* Colores UI fijos estilo Superstar Saga (indices 11..15) */
    BG_PALETTE[11] = RGB15(31, 29, 22); /* Marco crema dorado */
    BG_PALETTE[12] = RGB15(14, 17, 25); /* Bisel interior */
    BG_PALETTE[13] = RGB15(2, 4, 11);   /* Relleno ventana azul marino solido */
    BG_PALETTE[14] = RGB15(1, 1, 3);    /* Sombra texto */
    BG_PALETTE[15] = RGB15(31, 31, 31); /* Blanco puro */

    DimensionId dim = DIM_SMB1;
    switch (room) {
        case ROOM_HUB:
            BG_PALETTE[0]  = RGB15(10, 21, 31); /* Cielo azul vibrante */
            BG_PALETTE[1]  = RGB15(9, 25, 11);  /* Cesped esmeralda */
            BG_PALETTE[2]  = RGB15(5, 19, 8);   /* Sombra cesped */
            BG_PALETTE[3]  = RGB15(29, 25, 17); /* Camino dorado */
            BG_PALETTE[4]  = RGB15(2, 2, 4);    /* Contorno oscuro */
            BG_PALETTE[5]  = RGB15(24, 24, 28); /* Marmol templo */
            BG_PALETTE[6]  = RGB15(30, 30, 31); /* Brillo marmol */
            BG_PALETTE[7]  = RGB15(31, 26, 3);  /* Oro */
            BG_PALETTE[8]  = RGB15(25, 14, 2);  /* Ambar */
            BG_PALETTE[9]  = RGB15(7, 27, 31);  /* Cristal portal */
            BG_PALETTE[10] = RGB15(3, 12, 25);  /* Agua profunda */
            dim = DIM_SMW;
            break;
        case ROOM_SMB1:
            BG_PALETTE[0]  = RGB15(11, 18, 31);
            BG_PALETTE[1]  = RGB15(0, 22, 0);
            BG_PALETTE[2]  = RGB15(0, 15, 0);
            BG_PALETTE[3]  = RGB15(29, 22, 13);
            BG_PALETTE[4]  = RGB15(0, 0, 0);
            BG_PALETTE[5]  = RGB15(25, 10, 3);
            BG_PALETTE[6]  = RGB15(31, 20, 11);
            BG_PALETTE[7]  = RGB15(31, 25, 0);
            BG_PALETTE[8]  = RGB15(24, 12, 2);
            BG_PALETTE[9]  = RGB15(8, 25, 31);
            BG_PALETTE[10] = RGB15(2, 10, 24);
            dim = DIM_SMB1;
            break;
        case ROOM_SMB3:
            BG_PALETTE[0]  = RGB15(21, 26, 31);
            BG_PALETTE[1]  = RGB15(29, 23, 16);
            BG_PALETTE[2]  = RGB15(23, 16, 10);
            BG_PALETTE[3]  = RGB15(8, 22, 11);
            BG_PALETTE[4]  = RGB15(2, 2, 3);
            BG_PALETTE[5]  = RGB15(26, 6, 6);
            BG_PALETTE[6]  = RGB15(31, 17, 14);
            BG_PALETTE[7]  = RGB15(31, 27, 5);
            BG_PALETTE[8]  = RGB15(23, 14, 3);
            BG_PALETTE[9]  = RGB15(9, 26, 31);
            BG_PALETTE[10] = RGB15(4, 11, 23);
            dim = DIM_SMB3;
            break;
        case ROOM_SMW:
            BG_PALETTE[0]  = RGB15(8, 22, 30);
            BG_PALETTE[1]  = RGB15(8, 25, 10);
            BG_PALETTE[2]  = RGB15(4, 18, 7);
            BG_PALETTE[3]  = RGB15(28, 24, 15);
            BG_PALETTE[4]  = RGB15(3, 6, 5);
            BG_PALETTE[5]  = RGB15(10, 16, 25);
            BG_PALETTE[6]  = RGB15(19, 25, 31);
            BG_PALETTE[7]  = RGB15(31, 25, 4);
            BG_PALETTE[8]  = RGB15(24, 15, 3);
            BG_PALETTE[9]  = RGB15(7, 27, 30);
            BG_PALETTE[10] = RGB15(2, 13, 24);
            dim = DIM_SMW;
            break;
        case ROOM_YOSHI:
            BG_PALETTE[0]  = RGB15(28, 30, 24);
            BG_PALETTE[1]  = RGB15(20, 28, 16);
            BG_PALETTE[2]  = RGB15(27, 24, 14);
            BG_PALETTE[3]  = RGB15(30, 26, 20);
            BG_PALETTE[4]  = RGB15(10, 7, 8);
            BG_PALETTE[5]  = RGB15(29, 19, 14);
            BG_PALETTE[6]  = RGB15(31, 26, 21);
            BG_PALETTE[7]  = RGB15(31, 26, 9);
            BG_PALETTE[8]  = RGB15(26, 16, 7);
            BG_PALETTE[9]  = RGB15(13, 28, 27);
            BG_PALETTE[10] = RGB15(7, 17, 23);
            dim = DIM_YOSHI;
            break;
        default: /* ROOM_VOID */
            BG_PALETTE[0]  = RGB15(4, 2, 8);
            BG_PALETTE[1]  = RGB15(9, 4, 15);
            BG_PALETTE[2]  = RGB15(15, 6, 22);
            BG_PALETTE[3]  = RGB15(12, 8, 18);
            BG_PALETTE[4]  = RGB15(1, 1, 3);
            BG_PALETTE[5]  = RGB15(18, 5, 19);
            BG_PALETTE[6]  = RGB15(27, 10, 25);
            BG_PALETTE[7]  = RGB15(31, 24, 6);
            BG_PALETTE[8]  = RGB15(22, 11, 3);
            BG_PALETTE[9]  = RGB15(9, 26, 30);
            BG_PALETTE[10] = RGB15(4, 8, 20);
            dim = DIM_VOID;
            break;
    }

    /* Paletas de sprites (Bancos 0..4 para los 5 heroes y enemigos) */
    for (int bank = 0; bank < 5; bank++) {
        volatile uint16_t* sp = SPRITE_PALETTE + (bank * 16);
        sp[0] = 0;
        sp[4] = (dim == DIM_YOSHI) ? RGB15(9, 6, 7)    : RGB15(2, 2, 3);
        sp[5] = (dim == DIM_YOSHI) ? RGB15(31, 26, 21) : RGB15(31, 24, 18);
        sp[6] = RGB15(26, 17, 11);
        sp[7] = RGB15(31, 31, 31);
        sp[8] = RGB15(31, 26, 4);
        sp[9] = RGB15(16, 9, 3);

        if (bank == HERO_MARIO) {
            sp[1] = RGB15(30, 3, 3);
            sp[2] = RGB15(20, 2, 2);
            sp[3] = RGB15(3, 9, 27);
        } else if (bank == HERO_LUIGI) {
            sp[1] = RGB15(3, 24, 6);
            sp[2] = RGB15(2, 16, 4);
            sp[3] = RGB15(3, 8, 24);
        } else if (bank == HERO_BOWSER) {
            sp[1] = RGB15(28, 13, 2);
            sp[2] = RGB15(20, 8, 1);
            sp[3] = RGB15(4, 21, 6);
        } else if (bank == HERO_PEACH) {
            sp[1] = RGB15(31, 14, 22);
            sp[2] = RGB15(25, 8, 16);
            sp[3] = RGB15(6, 17, 30);
        } else {
            sp[1] = (dim == DIM_YOSHI) ? RGB15(14, 29, 15) : RGB15(5, 26, 7);
            sp[2] = RGB15(3, 18, 4);
            sp[3] = RGB15(29, 5, 4);
        }
    }

    build_environment_metatiles(room);
    build_all_sprites(dim);
}

void gfx_init_system(void) {
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;
    REG_BG0CNT  = BG_CBB(0) | BG_SBB(28) | BG_4BPP | BG_REG_64x32 | BG_PRIO(2);
    REG_BG1CNT  = BG_CBB(1) | BG_SBB(30) | BG_4BPP | BG_REG_32x32 | BG_PRIO(0);
    REG_BG2CNT  = BG_CBB(2) | BG_SBB(31) | BG_4BPP | BG_REG_32x32 | BG_PRIO(3);

    REG_BG1HOFS = 0;
    REG_BG1VOFS = 0;

    build_ui_tiles();
    build_parallax_backdrop();
    gfx_clear_ui_layer();
    gfx_hide_all_sprites();
    gfx_apply_room_theme(ROOM_HUB);
}

void gfx_clear_ui_layer(void) {
    volatile uint16_t* sbb30 = SCREEN_BLOCK_PTR(30);
    for (int i = 0; i < 32 * 32; i++) {
        sbb30[i] = 0;
    }
}

void gfx_draw_text_opaque(int tx, int ty, const char* str) {
    if (ty < 0 || ty >= 20 || !str) return;
    volatile uint16_t* sbb30 = SCREEN_BLOCK_PTR(30);
    int x = tx;
    for (int i = 0; str[i] != '\0' && x < 30; i++, x++) {
        if (x < 0) continue;
        char c = str[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        int idx = (c >= 32 && c <= 95) ? (c - 32) : 0;
        sbb30[ty * 32 + x] = (uint16_t)idx;
    }
}

void gfx_draw_text(int tx, int ty, const char* str) {
    gfx_draw_text_opaque(tx, ty, str);
}

void gfx_draw_int(int tx, int ty, int val) {
    char buf[12];
    int pos = 0;
    if (val < 0) {
        buf[pos++] = '-';
        val = -val;
    }
    if (val == 0) {
        buf[pos++] = '0';
    } else {
        char rev[10];
        int r = 0;
        while (val > 0 && r < 10) {
            rev[r++] = (char)('0' + (val % 10));
            val /= 10;
        }
        while (r > 0) buf[pos++] = rev[--r];
    }
    buf[pos] = '\0';
    gfx_draw_text_opaque(tx, ty, buf);
}

void gfx_draw_box(int tx, int ty, int w, int h) {
    volatile uint16_t* sbb30 = SCREEN_BLOCK_PTR(30);
    for (int dy = 0; dy < h; dy++) {
        int y = ty + dy;
        if (y < 0 || y >= 20) continue;
        int py = (dy == 0) ? 0 : ((dy == h - 1) ? 2 : 1);
        for (int dx = 0; dx < w; dx++) {
            int x = tx + dx;
            if (x < 0 || x >= 30) continue;
            int px = (dx == 0) ? 0 : ((dx == w - 1) ? 2 : 1);
            sbb30[y * 32 + x] = (uint16_t)(64 + py * 3 + px);
        }
    }
}

void gfx_draw_hp_bar(int tx, int ty, int cur, int max) {
    volatile uint16_t* sbb30 = SCREEN_BLOCK_PTR(30);
    if (max <= 0) max = 1;
    int filled = (cur * 6 + max - 1) / max;
    if (filled < 0) filled = 0;
    if (filled > 6) filled = 6;
    uint16_t fill_tile = (cur * 3 <= max) ? 75 : 74;
    for (int i = 0; i < 6; i++) {
        if (tx + i < 30 && ty >= 0 && ty < 20) {
            sbb30[ty * 32 + (tx + i)] = (i < filled) ? fill_tile : 73;
        }
    }
}

void gfx_hide_all_sprites(void) {
    for (int i = 0; i < 128; i++) {
        OAM_BUFFER[i].attr0 = ATTR0_HIDE;
    }
}

void gfx_set_sprite_tall(int oam_idx, int x, int y, int tile_id, int pal_bank, bool hflip, int prio) {
    if (oam_idx < 0 || oam_idx >= 128) return;
    if (x < -16 || x >= 240 || y < -32 || y >= 160) {
        OAM_BUFFER[oam_idx].attr0 = ATTR0_HIDE;
        return;
    }
    OAM_BUFFER[oam_idx].attr0 = ATTR0_Y(y) | ATTR0_4BPP | ATTR0_TALL;
    OAM_BUFFER[oam_idx].attr1 = ATTR1_X(x) | ATTR1_SIZE_32 | (hflip ? ATTR1_HFLIP : 0);
    OAM_BUFFER[oam_idx].attr2 = ATTR2_ID(tile_id) | ATTR2_PRIO(prio) | ATTR2_PAL(pal_bank);
}

void gfx_set_sprite_16(int oam_idx, int x, int y, int tile_id, int pal_bank, bool hflip, int prio) {
    if (oam_idx < 0 || oam_idx >= 128) return;
    if (x < -16 || x >= 240 || y < -16 || y >= 160) {
        OAM_BUFFER[oam_idx].attr0 = ATTR0_HIDE;
        return;
    }
    OAM_BUFFER[oam_idx].attr0 = ATTR0_Y(y) | ATTR0_4BPP | ATTR0_SQUARE;
    OAM_BUFFER[oam_idx].attr1 = ATTR1_X(x) | ATTR1_SIZE_16 | (hflip ? ATTR1_HFLIP : 0);
    OAM_BUFFER[oam_idx].attr2 = ATTR2_ID(tile_id) | ATTR2_PRIO(prio) | ATTR2_PAL(pal_bank);
}

void gfx_set_sprite_32(int oam_idx, int x, int y, int tile_id, int pal_bank, bool hflip, int prio) {
    if (oam_idx < 0 || oam_idx >= 128) return;
    if (x < -32 || x >= 240 || y < -32 || y >= 160) {
        OAM_BUFFER[oam_idx].attr0 = ATTR0_HIDE;
        return;
    }
    OAM_BUFFER[oam_idx].attr0 = ATTR0_Y(y) | ATTR0_4BPP | ATTR0_SQUARE;
    OAM_BUFFER[oam_idx].attr1 = ATTR1_X(x) | ATTR1_SIZE_32 | (hflip ? ATTR1_HFLIP : 0);
    OAM_BUFFER[oam_idx].attr2 = ATTR2_ID(tile_id) | ATTR2_PRIO(prio) | ATTR2_PAL(pal_bank);
}
