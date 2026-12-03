/* Layer indices: single source of truth for charybdis.keymap, charybdis_right.overlay and the C files in extras/src */
#ifndef CHARYBDIS_LAYERS_H
#define CHARYBDIS_LAYERS_H

#define BASE    0
#define MAC     1  /* switched by firmware: BLE profile 5 (extras/src/mac_mode.c) */
#define NAV     2
#define MAC_NAV 3  /* conditional: MAC + NAV */
#define SYM     4
#define MEDIA   5
#define PFX     6  /* held B: Ctrl+B sent once; the layer is empty and only drives the B key light */

#endif
