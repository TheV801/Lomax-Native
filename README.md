# Lomax Native · demo de movimiento en el mapa medieval

Prototipo nativo para Windows x64. Lomax corre y salta sobre el terreno del primer mapa de MEDIEVAL.WLD. La edición europea de PS1 del jugador proporciona el terreno y los sprites. Aún quedan pendientes los enemigos, ataques, fondos, audio, paredes, techos y progresión. La velocidad de carrera, la gravedad, la cadencia de animación y los perfiles de pendiente son provisionales.

## Controles

| Tecla | Acción |
| --- | --- |
| Flechas izquierda y derecha | Correr |
| Espacio | Saltar desde el suelo |
| R | Volver al punto de prueba |
| F2 | Alternar entre el control de Lomax y la cámara libre con las flechas |
| Esc | Salir |

La cámara sigue al personaje. Al caer fuera del mapa, Lomax vuelve al punto de prueba. La física avanza en pasos de 1/120 s independientemente del objetivo de presentación. Se probó carrera y salto con una secuencia idéntica de entradas a las siete frecuencias seleccionables. Falta comparar la trayectoria con una captura de PS1.

## Abrir la demo

Descargar el ZIP de la vista previa en Releases, descomprimirlo y abrir LomaxTerrain.exe. Elegir las opciones y seleccionar el archivo BIN de la pista 01 de la copia personal ya descomprimida. Esc cierra la ventana. LomaxImport.exe es una herramienta opcional para extraer los diez contenedores WLD. El visor no requiere esa extracción.

El terreno mide 3168 × 640 píxeles. La cámara conserva 240 píxeles verticales y amplía el campo horizontal de 320 píxeles en 4:3 hasta 853 en 32:9. Las bandas conservan la proporción elegida. La frecuencia elegida es un objetivo de presentación del visor. El monitor y el compositor pueden limitar la frecuencia efectiva. El ajuste base de 320 × 240 es una decisión del prototipo. La opción 2K corresponde a 2048 × 1080. En ventana y sin bordes, la resolución elegida limita el área de dibujo. En pantalla completa se solicita el modo al monitor.

## Disco de referencia

Sony PlayStation, edición europea PAL multilingüe (inglés, francés, alemán, español e italiano), SLES-00451. Imagen BIN/CUE dividida en 25 archivos BIN. La pista 01 usa MODE2/2352, y las pistas 02 a 25 son de audio. Conservar el conjunto completo para el futuro motor. El importador actual lee únicamente la primera pista descomprimida.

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
