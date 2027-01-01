# Versiones probadas

Cada etiqueta de la v1.27 a la v1.30 guarda el código de una versión con la que se jugó una misión de verdad en una PS4 Slim (14.00, GoldHEN) y una Quest 3S. Las medidas salen de una sola partida por versión y en misiones distintas: sirven de orientación, no de comparación exacta.

## v1.27 (prueba T4a, 25-12-2026)

Primera partida entera por WiFi.

- Tres niveles de imagen. B o Y cambia entre ellos: 2, 3, 1.
- 2 min 39 s de misión, 25,5 imágenes por segundo en la Quest y 87 ms de retraso normal (184 ms en el peor 5 %).
- Paquetes perdidos: 2,47 %. La vista volvió sola al frente 10 veces.

## v1.28 (prueba T4b, 25-12-2026)

- Nivel 4: el centro (33 grados) llega sin reducir. El nivel se elige solo, o a mano con B o Y.
- Aguanta mejor los cortes de red: la vista no volvió al frente ninguna vez.
- 8 min 49 s de misión, 28,7 imágenes por segundo y 88 ms de retraso normal (158 ms en el peor 5 %). Paquetes perdidos: 0,43 %.

## v1.29 (prueba T4c, 25-12-2026)

- Nivel 5: zona nítida de 43 grados. Presentación, panel de espera y «Acerca de» en la app. Un toque corto de A o X pone o quita el realce.
- 28,2 imágenes por segundo y 102 ms de retraso normal (116 ms en el peor 5 %) en la misión. Paquetes perdidos: 0,10 %.
- El juego bajó a unos 56,6 fotogramas por segundo en el nivel 5.
- Incluye un compresor ETC2 para la GPU de la PS4 que solo se compila sin `-Partida`. **Está probado en el PC, no en la consola.**

## v1.30 (prueba T4d, 25-12-2026)

- Sonido del juego en la Quest, a 48 kHz en estéreo y sin comprimir. Se capturó durante los 9 minutos y medio de VR, con 3 huecos muy breves.
- Las cargas se ven en una pantalla plana. En la prueba se vio entera una de 16 segundos.
- Centrar la vista apretando un joystick.
- 8 min 35 s de misión, 27,6 imágenes por segundo y 102 ms de retraso normal (117 ms en el peor 5 %). Paquetes perdidos: 0,19 %.
- El juego siguió por debajo de 60 fotogramas por segundo en el nivel 5: unos 56,2, con un tramo de 30 segundos a unos 50.

## v1.0 (28-12-2026)

Primera versión con descarga. Lleva el plugin 1.38 para Squadrons, el 0.12 para Ace Combat 7 y la app 1.41. Reúne lo hecho desde la v1.30:

- **Imagen:** la comprime la GPU de la PS4 y llega con más nitidez. La nitidez se elige sola o desde el menú.
- **Mandos de la Quest**, con vibración. El DualShock 4 sigue funcionando.
- **Menú en la Quest** para centrar la vista, elegir la nitidez y el sonido, probar los mandos y salir de la VR.
- **Sin límite de tiempo** en VR.
- La app **busca sola la PS4**.
- **Seguro:** si el juego se corta en plena VR, la siguiente vez arranca sin ella y se reactiva desde la Quest.
- **Movimiento de la cabeza** en la cabina, además del giro.
- **Malla** al acercarte al borde del área, o un círculo si juegas sentado.
- **Ace Combat 7:** misma imagen y mandos, sus menús y textos, y sonido. El juego corre a 60 imágenes por segundo en vez de a 30, y responde antes.

| Medida (28-12-2026, una partida de cada uno) | Squadrons | Ace Combat 7 |
|---|---|---|
| Duración | 35 min | 24 min |
| Imágenes por segundo en la Quest | unas 29,5 | unas 30 |
| Retraso | 104 ms | unos 105 ms (131 ms antes de los 60) |
| Paquetes perdidos | 0,7 % | 3,8 % |

En los primeros 10 minutos de la partida de Squadrons la imagen fue más lenta, entre 15 y 29 por segundo. No se conoce la causa.

## v1.1 (29-12-2026)

Lleva los plugins 1.46 (Squadrons), 0.14 (Ace Combat 7) y 0.14 (Farpoint, en pruebas), la app de la Quest 1.49 y la app de la PS4 0.5, que es nueva.

- **Portadas en la Quest**, sobre tu habitación: se elige el juego y se abre en la PS4. Las portadas se leen de tu consola; no van en la descarga.
- **Cerrar el juego desde la Quest.** Probado en Squadrons y Ace Combat 7. En Farpoint aún no se ha comprobado.
- **Ace Combat 7:** su menú se ve en la Quest antes de la VR, a 960x540 y unas 12 imágenes por segundo, y se maneja con los mandos.
- **Squadrons:** la VR empieza a los 10 segundos, no al minuto.
- **Farpoint:** primera descarga, en pruebas.

