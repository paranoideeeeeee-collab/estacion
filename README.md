# Firmament

Instala y mantiene al día una familia de plugins VST3 para Windows de 64 bits.

Este es el proyecto donde se desarrollan: el código completo de los veintiún plugins y de Firmament, la aplicación que los instala. En `descargas/` está la compilación de la versión actual de cada uno.

Proyecto personal de música, programado con ayuda de Claude (IA).

| Categoría | Plugin | Qué es |
|---|---|---|
| Instrumentos | Granular Cloud | Sampler granular: vuelve nube cualquier sonido |
| Instrumentos | Slice Drift | Corta una voz o un instrumento en slices y los reparte en el teclado |
| Instrumentos | Sample Polaris | Mete un sonido, una voz por ejemplo, y tócalo en todo el teclado |
| Instrumentos | Drum Nova | Caja de ritmos: 16 sonidos, kits por género y un secuenciador que se despliega |
| Instrumentos | Chord Solstice | Una tecla es un acorde completo; las negras lo transforman. También manda los acordes a otro sinte |
| Instrumentos | Chip Pulsar | Sintetizador de 8 bits tipo Game Boy: dos pulsos y ruido |
| Voz | Tune Constellation | Afina voces solo o nota por nota |
| Voz | Vocal Aurora | Armoniza tu voz con las notas que tocas |
| Voz | Formant Mirage | Cambia el tono y el formante de una voz, por separado |
| Transformar | Glitch Comet | Doce efectos de glitch en una cuadrícula, a tempo |
| Transformar | Destroy Quasar | Vuelve cualquier sonido algo raro sin que deje de ser él |
| Transformar | Scale Halo | Convierte cualquier sonido en las notas de tu escala, con una perilla |
| Transformar | Bit Dust | Bitcrusher de una sola perilla: quita agudos o baja los bits |
| Movimiento y espacio | Echo Horizon | Reverb y delay cálidos, juntos o por separado, que se agachan mientras cantas |
| Movimiento y espacio | Motion Orbit | Onda, sidechain o cortes de 16 pasos para mover volumen, filtro, tono, paneo y espacio |
| Movimiento y espacio | LFO Meridian | LFO libre o a tempo para volumen, filtro, tono, paneo y espacio |
| Movimiento y espacio | Pulse Equinox | Simula el sidechain o corta el sonido con 16 pasos, a tempo o libre |
| Movimiento y espacio | Chorus Nebula | Chorus, flanger y phaser en uno solo |
| Movimiento y espacio | Pan Eclipse | Autopaner a tempo que también puede pasar por atrás de ti |
| Dinámica | Comp Zenith | Compresor estilo OTT: aplasta lo fuerte y sube lo bajito |
| Dinámica | Gravity Gate | Compuerta sin latencia: solo sale lo que suena con fuerza |

Seis cambiaron de nombre y conservan el de su archivo y su código, para que los proyectos viejos abran: Tune Constellation (`Tonal Constellation.vst3`), LFO Meridian (`Motion Meridian.vst3`), Comp Zenith (`Pressure Zenith.vst3`), Scale Halo (`Harmonic Halo.vst3`), Destroy Quasar (`Mutant Quasar.vst3`) y Chip Pulsar (`Pixel Pulsar.vst3`).

## Usarlo
1. Compila Firmament desde `hub/` con CMake y ábrelo. También puedes copiar a mano el `.vst3` de cada zip a tu carpeta VST3.
2. Pulsa **Poner en el menú Inicio**.
3. Pulsa **Instalar** en cada plugin y acepta el permiso de Windows.
4. En tu DAW, vuelve a buscar plugins. Salen todos con el fabricante Firmament.

Con los tres puntos de cada plugin puedes regresar a la versión anterior, reinstalar o desinstalar.

## Cómo está hecho
- `familia/`: un plugin por carpeta, con su ficha, sus imágenes y su código.
- `hub/`: el código de Firmament.
- `sample-galaxy/`: Sample Galaxy, un gestor de samples para Windows, con su código y sus actualizaciones. Es un programa aparte, no un plugin.
- `descargas/`, `pantallas/`, `catalogo.json`: lo que lee Firmament. Los arma `herramientas/publicar.py`; no se editan a mano.
- Para sumar un plugin: [AGREGAR.md](AGREGAR.md).

Licencia GPLv3, porque usa la versión abierta de JUCE 7. Letra: Host Grotesk (OFL). Slice Drift usa además Rubber Band Library, de Particular Programs Ltd (GPL). Glitch Comet se inspira en la forma de trabajar de Glitch 2, de Kieran Foster (illformed); no usa su código.
