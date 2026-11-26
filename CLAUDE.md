# kybr-conf

Everything keyboard-related: ZMK firmware per keyboard, a host-side client, and remaps.
Moved here from the old `corne-conf` repo on 2026-11-26 (history kept via `git subtree`, under `corne/`).
This file is the context handover from that session; the rest of its context is in this project's Claude memory (Fraedi plan link, Charybdis notes, BT 2M PHY fix, RGB indicators).

## Layout

- `corne/` — Corne (nice!nano v2 + nice!view, ZMK v0.3). Firmware only.
  - `config/` — `corne.keymap`, `corne.conf`, `west.yml` (west `self.path: config`).
  - `src/layer_ble_service.c`, `Kconfig`, `dts/` — custom BLE GATT service publishing the active layer (central only).
  - `build.sh` / `build` — Docker builds (`zmkfirmware/zmk-build-arm:stable`) → `firmware/corne_{left,right}.uf2`. `build` adds Studio over USB on the left.
- `charybdis/` — Charybdis 4x6 firmware (see below). Based on Vzhao-L/zmk-for-charybdis @ 45ee4baf5dc7 (plain copy, no history, its `.github/` dropped); keymap since rewritten (v2).
  - `config/` — `charybdis.keymap`, `charybdis.conf`, `charybdis.json`, `west.yml` (pulls `zmk-pmw3610-driver`), `boards/shields/charybdis/` (shield defs, `charybdis_right.overlay` has the trackball).
  - `config/layers.h` — single source of layer numbers; included via `charybdis.dtsi` (not from the keymap: a second include breaks the ninja dep graph), the overlay and the C files.
  - `extras/` — Zephyr module (`zephyr/module.yml`, `CMakeLists.txt`, `Kconfig`, `dts/bindings/`, `src/`), passed by `build.sh` via `-DZMK_EXTRA_MODULES=/workspace/extras`. Named `extras` because ZMK already has a module named "module". Central-only C: `layer_lock.c` (`&lk`), `mac_mode.c` (Mac layer by BT profile), `layer_color.c` (layer LED colour + split sync).
  - `build.yaml` — unused (leftover from CI; CI is gone).
  - `build.sh` — Docker build like Corne's → `firmware/charybdis_{left,right}.uf2`. Studio over USB on the RIGHT (central).
  - `flash` — same as Corne's; `.flash-sides` gets recreated on first flash.
  - `zmk/ zephyr/ modules/ zmk-pmw3610-driver/ build-out/ .west/ firmware/` — own local west workspace, gitignored.
