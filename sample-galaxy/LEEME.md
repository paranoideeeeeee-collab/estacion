# Sample Galaxy 2.2.0

Gestor de samples para Windows. Lee las carpetas que elijas, reconoce el instrumento, si es loop o one shot, el tempo y el tono, y los acomoda en una galaxia donde los parecidos quedan cerca. Se arrastran al DAW. Nunca mueve ni renombra los archivos originales.

Aquí están el código y las actualizaciones, sin el instalador.

## Dos partes
- `galaxia.dll`: el programa completo, o sea el motor. Es lo que se actualiza.
- `Sample Galaxy.exe`: un lanzador chiquito (`lanzador/`) que abre el motor más nuevo. También es el instalador, y trae un motor de fábrica por si una actualización falla.

## Actualizar
El programa lee `actualizacion/version.json` al abrir y cada seis horas. Si hay versión nueva baja el zip, revisa su SHA-256 y ofrece reiniciar. Para sacar una:
1. Sube el número en `CMakeLists.txt` y compila `lanzador` con `mingw.cmake`.
2. `python3 lanzador/actualizacion.py build/galaxia.dll 2.2.0 "qué cambió" actualizacion`
3. Un solo commit con el código y la carpeta `actualizacion`. Ningún `.exe` va aquí.

## Compilar
Necesitas CMake 3.22 o más nuevo, Ninja y un compilador de C++17. JUCE 7.0.12 se descarga solo.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=mingw.cmake
ninja -C build lanzador
```

En Linux, sin el `mingw.cmake`, se usa `ninja -C build SampleGalaxy`. Con `-DGALAXY_PRUEBAS=ON` se arman `prueba` (revisa todo) y `cine` (graba la ventana cuadro por cuadro).

## Dónde está cada cosa
- `src/Analisis.cpp`: escucha el sonido y lee el nombre del archivo. `Modelo.h` son los pesos con los que reconoce el instrumento de oído.
- `src/Biblioteca.cpp`: carpetas, índice, favoritos, búsqueda y parecidos.
- `src/Mapa.cpp`: la pantalla de puntitos, sus tres formas, la constelación y el reposo.
- `src/Ventana.cpp`: el resto de la ventana. `src/Estilo.cpp`: colores, letra y números de puntitos.
- `src/Principal.cpp`: abrir, instalar y quitar. `src/Actualiza.h`: buscar y bajar versiones.
- `src/Captura.cpp`: graba lo que suena en la compu (WASAPI loopback) o el micro. `src/Grabador.cpp`: la pantalla de grabar. `src/Recorte.cpp`: encuentra golpes, tempo y la vuelta exacta del loop; `prueba/recorta.cpp` la mide y `prueba/oye.cpp` prueba la captura sola y `prueba/graba.cpp` la grabadora completa, las dos en Windows.
- `src/Tono.h`: cambia la nota. `src/Reproductor.h`: lo que suena.

Las grabaciones van a `Grabaciones`, dentro de la carpeta de datos, y el desinstalador no las borra. Los favoritos y cambios viven en `%LOCALAPPDATA%\Firmament\Sample Galaxy`. Los ocultos van aparte, en `ocultos.txt`, una huella por renglón; nunca se toca el archivo del sample. No cambiar esa carpeta ni el formato de `tuyo.txt`.

Licencia GPLv3, porque usa la versión abierta de JUCE 7. Letra: DM Sans (OFL).
