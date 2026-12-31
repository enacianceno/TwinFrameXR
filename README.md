<p align="center"><img src="docs/portada.jpg" alt="Una persona en su sofá con unas Meta Quest, y los nombres TwinFrameXR y GoldHEN como letreros luminosos" width="100%"><br><sub>Funciona con GoldHEN. Proyecto independiente, sin afiliación.</sub></p>

# TwinFrameXR

**Juega en VR a tus juegos de PS4 con unas Meta Quest: por WiFi, sin cables y sin un PSVR.** El juego corre en tu PS4. El PC solo hace falta para instalarlo.

### [⬇ Descargar](https://github.com/enacianceno/TwinFrameXR/releases/latest) · [📖 Instalar paso a paso](docs/INSTALACION.md) · [English](README.en.md)

> **Versión 1.2.** En desarrollo. Se han jugado partidas completas, pero lo ha probado una sola persona con un solo equipo. Necesitas una PS4 que ya tenga GoldHEN, tu propia copia del juego y una buena red WiFi.

https://github.com/user-attachments/assets/164cbf90-c21b-408f-b83e-b916ad466b2d

## Lo nuevo en la 1.2

- **Cerca de la mitad de datos por la red, con la misma imagen.** La PS4 comprime sin pérdidas lo que envía, así que deja más margen al WiFi. No hay que activar nada.
- **Los juegos aparecen donde abriste la app**, aunque en ese momento mires a otro lado.
- **Para centrar, mantén pulsado el botón Meta** del mando derecho.
- **Farpoint** se pone nítido solo unos segundos después de cargar.

[Todas las versiones](docs/VERSIONES.md)

## Casi todo desde la Quest

Abre TwinFrameXR en la PS4 y en la Quest. A partir de ahí, casi no tocas la consola:

1. Ves tu habitación y, delante, **las portadas de tus juegos compatibles**. Apunta a una y aprieta el gatillo: se abre en la PS4.
2. En *Ace Combat 7* ves **el menú del juego dentro de la Quest** y eliges ahí la VR con tus mandos.
3. Juegas en VR con imagen, sonido, vibración y los mandos de la Quest.
4. Al salir, **cierras el juego desde la Quest** y vuelves a las portadas para elegir otro.

## Juegos

| Juego | Identificador y versión | Estado |
|---|---|---|
| *Star Wars: Squadrons* | CUSA15089, 1.10 | **Funciona.** Partidas completas, la más larga de 35 minutos |
| *Ace Combat 7* | CUSA07202, 1.00 | **Funciona.** Menús, hangar y misiones, con el juego a 60 imágenes por segundo |
| *Farpoint* | CUSA04508, 1.00 | **Funciona.** Tu mano derecha apunta el arma. Partida más larga: 22 minutos |
| *No Man's Sky* | CUSA04841 | **En camino.** Ya entra en VR en las pruebas; aún no va en la descarga |

Otra región o versión no entra en VR: sale un aviso y el juego va normal en la TV.

Probado solo con una **PS4 Slim (firmware 14.00, GoldHEN)**, una **Meta Quest 3S** y WiFi doméstico.