- `host/` — Go client (`cornd` daemon, `cornectl` CLI) reading the layer service over BlueZ. Root `go.mod`. Config: `~/.config/corned/config.yaml` (`device_name`). Still Corne-named; goal is to make it work with any keyboard. `make install` from the root.
- `remaps/` — planned: remaps for built-in keyboards (e.g. the laptop's).
- No CI: `.github/workflows/` was deleted; all builds are local via each keyboard's `build.sh`.

## Charybdis 4x6 (AliExpress, wireless, per-key RGB)

- Runs ZMK; BLE/USB name `XI-MK1_2`, USB `1d50:615e`.
- Firmware source: https://github.com/Vzhao-L/zmk-for-charybdis (fork of HeeTuic/zmk-for-charybdis). ZMK v0.3, `nice_nano_v2`, shield `charybdis_left/right`, PMW3610 driver from `DoctorWangWang/zmk-pmw3610-driver`. Already has `CONFIG_BT_CTLR_PHY_2M=n`.
- **Right half (trackball) is the central.** Only it does USB HID and ZMK Studio over USB (`/dev/ttyACM0`, group `uucp`). Left half over USB = charge only (0 interfaces).
- Studio locking is off (no `&studio_unlock` needed).
- Before first flash: back up `CURRENT.UF2` from each half's `NICENANO` drive. Done: stock firmware is in `charybdis/stock/{left,right}.uf2`.
- Boards are clone nice!nanos ("Daxiong NICE NANO", SoftDevice S140 6.1.1): bootloader drive is labelled `DXNICEBOOT`, not `NICENANO` (`flash` handles both).
- After flashing: ZMK Studio → **Restore Stock Settings**. Saved Studio edits survive a flash and get reinterpreted against the new firmware (a stock `&to 1` leftover turned the Tab/Sym thumb into `u_lt Base 0`).
- Gotcha: if BT "connected" but nothing types, the active BT slot is a different one (keyboard keeps advertising). Cycle with Media layer BT_SEL keys.

### v2 keymap (`charybdis/config/charybdis.keymap`)

- Miryoku-based, QWERTY, no home row mods. Spec/visual: Fraedi page "Charybdis Miryoku" https://fraedi.ai/artifacts/2ecbd066-1eca-4192-ae3e-97c654237b2b (v2 tab).
- Layers (`layers.h`): BASE 0, MAC 1, NAV 2, MAC_NAV 3, SYM 4, MEDIA 5. Base thumbs: `u_lt` MEDIA/Esc, NAV/Space, SYM/Tab, then Enter, Space, LMB, RMB, Backspace; NAV adds Del on the right bottom thumb.
- Left thumbs (hold-tap `&u_lt`, balanced, 200 ms): Esc = Media, Space = Nav, Tab = Sym. Right thumbs: Enter, Space; right bottom Backspace (Del on Nav). Left bottom thumbs: LMB, RMB.
- Lock: Z on NAV/SYM/MEDIA is `&lk <layer>` (`extras/src/layer_lock.c`); press Z again to unlock. Lock steps aside while another layer is held. NAV/SYM/MEDIA thumbs are transparent so layer keys still work while locked.
- NAV: F-keys on the number row, clipboard/arrows/Home/End/PgUp/PgDn on the right. SYM: bracket/symbol grid on the right hand. MEDIA: BT select/clear, RGB toggle/brightness, volume/media, output toggle.
- No auto-mouse. Trackball scrolls while NAV (or MAC_NAV) is the topmost layer and goes slow/precise while SYM is topmost (`scroll-layers`/`snipe-layers` in `charybdis_right.overlay`, driver compares against the highest active layer).
- Mac mode: BT slot 5 (profile index 4) activates MAC (`extras/src/mac_mode.c`); conditional layer MAC+NAV → MAC_NAV swaps clipboard / Home / End / PrtSc to Cmd variants. USB is always Linux.
- Num layer kept commented out at the end of the keymap (no key reaches it). Fun, Mouse, Scroll and Slow layers deleted.
- Original (stock) keymap, for reference only: layer 0 base, purple thumb `&to 1`, layer 1 had BT_NXT/BT_CLR/RGB keys, layers 2-10 empty, no `&bootloader` key. Now `&boot` / `&bt_clr` are double-tap-guarded keys on NAV/SYM/MEDIA (`boot`, `bt_clr` in the keymap).

### LEDs and trackball

- 29 left + 27 right per-key LEDs, driven as underglow (`zmk,underglow`) — no per-key control without a module like zmk-rgb-matrix.
- `extras/src/layer_color.c`: whole board is one solid colour per active layer (full saturation: Base blue hue 220, Nav teal 170, Sym green 120, Media purple 275). Synced to the left half via `rgb_ug` split invoke. Full LED state (effect, colour+brightness, on/off) is resent to the left ~2 s after it connects (timing assumption).
- Power (`charybdis.conf`): LEDs auto-off after 30 s idle (`ZMK_IDLE_TIMEOUT`), deep sleep after 30 min (`ZMK_IDLE_SLEEP_TIMEOUT`). The left-half connect sync skips on/off while the central is idle.
- `CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER=n`: RGB off no longer cuts LED power; Ext pwr key removed. RGB fx/hue/sat keys removed from Media.
- Trackball knobs (build-time only): `PMW3610_CPI` (400), `SNIPE_CPI` (200), `SCROLL_TICK` (70), orientation 90 + invert X, 125 Hz SW polling. `scroll-layers = <NAV MAC_NAV>`, `snipe-layers = <SYM>` in the overlay.

## Planned / open

- (a) Flash + hardware test (back up `CURRENT.UF2` first): thumb order, tap/hold balanced timing, Z lock/unlock, scroll on Nav / slow on Sym, slot-5 Mac mode, layer colours on both halves, trackball with RGB off. If the ball still works with RGB off, re-enable the ext-power cut for battery.
- (b) Later: upgrade to ZMK main + matching PMW3610 driver, then zmk-rgb-matrix for per-key layer/BT/battery indicators. Our C uses v0.3 APIs and needs porting; ZMK main has native layer locking that may replace `&lk`.
- Layer BLE service: copy per keyboard for now; maybe a shared ZMK module later.
- Corne build may not actually compile `layer_ble_service.c` (unverified — no object in the stale `build-out`).
- Old "Keyboard Upgrade Plan" Fraedi page (#legends) holds the superseded merged-layout spec; the "Port the merged layout" item is dropped.
