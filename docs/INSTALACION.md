# Instalar TwinFrameXR

Lee la guía entera antes de empezar. La primera vez se tarda alrededor de media hora. Después, para jugar no hace falta el PC.

## 1. Comprueba que tu equipo sirve

| Necesitas | Detalle |
|---|---|
| Una PS4 con **GoldHEN** ya funcionando | Probado solo en una PS4 Slim con firmware 14.00. Este proyecto no explica cómo modificar la consola |
| **Tu propia copia** de uno de los juegos | *Star Wars: Squadrons* **CUSA15089**, versión 1.10. *Ace Combat 7* **CUSA07202**, versión 1.00 |
| Unas **Meta Quest** con el modo de desarrollador activado | Probado solo en unas Quest 3S |
| WiFi de 5 GHz | Lo mejor es la PS4 por cable al router y la Quest en la misma habitación que el router |
| Un PC con Windows, solo para instalar | Con un programa de FTP, como [FileZilla](https://filezilla-project.org), y [SideQuest](https://sidequestvr.com) o `adb` |

**Si tu juego es de otra región o de otra versión, no entrará en VR.** Verás el aviso «Versión no compatible» y el juego irá normal en la TV.

El identificador (CUSA…) y la versión están en la PS4: marca el juego, pulsa OPTIONS y elige **Información**.

## 2. Haz una copia de tu partida

En la PS4: **Ajustes → Gestión de datos guardados de la aplicación**, y cópiala a una memoria USB. Hazlo antes de seguir. El juego puede cerrarse.

## 3. Comprueba la descarga (recomendado)

En la carpeta donde descomprimiste el archivo, abre PowerShell y escribe:

```powershell
Get-FileHash -Algorithm SHA256 *.apk, ps4\data\GoldHEN\plugins\*.prx
```

Los códigos deben coincidir con los de `SHA256SUMS.txt`. Si alguno no coincide, no lo instales.

## 4. Copia los archivos a la PS4

1. **Cierra el juego.** Enciende la PS4 y carga GoldHEN.
2. En el menú de GoldHEN, activa el servidor FTP.
3. En el PC, abre el programa de FTP y conéctate a la dirección de tu PS4, puerto **2121**, sin usuario ni contraseña. La dirección está en **Ajustes → Red → Ver estado de la conexión**.
4. Copia estos archivos de la carpeta `ps4` de la descarga. Crea las carpetas que falten:

| Juego | Archivo | Dónde va en la PS4 |
|---|---|---|
| Squadrons | `psvr_probe.prx` | `/data/GoldHEN/plugins/` |
| Squadrons | `config.txt` (el de `data/psvrquest`) | `/data/psvrquest/` |
| Ace Combat 7 | `psvr_ac7.prx` | `/data/GoldHEN/plugins/` |
| Ace Combat 7 | `config.txt` (el de `data/psvrquest/ac7`) | `/data/psvrquest/ac7/` |

Copia solo lo del juego que tengas.

## 5. Activa el plugin

**No sustituyas tu lista de plugins: añade lo nuevo al final.**

1. Con el FTP, descarga `/data/GoldHEN/plugins.ini` a tu PC y guarda una copia sin tocar.
2. Ábrelo con el Bloc de notas y añade al final las líneas de tu juego:

   ```ini
   [CUSA15089]
   /data/GoldHEN/plugins/psvr_probe.prx
   ```

   ```ini
   [CUSA07202]
   /data/GoldHEN/plugins/psvr_ac7.prx
   ```

3. Guárdalo y súbelo al mismo sitio.
4. En el menú de GoldHEN, comprueba que **Plugin Settings → Enable Plugins Loader** está encendido.

Si el archivo no existe en tu PS4, créalo con esas líneas.

## 6. Instala la app en la Quest

1. Conecta la Quest al PC por USB, póntela y acepta la depuración USB.
2. Instala `TwinFrameXR.apk` con SideQuest («Install APK file from folder»), o con este comando:

   ```powershell
   adb install TwinFrameXR.apk
   ```

3. En la Quest, la app está en la biblioteca, en **Orígenes desconocidos**.

La PS4 se busca sola: no hay que escribir su dirección.

## 7. Juega

1. Enciende la PS4 y **carga GoldHEN**. Hay que hacerlo cada vez que la consola se apaga del todo.
2. Ponte la Quest y abre **TwinFrameXR** mirando al frente. Dirá «Buscando la PS4».
3. Abre el juego en la PS4. En la TV sale «TwinFrameXR · Iniciando…».
4. Según el juego:
   - **Squadrons:** ve al menú principal y quédate ahí. La VR empieza en un minuto.
   - **Ace Combat 7:** cuando salga «VR preparada», entra en el modo VR del juego. A los 20 segundos el juego pasa a 60 imágenes por segundo; si tu consola no llega, vuelve solo a 30.

Si no abres la app de la Quest, el juego va normal en la TV.

### Botones

El botón de menú (☰) es el del mando izquierdo de la Quest. El DualShock 4 sigue funcionando a la vez.

| En la PS4 | En la Quest |
|---|---|
| Joysticks, gatillos, L1 y R1 | Los mismos: los joysticks, los gatillos y los botones de agarre |
| OPTIONS | Pulsa y suelta el botón de menú |
| Cruceta | Mantén menú e inclina el joystick derecho |
| Panel táctil | Mantén menú y pulsa A (centro), X (izquierda) o B (derecha) |
| Menú de TwinFrameXR | Mantén menú algo más de 1 segundo |

En el menú de TwinFrameXR puedes:

- centrar la vista;
- cambiar la nitidez (déjala en **Automática** si no sabes cuál elegir);
- elegir si suena la Quest, la TV o las dos;
- activar o quitar el movimiento de la cabeza en la cabina;
- activar o quitar la malla que aparece al acercarte al borde;
- probar los mandos y salir de la VR.

**La malla es solo una ayuda.** No sustituye al límite de seguridad de la Quest: déjalo siempre activado.

### Terminar

1. Abre el menú de TwinFrameXR y elige **Salir de la VR… → Sí, salir de la VR**.
2. Espera al aviso «VR finalizada» en la TV.
3. Cierra el juego con el botón PS.

## Si algo va mal

| Qué pasa | Qué hacer |
|---|---|
| La Quest sigue en «Buscando la PS4» | Comprueba que las dos están en la misma red, que GoldHEN está cargado y que el juego está abierto |
| No sale «TwinFrameXR · Iniciando…» | GoldHEN no está cargado, «Enable Plugins Loader» está apagado o faltan las líneas en `plugins.ini` |
| «Versión no compatible» | Tu juego es de otra versión. No hay solución por ahora |
| No entra en VR y no sale ningún error | Comprueba que `config.txt` está en su carpeta y contiene `spoof=1` |
| «VR en pausa por seguridad» | El juego se cortó la última vez. Con el juego abierto, abre la app, pulsa A y confirma con A. Después cierra y abre el juego |
| Imagen borrosa, tirones o cortes de sonido | Pon la nitidez en Automática. Casi siempre es el WiFi: acércate al router, usa 5 GHz y conecta la PS4 por cable |
| La imagen se congela | Cierra el juego con el botón PS. Si no responde, mantén unos 10 segundos el botón de encendido de la PS4 |
| Mareo | Para y descansa. Ayuda jugar sentado y en ratos cortos |
| `adb` dice que la firma no coincide | Tenías otra versión de la app con otra firma: desinstálala y vuelve a instalar |
| El juego no abre bien | Apaga «Enable Plugins Loader» en GoldHEN y ábrelo otra vez |

## Actualizar

Cierra el juego, sustituye el `.prx` de la PS4 por el nuevo e instala la app encima (`adb install -r TwinFrameXR.apk`). No hace falta tocar `plugins.ini`.

## Desinstalar

1. Cierra el juego y vuelve a subir la copia de `plugins.ini` que guardaste. Si no la tienes, borra solo las líneas que añadiste.
2. Borra `psvr_probe.prx` y `psvr_ac7.prx` de `/data/GoldHEN/plugins/`, y la carpeta `/data/psvrquest/`.
3. Desinstala TwinFrameXR desde la Quest.

El plugin no cambia el juego, tu partida ni el firmware.

## Si pides ayuda

No publiques los registros de `/data/psvrquest/` (`hmd.txt`, `medida_*.bin`) sin revisarlos: contienen el identificador de tu usuario de la PS4 y direcciones de tu red. Cuenta el modelo de consola, el firmware, el identificador y la versión del juego, y qué aviso sale.
