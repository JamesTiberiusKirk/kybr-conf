/* Layer indices: single source of truth for charybdis.keymap, charybdis_right.overlay and the C files in extras/src */
#ifndef CHARYBDIS_LAYERS_H
#define CHARYBDIS_LAYERS_H

#define BASE    0
#define MAC     1  /* switched by firmware: BLE profile 5 (extras/src/mac_mode.c) */
#define GAME    2  /* toggled by MEDIA + G; below NAV/SYM/MEDIA so those still work on top of it */
#define NAV     3
#define MAC_NAV 4  /* conditional: MAC + NAV */
#define SYM     5
#define MEDIA   6
#define GAME_MEDIA 7  /* conditional: GAME + MEDIA; blocks BT select/clear, boot and the layer lock */
#define PFX     8  /* held B: Ctrl+B sent once; the layer is empty and only drives the B key light */

#endif
