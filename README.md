# Lomax Native para Windows x64

Vista previa jugable para Windows 10 y 11 x64 de la edición europea de PlayStation. Los once mapas medievales usan el terreno, los objetos y las animaciones de MEDIEVAL.WLD en el disco del jugador.

El launcher utiliza el paisaje, el logotipo y el retrato suministrados para el proyecto. Los sprites de las partidas, la tipografía del título y los consejos de Lorock se leen del disco europeo del jugador.

## Mundo medieval

Las plataformas, balsas y columpios transportan al personaje. Las ramas ceden, las cajas ascienden al pisarlas y los brotes impulsan el salto. Con Arriba puedes sujetarte a cuerdas y postes. Al acercarte a un borde en el aire, pulsa hacia él y Arriba para subir. Los generadores vuelven a activar objetos enlazados por los datos del mapa. El ladrón puede llevarse el casco y soltarlo cuando lo rescatas. Los peces lanzan burbujas, los globos sueltan bombas y los barriles explotan cuando los golpeas. El casco absorbe un impacto y los puntos de control fijan la reaparición.

Las cuerdas conectan con el borde superior del terreno, con avance continuo al trepar. Lorock aterriza al acercarte y muestra el consejo de su ubicación en español. La segunda pulsación de Cruz durante el salto activa el giro. El casco equipado absorbe el golpe y se desprende. Sin protección, Lomax reproduce su animación antes de volver al punto de reaparición.

En el undécimo mapa, atrae los misiles del dirigible hacia la roca alta. Cuando empiece a embestir, colócate de forma que choque con la roca. Tras la victoria, Enter u Options devuelve al título. Se reconstruyeron las trayectorias, los tiempos de ataque y el número de impactos del combate. Su equivalencia exacta con la PS1 está pendiente. También quedan pendientes comportamientos secundarios como la asignación completa de habilidades de las vasijas y la música por zona. Los otros mundos siguen en desarrollo.

### Repetir la prueba de recorrido

El ZIP incluye un verificador opcional que ejecuta la misma física y las mismas interacciones que el juego. Comienza en el punto inicial del segundo mapa, conserva el inventario entre mapas y comprueba las nueve transiciones y la victoria. La grabación contiene únicamente entradas de control. Desde la carpeta descomprimida:

```bat
LomaxReplay.exe "D:\Lomax PAL" medieval.inputs
```

## Presentación y pantalla completa

Al pulsar Jugar, el launcher guarda los FPS, el modo de pantalla, la resolución, la proporción, la casilla de introducción y la carpeta del disco para el siguiente inicio. Se minimiza durante la partida y se restaura al salir. Puedes cambiar el disco con Cambiar carpeta.

Con la introducción activada, Cruz u Options (Espacio o Enter en teclado) avanza exactamente una pantalla por pulsación. Primero aparece una recreación gráfica de Sony Computer Entertainment y luego el modelo de PlayStation leído del área de sistema de tu disco. Ambas usan acordes de nueva composición. Les siguen el aviso PAL y las pantallas del juego. Al omitir la presentación se entra directamente al título. El logotipo procede de TITLEXXX.WLD. El fondo ejecuta una demostración del primer mapa. Enter u Options inicia una partida nueva. Tab o Create abre las opciones de audio y Cruz o Espacio alterna el sonido. Durante una partida, Options pausa y Create selecciona la habilidad.

Puedes sustituir cada una de las dos pantallas de arranque por un vídeo local. Crea la subcarpeta `intro` dentro de la carpeta del CUE. Coloca el primer clip en `intro/sony.mp4` y el segundo en `intro/playstation.mp4`. Cruz u Options avanza al clip siguiente. El programa utiliza los decodificadores DirectShow de Windows y vuelve a la presentación integrada si falta el clip o falla su apertura.

F11 alterna ventana y pantalla completa desde el título, la presentación o el juego. En pantalla completa se ocupa el monitor conservando la proporción elegida. Si el modo exclusivo solicitado está disponible, se usa la resolución seleccionada. En caso contrario se usa una ventana sin bordes con la resolución del escritorio.

## Controles

| Función | PlayStation | DualSense | Teclado |
| --- | --- | --- | --- |
| Moverse / agacharse | Cruceta | Cruceta o stick izquierdo | WASD o flechas |
| Correr | R1 | R1 | Shift |
| Saltar y girar con una segunda pulsación en el aire | Cruz | Cruz | K o Espacio |
| Lanzar el casco | Círculo | Círculo | J |
| Usar habilidad | Cuadrado | Cuadrado | L |
| Equipar un casco de reserva | Triángulo | Triángulo | I |
| Seleccionar habilidad disponible | Select | Create | Tab |
| Pausar o continuar | Start | Options | Enter |
| Ayuda / confirmar salida | | | F1 / Esc |

El teclado permite mover con la izquierda y saltar, lanzar y usar la habilidad con la mano derecha. El lanzador muestra la entrada del mando conectado. La verificación física de DualSense por USB y Bluetooth sigue pendiente. L1, L2 y R2 quedan sin asignar en el juego normal.

