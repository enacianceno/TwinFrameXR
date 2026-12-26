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

## Diferencias con el código que se probó

Se ha comprobado compilando cada versión desde este repositorio:

- **App:** todo el contenido del paquete es idéntico, byte a byte, al que se instaló. Cambia la firma.
- **Plugin:** el ELF es idéntico, byte a byte. El `.prx` solo difiere en la ruta de compilación que la herramienta guarda dentro.

Lo que sí se cambió, sin efecto en los compilados:

- Aviso de licencia en cada archivo, y rutas y firma en `config.local.env`.
- En las pruebas, un identificador de usuario y una dirección de red pasan a ser inventados, y las imágenes del juego se sustituyen por `pruebas/escena.py`.
- `test_modwatch.py`, `test_png.py` y los scripts no estaban en la carpeta de esta versión. Se toman de la carpeta de trabajo, donde su fecha es anterior a esta versión. Falta `test_gpujob.py`: necesita un script de análisis del que no se conserva la versión de entonces.
