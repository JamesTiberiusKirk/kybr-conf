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
  - `config/` — `charybdis.keymap`, `charybdis.conf`, `charybdis.json`, `west.yml` (pins ZMK main + `badjeff/zmk-pmw3610-driver`), `boards/shields/charybdis/` (shield defs, `charybdis_right.overlay` has the trackball + listener layer overrides).
  - `config/layers.h` — single source of layer numbers; included via `charybdis.dtsi` (not from the keymap: a second include breaks the ninja dep graph), the overlay and the C files.
  - `extras/` — Zephyr module (`zephyr/module.yml`, `CMakeLists.txt`, `Kconfig`, `src/`), passed by `build.sh` via `-DZMK_EXTRA_MODULES=/workspace/extras`. Named `extras` because ZMK already has a module named "module". Central-only C: `mac_mode.c` (Mac layer by BT profile), `name_sync.c` (BT name follows the config).
  - `build.yaml` — unused (leftover from CI; CI is gone).
  - `build.sh` — Docker build like Corne's → `firmware/charybdis_{left,right}.uf2`. Studio over USB on the RIGHT (central).
  - `flash` — same as Corne's; `.flash-sides` gets recreated on first flash.
  - `zmk/ zephyr/ modules/ zmk-pmw3610-driver/ build-out/ .west/ firmware/` — own local west workspace, gitignored.
