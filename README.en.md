<p align="center"><img src="docs/portada.jpg" alt="A person on a sofa wearing a Meta Quest, with TwinFrameXR and GoldHEN as glowing signs" width="100%"><br><sub>Works with GoldHEN. Independent project, not affiliated.</sub></p>

# TwinFrameXR

**Play your PS4 games in VR on a Meta Quest: over WiFi, no cables, no PSVR.** The game runs on your own PS4. A PC is only needed for the installation.

### [⬇ Download](https://github.com/enacianceno/TwinFrameXR/releases/latest) · [📖 Install](#install) · [Español](README.md)

> **Version 1.2.** Work in progress. Full sessions have been played, but only one person has tested it, on one setup. You need a PS4 that already runs GoldHEN, your own copy of the game and good WiFi. **On-screen messages and menus are in Spanish only**; the ones you need are translated below.

https://github.com/user-attachments/assets/164cbf90-c21b-408f-b83e-b916ad466b2d

## New in 1.2

- **About half the network data, same image.** The PS4 now compresses what it sends without loss, which leaves more room on your WiFi. Nothing to turn on.
- **Games appear where you opened the app**, even if you are looking elsewhere at that moment.
- **To recenter, hold the Meta button** on the right controller.
- **Farpoint** becomes sharp by itself a few seconds after loading.

**Updating from 1.1:** close the game, copy the new `data` folder over the old one and install the Quest app on top. The PS4 app and `plugins.ini` do not change.

## Almost everything from the Quest

1. You see your room and **the covers of your supported games**. Point at one and pull the trigger: it opens on the PS4.
2. In *Ace Combat 7* you see **the game's own menu inside the Quest** and choose VR there with your controllers.
3. You play in VR with image, sound, vibration and the Quest controllers.
4. When you leave VR, you **close the game from the Quest** and pick another one.

## Games

| Game | ID and version | Status |
|---|---|---|
| *Star Wars: Squadrons* | CUSA15089, 1.10 | **Works.** Full sessions, the longest one 35 minutes |
| *Ace Combat 7* | CUSA07202, 1.00 | **Works.** Menus, hangar and missions, with the game at 60 fps |
| *Farpoint* | CUSA04508, 1.00 | **Works.** Your right hand aims the gun. Longest session: 22 minutes |
| *No Man's Sky* | CUSA04841 | **On the way.** It enters VR in our tests; not in the download yet |

Any other region or version will not enter VR: you get a notice and the game runs normally on the TV. Tested only on a PS4 Slim (firmware 14.00, GoldHEN) and a Meta Quest 3S.

