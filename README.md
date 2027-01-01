# X1 Fold

An [Omarchy](https://omarchy.org/) shell plugin for the **Lenovo ThinkPad X1 Fold 16 Gen 1**.

It treats the folding OLED as a real posture, not just a rotated monitor: any of the four orientations, a clamshell “keyboard on glass” mode that blacks out the lower half, auto-rotate from the chassis accelerometers, and an on-screen keyboard for tablet use.

Built with help from Grok. Your mileage may vary: this is one ThinkPad X1 Fold 16 Gen 1 on Omarchy 4. Other kernels, Hyprland builds, firmware, and accessories can behave differently.

![X1 Fold settings panel](screenshots/panel.png)

<p align="center"><sub>Settings panel (Event Horizon). Left-click the bar widget to open it.</sub></p>

## What it does

**Clamshell** is the folded posture. Fold the panel, set the Bluetooth keyboard on the lower half, and work on the top half only. The plugin:

- Reserves that lower region so tiled windows cannot sit under the keys. While clamshell or the on-screen keyboard is up, Omarchy's floating layout opens and centers its windows in that visible viewport instead of the full portrait panel
- Insets Omarchy Quickshell overlays to the visible area while clamshell or the on-screen keyboard is up, so scrims, clicks, and cards stay above that band. Omarchy 4.5 still sizes those overlays to the full Quickshell screen, and there is no usable-area hint that would make the stock copies do it. `setup.sh` therefore keeps publisher-owned clones `dubhagen.menu`, `dubhagen.image-picker`, `dubhagen.osd`, `dubhagen.clipboard`, `dubhagen.emojis`, `dubhagen.dock`, and `dubhagen.polkit`. The password dialog is that polkit clone, so its card centers in the visible half. Each run copies the current built-in and applies the clamshell inset from `state.json`. The dock clone is the icon app grid, opened from the floating-workspace apps button and from Super+Alt+Space on any layout, including scrolling. A clone does not receive the host shell, so that dock reads `shell.json` and the desktop entries itself: pins in your `shell.json` win, and a file without pins keeps the defaults. The icon chooser and the pin strip stay populated. The theme wallpaper, still or motion, is cropped with a click-through Bottom layer (`dubhagen-x1fold-wallpaper`) sized to the visible half, because Hyprland keeps the stock Background layer full-output. Other plugins can read `omarchy-shell dubhagen.x1fold usableArea`. With clamshell off and the keyboard hidden, overlays stay full screen. Voxtype settings use that same visible half: `setup.sh` keeps a copy of the packaged panel under `~/.local/share/x1fold`, insets only the settings window, and a post-update hook rebuilds the copy when the package changes, while meetings and history stay as Voxtype ships them.
- In clamshell only, the screensaver overlay is configured to the visible half. Omarchy draws it as a layer anchored to the whole output, and a layer rule cannot resize that. A small Hyprland plugin sets the layer's bottom margin to the folio cover, which is the height Hyprland then configures, so the effect is composed for that half. Outside clamshell the margin stays zero and the overlay is the full panel.
- While clamshell or the on-screen keyboard is up, Super+F, YouTube, and other fullscreen clients use that same viewport float (cinema mode to the app, no compositor gaps). The bar parks for that duration on the fullscreen workspace only. Exit tiles the window back into its original split, restores the focus border, and brings the bar back. YouTube’s own fullscreen (the player’s F key or fullscreen button) is the same float, and leaving that fullscreen returns the window to the tiled desktop. Super+F still toggles cinema for the window itself and stays up until Super+F again, unless the app then leaves a fullscreen it requested. Outside clamshell and with the on-screen keyboard hidden, Super+F is stock covering fullscreen. While any window on the workspace that is on screen is playing, the plugin holds a Wayland idle inhibitor, so the screensaver and lock wait even when the window is tiled or unfocused. Playing means MPRIS status Playing, or an uncorked audio stream from that window when MPRIS does not say the player is paused or stopped. Pausing, stopping, or switching to a workspace that is not playing drops the inhibitor and lets the normal idle timeout run.
- Paints the covered half true black (`#000000`) on an Overlay layer so those OLED pixels turn off
- Swallows input on the covered half
- Scales the Omarchy theme wallpaper to the visible half (`PreserveAspectCrop` on a click-through Bottom layer over the stock wallpaper, including overlap). Motion backgrounds (video and gif) play in that same layer, cropped the same way, and the stock video renderer is paused while the folio is closed so it does not keep drawing the full panel. Full panel leaves the stock full-output wallpaper.
- Leaves the on-screen keyboard available. While it is up, that bottom strip is masked and windows and fullscreen stay above the keys. With the folio closed, the keys sit at the bottom of the visible area, above the black cover.

There is no xrandr-style crop on this panel. The Wayland equivalent is `hl.monitor({ mode = "…" })`, but the OLED only advertises `2024×2560@60`, and Intel’s scaler can only Full / Center / Full-aspect a smaller mode — it cannot pin a half-height framebuffer to the top. So clamshell is a compositor reserved region plus a true-black overlay, not a different video mode.

Covering fullscreen always uses the whole output; `reserved_area` does not apply to it. Maximize keeps compositor gaps and borders, and Hyprland will not move or resize a maximized window. In clamshell the screensaver overlay is configured to the visible half. Other fullscreen clients do the same while clamshell or the on-screen keyboard is up. The plugin parks the bar only while that workspace is the one on screen — the same visual as covering-fullscreen on the full panel, cropped to the OLED half. Other workspaces keep the bar and their normal tiling. Switching back to the fullscreen workspace parks the bar again.

**Full panel** (tablet) is the other posture: the whole OLED is the desktop. Rotate it to any of the four orientations. Use the on-screen keyboard when the hardware keyboard is away. While that keyboard is up, windows and fullscreen use only the space above the keys.

Each rotate maps the Wacom HID 52BA touchscreen and pen (`i2c-WACF2200:00`, Hyprland names `wacom-hid-52ba-finger` / `wacom-hid-52ba-pen`) to the same transform as the OLED. Hyprland does not follow the monitor for touch, so landscape would otherwise keep taps in native portrait space.

- Output stays **Auto**. Binding the digitizer to `eDP-1` maps taps into the usable layout box (minus bar/OSK exclusive zones). The bar and notifications then get no touches, and OSK taps land on the window.
- Transform is written only when the OLED is actually rotated (`input.touchdevice` / `input.tablet`, plus those two devices). Returning to portrait drops that block and runs `hyprctl reload`.
- Do not write `transform = 0`. An explicit 0 is “set” and replaces the live libinput matrix; reload cannot restore the native mapping, and the bar stops receiving taps. Recreating the Wacom HID (unbind/rebind `i2c-WACF2200:00`, same idea as `omarchy restart trackpad`) does. `omarchy restart shell` is not enough.

Portrait → landscape → portrait, including the bar, is the verified path. The folio keyboard touchpad is a pointer and is left alone.

**Active Pen.** Hover already moves the cursor. **Pen as mouse** (on by default; the panel switch, or `x1fold pen toggle`) turns the tip into a left click and a barrel button into a right click at that cursor. The eraser end stays an eraser. **Pen only** leaves the pen on the tablet protocol, which is what a drawing app expects. The helper does not grab the digitizer, so hover and pen-aware apps keep working. In mouse mode a pen-aware app can see the tip twice, once as a pen and once as a click.

Reading the pen needs a udev `uaccess` tag on `Wacom HID 52BA Pen`. The session user is not in the `input` group. `setup.sh --boot` installs the rule with the folio-keyboard hook. To install only that rule:

```bash
sudo install -m 644 contrib/udev-x1fold-pen.rules /etc/udev/rules.d/66-x1fold-pen.rules
sudo udevadm control --reload
sudo udevadm trigger --subsystem-match=input --action=change --sysname-match='event*'
```

The trigger has to select the event node. A match on the pen’s name hits the parent input device and leaves `/dev/input/event*` unchanged, so the helper still cannot read the pen. The rule itself only tags `Wacom HID 52BA Pen`. The daemon retries, so clicks follow the switch after that trigger without another shell restart. Hover still moves the cursor in both positions; Hyprland does that on its own.

**Auto-rotate** reads the two `accel_3d` IIO sensors. It is paused while the screensaver is up, and for a few seconds after, so a noisy sample cannot flip the desktop on wake.

Omarchy’s idle-wake path re-enables the internal panel *without* a transform, and this OLED is natively portrait. The plugin watches screensaver dismiss, DPMS restore, and `monitoradded` / `configreloaded`, then puts the saved orientation back.

**Dual battery** is a separate bar widget. The Fold has two cells (~50 Wh + ~14.6 Wh). The bar icon already follows UPower’s combined DisplayDevice. The open panel’s size, rate, and time come from `omarchy-battery-status`, which stops at the first cell. `setup.sh` keeps a publisher-owned `dubhagen.power` clone, refreshed from the current built-in on every run, and changes one command to `x1fold-battery-status` (`~/.local/bin/x1fold-battery-status`). With a single cell that command is the stock tool. That clone is not part of `dubhagen.x1fold`; uninstalling the fold plugin leaves it installed.

## Requirements

- Omarchy 4 with Hyprland (Lua config: `hyprctl eval "hl.monitor({...})"`)
- ThinkPad X1 Fold 16 Gen 1 (Sharp 2024×2560 OLED, `eDP-1`)
- Optional: ThinkPad Bluetooth TrackPoint Keyboard
- `wayland`, `pango`, `cairo`, and `libxkbcommon` to build the on-screen keyboard (usual Arch desktop already has these)

Other folding PCs are untested. The accelerometer map and native portrait panel are specific to this chassis.

## Install

`omarchy plugin add` copies this repo into the plugins directory and enables the bar widget. Keybindings, the on-screen keyboard, clamshell insets, and the reserved area come from `setup.sh`, which you run from that checkout:

```bash
omarchy plugin add https://github.com/dubhagen/omarchy-x1fold.git --enable
~/.config/omarchy/plugins/dubhagen.x1fold/setup.sh
```

A separate checkout works too. `setup.sh` symlinks it to `~/.config/omarchy/plugins/dubhagen.x1fold`. When the checkout is already that directory, it stays a normal folder.

```bash
git clone https://github.com/dubhagen/omarchy-x1fold.git ~/Projects/omarchy/x1fold-plugin
cd ~/Projects/omarchy/x1fold-plugin
./setup.sh
```

`setup.sh` will:

1. Use this checkout as `~/.config/omarchy/plugins/dubhagen.x1fold`
2. Put `x1fold` on your `PATH` (`~/.local/bin/x1fold`)
3. Enable the bar widget (right section)
4. Build `wvkbd-deskintl` into `~/.local/bin` and install keybindings, layer rules, TrackPoint-keyboard input, and Omarchy menu entries
5. Refresh `dubhagen.power` from `omarchy.power` and point its battery command at `x1fold-battery-status`
6. Refresh `dubhagen.menu`, `dubhagen.image-picker`, `dubhagen.osd`, `dubhagen.clipboard`, `dubhagen.emojis`, `dubhagen.dock`, and `dubhagen.polkit` from the current built-ins and inset them in clamshell. The polkit clone is the superuser password dialog, centered in the visible half. The menu clone fills Apps from desktop entries when the shell proxy returns no usable rows. The dock clone insets the app grid, including when Super+Alt+Space opens it on a scrolling workspace. A clone does not receive the host shell, so the dock reads `shell.json` and the desktop entries itself: pins in your `shell.json` win, and a file without pins keeps the defaults

Those ids are the publisher’s. The install does not take a clone in your own user namespace, and it does not run `omarchy plugin clone` (that command always names the copy after the unix user). The next `./setup.sh` copies upstream again and reapplies only that patch, so an edit inside `~/.config/omarchy/plugins/dubhagen.*` does not survive. A clone you made yourself, without this installer’s marker, is left in place.
7. When Voxtype settings are linked from the package, keep an inset copy of that panel so the settings window stays in the visible half. Meetings and history stay as Voxtype ships them
8. Restart the Omarchy shell

To also install the Bluetooth-keyboard-at-LUKS initramfs hook, the libinput quirk so disable-while-typing applies to the folio keyboard on Bluetooth and USB-C, and the Active Pen udev rule (needs `sudo` in a terminal):

```bash
./setup.sh --boot
```

Uninstall desktop integration before removing the plugin. `omarchy plugin remove` deletes the checkout, and `setup.sh` is inside it.

```bash
~/.config/omarchy/plugins/dubhagen.x1fold/setup.sh --uninstall
omarchy plugin remove dubhagen.x1fold
```

That leaves `dubhagen.power`, the overlay clones (`dubhagen.menu`, `dubhagen.image-picker`, `dubhagen.osd`, `dubhagen.clipboard`, `dubhagen.emojis`, `dubhagen.dock`, `dubhagen.polkit`), and `~/.local/bin/x1fold-battery-status` installed. When this install owns the Voxtype settings link, uninstall points it back at the packaged panel and removes the inset copy. The power panel still calls that command. Without a clamshell `state.json` the insets stay inactive. The menu clone still lists Apps from desktop entries, because the shell proxy drops those objects even on the full panel. The dock clone still reads `shell.json` and the desktop entries the same way, so the pin strip and the icon chooser stay populated without that state file. A development symlink is removed by `--uninstall`. A checkout created by `omarchy plugin add` stays until `omarchy plugin remove`.

## Usage

### Bar widget

Lives in the right section of the Omarchy bar.

| Click | Action |
| --- | --- |
| Left | Open the panel |
| Right | Toggle clamshell |
| Middle | Cycle orientation |

### Keybindings

| Shortcut | Action |
| --- | --- |
| <kbd>Super</kbd>+<kbd>R</kbd> | Cycle orientation |
| <kbd>Super</kbd>+<kbd>Shift</kbd>+<kbd>R</kbd> | Toggle clamshell |
| <kbd>Super</kbd>+<kbd>Alt</kbd>+<kbd>R</kbd> | Toggle on-screen keyboard |
| <kbd>Super</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>R</kbd> | Full panel (clamshell off) |

The Omarchy menu also has a **Hardware → X1 Fold** submenu.

### CLI

```bash
x1fold status
x1fold rotate portrait|portrait-flip|landscape|landscape-flip|cycle
x1fold clamshell on|off|toggle
x1fold osk on|off|toggle
x1fold autorotate on|off|toggle
x1fold overlap 0          # -50..50, snapped to 5 px
x1fold cover-ratio 0.50
x1fold tablet             # clamshell off
x1fold apply
```

`x1fold status` prints JSON (orientation, reserved pixels, monitor, …).

## Clamshell overlap

**Overlap** is extra reserved space on top of the half-screen split, from **−50 to +50** logical pixels. **0** is a clean half.

- **Negative** reveals more screen below the fold.
- **Positive** adds black reserved space above the keyboard, for the top/back edge of the ThinkPad Bluetooth keyboard.

The panel slider steps by 5 px, with − / + on either side. The same value is `x1fold overlap N`.

## Folio keyboard

The ThinkPad TrackPoint Keyboard presents as an external HID on Bluetooth (`17ef:613e`, `X1FKeyboard` or `ThinkPad Bluetooth TrackPoint Keyboard`) and USB-C (`17ef:6142`, Primax). Stock libinput will not suppress its touchpad while you type on an external keyboard. The plugin’s Hyprland device block turns disable-while-typing on those pointers (both names and both buses) and uses a slower key-repeat. Tap-to-click stays on.

Once typing is underway, libinput keeps the touchpad off for 500 ms after the last key. Hyprland 0.56 has no setting for that pause (libinput allows 100–5000 ms). `setup.sh` builds `contrib/dwt/x1fold-dwt.so` and loads it; that asks libinput for 1500 ms. The first key after a gap still uses libinput’s fixed 200 ms latch. The longer pause applies from the next key until you stop.

The timer starts only when libinput treats the keyboard as internal. Bluetooth uhid has no USB `idVendor`, so a rule that matches `17ef:613e` that way never hits, and an unknown key in `/etc/libinput/local-overrides.quirks` makes libinput ignore every quirk file. `setup.sh` points the next Hyprland start at `~/.local/share/x1fold/libinput-quirks` (the system quirks, plus this keyboard marked internal), which skips that broken override. `./setup.sh --boot` replaces the override and installs a udev rule that matches the Bluetooth HID parent (`0005:17EF:613E.*`). After that rule is installed, switching the keyboard off and on pairs it in the current session.

Omarchy hides the cursor on a key press until the pointer moves. Bringing this keyboard back emits keys, so the cursor vanishes, and the touchpad’s first events are jumps that libinput throws away. The daemon then places the cursor in the visible half, which shows it again. The trackpoint does the same thing by hand.

USB-C DWT (internal keyboard/touchpad tagging, Primax USB device names) follows [harshach/x1fold](https://github.com/harshach/x1fold).

## On-screen keyboard

The tablet OSK is [wvkbd](https://github.com/jjsullivan5196/wvkbd) built as `wvkbd-deskintl`: a PC-shaped board (Shift as a real modifier, number row, Ctrl, Super, Alt, Tab, Esc, F-keys). Super+Alt+R shows or hides it. It stays at the bottom of the screen. While it is up, portrait works like clamshell: a black strip covers the keys from below, and windows and fullscreen can use only the space above them. Clamshell still uses the cover slider. With both on, the keys sit at the bottom of that viewport.

`setup.sh` downloads wvkbd 0.20, checks that tarball against a pinned SHA-256, and builds it into `~/.local/bin/wvkbd-deskintl`. The plugin starts it on demand (no session autostart) and restores it after `x1fold apply` if it was left on. The overlay is hidden (SIGUSR1) while the screensaver is up so it cannot paint above the saver, and shown again afterwards if it was on. Portrait height is 520 logical pixels, landscape 400. The layer namespace is `wvkbd`. Hyprland gives it an exclusive zone so tiled windows sit above the keys. The virtual keyboard keeps `share_states = 0` and an empty `kb_options`, so Shift and Caps stay off the hardware keyboard. Keybinds are on: Sup is a latch, so tap it (it stays highlighted) and then tap the other key. Super+Backspace, Super+Shift+Backspace, and Super+Ctrl+Backspace stay on the hardware keyboard only, so a latched Sup followed by Backspace still deletes. Hide tears the process down so unreleased OSK keys cannot leak into the folio keyboard.

## Bluetooth keyboard at the LUKS prompt

The root filesystem is encrypted. After pairing the ThinkPad keyboard in the running system, install the initramfs hook once:

```bash
./setup.sh --boot
# or: ~/.config/omarchy/plugins/dubhagen.x1fold/bin/x1fold-install-boot-keyboard
```

That copies a `bluetoothkbd` mkinitcpio hook (before `encrypt`), includes `/var/lib/bluetooth` pairing data, the Intel CNVi firmware this adapter loads at runtime (`intel/ibt-0040-0041.sfi`), the `uhid` module BLE HID needs, enables `AutoEnable` in `bluetoothd`, and rebuilds the initramfs.

Unplug USB-C before the passphrase prompt. This folio switches to USB HID when the cable is in, and Bluetooth goes idle. With the cable out, Plymouth shows **Waiting for Bluetooth keyboard** with a countdown, then **Bluetooth keyboard connected** or **Bluetooth keyboard not connected**. That status stays on the splash through the passphrase prompt. USB still works as a fallback if you plug it in, or if Bluetooth is slow.

Hook order is `bluetoothkbd encrypt bluetoothkbd-stop` on Omarchy 4’s busybox `udev`+`encrypt` initramfs (not `systemd`/`sd-encrypt`). BlueZ uses a **private** bus at `/run/btbus/bus`. After unlock, `bluetoothkbd-stop` disconnects the HID device, kills bluetoothd and the private bus, unloads `uhid`/`hidp` if idle, and settles udev. It does **not** unbind `btusb` (that survives switch-root and leaves no `hci0`) and does **not** `rfkill block` (Omarchy persists that). `x1fold-rebind-bluetooth.service` binds `8087:0033` if the interfaces ever come up without a driver.

A line `Unable to resume from device '/dev/mapper/root' ... continuing boot process` comes from Omarchy's stock `systemd-hibernate-resume` (swapfile offset on the LUKS volume). It means there was no hibernation image, not that mapper failed. This plugin does not edit the packaged splash, Plymouth, or the resume hook.

The unlock prompt itself is Omarchy's splash: the logo centered, the password field 40px under it. On this portrait panel that puts the field in the lower half, under the folio keyboard. `x1fold-splash` runs after `omarchy-splash` and, only while the output is taller than it is wide, centers that logo-and-field cluster in the top half. The progress bar and the Bluetooth status line follow the field. A landscape output, such as an external display, stays centered. The login screen after unlock still uses the packaged copy, so it stays centered.

## Book mode (not implemented)

Lenovo’s “book mode” is a different fold: stand the device up like an open hardcover, hinge running vertically down the middle, both halves visible. The use case is reading or proofing — two pages side by side — without a keyboard on the glass. It is not clamshell.

Doing it well needs a working hinge angle so the compositor can put a gap on the crease. This machine’s HID hinge still reports 0°. Left as a later feature.

## Layout

Omarchy loads user plugins from `~/.config/omarchy/plugins/<id>/`. This repo *is* that plugin (`manifest.json` at the root), so `omarchy plugin add` and a development symlink both work.

```
x1fold-plugin/
├── manifest.json          Omarchy plugin id dubhagen.x1fold
├── Service.qml            Daemon, IPC, OLED mask layer
├── BarWidget.qml          Bar icon
├── Panel.qml              Settings panel
├── bin/x1fold             Posture CLI (Python)
├── initcpio/              bluetoothkbd hook for LUKS
├── contrib/               Hyprland + menu snippets, the clamshell patch, and the pack battery command
├── setup.sh               Install / uninstall (builds the on-screen keyboard)
├── preview.png            Marketplace card
├── screenshots/panel.png
└── LICENSE                MIT
```

Runtime state (not in git) lives at `~/.local/state/omarchy/x1fold/state.json`. The live Hyprland transform, reserved area, and touch/pen mapping are also persisted in a marked block at the end of `~/.config/hypr/monitors.lua` so they survive compositor reload.

### Development

```bash
# edit this checkout; Omarchy hot-reloads QML on save
# if the panel looks stale:
omarchy restart shell
```

`setup.sh` makes this checkout the live plugin. A separate directory is symlinked to `~/.config/omarchy/plugins/dubhagen.x1fold`. A checkout that is already that directory stays a normal folder, which is what `omarchy plugin add` creates.

## Credits

- [harshach/x1fold](https://github.com/harshach/x1fold) — USB-C disable-while-typing (mark the keyboard and touchpad internal; match the Primax USB names)
- [wvkbd](https://github.com/jjsullivan5196/wvkbd) — on-screen keyboard (`deskintl` layout)
- Grok — help throughout this plugin

## License

[MIT](LICENSE) © 2026 dubhagen
