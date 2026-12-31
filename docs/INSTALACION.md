# Instalar TwinFrameXR

Lee la guía entera antes de empezar. La primera vez se tarda alrededor de media hora. Después, para jugar no hace falta el PC.

## 1. Comprueba que tu equipo sirve

| Necesitas | Detalle |
|---|---|
| Una PS4 con **GoldHEN** ya funcionando | Probado solo en una PS4 Slim con firmware 14.00. Este proyecto no explica cómo modificar la consola |
| **Tu propia copia** de uno de los juegos | *Star Wars: Squadrons* **CUSA15089**, versión 1.10. *Ace Combat 7* **CUSA07202**, versión 1.00. *Farpoint* **CUSA04508**, versión 1.00 |
| Unas **Meta Quest** con el modo de desarrollador activado | Probado solo en unas Quest 3S |
| WiFi de 5 GHz | Lo mejor es la PS4 por cable al router y la Quest en la misma habitación que el router |
| Una memoria USB en exFAT o FAT32 | Para instalar la app de la PS4 y copiar tu partida |
| Un PC con Windows, solo para instalar | Con un programa de FTP, como [FileZilla](https://filezilla-project.org), y [SideQuest](https://sidequestvr.com) o `adb` |

**Si tu juego es de otra región o de otra versión, no entrará en VR.** Verás el aviso «Versión no compatible» y el juego irá normal en la TV.

El identificador (CUSA…) y la versión están en la PS4: marca el juego, pulsa OPTIONS y elige **Información**.

## 2. Haz una copia de tu partida

En la PS4: **Ajustes → Gestión de datos guardados de la aplicación**, y cópiala a una memoria USB. Hazlo antes de seguir. El juego puede cerrarse.

## 3. Descarga y descomprime

Baja `TwinFrameXR-v1.2.zip` de [Descargas](https://github.com/enacianceno/TwinFrameXR/releases/latest) y descomprímelo. Dentro hay:

| Archivo | Para qué |
|---|---|
| `TwinFrameXR.apk` | La app de la Quest |
| `ps4/TwinFrameXR_lanzador.pkg` | La app de la PS4: abre y cierra los juegos desde la Quest |
| `ps4/data` | Los plugins de los juegos |
| `ps4/plugins_anadir.ini` | Las líneas para la lista de GoldHEN |

Comprobarlo es opcional: `Get-FileHash -Algorithm SHA256 archivo` en PowerShell debe dar el mismo código que `SHA256SUMS.txt`.

## 4. Instala la app en la PS4

1. Copia `TwinFrameXR_lanzador.pkg` a la raíz de la memoria USB y conéctala a la PS4.
2. Enciende la PS4 y carga GoldHEN.
3. En **Ajustes**, busca **Package Installer**. Según la versión de GoldHEN está en su propio menú o en **Debug Settings → Game**.
4. Elige `TwinFrameXR_lanzador.pkg` y espera a que termine. Aparecerá **TwinFrameXR** entre tus juegos.

Mientras está abierta, esta app usa los permisos de GoldHEN para poder abrir y cerrar juegos. No cambia nada de la consola.

## 5. Copia los plugins a la PS4

1. **Cierra el juego.** En el menú de GoldHEN, activa el servidor FTP.
2. En el PC, abre el programa de FTP y conéctate a la dirección de tu PS4, puerto **2121**, sin usuario ni contraseña. La dirección está en **Ajustes → Red → Ver estado de la conexión**.
3. Arrastra la carpeta **`data`** de la descarga a la **raíz** de la PS4 (`/`). Se mezcla con la que ya hay: no borra nada tuyo.

No importa si no tienes todos los juegos: un plugin no hace nada si su juego no está en la lista del paso siguiente.

## 6. Activa los plugins

**No sustituyas tu lista: añade lo nuevo al final.**

1. Con el FTP, entra en `/data/GoldHEN/`. Si hay un `plugins.ini`, descárgalo y guarda una copia sin tocar.
2. Ábrelo con el Bloc de notas y pega al final las líneas de tus juegos. Están en `plugins_anadir.ini`:

   ```ini
   [CUSA15089]
   /data/GoldHEN/plugins/psvr_probe.prx

   [CUSA07202]
   /data/GoldHEN/plugins/psvr_ac7.prx

   [CUSA04508]
   /data/GoldHEN/plugins/psvr_farpoint.prx
   ```

3. Guárdalo y súbelo al mismo sitio. Si no existía, sube `plugins_anadir.ini` con el nombre `plugins.ini`.
4. En el menú de GoldHEN, comprueba que **Plugin Settings → Enable Plugins Loader** está encendido.

## 7. Instala la app en la Quest

1. Conecta la Quest al PC por USB, póntela y acepta la depuración USB.
2. Instala `TwinFrameXR.apk` con SideQuest («Install APK file from folder»), o con este comando:

   ```powershell
   adb install -r TwinFrameXR.apk
   ```

3. En la Quest, la app está en la biblioteca, en **Orígenes desconocidos**.

La PS4 se busca sola: no hay que escribir su dirección.

## 8. Juega

1. Enciende la PS4 y **carga GoldHEN**. Hay que hacerlo cada vez que la consola se apaga del todo.
2. Abre **TwinFrameXR** en la PS4. Deja el DualShock 4 encendido.
3. Ponte la Quest y abre **TwinFrameXR** mirando hacia donde quieras jugar: los juegos saldrán ahí. Verás tu habitación y las portadas de tus juegos.
4. Apunta a un juego y aprieta el gatillo. Puede tardar un minuto en abrirse.
5. Según el juego:
   - **Squadrons:** entra solo. Si pide pulsar un botón, usa el DualShock 4. La VR empieza unos 10 segundos después de llegar al menú principal.
   - **Ace Combat 7:** aparece el menú del juego en una pantalla grande. Muévete con los mandos y elige la VR. A los 20 segundos el juego pasa a 60 imágenes por segundo; si tu consola no llega, vuelve solo a 30.
   - **Farpoint:** entra solo. La mano derecha apunta el arma y el gatillo dispara. Al cargar puede verse borroso unos 10 segundos.

También puedes abrir el juego desde el menú de la PS4, como siempre. Si no abres la app de la Quest, el juego va normal en la TV.

### Botones

El botón de menú (☰) es el del mando izquierdo de la Quest. El DualShock 4 sigue funcionando a la vez.

| En la PS4 | En la Quest |
|---|---|
| Joysticks, gatillos, L1 y R1 | Los mismos: los joysticks, los gatillos y los botones de agarre |
| OPTIONS | Pulsa y suelta el botón de menú |
| Cruceta | Mantén menú e inclina el joystick derecho |
| Panel táctil | Mantén menú y pulsa A (centro), X (izquierda) o B (derecha) |
| Menú de TwinFrameXR | Mantén menú algo más de 1 segundo |
| Centrar la vista | Mantén pulsado el botón Meta del mando derecho |

En el menú de TwinFrameXR puedes:

- cambiar la nitidez (déjala en **Automática** si no sabes cuál elegir);
- elegir si suena la Quest, la TV o las dos;
- activar o quitar el movimiento de la cabeza en la cabina;
- activar o quitar la malla que aparece al acercarte al borde;
- probar los mandos y salir de la VR.

**La malla es solo una ayuda.** No sustituye al límite de seguridad de la Quest: déjalo siempre activado.

### Terminar

1. Abre el menú de TwinFrameXR y elige **Salir de la VR… → Sí, salir de la VR**.
2. Vuelves a ver tu habitación, con el juego abierto delante. Elige **Cerrar el juego** y confirma. Guarda antes tu partida.
3. Cuando se cierre, vuelven las portadas y puedes elegir otro.

## Si algo va mal

| Qué pasa | Qué hacer |
|---|---|
| La Quest sigue en «Buscando la PS4» | Comprueba que las dos están en la misma red, que GoldHEN está cargado y que el juego está abierto |
| «Abre TwinFrameXR en la PS4» | Abre la app en la consola y espera a que diga «Listo» |
| «No pudo abrir el juego» | Carga GoldHEN, cierra y abre TwinFrameXR en la PS4. Si sigue igual, abre el juego desde el menú de la consola |
| «Hay otro juego abierto» | Ciérralo y vuelve a elegir |
| En Ace Combat 7 no aparece el menú en la Quest | Elige la VR mirando la TV: los mandos de la Quest funcionan igual |
| No sale «TwinFrameXR · Iniciando…» | GoldHEN no está cargado, «Enable Plugins Loader» está apagado o faltan las líneas en `plugins.ini` |
| «Versión no compatible» | Tu juego es de otra versión. No hay solución por ahora |
| No entra en VR y no sale ningún error | Comprueba que `config.txt` está en su carpeta y contiene `spoof=1` |
| «VR en pausa por seguridad» | El juego se cortó la última vez. Con el juego abierto, abre la app, pulsa A y confirma con A. Después cierra y abre el juego |
| Imagen borrosa, tirones o cortes de sonido | Pon la nitidez en Automática. Casi siempre es el WiFi: acércate al router, usa 5 GHz y conecta la PS4 por cable |
| La pantalla se queda en negro al cerrar un juego | Espera un minuto. No pulses varias veces el botón de encendido: puede apagar la consola |
| La imagen se congela | Cierra el juego con el botón PS. Si no responde, mantén unos 10 segundos el botón de encendido de la PS4 |
| Mareo | Para y descansa. Ayuda jugar sentado y en ratos cortos |
| `adb` dice que la firma no coincide | Tenías otra versión de la app con otra firma: desinstálala y vuelve a instalar |
| El juego no abre bien | Apaga «Enable Plugins Loader» en GoldHEN y ábrelo otra vez |

## Actualizar desde la 1.1

1. Cierra el juego. Arrastra la carpeta `data` nueva a la PS4, como en el paso 5, y acepta sobrescribir.
2. Instala la app de la Quest encima de la anterior (`adb install -r TwinFrameXR.apk`).

La app de la PS4 y `plugins.ini` no cambian. Actualiza las dos partes: si solo cambias una funciona, pero sin la compresión.

## Actualizar desde la 1.0

1. Cierra el juego. Arrastra la carpeta `data` nueva a la PS4, como en el paso 5, y acepta sobrescribir.
2. Instala la app de la PS4 (paso 4): la 1.0 no la llevaba.
3. Instala la app de la Quest encima de la anterior (`adb install -r TwinFrameXR.apk`).

`plugins.ini` solo hay que tocarlo si vas a añadir Farpoint. Actualiza las tres partes a la vez.

## Desinstalar

1. Cierra el juego y vuelve a subir la copia de `plugins.ini` que guardaste. Si no la tienes, borra solo las líneas que añadiste.
2. Borra `psvr_probe.prx`, `psvr_ac7.prx` y `psvr_farpoint.prx` de `/data/GoldHEN/plugins/`, y la carpeta `/data/psvrquest/`.
3. Borra TwinFrameXR de la PS4 como cualquier juego, y desinstálala de la Quest.

El plugin no cambia el juego, tu partida ni el firmware.

## Si pides ayuda

No publiques los registros de `/data/psvrquest/` (`hmd.txt`, `medida_*.bin`) sin revisarlos: contienen el identificador de tu usuario de la PS4 y direcciones de tu red. Cuenta el modelo de consola, el firmware, el identificador y la versión del juego, y qué aviso sale.
