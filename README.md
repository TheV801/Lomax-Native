# Lomax Native · demo de movimiento en el mapa medieval

Versión de desarrollo para Windows x64. Carga los tres primeros mapas de MEDIEVAL.WLD, los puntos iniciales y las dos primeras salidas del disco. El salto, la carrera, el giro y los Henchlemmings permiten probar interacciones con el terreno. El contacto con un enemigo durante el giro lo retira de la escena. Los patrones y daños siguen siendo aproximados.

La campaña está incompleta. Quedan por implementar otros tipos de enemigo y sus acciones, plataformas móviles, objetos, habilidades, jefes, menús, progresión después del tercer mapa, ambientación y efectos de los demás niveles. No se ha verificado una partida de principio a fin.

## Controles

| Acción | Teclado | DualSense |
| --- | --- | --- |
| Correr | ← / → o A / D | Cruceta o stick izquierdo |
| Saltar (mantener para ganar altura) | Espacio, W o ↑ | Cruz |
| Alternar cámara libre | F2 | Create |
| Mover la cámara libre | Flechas o WASD | Cruceta o stick izquierdo |
| Ataque de giro | X | Cuadrado |
| Abrir o cerrar la ayuda y pausar | F1 | Options |
| Solicitar salida | Esc | Usar Esc |

El lanzador muestra el nombre del mando y las entradas que recibe. La ayuda dentro del juego también muestra su estado. La lectura del mando usa SDL 2.32.10, incluida en el ejecutable. La prueba automatizada de física se ejecuta en Windows. La prueba con un DualSense físico por USB y Bluetooth sigue pendiente.

## Comparación con el ejecutable PAL

Se contrastó el código con las rutinas del disco SLES-00451, no con una grabación cuadro a cuadro. La tabla en 0x80064EFC define velocidades objetivo y aceleraciones. El port usa un objetivo de 4 píxeles por paso en carrera por suelo plano y 3 en el aire, con aceleración inicial de 1/8. El salto normal parte de −4 píxeles por paso (0x80015038). La gravedad ordinaria suma 3/8 hasta el límite de caída de 6 (0x800156F4). Mantener salto prolonga el impulso. Se adoptó una simulación de 50 pasos por segundo, independiente de la frecuencia de dibujo. La prueba desde el punto inicial, sin desplazamiento lateral, arroja alturas de 19,375 y 76,125 píxeles en el port para una pulsación breve y una mantenida. La equivalencia temporal con hardware PAL queda pendiente.

La consulta del terreno en 0x80019AC0 usa los bits de forma y orientación de cada celda de 16 píxeles y redondea a posiciones enteras. Para las caras laterales e inferiores del prototipo se sigue el espesor visible bajo cada superficie marcada. Esta parte es una aproximación y puede diferir en plataformas atravesables. La cámara sigue a Lomax y las caídas fuera del mapa reinician la posición.

## Fondos y color

Direct2D compone las texturas y animaciones directamente en el destino de Windows. Se mantienen los píxeles del arte original y las coordenadas fraccionarias de cámara y personaje hasta el dibujado final. La demo recupera una capa de torres y una de árboles de MEDIEVAL.WLD y las compone con el terreno y el actor de paralaje presente en los datos del mapa. Cada tesela selecciona su propia paleta y orientación. El índice transparente deja ver la capa inferior incluso junto a píxeles negros opacos. Las velocidades de paralaje, la colocación de las capas y el color del cielo son provisionales. No se ha comprobado toda la composición contra una captura PAL.

## Abrir la demo

Descargar el ZIP de la vista previa en Releases, descomprimirlo y abrir LomaxTerrain.exe. Elegir las opciones y seleccionar la carpeta que contiene el CUE y sus 25 BIN descomprimidos. El programa valida nombres referenciados, tamaños, orden, modos e índices de inicio. Esc y la X de la ventana preguntan si se desea salir. La opción predeterminada permite continuar. LomaxImport.exe es una herramienta opcional para extraer los diez contenedores WLD. El visor no requiere esa extracción.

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
