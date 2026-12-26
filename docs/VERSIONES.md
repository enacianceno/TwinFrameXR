# Versiones probadas

Cada etiqueta de este repositorio guarda el código de una versión con la que se jugó una misión de verdad en una PS4 Slim (14.00, GoldHEN) y una Quest 3S. Las medidas salen de una sola partida por versión y en misiones distintas: sirven de orientación, no de comparación exacta.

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

## Diferencias con el código que se probó

Se ha comprobado compilando cada versión desde este repositorio:

- **App:** todo el contenido del paquete es idéntico, byte a byte, al que se instaló. Cambia la firma.
- **Plugin:** el `.prx` es idéntico, byte a byte, al que se usó en T4d.

Lo que sí se cambió, sin efecto en los compilados:

- Aviso de licencia en cada archivo, y rutas y firma en `config.local.env`.
- En las pruebas, un identificador de usuario y una dirección de red pasan a ser inventados, y las imágenes del juego se sustituyen por `pruebas/escena.py`.
- En `test_partida.py`, dos partes leían un archivo temporal de otra. Ahora usan el que prepara `pruebas/ejecuta.py`.
