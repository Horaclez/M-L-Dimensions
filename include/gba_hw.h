#ifndef GBA_HW_H
#define GBA_HW_H

#include <stdint.h>
#include <stdbool.h>

#define SCREEN_WIDTH   240
#define SCREEN_HEIGHT  160

/* Registros de Pantalla (I/O) */
#define REG_DISPCNT    (*(volatile uint32_t*)0x04000000)
#define REG_DISPSTAT   (*(volatile uint16_t*)0x04000004)
#define REG_VCOUNT     (*(volatile uint16_t*)0x04000006)

#define REG_BG0CNT     (*(volatile uint16_t*)0x04000008)
#define REG_BG1CNT     (*(volatile uint16_t*)0x0400000A)
#define REG_BG2CNT     (*(volatile uint16_t*)0x0400000C)

#define REG_BG0HOFS    (*(volatile uint16_t*)0x04000010)
#define REG_BG0VOFS    (*(volatile uint16_t*)0x04000012)
#define REG_BG1HOFS    (*(volatile uint16_t*)0x04000014)
#define REG_BG1VOFS    (*(volatile uint16_t*)0x04000016)
#define REG_BG2HOFS    (*(volatile uint16_t*)0x04000018)
#define REG_BG2VOFS    (*(volatile uint16_t*)0x0400001A)

/* Flags de DISPCNT */
#define DCNT_MODE0     0x0000
#define DCNT_OBJ_1D    0x0040
#define DCNT_BG0       0x0100
#define DCNT_BG1       0x0200
#define DCNT_BG2       0x0400
#define DCNT_OBJ       0x1000

/* Configuracion BGCNT */
#define BG_CBB(n)      ((n) << 2)
#define BG_SBB(n)      ((n) << 8)
#define BG_4BPP        0x0000
#define BG_REG_32x32   0x0000
#define BG_REG_64x32   0x4000
#define BG_PRIO(n)     (n)

/* Memoria de Paletas y VRAM */
#define BG_PALETTE     ((volatile uint16_t*)0x05000000)
#define SPRITE_PALETTE ((volatile uint16_t*)0x05000200)
#define VRAM_BASE      ((volatile uint16_t*)0x06000000)
#define OBJ_VRAM_BASE  ((volatile uint16_t*)0x06010000)
#define OAM_BASE       ((volatile uint16_t*)0x07000000)

#define CHAR_BLOCK_PTR(cbb)   ((volatile uint32_t*)(0x06000000 + ((cbb) * 0x4000)))
#define SCREEN_BLOCK_PTR(sbb) ((volatile uint16_t*)(0x06000000 + ((sbb) * 0x0800)))

/* Macro de Color RGB555 */
#define RGB15(r, g, b) ((uint16_t)((r) | ((g) << 5) | ((b) << 10)))

/* Entrada de Botones */
#define REG_KEYINPUT   (*(volatile uint16_t*)0x04000130)
#define KEY_A          0x0001
#define KEY_B          0x0002
#define KEY_SELECT     0x0004
#define KEY_START      0x0008
#define KEY_RIGHT      0x0010
#define KEY_LEFT       0x0020
#define KEY_UP         0x0040
#define KEY_DOWN       0x0080
#define KEY_R          0x0100
#define KEY_L          0x0200
#define KEY_MASK       0x03FF

/* Registros de Sonido PSG (Canales 1, 2 y 4) */
#define REG_SOUNDCNT_L  (*(volatile uint16_t*)0x04000080)
#define REG_SOUNDCNT_H  (*(volatile uint16_t*)0x04000082)
#define REG_SOUNDCNT_X  (*(volatile uint16_t*)0x04000084)

#define REG_SOUND1CNT_L (*(volatile uint16_t*)0x04000060)
#define REG_SOUND1CNT_H (*(volatile uint16_t*)0x04000062)
#define REG_SOUND1CNT_X (*(volatile uint16_t*)0x04000064)

#define REG_SOUND2CNT_L (*(volatile uint16_t*)0x04000068)
#define REG_SOUND2CNT_H (*(volatile uint16_t*)0x0400006C)

#define REG_SOUND4CNT_L (*(volatile uint16_t*)0x04000078)
#define REG_SOUND4CNT_H (*(volatile uint16_t*)0x0400007C)

/* Estructura OAM */
typedef struct {
    uint16_t attr0;
    uint16_t attr1;
    uint16_t attr2;
    int16_t  fill;
} __attribute__((aligned(4))) ObjAttr;

#define OAM_BUFFER ((volatile ObjAttr*)0x07000000)

#define ATTR0_Y(y)         ((y) & 0x00FF)
#define ATTR0_HIDE         0x0200
#define ATTR0_4BPP         0x0000
#define ATTR0_SQUARE       0x0000
#define ATTR0_WIDE         0x4000
#define ATTR0_TALL         0x8000

#define ATTR1_X(x)         ((x) & 0x01FF)
#define ATTR1_HFLIP        0x1000
#define ATTR1_VFLIP        0x2000
#define ATTR1_SIZE_8       0x0000
#define ATTR1_SIZE_16      0x4000
#define ATTR1_SIZE_32      0x8000

#define ATTR2_ID(id)       ((id) & 0x03FF)
#define ATTR2_PRIO(p)      (((p) & 3) << 10)
#define ATTR2_PAL(pal)     (((pal) & 0xF) << 12)

/* Funciones de sincronizacion e input */
void hw_wait_vblank(void);
void hw_poll_keys(void);
bool hw_key_down(uint16_t key);
bool hw_key_hit(uint16_t key);

#endif /* GBA_HW_H */
