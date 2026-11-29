/*
 * The controllers onto the cabinet, shared by the board (main.cpp) and the
 * host harness, so that both behave the same:
 *
 *   d-pad        joystick (8-way), as the player sees the upright picture
 *   A            button 1, fire
 *   B            button 2, jump
 *   X or Y       button 1, fire
 *   SELECT       coin, when released, unless another button was pressed
 *                while it was held (SELECT + START opens the settings menu)
 *   START        1 player start; START on the second controller: 2 players
 *   START + A    shows or hides the frame rate
 *
 * The second controller plays player 2; its SELECT inserts a coin in the
 * second slot, the same way. Rapid fire, when set for A: 4 frames pressed, 4
 * released.
 */
#ifndef CT_INPUT_H
#define CT_INPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Pad buttons: those of io::GamePadState mapped by the board, the host's
 * keyboard (host_sdl.h uses the same bits). */
#define CT_PAD_A 0x001
#define CT_PAD_B 0x002
#define CT_PAD_X 0x004
#define CT_PAD_Y 0x008
#define CT_PAD_SELECT 0x010
#define CT_PAD_START 0x020
#define CT_PAD_UP 0x040
#define CT_PAD_DOWN 0x080
#define CT_PAD_LEFT 0x100
#define CT_PAD_RIGHT 0x200
#define CT_PAD_COIN 0x400   /* a coin key of its own (host: 5) */
#define CT_PAD_START2 0x800 /* a 2 player start key (host: 2) */

typedef struct
{
    uint32_t prev, prev2;
    int select_used, select2_used;
    int coin, coin2;
    int wait_release;
    uint32_t frame;
} ct_pads_t;

/* Clears the state; buttons held now count only once
 * released (after the settings menu, which returns with buttons still down). */
void ct_pads_reset(ct_pads_t *s);

/* One frame: the two controllers to CT_IN_* bits. *settings is set when
 * SELECT + START was pressed, *fps when START + A was. */
uint32_t ct_pads_map(ct_pads_t *s, uint32_t p1, uint32_t p2, int rapid_a, int *settings, int *fps);

#ifdef __cplusplus
}
#endif

#endif