En la prueba de Ace Combat 7, la imagen del menú se encontró en 0,6 segundos y tardó 42 ms de media en leerse. Ninguna de las 238 imágenes quedó a medias.

## v1.2 (30-12-2026)

Lleva los tres plugins nuevos y la app de la Quest 1.50. La app de la PS4 sigue siendo la 0.5.

- **Compresión sin pérdidas** de lo que envía la PS4: la imagen que llega es la misma, bit a bit, y ocupa cerca de la mitad. Añade paquetes de reserva para rehacer los que se pierdan en el centro de la imagen.
- **Un solo frente:** los juegos y los paneles salen donde se miraba al abrir la app. Comprobado en el visor con los tres juegos.
- **Centrar** se hace con el botón Meta; en el menú queda un aviso. Si el juego se queda en negro justo después, la app vuelve al centro anterior (esto solo está probado en el PC).
- **Farpoint:** al cargar, la GPU va tarde unos segundos y la imagen se quedaba borrosa. Ahora vuelve sola a 65 grados a los 10 segundos.
- El punto del rayo coincide con su punta.

| Medida (30-12-2026, una partida de cada uno) | Squadrons | Ace Combat 7 | Farpoint |
|---|---|---|---|
| Duración | 14 min | 20 min | 14 min |
| Imágenes por segundo en la Quest | 28,3 | 29,6 | 29,7 |
| Retraso | 103 ms | 103 ms | 173 ms |
| Paquetes perdidos | 0 de 2,7 millones | 0 de 4,2 millones | 0 de 3,3 millones |
| Datos enviados, frente a enviarlos sin comprimir | 39 % | 45 % | 56 % |
| Comprimir cada ojo, de media | 2,8 ms | 3,4 ms | 3,2 ms |

**La PS4 estaba conectada por cable a la red de casa** y la Quest por WiFi. En las medidas anteriores la PS4 iba por WiFi, así que la mejora en paquetes perdidos no se debe solo a la compresión. Hubo algún corte breve de sonido. La partida de Farpoint es anterior al arreglo de la carga, que se probó después en una partida corta.

## v1.3 (01-01-2027)

Solo cambia la app de la Quest, que pasa a la 1.51. Los plugins y la app de la PS4 son los mismos archivos que en la 1.2.

- **Cortes de sonido de varios segundos, arreglados.** A veces el juego deja de dar sonido un momento y luego sigue, con retraso. La app intentaba recuperarlo poco a poco y el sonido se entrecortaba durante segundos. Ahora hace un solo silencio, de lo que dure el hueco, y sigue.

| El juego deja de dar sonido | 55 ms | 210 ms | 255 ms |
|---|---|---|---|
| Silencio con la 1.2, en el PC | 0,2 a 1,5 s | 3,2 s | 3,2 s |
| Silencio con la 1.3, en el PC | 0,1 s | 0,2 s | 0,2 s |

En una partida de Farpoint de 16 minutos pasó dos veces, y las dos quedaron en un silencio de unos 0,3 segundos. En Squadrons y Ace Combat 7 este arreglo solo se ha probado en el PC. No se sabe por qué se para el sonido del juego. Los cortes por mal WiFi siguen siendo posibles.

## Diferencias con el código que se probó

Se ha comprobado compilando cada versión desde este repositorio:

- **App:** todo el contenido del paquete es idéntico, byte a byte, al que se instaló. Cambia la firma.
- **Plugin:** el `.prx` es idéntico, byte a byte, al que se usó en T4d.
- **v1.0:** los dos plugins son idénticos, byte a byte, a los compilados para la consola. La app tiene el mismo contenido que la instalada; cambia la firma.

- **v1.1:** los tres plugins son idénticos, byte a byte, a los instalados. La app de la Quest tiene el mismo contenido y cambia la firma. El programa de la app de la PS4 es idéntico.
- **v1.2:** los tres plugins son idénticos, byte a byte, a los instalados. La app de la Quest tiene el mismo contenido y cambia la firma. La app de la PS4 es el mismo archivo que en la 1.1.
- **v1.3:** el programa de la app de la Quest es idéntico, byte a byte, al que se probó; cambian el número de versión y la firma.

Lo que sí se cambió, sin efecto en los compilados:

- Aviso de licencia en cada archivo, y rutas y firma en `config.local.env`.
- En las pruebas, un identificador de usuario y una dirección de red pasan a ser inventados, y las imágenes del juego se sustituyen por `pruebas/escena.py`.
- En `test_partida.py`, dos partes leían un archivo temporal de otra. Ahora usan el que prepara `pruebas/ejecuta.py`.