**¿Te interesa otro juego de PSVR?** [Pídelo aquí](https://github.com/enacianceno/TwinFrameXR/issues).

## Instalar, en corto

1. **Copia tu partida** a un USB, por si acaso.
2. **PS4:** instala `TwinFrameXR_lanzador.pkg` desde un USB con el instalador de paquetes de GoldHEN.
3. **PS4:** por FTP, copia la carpeta `data` de la descarga y añade las líneas de tus juegos a `plugins.ini`.
4. **Quest:** instala `TwinFrameXR.apk` con SideQuest.

Se hace una sola vez y lleva alrededor de media hora. **[Aquí está cada paso explicado](docs/INSTALACION.md)**, con qué hacer si algo falla.

## Jugar

1. Enciende la PS4, carga GoldHEN y abre **TwinFrameXR** en la consola.
2. Ponte la Quest y abre **TwinFrameXR**. La PS4 se busca sola.
3. Elige el juego. En *Ace Combat 7*, elige la VR en su menú; los demás entran solos.
4. Para salir, mantén el botón de menú (☰) algo más de 1 segundo y elige **Salir de la VR**.

Deja el DualShock 4 encendido: sigue funcionando a la vez.

## Qué viene después

- **No Man's Sky**, con tus dos manos como mandos Move.
- Mejorar el ambiente en la Quest para tocar la PS4 todavía menos.
- Ver los menús de la PS4 desde la Quest.
- Aguantar mejor los cortes del WiFi.
- Más juegos, según lo que pidáis.
- Más adelante, estudiar si puede funcionar con un móvil Android y un visor de cartón.

Son planes, no promesas: no hay fechas.

## Límites

- **Ritmo y retraso:** unas 30 imágenes por segundo en la Quest, y alrededor de 0,1 segundos desde que mueves la cabeza hasta que llega la imagen (en *Farpoint*, unos 0,17). Con mal WiFi, peor. La Quest corrige el giro, pero no lo que se mueve dentro del juego. **Puede marear.**
- **Calidad:** el centro se ve nítido y los lados, menos.
- **Cabeza:** se envían el giro y los movimientos cortos, hasta unos 35 cm. Es para jugar sentado; no sirve para caminar.
- **Idioma:** los avisos y el menú solo están en español.
- **Sonido:** llega en estéreo. Con mal WiFi puede tener pequeños cortes. No se envían el chat de voz ni el altavoz del mando.
- **Ace Combat 7:** los textos van pegados a la vista. El menú que se ve antes de la VR va a unas 12 imágenes por segundo.
- **Estabilidad:** el juego puede cerrarse. Haz antes una copia de tu partida.
- **Red:** los datos van sin cifrar y sin contraseña. Úsalo solo en una red doméstica de confianza, nunca por internet.

## Cómo funciona

- **Plugin para la PS4** (`psvr_probe`), en C. Se carga con GoldHEN. Contesta al juego como si hubiera un PSVR conectado, lee la imagen de los dos ojos, la comprime con la GPU de la consola y la envía por la red de casa. Solo actúa en los juegos que pongas en la lista de GoldHEN.
- **App para la PS4** (`lanzador`), en C. Abre y cierra los juegos cuando se lo pides desde la Quest.
- **App para la Quest** (`quest_cadena`), en C++ con OpenXR. Muestra a cada ojo su imagen, corrige el giro ocurrido mientras viajaba, reproduce el sonido y devuelve a la PS4 el movimiento de la cabeza y los mandos.

[Versiones y medidas](docs/VERSIONES.md) · [Software de terceros](THIRD_PARTY.md)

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

4. App de la PS4, desde Git Bash. Sale en `lanzador/TwinFrameXR_lanzador.pkg`:

   ```bash
   bash lanzador/compila.sh
   ```

5. Pruebas en el PC, sin consola ni visor:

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
| `lanzador` | App de la PS4 que abre y cierra los juegos |
| `scripts` | Análisis de las medidas y generador del código de la GPU |
| `pruebas` | Escena inventada y lanzador de las pruebas |

## Licencia

Copyright (C) 2026 OneLunchMan.

Este programa es software libre: puedes redistribuirlo y modificarlo según los términos de la **GNU General Public License, versión 3**, publicada por la Free Software Foundation. Se distribuye con la esperanza de que sea útil, pero **sin ninguna garantía**, ni siquiera la implícita de comerciabilidad o adecuación a un fin concreto. El texto completo está en [LICENSE](LICENSE), y las licencias ajenas, en [THIRD_PARTY.md](THIRD_PARTY.md).

Desarrollado con ayuda de IA (Claude Code).

## Aviso legal

- Proyecto independiente. **No está afiliado, patrocinado ni aprobado** por Sony, Meta, Electronic Arts, Lucasfilm, Bandai Namco, Hello Games ni Anthropic. PlayStation, PS4, PSVR, Meta Quest, Star Wars, Star Wars: Squadrons, Ace Combat, Farpoint y No Man's Sky son marcas de sus dueños y se citan solo para decir con qué funciona.
- **No incluye material suyo:** ni juegos, ni imágenes del juego, ni firmware, ni bibliotecas o claves de la consola.
- No sirve para obtener juegos ni para saltarse su protección. Necesitas tu consola y tu copia legítima.
- Modificar una consola puede incumplir las condiciones de uso del fabricante y causar pérdida de datos o la suspensión de la cuenta. Lo haces bajo tu responsabilidad.
