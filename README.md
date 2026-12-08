# Lomax Native para Windows x64

Vista previa jugable de la edición europea de PlayStation. El motor abre desde el disco del jugador once mapas de MEDIEVAL.WLD y reconoce los marcadores Exit y Finish en los diez primeros. Una prueba con entradas de movimiento, salto, casco y cuerdas recorrió el primer mapa desde el inicio hasta el segundo. Las otras nueve transiciones se comprobaron colocando al personaje junto a las salidas en una prueba aislada. La campaña sigue en desarrollo. Algunas secciones dependen de mecanismos pendientes y el encuentro final del mundo medieval todavía carece de lógica de jefe.

Arriba permite agarrarse y subir por una cuerda. Salto permite soltarse. Los trampolines impulsan a Lomax hasta las plataformas superiores. Abajo durante una carrera por una pendiente descendente de 45 grados activa el ataque en descenso. Mantener el botón de habilidad durante la flotación frena la caída.

Los Henchlemmings saltan con fases individuales. El giro y el casco convierten al enemigo en una animación de lemming liberado. El casco regresa a Lomax después del lanzamiento. Un golpe con el casco puesto lo hace perder, y un golpe sin protección devuelve a Lomax al punto de control. Se leen del disco las áreas de contacto de los actores, los gráficos y los efectos de sonido. El comportamiento de los enemigos, las recompensas de vasijas, los puentes, la flotación y los tiempos del combate son provisionales. El ladrón y los peces usan contactos básicos. Faltan sus patrones particulares, otros enemigos, mecanismos, música por zona, guardado y el resto de los mundos.

## Presentación y pantalla completa

La casilla del lanzador recuerda si mostrar el aviso PAL, los logotipos y las pantallas de carga del disco. Al omitir la presentación se entra directamente al título. El logotipo procede de TITLEXXX.WLD. El fondo ejecuta una demostración del primer mapa. Enter u Options inicia una partida nueva. Tab o Create abre las opciones de audio y Cruz o Espacio alterna el sonido. Durante una partida, Options pausa y Create selecciona la habilidad.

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
| Ayuda / cámara de inspección / confirmar salida | | | F1 / F2 / Esc |

El teclado permite mover con la izquierda y saltar, lanzar y usar la habilidad con la mano derecha. El lanzador muestra la entrada del mando conectado. La verificación física de DualSense por USB y Bluetooth sigue pendiente. L1, L2 y R2 quedan sin asignar en el juego normal.

Referencias de los controles: [ficha PAL SLES-00451](https://psxdatacenter.com/games/SLES-00451.html) y [descripción de los controles de PlayStation](https://lofi.mariteaux.somnolescent.net/writing/recommendations/games/psx/the-adventures-of-lomax/).

## Comparación con el ejecutable PAL

Se contrastó el código con las rutinas del disco SLES-00451, no con una grabación cuadro a cuadro. La tabla en 0x80064EFC define velocidades objetivo y aceleraciones. El port usa un objetivo de 4 píxeles por paso en carrera por suelo plano y 3 en el aire, con aceleración inicial de 1/8. El salto normal parte de −4 píxeles por paso (0x80015038). La gravedad ordinaria suma 3/8 hasta el límite de caída de 6 (0x800156F4). Mantener salto prolonga el impulso. Se adoptó una simulación de 50 pasos por segundo, independiente de la frecuencia de dibujo. La prueba desde el punto inicial, sin desplazamiento lateral, arroja alturas de 19,375 y 76,125 píxeles en el port para una pulsación breve y una mantenida. La equivalencia temporal con hardware PAL queda pendiente.

La consulta del terreno en 0x80019AC0 usa los bits de forma y orientación de cada celda de 16 píxeles y redondea a posiciones enteras. Para las caras laterales e inferiores del prototipo se sigue el espesor visible bajo cada superficie marcada. Esta parte es una aproximación y puede diferir en plataformas atravesables. La cámara sigue a Lomax y las caídas fuera del mapa reinician la posición.

## Fondos y color

Direct2D compone las texturas y animaciones directamente en el destino de Windows. Se mantienen los píxeles del arte original y las coordenadas fraccionarias de cámara y personaje hasta el dibujado final. La demo dibuja la capa de nubes del disco, una capa de torres y una de árboles de MEDIEVAL.WLD y las compone con el terreno y el actor de paralaje presente en los datos del mapa. Cada tesela selecciona su propia paleta y orientación. Los sprites usan la paleta y las coordenadas de cada pieza en la secuencia de animación. Esto corrige el desplazamiento que producía sumar por segunda vez el recorte del banco, visible en los pies de los enemigos y en las explosiones. El índice transparente deja ver la capa inferior incluso junto a píxeles negros opacos. Las velocidades de paralaje, la colocación de las capas y el color del cielo son provisionales. No se ha comprobado toda la composición contra una captura PAL.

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