- `host/` — Go client (`cornd` daemon, `cornectl` CLI) reading the layer service over BlueZ. Root `go.mod`. Config: `~/.config/corned/config.yaml` (`device_name`). Still Corne-named; goal is to make it work with any keyboard. `make install` from the root.
- `remaps/` — planned: remaps for built-in keyboards (e.g. the laptop's).
- No CI: `.github/workflows/` was deleted; all builds are local via each keyboard's `build.sh`.

## Charybdis 4x6 (AliExpress, wireless, per-key RGB)

- Runs ZMK; BLE/USB name `Charybdis` (`CONFIG_ZMK_KEYBOARD_NAME`, was `XI-MK1_2` until 2026-12-02), USB `1d50:615e`. A name saved in the right half's settings (`bt/name`) overrides the config, so `extras/src/name_sync.c` (central) rewrites it 2 s after boot when it differs. Writing the name over BT from the host is refused (NotAuthorized).
- Gotcha: a firmware change that adds/removes a BT service (e.g. the left-battery proxy) shifts the GATT table; the Linux laptop then shows "connected" with no input device. Fix: `bluetoothctl remove`, BT clear on the keyboard, pair again.
- Firmware source: https://github.com/Vzhao-L/zmk-for-charybdis (fork of HeeTuic/zmk-for-charybdis), since ported to **ZMK main** (post-v0.3.0, Zephyr 4.1): zmk pinned `4de3133` (2026-11-14), `badjeff/zmk-pmw3610-driver` pinned `44b4a76` (compatible `pixart,pmw3610-alt`, `CONFIG_PMW3610_ALT_*`). Docker image `zmkfirmware/zmk-build-arm:4.1`, board `nice_nano//zmk`, shield `charybdis_left/right`. Has `CONFIG_BT_CTLR_PHY_2M=n`. **Rollback** to ZMK v0.3: git commit `c1e6d96` (rebuild; needs its old west workspace) or the stock firmware in `charybdis/stock/`. CI workflow/`build.yaml` still target v0.3 (`nice_nano_v2`) and are not updated.
- **Right half (trackball) is the central.** Only it does USB HID and ZMK Studio over USB (`/dev/ttyACM0`, group `uucp`). Left half over USB = charge only (0 interfaces).
- Studio locking is off (no `&studio_unlock` needed).
- Before first flash: back up `CURRENT.UF2` from each half's `NICENANO` drive. Done: stock firmware is in `charybdis/stock/{left,right}.uf2`.
- Boards are clone nice!nanos ("Daxiong NICE NANO", SoftDevice S140 6.1.1): bootloader drive is labelled `DXNICEBOOT`, not `NICENANO` (`flash` handles both).
- After flashing: ZMK Studio → **Restore Stock Settings**. Saved Studio edits survive a flash and get reinterpreted against the new firmware (a stock `&to 1` leftover turned the Tab/Sym thumb into `u_lt Base 0`).
- Gotcha: if BT "connected" but nothing types, the active BT slot is a different one (keyboard keeps advertising). Cycle with Media layer BT_SEL keys.

### v2 keymap (`charybdis/config/charybdis.keymap`)

- Miryoku-based, QWERTY, no home row mods. Spec/visual: Fraedi page "Charybdis Miryoku" https://fraedi.ai/artifacts/2ecbd066-1eca-4192-ae3e-97c654237b2b (v2 tab).
- Layers (`layers.h`): BASE 0, MAC 1, NAV 2, MAC_NAV 3, SYM 4, MEDIA 5, PFX 6. Base thumbs: plain LGUI, `u_lt` NAV/Space, `u_lt` MEDIA/Esc, then Enter, `u_lt` SYM/Space, LMB, RMB, RAlt; NAV has Del on the right bottom thumb. Backspace is the top-right outer key (old RAlt spot), Tab the top-left outer key (old GUI spot).
- Left thumbs (physically inner to outer: 48, 49, 50; the physical-layout x coords are reversed): GUI (48, plain, so it can be held), Space/hold Nav (`&u_lt`, balanced, hold after 170 ms, tap if another key was typed in the last 120 ms), Esc/hold Media (50). Right thumbs: Enter, Space/hold Sym (52); right bottom RAlt (Del on Nav). Left bottom thumbs: LMB, RMB; both together = middle click (combo `combo_mclk`, 30 ms).
- B on Base is `&b_ht` (tap-preferred, 200 ms, prior idle 120 ms): tap b, hold sends Ctrl+B once (macro `ctrl_b`) and holds the empty layer PFX until release, which lights the B key (41) blue via `cond_pfx` / `ov_pfx` in `charybdis_rgb.dtsi`. Holding B no longer auto-repeats b. Hardware-verified 2026-12-03 (hold and blue light); it needs a pause before the press, by design.
- Lock: Z on NAV/SYM/MEDIA is `&tog <layer>` (ZMK main native layer locking: hold the thumb, tap Z, release; press Z again to unlock). Our own `&lk` is gone, so no "one lock at a time" and no "lock steps aside while another layer is held" (a locked MEDIA hides a held NAV). NAV/SYM/MEDIA thumbs are transparent so layer keys still work while locked.
- NAV: F-keys on the number row, browser Back/Forward (`&mkp MB4`/`MB5`) on W/E, clipboard/arrows/Home/End/PgUp/PgDn on the right. SYM: bracket/symbol grid on the right hand. MEDIA: BT select/clear, RGB toggle/brightness, volume/media, output toggle.
- No auto-mouse. Trackball scrolls while NAV (or MAC_NAV) is active and goes slow (x1/2) while SYM is active, via `zmk,input-listener` layer overrides in `charybdis_right.overlay` (first match wins, so declared MEDIA > SYM > MAC_NAV > NAV; MEDIA is an empty override = plain pointer).
- Mac mode: BT slot 5 (profile index 4) activates MAC (`extras/src/mac_mode.c`); conditional layer MAC+NAV → MAC_NAV swaps clipboard / Home / End / PrtSc to Cmd variants. USB is always Linux.
- Num layer kept commented out at the end of the keymap (no key reaches it). Fun, Mouse, Scroll and Slow layers deleted.
- Original (stock) keymap, for reference only: layer 0 base, purple thumb `&to 1`, layer 1 had BT_NXT/BT_CLR/RGB keys, layers 2-10 empty, no `&bootloader` key. Now `&boot` / `&bt_clr` are double-tap-guarded keys (`&boot` wraps `&bootred`, `extras/src/behavior_boot_red.c`: paints that half red, then writes the UF2 magic 0x57 straight to GPREGRET and resets (hardware-verified; on Zephyr 4.1 neither `sys_reboot(RST_UF2)` nor ZMK's `bootmode_set` path kept these clones in the bootloader); nodes in `charybdis_rgb.dtsi`, both halves) on NAV/SYM/MEDIA (`boot`, `bt_clr` in the keymap).

### LEDs and trackball

- 29 left + 27 right per-key LEDs (WS2812 over SPI3, P0.10), see the next bullet.
- LEDs: `gudzpoz/zmk-rgb-matrix` pinned `3f1ce9b` replaces ZMK underglow; per-half `keypaw,rgb-matrix` node `rgb` in the shield overlays, `mapping` = key position under each LED in chain order (measured on hardware: chains start at the thumbs, then zig-zag column by column from the inner column, bottom to top; thumbs confirmed). All lighting is in `boards/shields/charybdis/charybdis_rgb.dtsi` (identical on both halves, overlays composite in declaration order). Everything not explicitly lit is OFF (no dimming): Base = whole board warm white (0xffa050) with the three layer thumbs 50/49 (left) and 52 (right) in purple/teal/green on top; on Base the BT slot keys 1-5 show the active slot (green connected, blue pulse bonded-not-connected, red pulse open), outer Shift keys show each half's own battery (green 50%+, yellow 20-49, red <20), breathing while that half has USB power, solid green once it reads 100% (voltage-based, may go solid slightly early) and host Caps Lock (red); NAV/SYM/MEDIA (topmost only, MAC/MAC_NAV ignored) cover the board with a black overlay (hides status lights), then light only the keys that do something in the layer colour (teal 0x00ffd4 / green 0x00ff00 / purple 0x9500ff) and the held thumb white. Not reproducible vs the Fraedi page: Caps Word light (ZMK exposes no state; only host Caps Lock) and paired/empty state of inactive BT slots (module only knows the active profile). `idle-brightness = 0` blanks LEDs on idle; Media keys `&rgb_matrix RGB_TOG/BRI/BRD`. `extras/src/layer_color.c` deleted.
- Power (`charybdis.conf`): LEDs auto-off after 5 min idle (`ZMK_IDLE_TIMEOUT`; the trackball has `force-awake`, so it stays in full run mode exactly while the LEDs are on), deep sleep after 30 min (`ZMK_IDLE_SLEEP_TIMEOUT`). Each half's idle timer only sees its own activity, so `extras/src/activity_sync.c` (central) runs `&wake` (`extras/src/behavior_wake.c`, node in `charybdis_left.overlay`) on the left at most once per second on right-side activity; the left then idles/sleeps with the right. `kscan0` has `wakeup-source` (keys wake a half from deep sleep; one key per half, the waking press is not typed). A half on USB power never deep-sleeps. The left-half connect sync skips on/off while the central is idle.
- `CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER=n`: RGB off no longer cuts LED power; Ext pwr key removed. RGB fx/hue/sat keys removed from Media.
- Trackball (overlay, DT props on the `pixart,pmw3610-alt` node): `cpi = <400>`, `swap-xy; invert-x; invert-y;` (hardware-verified: old orientation 90 + invert X needed invert-y on the new driver), 125 Hz ~ `CONFIG_PMW3610_ALT_REPORT_INTERVAL_MIN=8`, `PMW3610_ALT_INIT_POWER_UP_EXTRA_DELAY_MS=1000`. Scroll = mapper + horizontal invert (both axes natural). Smooth scrolling is on (`CONFIG_ZMK_POINTING_SMOOTH_SCROLLING`, 16 units per wheel click on Linux/Windows; changes the BT HID service; the Linux laptop picked it up without a re-pair on 2026-12-03, other hosts may need one): NAV uses scaler 1/4 (about the old ~1 click per 70 counts, tune on hardware); MAC_NAV has its own override, declared first, with the coarse scalers 1/7 and 1/10 because macOS ignores the resolution multiplier and ZMK sends fine units to every host; slow = `zip_xy_scaler 1 2` (old SNIPE_CPI 200).

## Planned / open

- Flashing: a half that goes dark after a flash is most likely a cut-off write (2026-12-03: left unplugged too early, looked dead; the same file flashed again worked). `flash` prints `✓ flashed` as soon as the drive disappears, so that line is not proof. Recovery: double-tap the physical reset button (the Boot key needs running firmware), flash again, leave the cable in until the lights are back.
- (a) Flash + hardware test (back up `CURRENT.UF2` first): thumb order, tap/hold balanced timing, Z lock/unlock, scroll on Nav / slow on Sym, slot-5 Mac mode, layer colours on both halves, trackball with RGB off. If the ball still works with RGB off, re-enable the ext-power cut for battery.
- (b) Step 2: per-layer colours, Mac/BT/battery indicators via rgb-matrix overlays once the LED order is confirmed.
- Layer BLE service: copy per keyboard for now; maybe a shared ZMK module later.
- Corne build may not actually compile `layer_ble_service.c` (unverified — no object in the stale `build-out`).
- Old "Keyboard Upgrade Plan" Fraedi page (#legends) holds the superseded merged-layout spec; the "Port the merged layout" item is dropped.
