<p align="center"><img src="docs/logo.png" alt="TwinFrameXR" width="560"></p>

# TwinFrameXR

**TwinFrameXR**, by OneLunchMan, lets you play two PS4 games in VR on a Meta Quest, over WiFi and without a PSVR. The game runs on your own PS4; a PC is only needed for the installation.

**[Español](README.md)** · **[Download](https://github.com/enacianceno/TwinFrameXR/releases)** · [Third-party software](THIRD_PARTY.md) (Spanish)

> **Version 1.0.** Full sessions have been played, but only one person has tested it, on one setup. You need a PS4 that already runs GoldHEN and your own copy of the game. **On-screen messages and menus are in Spanish only**; the ones you need are translated below.

## What works

| Game | ID and version | Plugin | Status |
|---|---|---|---|
| *Star Wars: Squadrons* | CUSA15089, 1.10 | `psvr_probe.prx` 1.38 | **Works.** Full sessions, the last one 35 minutes long |
| *Ace Combat 7* | CUSA07202, 1.00 | `psvr_ac7.prx` 0.12 | **Works.** Menus, hangar and missions, with the game at 60 fps. Longest session on this version: about 24 minutes |

Tested only on a PS4 Slim (firmware 14.00, GoldHEN) and a Meta Quest 3S. Any other region or version of these games will not enter VR: you get a notice and the game runs normally on the TV.

*Farpoint* (CUSA04508) is being tested. Its code is here, but it is not in the download.

## How it works

- **PS4 plugin** (C, loaded by GoldHEN): answers the game as if a PSVR were connected, reads the image of both eyes, compresses it on the console's GPU and sends it over your home network.
- **Quest app** (C++, OpenXR): shows each eye its image, corrects the head rotation that happened on the way, plays the sound and sends head movement and controllers back to the PS4.

## Limits

- **Frame rate and delay:** about 30 images per second on the Quest and around 0.1 seconds of delay; worse on bad WiFi. **It can cause motion sickness.**
- **Image:** sharp in the center, softer at the sides.
- **Head movement:** rotation plus short movements, up to about 35 cm. Made for seated play.
- **Sound:** stereo. Voice chat and the controller speaker are not sent.
- **Stability:** the game can crash. Back up your saved data first.
- **Network:** data is sent without encryption or a password. Use it only on a trusted home network, never over the internet.

## Install

1. **Back up your saved data** to a USB drive from the PS4 settings.
2. Close the game, load GoldHEN and turn on its FTP server. Connect from the PC to your PS4's address, port **2121**.
3. Copy the files for your game from the `ps4` folder of the download, keeping the same paths:

   | Game | File | Folder on the PS4 |
   |---|---|---|
   | Squadrons | `psvr_probe.prx` | `/data/GoldHEN/plugins/` |
   | Squadrons | `config.txt` from `data/psvrquest` | `/data/psvrquest/` |
   | Ace Combat 7 | `psvr_ac7.prx` | `/data/GoldHEN/plugins/` |
   | Ace Combat 7 | `config.txt` from `data/psvrquest/ac7` | `/data/psvrquest/ac7/` |

4. Download `/data/GoldHEN/plugins.ini`, keep an untouched copy, **add** the lines for your game at the end and upload it again:

   ```ini
   [CUSA15089]
   /data/GoldHEN/plugins/psvr_probe.prx
   ```

   ```ini
   [CUSA07202]
   /data/GoldHEN/plugins/psvr_ac7.prx
   ```

5. In GoldHEN, check that **Plugin Settings → Enable Plugins Loader** is on.
6. With developer mode on, install the app on the Quest with SideQuest or `adb install TwinFrameXR.apk`. It appears under **Unknown Sources**.

Best results: PS4 wired to the router, Quest on 5 GHz WiFi in the same room as the router.

## Play

1. Load GoldHEN, then open **TwinFrameXR** on the Quest while looking straight ahead. It finds the PS4 by itself.
2. Start the game on the PS4.
   - **Squadrons:** go to the main menu and stay there. VR starts within a minute.
   - **Ace Combat 7:** when «VR preparada» (VR ready) appears, enter the game's VR mode.
3. To finish, hold the menu button (☰, left controller) for just over a second, choose **Salir de la VR… → Sí, salir de la VR** (leave VR → yes), wait for «VR finalizada» (VR ended) on the TV, and close the game.

| On the PS4 | On the Quest |
|---|---|
| Sticks, triggers, L1 and R1 | The same: sticks, triggers and grip buttons |
| OPTIONS | Press and release menu |
| D-pad | Hold menu and tilt the right stick |
| Touchpad | Hold menu and press A (center), X (left) or B (right) |
| TwinFrameXR menu | Hold menu for just over 1 second |

The DualShock 4 keeps working at the same time.

| Menu entry | Meaning |
|---|---|
| Centrar la vista | Recenter the view |
| Nitidez | Sharpness. Leave it on **Automática** |
| Sonido | Sound: Quest, TV or both |
| Mover la cabeza en la cabina | Head movement on or off |
| Malla al acercarte al borde | Grid near the edge of your area. It only helps: always keep the Quest's own boundary on |

## If something goes wrong

| Problem | What to do |
|---|---|
| «Buscando la PS4» (searching for the PS4) never ends | Same network? GoldHEN loaded? Game open? |
| No TwinFrameXR notice on the TV | GoldHEN or its plugin loader is off, or the `plugins.ini` lines are missing |
| «Versión no compatible» | Your game is a different version. There is no fix for now |
| «VR en pausa por seguridad» (VR paused for safety) | The game was cut off last time. With the game open, open the app, press A and confirm with A. Then close and reopen the game |
| Blurry image, stutter, sound gaps | Usually WiFi. Move closer to the router and wire the PS4 |
| The game does not start properly | Turn off **Enable Plugins Loader** and open it again |

**Uninstall:** close the game, restore your copy of `plugins.ini`, delete the `.prx` files and `/data/psvrquest/`, and remove the app from the Quest. The plugin does not change the game, your saved data or the firmware.

Do not post the logs in `/data/psvrquest/` without reviewing them: they contain your PS4 user ID and network addresses.

## Build

See [Compilar](README.md#compilar) in the Spanish README. The commands are the same.

## License and legal notice

Copyright (C) 2026 OneLunchMan. **GNU General Public License, version 3**, without any warranty: see [LICENSE](LICENSE). Developed with the help of AI (Claude Code).

Independent project, **not affiliated with, sponsored or endorsed by** Sony, Meta, Electronic Arts, Lucasfilm, Bandai Namco or Anthropic. Trademarks belong to their owners and are named only to say what it works with. It contains no games, game images, firmware, or console libraries or keys, and it does not help obtain games or bypass their protection. Modifying a console may breach the manufacturer's terms and cause data loss or an account ban. You do so at your own risk.