**Want another PSVR game?** [Ask here](https://github.com/enacianceno/TwinFrameXR/issues).

**Next:** No Man's Sky with both hands, PS4 menus inside the Quest, better handling of WiFi drops, more games. Later, maybe Android phones with a cardboard viewer. These are plans without dates.

## How it works

- **PS4 plugin** (C, loaded by GoldHEN): answers the game as if a PSVR were connected, reads the image of both eyes, compresses it on the console's GPU and sends it over your home network.
- **PS4 app** (C): opens and closes the games when you ask from the Quest.
- **Quest app** (C++, OpenXR): shows each eye its image, corrects the head rotation that happened on the way, plays the sound and sends head movement and controllers back to the PS4.

## Limits

- **Frame rate and delay:** about 30 images per second on the Quest and around 0.1 seconds of delay (about 0.17 in *Farpoint*); worse on bad WiFi. **It can cause motion sickness.**
- **Image:** sharp in the center, softer at the sides.
- **Head movement:** rotation plus short movements, up to about 35 cm. Made for seated play.
- **Sound:** stereo. Voice chat and the controller speaker are not sent.
- **Stability:** the game can crash. Back up your saved data first.
- **Network:** data is sent without encryption or a password. Use it only on a trusted home network, never over the internet.

## Install

It is done once and takes about half an hour. Download and unzip `TwinFrameXR-v1.2.zip` first.

1. **Back up your saved data** to a USB drive from the PS4 settings.
2. **PS4 app:** copy `ps4/TwinFrameXR_lanzador.pkg` to the root of a USB drive (exFAT or FAT32) and plug it into the PS4. Load GoldHEN and install the file with **Package Installer** (in GoldHEN's own menu or in **Debug Settings → Game**, depending on the version).
3. **Plugins:** close the game, turn on GoldHEN's FTP server and connect from the PC to your PS4's address, port **2121**. Drag the **`data`** folder of the download to the **root** of the PS4 (`/`). It merges with the existing one.
4. **Plugin list:** download `/data/GoldHEN/plugins.ini`, keep an untouched copy, **add** the lines for your games at the end (they are in `ps4/plugins_anadir.ini`) and upload it again. If the file does not exist, upload `plugins_anadir.ini` renamed to `plugins.ini`.

   ```ini
   [CUSA15089]
   /data/GoldHEN/plugins/psvr_probe.prx

   [CUSA07202]
   /data/GoldHEN/plugins/psvr_ac7.prx

   [CUSA04508]
   /data/GoldHEN/plugins/psvr_farpoint.prx
   ```

5. In GoldHEN, check that **Plugin Settings → Enable Plugins Loader** is on.
6. With developer mode on, install the app on the Quest with SideQuest or `adb install -r TwinFrameXR.apk`. It appears under **Unknown Sources**.

Best results: PS4 wired to the router, Quest on 5 GHz WiFi in the same room as the router.

## Play

1. Load GoldHEN and open **TwinFrameXR** on the PS4. Keep the DualShock 4 on.
2. Open **TwinFrameXR** on the Quest while facing the way you want to play: games will appear there. It finds the PS4 by itself.
3. Point at a game and pull the trigger. It can take a minute to open.
   - **Squadrons** and **Farpoint** enter VR by themselves. If the game asks for a button, press it on the DualShock 4.
   - **Ace Combat 7:** its menu appears on a large screen. Choose VR there.
4. To finish, hold the menu button (☰, left controller) for just over a second and choose **Salir de la VR… → Sí, salir de la VR** (leave VR → yes). Then **Cerrar el juego** (close the game) takes you back to the covers. Save your progress first.

| On the PS4 | On the Quest |
|---|---|
| Sticks, triggers, L1 and R1 | The same: sticks, triggers and grip buttons |
| OPTIONS | Press and release menu |
| D-pad | Hold menu and tilt the right stick |
| Touchpad | Hold menu and press A (center), X (left) or B (right) |
| TwinFrameXR menu | Hold menu for just over 1 second |
| Recenter the view | Hold the Meta button on the right controller |

The DualShock 4 keeps working at the same time.

| Menu entry | Meaning |
|---|---|
| Para centrar: mantén pulsado el botón Meta… | Only a reminder: hold the Meta button to recenter |
| Nitidez | Sharpness. Leave it on **Automática** |
| Sonido | Sound: Quest, TV or both |
| Mover la cabeza en la cabina | Head movement on or off |
| Malla al acercarte al borde | Grid near the edge of your area. It only helps: always keep the Quest's own boundary on |

## If something goes wrong

| Problem | What to do |
|---|---|
| «Buscando la PS4» (searching for the PS4) never ends | Same network? GoldHEN loaded? Game open? |
| No TwinFrameXR notice on the TV | GoldHEN or its plugin loader is off, or the `plugins.ini` lines are missing |
| «Abre TwinFrameXR en la PS4» | Open the app on the console and wait for «Listo» (ready) |
| The Ace Combat 7 menu does not appear | Choose VR looking at the TV; the Quest controllers work anyway |
| «Versión no compatible» | Your game is a different version. There is no fix for now |
| «VR en pausa por seguridad» (VR paused for safety) | The game was cut off last time. With the game open, open the app, press A and confirm with A. Then close and reopen the game |
| Blurry image, stutter, sound gaps | Usually WiFi. Move closer to the router and wire the PS4 |
| Black screen while a game closes | Wait a minute. Do not press the power button repeatedly: it can turn the console off |
| The game does not start properly | Turn off **Enable Plugins Loader** and open it again |

**Uninstall:** close the game, restore your copy of `plugins.ini`, delete the `.prx` files and `/data/psvrquest/`, and remove the apps from the PS4 and the Quest. The plugin does not change the game, your saved data or the firmware.

Do not post the logs in `/data/psvrquest/` without reviewing them: they contain your PS4 user ID and network addresses.

## Build

See [Compilar](README.md#compilar) in the Spanish README. The commands are the same.

## License and legal notice

Copyright (C) 2026 OneLunchMan. **GNU General Public License, version 3**, without any warranty: see [LICENSE](LICENSE). Developed with the help of AI (Claude Code).

Independent project, **not affiliated with, sponsored or endorsed by** Sony, Meta, Electronic Arts, Lucasfilm, Bandai Namco, Hello Games or Anthropic. Trademarks belong to their owners and are named only to say what it works with. It contains no games, game images, firmware, or console libraries or keys, and it does not help obtain games or bypass their protection. Modifying a console may breach the manufacturer's terms and cause data loss or an account ban. You do so at your own risk.
