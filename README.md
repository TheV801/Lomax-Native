# Lomax Native · vista previa del terreno medieval

Proyecto experimental para Windows x64. El visor nativo lee el primer mapa de MEDIEVAL.WLD directamente del disco del usuario. Permite recorrer el terreno con las flechas. Faltan el personaje, las colisiones, el fondo, el audio, los enemigos y la progresión. El importador separa los índices de terreno de los atributos de mapa. Su significado para las colisiones sigue pendiente de verificación.

## Abrir el visor

Descargar el ZIP de la vista previa en Releases, descomprimirlo y abrir LomaxTerrain.exe. Elegir las opciones y seleccionar el archivo BIN de la pista 01 de la copia personal ya descomprimida. Esc cierra la ventana. LomaxImport.exe es una herramienta opcional para extraer los diez contenedores WLD. El visor no requiere esa extracción.

El terreno mide 3168 × 640 píxeles. La cámara conserva 240 píxeles verticales y amplía el campo horizontal de 320 píxeles en 4:3 hasta 853 en 32:9. Las bandas conservan la proporción elegida. La frecuencia elegida es un objetivo de presentación del visor. El monitor y el compositor pueden limitar la frecuencia efectiva. El ajuste base de 320 × 240 es una decisión del prototipo. La opción 2K corresponde a 2048 × 1080. En ventana y sin bordes, la resolución elegida limita el área de dibujo. En pantalla completa se solicita el modo al monitor.

## Equipos modestos

Para empezar, usa 720p, 4:3 y 60 FPS en ventana. Si el movimiento no es estable, prueba 30 FPS y el tamaño base de 320 × 240. El visor conserva el mapa como índices de 8 bits (1,93 MiB en lugar de 7,73 MiB para el búfer de terreno) y no redibuja continuamente cuando la cámara está quieta. Esto no es una medición del rendimiento del juego completo.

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

Los dos ejecutables quedan en build/Release. La compilación de Windows se automatiza en GitHub Actions. Las pruebas manuales del visor en Windows 10 y 11 quedan pendientes.

## Formato leído

El importador lee 2048 bytes desde el desplazamiento 24 de cada sector físico de 2352 bytes. El visor localiza los bloques HEAD, TTAB, MAP y CELL en MEDIEVAL.WLD. Resuelve las cuatro teselas de cada bloque de terreno en orden de columna, toma sus píxeles de las celdas de 8 × 8 y aplica la paleta del mapa. Se verificó la salida píxel a píxel contra una segunda implementación en Linux.

Los bloques MAP de referencia tienen dos planos consecutivos: un índice de 16 bits big-endian por bloque de 16 × 16 píxeles, luego un byte de atributos por bloque. El contenedor puede rellenar hasta tres bytes al final. La estructura se comprobó en 109 mapas de los diez contenedores de SLES-00451. El visor no interpreta ese byte como colisión: todavía no se ha verificado qué representa cada valor.
