# Agregar o actualizar un plugin

Firmament no se toca: lee `catalogo.json` y muestra lo que haya. Quien ya lo tiene ve el plugin nuevo solo.

## Plugin nuevo
1. Crea `familia/<id>/` (minúsculas y guiones, por ejemplo `solar-bass`) con:
   - `ficha.json`: copia la de otro plugin. `nombre` debe ser igual al del archivo `.vst3` y no cambia nunca; `titulo` es el nombre que se lee. `funcion` dice qué hace en dos o tres palabras, `categoria` es una de Instrumentos, Voz, Transformar, Movimiento y espacio o Dinámica, `tamano` es `grande` o `chico`, y `orden` decide su lugar.
   - `pantalla.png`: solo la pantalla, para el hub viejo. Cuadros de 411 x 274 acomodados en `columnas`; `ms` es lo que dura cada uno.
   - `ventana.png` y `vivo.jpg`: el plugin completo y su pantalla en movimiento. Los arma `herramientas/vistas.py` con una grabación de la ventana (56 cuadros `c01.png`…, uno cada 70 ms, tema claro).
   - `codigo/`: el código, por la licencia GPL.
2. Haz el zip de Windows con `<Nombre>.vst3/Contents/x86_64-win/<Nombre>.vst3`. Si trae un `.exe`, la herramienta lo deja fuera: aquí no se publican programas.
3. `python3 herramientas/publicar.py <id>=ruta/al.zip`
4. `python3 herramientas/publicar.py --revisar`, commit y una sola subida a GitHub.
5. Respaldo en GitLab: `--entregar https://gitlab.com/USUARIO/estacion CARPETA`. El dueño del proyecto lo sube con `Subir a GitLab.bat`.

## Versión nueva
Sube `version` y escribe `nuevo` (qué cambió, corto) en su `ficha.json`; luego los pasos 2 a 4.
La herramienta no deja publicar otro contenido con un número ya usado.

## Reglas de la familia
- Una versión nueva **siempre** abre los proyectos y presets de las anteriores desde esta publicación.
- Los identificadores `PLUGIN_MANUFACTURER_CODE` y `PLUGIN_CODE` no cambian nunca. Fabricante: `Grcl`. Usados: `Gcl1`, `Vau1`, `Gcm1`, `Fmi1`, `Tcn1`, `Drn1`, `Ehz1`, `Sdr1`, `Bdt1`, `Pxp1`, `Hho1`, `Pec1`, `Ggt1`, `Mqz1`, `Cnb1`, `Pzn1`, `Mmd1`, `Chs1`, `Peq1`, `Spl1`, `Mor1`. `Twl1` ya se usó en Tape Twilight, que se retiró: no se repite.
- El fabricante visible es `COMPANY_NAME "Firmament"` en todos: así salen juntos en el DAW.
- Estilo: claro con rosa de fábrica, letra Host Grotesk, pantalla menta con cuadritos de tamaño variable, sin letras dentro de la pantalla, sombras discretas, cada uno con su proporción y su concepto de cielo.
- Pasa `pluginval` antes de publicar.

## Sin internet
Cada `descargas/<id>-<version>.zip` es también un paquete: si cae en la carpeta Descargas, o se arrastra a la ventana, Firmament lo muestra solo.
- Todos en un archivo: `publicar.py --familia Familia.zip`
- Cambiar de servidor sin otro `.exe`: `publicar.py --fuente https://gitlab.com/USUARIO/estacion/-/raw/main/ Direccion.zip`

## Versión nueva de Firmament
Sube `VERSION` en `hub/CMakeLists.txt`, compila y mándalo directo. El `.exe` no se sube al repositorio.

## Cuidar la cuenta
- El proyecto es de código. Las reglas de GitHub y GitLab no permiten usarlo sobre todo para repartir archivos: el código va siempre completo y a la vista.
- Nunca subir `.exe`, ni suelto ni dentro de un zip. Una sola subida por versión.
- Sin sesión, GitLab permite 60 peticiones por hora por conexión. Firmament usa una por búsqueda, y dos más por cada plugin con imágenes nuevas.

El pictograma de la familia está en `src/Marca.h` (el mismo archivo en todos): va a la izquierda del nombre, en el color de acento.
