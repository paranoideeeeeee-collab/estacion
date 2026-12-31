# Sample Galaxy 1.0.0

Gestor de samples para Windows. Lee las carpetas que elijas, reconoce el instrumento, si es loop o one shot, el tempo y el tono, y los acomoda en una galaxia donde los parecidos quedan cerca. Se arrastran al DAW. Nunca mueve ni renombra los archivos originales.

Aquí está solo el código, sin el programa compilado.

## Compilar
Necesitas CMake 3.22 o más nuevo, Ninja y un compilador de C++17. JUCE 7.0.12 se descarga solo.

```
cmake -S . -B build -G Ninja
ninja -C build SampleGalaxy
```

Para hacer el de Windows desde Linux, agrega `-DCMAKE_TOOLCHAIN_FILE=mingw.cmake`. Con `-DGALAXY_PRUEBAS=ON` se arman también las pruebas.

## Dónde está cada cosa
- `src/Analisis.cpp`: escucha el sonido y lee el nombre del archivo. `Modelo.h` son los pesos con los que reconoce el instrumento de oído.
- `src/Biblioteca.cpp`: carpetas, índice, búsqueda y parecidos.
- `src/Pantalla.cpp`: la galaxia. `src/Ventana.cpp`: el resto de la ventana.
- `src/Tono.h`: cambia la nota. `src/Reproductor.h`: lo que suena.

Licencia GPLv3, porque usa la versión abierta de JUCE 7. Letra: Host Grotesk (OFL).
