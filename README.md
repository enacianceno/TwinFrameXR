<p align="center"><img src="docs/logo.png" alt="TwinFrameXR" width="560"></p>

# TwinFrameXR

**TwinFrameXR** (nombre interno: PS4QuestVR), de OneLunchMan, es un experimento para jugar en VR a *Star Wars: Squadrons* de una PS4 con unas Meta Quest, por WiFi y sin un PSVR.

Tiene dos partes:

- **Plugin para la PS4** (`psvr_probe`, en C). Se carga con GoldHEN. Contesta al juego como si hubiera un PSVR conectado, lee la imagen de los dos ojos, la reduce y la comprime en el procesador y la envía por UDP (puerto 9777).
- **App para la Quest** (`quest_cadena`, en C++ con OpenXR). Muestra a cada ojo su imagen, corrige el giro ocurrido mientras viajaba y devuelve a la PS4 el giro de la cabeza.

Versión de este código: **v1.30**.

## Estado: experimental

Funciona, pero es un prototipo hecho y probado por una sola persona con un solo equipo. No es un producto, y no hay compilados para descargar.

| Probado con | |
|---|---|
| Consola | PS4 Slim, firmware 14.00, con GoldHEN |
| Visor | Meta Quest 3S |
| Red | WiFi doméstica |
| Juego | *Star Wars: Squadrons* |

| Versión | Prueba real en la consola | Resultado |
|---|---|---|
| v1.27 | T4a, 25-12-2026 | Misión jugada con imagen en vivo; 25,5 imágenes por segundo en la Quest |
| v1.28 | T4b, 25-12-2026 | Misión jugada; 28,7 imágenes por segundo y centro más nítido |
| v1.29 | T4c, 25-12-2026 | Misión jugada; 28,2 imágenes por segundo y zona nítida más ancha |
| v1.30 | T4d, 25-12-2026 | Misión jugada con sonido y pantalla de carga; 27,6 imágenes por segundo |

Los detalles están en [docs/VERSIONES.md](docs/VERSIONES.md). Ningún otro modelo de consola, firmware, visor o juego está probado.

## Límites

- **Calidad:** la imagen llega muy reducida. Solo el centro se acerca a la nitidez original.
- **Ritmo y retraso:** unas 25 a 29 imágenes por segundo, y unos 90 a 100 ms desde que mueves la cabeza hasta que se ve. La Quest corrige el giro, pero no lo que se mueve dentro del juego.
- **Cabeza:** solo se envía el giro. Acercarse o inclinarse no hace nada.
- **Sonido:** llega mezclado a estéreo. No se envían el chat de voz ni el altavoz del mando.
- **Cargas:** se ven en una pantalla plana de 480x270, a unas 15 imágenes por segundo.
- **Estabilidad:** el juego puede cerrarse. Haz antes una copia de tu partida.
- **Red:** los datos van sin cifrar y sin contraseña. Úsalo solo en una red doméstica de confianza, nunca por internet.
- **Un intento por permiso:** el plugin crea `spoof_usado_*.txt` al empezar y no vuelve a fingir hasta que lo borres.

## Compilar

Se compila en Windows x64. Hace falta:

- **Plugin:** [LLVM](https://github.com/llvm/llvm-project/releases) 20.1.8, [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) y una copia del [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK).
- **App:** Android SDK (plataforma 34, build-tools 35.0.0, NDK 27.0.12077973), Java, Git Bash, las cabeceras de OpenXR y el cargador [`openxr_loader_for_android`](https://central.sonatype.com/artifact/org.khronos.openxr/openxr_loader_for_android) 1.1.43. El `.aar` es un zip que trae las dos cosas. Las versiones probadas se compilaron con cabeceras 1.0.34.
- **Pruebas:** Python 3.12 o posterior con `numpy` y `Pillow`.

1. Copia `config.ejemplo.env` como `config.local.env` y escribe tus rutas y tu clave de firma. Git ignora ese archivo.
2. Plugin, desde PowerShell. Sale en `build\plugin\psvr_probe.prx`:

   ```powershell
   powershell -ExecutionPolicy Bypass -File build.ps1 -Partida
   ```

3. App, desde Git Bash. Sale en `build/quest/cadena.apk`:

   ```bash
   bash quest_cadena/compila.sh
   ```

4. Pruebas en el PC, sin consola ni visor:

   ```powershell
   python pruebas/ejecuta.py
   ```

Las pruebas usan un juego simulado y una escena geométrica generada con fórmulas (`pruebas/escena.py`).

## Usar

Solo para quien ya tiene su propia consola con GoldHEN, su propio juego y sabe restaurarla.

1. Copia `psvr_probe.prx` a `/data/GoldHEN/plugins/` y actívalo en `plugins.ini` solo para el identificador de tu juego.
2. Crea `/data/psvrquest/config.txt` con la línea `spoof=1`.
3. Instala la app en la Quest y escribe la dirección de tu PS4 en `ip.txt`, dentro de la carpeta privada de la app (`files/`). Sin ese archivo la app no envía nada a nadie.
4. Abre la app y después el juego. El plugin espera a que el menú esté estable durante un minuto, avisa en la TV y entonces activa la VR.
5. **A o X durante 2 segundos:** salir de la VR. **B o Y:** cambiar el nivel de imagen.
6. **B o Y durante 1 segundo:** pasar de sonido en la Quest y la TV a solo la Quest o solo la TV. **Apretar un joystick:** centrar la vista.

Para desactivarlo, vacía `plugins.ini` y pon `spoof=0`.

## Carpetas

| Carpeta | Contenido |
|---|---|
| `psvr_probe/source` | Plugin. `cadcomun.h` y `receptor.h` los comparte con la app |
| `psvr_probe/test` | Pruebas del plugin con un juego simulado |
| `psvr_probe/gpu` | Compresor ETC2 para la GPU de la PS4. **Sin probar en la consola**: la versión de partida no lo usa |
| `quest_cadena` | App de la Quest y `ps4_imitada.py`, que imita a la PS4 desde el PC |
| `scripts` | Análisis de las medidas y generador del código de la GPU |
| `pruebas` | Escena inventada y lanzador de las pruebas |

## Licencia

Copyright (C) 2026 OneLunchMan.

Este programa es software libre: puedes redistribuirlo y modificarlo según los términos de la **GNU General Public License, versión 3**, publicada por la Free Software Foundation. Se distribuye con la esperanza de que sea útil, pero **sin ninguna garantía**, ni siquiera la implícita de comerciabilidad o adecuación a un fin concreto. El texto completo está en [LICENSE](LICENSE), y las licencias ajenas, en [THIRD_PARTY.md](THIRD_PARTY.md).

Desarrollado con ayuda de IA (Claude Code).

## Aviso legal

- Proyecto independiente. **No está afiliado, patrocinado ni aprobado** por Sony, Meta, Electronic Arts, Lucasfilm ni Anthropic. PlayStation, PS4, PSVR, Meta Quest, Star Wars y Star Wars: Squadrons son marcas de sus dueños y se citan solo para decir con qué funciona.
- **No incluye material suyo:** ni juegos, ni imágenes del juego, ni firmware, ni bibliotecas o claves de la consola.
- No sirve para obtener juegos ni para saltarse su protección. Necesitas tu consola y tu copia legítima.
- Modificar una consola puede incumplir las condiciones de uso del fabricante y causar pérdida de datos o la suspensión de la cuenta. Lo haces bajo tu responsabilidad.
