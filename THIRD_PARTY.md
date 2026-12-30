# Software de terceros

TwinFrameXR se publica con licencia GPL-3.0 (ver [LICENSE](LICENSE)). **Este repositorio no contiene archivos de terceros**: solo código propio. Lo que sigue es lo que se necesita para compilarlo, lo que acaba dentro de los compilados y lo que se consultó. Las licencias se comprobaron el 25-12-2026 en los textos de cada proyecto.

## Acaba dentro de los plugins (`psvr_probe.prx`, `psvr_ac7.prx` y `psvr_farpoint.prx`)

| Componente | Licencia | Con GPLv3 | Qué se usa |
|---|---|---|---|
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) `bcea3c7`, © 2022 GoldHEN | MIT | Compatible | `GoldHEN.c`, `Syscall.c`, `crtprx.c` y cabeceras |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | GPL-3.0 | Compatible | Cabeceras, guion de enlace y biblioteca de enlace de `libkernel` |
| [musl](https://github.com/OpenOrbis/musl) (la de OpenOrbis), © 2005-2020 Rich Felker y otros | MIT | Compatible | `memcpy`, `memset`, `strncpy`, `stpncpy` |

`HDE64` (© 2008-2009 Vyacheslav Patkov) viene con el SDK de GoldHEN y se compila con él, pero el enlazador no lo incluye en el plugin. El SDK conserva su aviso de autoría sin el texto de su licencia, así que esa licencia queda sin comprobar.

## Acaba dentro de la app (`TwinFrameXR.apk`)

| Componente | Licencia | Con GPLv3 | Qué se usa |
|---|---|---|---|
| [Cargador de OpenXR](https://github.com/KhronosGroup/OpenXR-SDK-Source) 1.1.43, © The Khronos Group Inc. | Apache-2.0 | Compatible | `libopenxr_loader.so`, sin cambios |
| JsonCpp (dentro del cargador), © 2007-2010 Baptiste Lepilleur y otros | MIT o dominio público | Compatible | |
| Cabeceras de OpenXR 1.0.34, © 2017-2024 The Khronos Group Inc. | Apache-2.0 o MIT | Compatible | `openxr.h`, `openxr_platform.h` |
| `android_native_app_glue` (NDK r27), © 2010 The Android Open Source Project | Apache-2.0 | Compatible | Compilado sin cambios |
| libc++ y libc++abi (NDK r27), © LLVM Project | Apache-2.0 con excepciones de LLVM | Compatible | Enlazadas de forma estática |

Apache-2.0 es compatible con la versión 3 de la GPL, pero **no** con la 2.

Quien reparta compilados debe acompañarlos de los avisos y textos de estas licencias. La descarga los lleva en `LICENCIAS.txt`.

## Acaba dentro de la app de la PS4 (`TwinFrameXR_lanzador.pkg`)

| Componente | Licencia | Con GPLv3 | Qué se usa |
|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | GPL-3.0 | Compatible | Cabeceras, enlace y los módulos libres `libc.prx`, `libSceFios2.prx` y `right.sprx` que trae para programas propios |
| [musl](https://github.com/OpenOrbis/musl) (la de OpenOrbis) | MIT | Compatible | Biblioteca de C |

Esos tres módulos los hizo OpenOrbis; no son los de Sony.

## Herramientas para compilar y probar (no se reparten)

| Herramienta | Licencia |
|---|---|
| LLVM (clang, lld) 20.1.8 | Apache-2.0 con excepciones de LLVM |
| [create-fself](https://github.com/OpenOrbis/create-fself) (OpenOrbis) | GPL-3.0 |
| Android SDK y NDK | Condiciones propias de Google; el NDK trae sus avisos en `NOTICE` |
| [Zig](https://ziglang.org) 0.17.1, solo para regenerar `etc2_gcn.h` con el clang que trae | MIT |
| Python, NumPy, Pillow | PSF-2.0; BSD-3-Clause; MIT-CMU |

## Consultado como referencia

De aquí salen **datos de la interfaz**: firmas de funciones, tamaños y posiciones de estructuras, códigos de error y formatos de órdenes. Los comentarios del código dicen de dónde sale cada uno.

| Proyecto | Licencia | Con GPLv3 | Qué se tomó |
|---|---|---|---|
| [shadPS4](https://github.com/shadps4-emu/shadPS4) | GPL-2.0-or-later | Compatible (por «or later») | Firmas, estructuras y valores de visor, seguimiento, cámara, vídeo, sonido y GPU, y reglas del orden de la imagen en memoria |
| [AstroQuest](https://github.com/bigmak94/AstroQuest) | GPL-2.0-or-later en los archivos consultados | Compatible (por «or later») | Valores del visor y encuadre de los ojos |
| [Ghost VR](https://github.com/theghostonline1/Ghost-VR) | GPL-3.0-or-later | Compatible | Estructuras, ejes, ritmo de la cámara |
| [AnyPS5](https://github.com/boykopovar/AnyPS5) | **GPL-2.0-only** | **Incompatible si se copiara código** | Unos pocos datos medidos y publicados en sus incidencias, como el error de «cola en uso» y el tamaño del anillo de órdenes. Ningún código |
| Linux (`cikd.h`, `gfx_v7_0.c`), © Advanced Micro Devices, Inc. | MIT | Compatible | Formato de órdenes de la GPU |
| Mesa (`ac_cmdbuf_cp.c`, `radv_cp_dma.c`) | MIT | Compatible | Formato de órdenes de la GPU |
| [OrbisCast](https://github.com/thedavidweng/orbiscast) | GPL-3.0 | Compatible | Nada: solo se estudió |

**Comprobación de copia.** Se compararon automáticamente las fuentes en C y C++ con las copias locales de shadPS4, AstroQuest, Ghost VR, OrbisCast y otros proyectos parecidos, buscando 25 elementos seguidos iguales. Solo coinciden fórmulas matemáticas comunes, como el producto de cuaterniones, y una tabla de 10 números con los formatos de la cámara (`camhead.h`), que se apuntó como dato de shadPS4 y aparece escrita igual en Ghost VR. AnyPS5, Linux y Mesa no se compararon así, porque no había copia local.

No se incluye ni se usa ningún kit de desarrollo ni archivo de Sony.
