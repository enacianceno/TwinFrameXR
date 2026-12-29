<p align="center"><img src="docs/logo.png" alt="TwinFrameXR" width="560"></p>

# TwinFrameXR

**TwinFrameXR**, de OneLunchMan, permite jugar en VR a dos juegos de PS4 con unas Meta Quest, por WiFi y sin un PSVR. El juego corre en tu PS4: el PC solo hace falta para instalarlo.

**[English](README.en.md)** · **[Descargar](https://github.com/enacianceno/TwinFrameXR/releases)**

> **Versión 1.0.** Se han jugado partidas completas, pero lo ha probado una sola persona con un solo equipo. Necesitas una PS4 que ya tenga GoldHEN y tu propia copia del juego. Esta version solo es para 2 juegos, esta en desarrollo y proximamente se añadiran mas juegos, los siguientes: FARPOIN y No Man's Sky. asi como una mejora al hambiente XR en las quest para minimizar el uso de la PS4. si te interesa un juegoen especial ponlo en los comentarios. se necesita una buena red WIFI.

**[Instalación paso a paso](docs/INSTALACION.md)** · [Versiones](docs/VERSIONES.md) · [Software de terceros](THIRD_PARTY.md)

## Qué funciona

| Juego | Identificador y versión | Plugin | Estado |
|---|---|---|---|
| *Star Wars: Squadrons* | CUSA15089, 1.10 | `psvr_probe.prx` 1.38 | **Funciona.** Partidas completas; la última, de 35 minutos seguidos |
| *Ace Combat 7* | CUSA07202, 1.00 | `psvr_ac7.prx` 0.12 | **Funciona.** Menús, hangar y misiones, con el juego a 60. La partida más larga con esta versión fue de unos 24 minutos |

| Probado con | |
|---|---|
| Consola | PS4 Slim, firmware 14.00, con GoldHEN |
| Visor | Meta Quest 3S |
| Red | WiFi doméstica |

*Farpoint* (CUSA04508) está en pruebas: su código está aquí, pero no va en la descarga.

Otra región o versión del juego no entra en VR: sale un aviso y el juego va normal. Ningún otro modelo de consola, firmware o visor está probado.

Tiene dos partes:

- **Plugin para la PS4**, en C. Se carga con GoldHEN. Contesta al juego como si hubiera un PSVR conectado, lee la imagen de los dos ojos, la comprime con la GPU de la consola y la envía por la red de casa. Solo actúa en los juegos que pongas en la lista de GoldHEN.
- **App para la Quest** (`quest_cadena`), en C++ con OpenXR. Muestra a cada ojo su imagen, corrige el giro ocurrido mientras viajaba, reproduce el sonido y devuelve a la PS4 el movimiento de la cabeza y los mandos.

## Límites

- **Ritmo y retraso:** unas 30 imágenes por segundo en la Quest, y alrededor de 0,1 segundos desde que mueves la cabeza hasta que llega la imagen. Con mal WiFi, peor. La Quest corrige el giro, pero no lo que se mueve dentro del juego. **Puede marear.**
- **Calidad:** el centro se ve nítido y los lados, menos.
- **Cabeza:** se envían el giro y los movimientos cortos, hasta unos 35 cm. Es para jugar sentado; no sirve para caminar.
- **Idioma:** los avisos y el menú solo están en español.
- **Sonido:** llega en estéreo. Con mal WiFi puede tener pequeños cortes. No se envían el chat de voz ni el altavoz del mando.
- **Ace Combat 7:** los textos van pegados a la vista.
- **Estabilidad:** el juego puede cerrarse. Haz antes una copia de tu partida.
- **Red:** los datos van sin cifrar y sin contraseña. Úsalo solo en una red doméstica de confianza, nunca por internet.

## Compilar

Se compila en Windows x64. Hace falta:

- **Plugin:** [LLVM](https://github.com/llvm/llvm-project/releases) 20.1.8, [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) y una copia del [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK).
- **App:** Android SDK (plataforma 34, build-tools 35.0.0, NDK 27.0.12077973), Java, Git Bash, las cabeceras de OpenXR y el cargador [`openxr_loader_for_android`](https://central.sonatype.com/artifact/org.khronos.openxr/openxr_loader_for_android) 1.1.43. El `.aar` es un zip que trae las dos cosas. Las versiones probadas se compilaron con cabeceras 1.0.34.
- **Pruebas:** Python 3.12 o posterior con `numpy` y `Pillow`.

1. Copia `config.ejemplo.env` como `config.local.env` y escribe tus rutas y tu clave de firma. Git ignora ese archivo.
2. Plugin, desde PowerShell. Los tres salen del mismo código, cada uno en su carpeta de `build`:

   ```powershell
   powershell -ExecutionPolicy Bypass -File build.ps1 -Partida
   powershell -ExecutionPolicy Bypass -File build.ps1 -Ac7
   powershell -ExecutionPolicy Bypass -File build.ps1 -Farpoint
   ```

3. App, desde Git Bash. Sale en `build/quest/cadena.apk`:

   ```bash
   bash quest_cadena/compila.sh
   ```

4. Pruebas en el PC, sin consola ni visor:

   ```powershell
   python pruebas/ejecuta.py
   python pruebas/ejecuta.py --ac7
   python pruebas/ejecuta.py --farpoint
   ```

Las pruebas usan un juego simulado y una escena geométrica generada con fórmulas (`pruebas/escena.py`).

## Carpetas

| Carpeta | Contenido |
|---|---|
| `psvr_probe` | Plugin de los tres juegos: fuentes, compresor para la GPU y pruebas. La app usa también algunos de sus archivos |
| `quest_cadena` | App de la Quest y `ps4_imitada.py`, que imita a la PS4 desde el PC |
| `scripts` | Análisis de las medidas y generador del código de la GPU |
| `pruebas` | Escena inventada y lanzador de las pruebas |

## Licencia

Copyright (C) 2026 OneLunchMan.

Este programa es software libre: puedes redistribuirlo y modificarlo según los términos de la **GNU General Public License, versión 3**, publicada por la Free Software Foundation. Se distribuye con la esperanza de que sea útil, pero **sin ninguna garantía**, ni siquiera la implícita de comerciabilidad o adecuación a un fin concreto. El texto completo está en [LICENSE](LICENSE), y las licencias ajenas, en [THIRD_PARTY.md](THIRD_PARTY.md).

Desarrollado con ayuda de IA (Claude Code).

## Aviso legal

- Proyecto independiente. **No está afiliado, patrocinado ni aprobado** por Sony, Meta, Electronic Arts, Lucasfilm, Bandai Namco ni Anthropic. PlayStation, PS4, PSVR, Meta Quest, Star Wars, Star Wars: Squadrons, Ace Combat y Farpoint son marcas de sus dueños y se citan solo para decir con qué funciona.
- **No incluye material suyo:** ni juegos, ni imágenes del juego, ni firmware, ni bibliotecas o claves de la consola.
- No sirve para obtener juegos ni para saltarse su protección. Necesitas tu consola y tu copia legítima.
- Modificar una consola puede incumplir las condiciones de uso del fabricante y causar pérdida de datos o la suspensión de la cuenta. Lo haces bajo tu responsabilidad.