Referencias de los controles: [ficha PAL SLES-00451](https://psxdatacenter.com/games/SLES-00451.html) y [descripción de los controles de PlayStation](https://lofi.mariteaux.somnolescent.net/writing/recommendations/games/psx/the-adventures-of-lomax/).

## Comparación con el ejecutable PAL

Se contrastó el código con las rutinas del disco SLES-00451, no con una grabación cuadro a cuadro. La tabla en 0x80064EFC define velocidades objetivo y aceleraciones. El port usa un objetivo de 4 píxeles por paso en carrera por suelo plano y 3 en el aire, con aceleración inicial de 1/8. El salto normal parte de −4 píxeles por paso (0x80015038). La gravedad ordinaria suma 3/8 hasta el límite de caída de 6 (0x800156F4). Mantener salto prolonga el impulso. Se adoptó una simulación de 50 pasos por segundo, independiente de la frecuencia de dibujo. La prueba desde el punto inicial, sin desplazamiento lateral, arroja alturas de 19,375 y 76,125 píxeles en el port para una pulsación breve y una mantenida. La equivalencia temporal con hardware PAL queda pendiente.

La consulta del terreno en 0x80019AC0 usa los bits de forma y orientación de cada celda de 16 píxeles y redondea a posiciones enteras. Para las caras laterales e inferiores del prototipo se sigue el espesor visible bajo cada superficie marcada. Esta parte es una aproximación y puede diferir en plataformas atravesables. La cámara sigue a Lomax y las caídas fuera del mapa reinician la posición.

## Fondos y color

Direct2D compone las texturas y animaciones directamente en el destino de Windows. Se mantienen los píxeles del arte original y las coordenadas fraccionarias de cámara y personaje hasta el dibujado final. La demo dibuja la capa de nubes del disco, una capa de torres y una de árboles de MEDIEVAL.WLD y las compone con el terreno y el actor de paralaje presente en los datos del mapa. Cada tesela selecciona su propia paleta y orientación. Los sprites usan la paleta y las coordenadas de cada pieza en la secuencia de animación. Esto corrige el desplazamiento que producía sumar por segunda vez el recorte del banco, visible en los pies de los enemigos y en las explosiones. El índice transparente deja ver la capa inferior incluso junto a píxeles negros opacos. Las velocidades de paralaje, la colocación de las capas y el color del cielo son provisionales. No se ha comprobado toda la composición contra una captura PAL.

## Abrir la demo

Descargar el ZIP de la vista previa en Releases, descomprimirlo y abrir LomaxTerrain.exe. Pulsar Jugar y seleccionar la carpeta que contiene el CUE y sus 25 BIN descomprimidos. El programa valida nombres referenciados, tamaños, orden, modos e índices de inicio. Esc y la X de la ventana preguntan si se desea salir. La opción predeterminada permite continuar. LomaxImport.exe es una herramienta opcional para extraer los diez contenedores WLD. El visor no requiere esa extracción.

El primer terreno mide 3168 × 640 píxeles. La cámara conserva 240 píxeles verticales y amplía el campo horizontal de 320 píxeles en 4:3 hasta 853 en 32:9. Las bandas conservan la proporción elegida. La frecuencia elegida es un objetivo de presentación del visor. El monitor y el compositor pueden limitar la frecuencia efectiva. El ajuste base de 320 × 240 es una decisión del prototipo. La opción 2K corresponde a 2048 × 1080. En ventana y sin bordes, la resolución elegida limita el área de dibujo. En pantalla completa se solicita el modo al monitor.

## Disco de referencia

Sony PlayStation, edición europea PAL multilingüe (inglés, francés, alemán, español e italiano), SLES-00451. Imagen BIN/CUE dividida en 25 archivos BIN. La pista 01 usa MODE2/2352, y las pistas 02 a 25 son de audio. El juego abre la pista de datos y reproduce la música de la pista 02 a partir de INDEX 01. Los sonidos de salto y giro se decodifican de SOUND.DAT en la copia local. Si Windows no ofrece dispositivo de audio, se puede continuar en silencio.

La pista de datos de referencia tiene 37 514 400 bytes. SHA-256:
`6e859fc8a8641427d7b33a704f6f833f51343864f867f240c42114c11476f111`.

## Compilar desde el código fuente

Con CMake, el SDK de Windows y Visual Studio con las herramientas de C++:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
```

Los ejecutables quedan en build/Release. La compilación de Windows se automatiza en GitHub Actions. Las pruebas manuales del visor en Windows 10 y 11 quedan pendientes.

## Formato leído

El importador lee 2048 bytes desde el desplazamiento 24 de cada sector físico de 2352 bytes. El visor localiza los bloques HEAD, TTAB, MAP y CELL en MEDIEVAL.WLD. Resuelve las cuatro teselas de cada bloque de terreno en orden de columna, toma sus píxeles de las celdas de 8 × 8 y aplica la paleta del mapa. Se verificó la salida píxel a píxel contra una segunda implementación en Linux.

Las secuencias STA1, RUN y JMP1 del actor Hero referencian las imágenes de los bloques ANIM en MAINXXXX.WLD. La demo compone esas capas en memoria. Las superficies de apoyo se leen del último tercio del bloque MAP.
