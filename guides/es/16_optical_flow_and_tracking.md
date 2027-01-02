<!-- source_digest: c9be427b1617 -->
# Capítulo 16 · Flujo óptico y seguimiento

[English version](../en/16_optical_flow_and_tracking.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 16 del libro. Cada apartado corresponde a un ejemplo del directorio [`16_optical_flow_and_tracking`](../../16_optical_flow_and_tracking/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

Los cuatro primeros procesan por omisión el vídeo de la plaza con el que están hechas las figuras del capítulo (`town_square.mp4`, gente andando vista desde arriba, 1920 × 1080 a 25 fps) y aceptan otro como argumento. [16_06](#16_06) usa otro vídeo, y [16_05](#16_05) y [16_07](#16_07) no leen ninguno: el primero sigue al ratón y el segundo simula sus propios datos. Tampoco lo lee `horn_schunck.cpp`, el segundo programa de [16_03](#16_03), que dibuja su escena. Como el vídeo no cabe en una pantalla normal, las ventanas muestran una copia reducida a 800 píxeles por el lado mayor, pero el cálculo se hace a la resolución con la que se lee el fotograma, salvo en [16_03](#16_03), que la reduce a la mitad por omisión.

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [16_01](#16_01) | Acumula diferencias de fotogramas con pesos crecientes y las pinta como mapa de calor | *Método de diferencias* |
| [16_02](#16_02) | Rastrea esquinas de Shi-Tomasi con Lucas-Kanade piramidal y dibuja sus estelas | *Lucas-Kanade* |
| [16_03](#16_03) | Calcula el flujo denso de Farnebäck y lo pinta en color, y programa el de Horn-Schunck sobre una escena de movimiento conocido | *Farnebäck y el flujo denso de OpenCV* y *Horn-Schunck* |
| [16_04](#16_04) | Aprende el fondo con MOG2, descarta las sombras y encierra en cajas lo que se mueve | *Sustracción de fondo* |
| [16_05](#16_05) | Sigue al ratón, con ruido añadido, con un filtro de Kalman de velocidad constante | *El filtro de Kalman* |
| [16_06](#16_06) | Enfrenta CamShift y CSRT sobre el mismo objeto, y los cronometra | *Otros métodos de seguimiento* |
| [16_07](#16_07) | Fusiona ruedas, giróscopo y odometría visual con un filtro de Kalman extendido | *Ruedas, giróscopo y odometría visual* |

<a id="16_01"></a>
## 16_01 · Diferencia acumulada de fotogramas

Código: [`16_01_frame_difference`](../../16_optical_flow_and_tracking/16_01_frame_difference/main.cpp)

Implementa la ecuación de las diferencias acumuladas del libro: lee un bloque de n fotogramas, acumula la diferencia de cada uno respecto del primero con un peso que crece con la distancia temporal y normaliza el resultado para verlo como mapa de calor. El número de fotogramas se cambia en caliente, que es la forma rápida de ver el compromiso entre robustez al ruido y longitud del rastro.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 16_01_frame_difference   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./16_01_frame_difference                         # el vídeo de la plaza, n = 4
./16_01_frame_difference --frames=8              # n entre 2 y 20 (también -f=8)
./16_01_frame_difference mi_video.mp4 -f=8       # cualquier vídeo
```

Se abre una sola ventana, *Motion Detection*: a la izquierda, el último fotograma del bloque en gris; a la derecha, la diferencia acumulada. Las teclas son `+` y `-` (también `=` y `_`) para cambiar n entre 2 y 20, `c` para alternar entre el mapa de color y el gris, la barra espaciadora para pausar y `q` o `ESC` para salir. Cada tecla escribe en la consola el valor nuevo. El vídeo vuelve a empezar cuando se acaba.

### Qué mirar

```
=== Motion Detection (Frame Differences) ===
Video: ../../data/town_square.mp4
Accumulating 4 frames
```

Un valor de `--frames` fuera de rango se recorta sin avisar: con `-f=30` la última línea dice `Accumulating 20 frames`.

- **El rastro no es uniforme.** El sitio que ocupaba una persona en el primer fotograma del bloque aparece en todas las diferencias en cuanto ella se aparta, así que acumula la suma de todos los pesos. Cada posición posterior aparece solo en la diferencia de su fotograma, con el peso de ese fotograma: las más recientes pesan más y las intermedias se desvanecen hacia el pasado.
- **Cada resultado consume n fotogramas nuevos.** Los bloques no se solapan: con n = 4 el vídeo avanza cuatro fotogramas por cada imagen que se muestra, así que, al subir n, la reproducción se acelera y los rastros se alargan. El rótulo `FPS` cuenta resultados, no fotogramas del vídeo.
- **La normalización es relativa a cada bloque.** `cv::NORM_MINMAX` estira cada resultado entre 0 y 255, de modo que el máximo es siempre rojo aunque el movimiento sea pequeño. Si nada se moviera, lo que se estiraría hasta el rojo sería el ruido del sensor.
- **El ejemplo no umbraliza.** Se queda en el mapa acumulado. Umbralizarlo y limpiar la máscara con una apertura morfológica (capítulo 11) es el paso siguiente de cualquier detector de movimiento, y el primer ejercicio de abajo.

### Cómo funciona

Cada fotograma se pasa a gris con `cv::cvtColor` en cuanto se lee, y la diferencia la calcula una sola función:

```cpp
void cv::absdiff(cv::InputArray src1, cv::InputArray src2,
                 cv::OutputArray dst);
```

- `src1` y `src2`: las dos imágenes a comparar, del mismo tamaño y tipo. Conviene pasarlas a gris antes: en color, la diferencia se calcula canal a canal y el ruido cromático del sensor pasa al resultado.
- `dst`: el valor absoluto de la resta, del mismo tipo que la entrada. La diferencia de dos imágenes de 8 bits cabe en 8 bits, pero la suma ponderada de varias no, y por eso el ejemplo convierte cada diferencia a `CV_32F` antes de acumularla.

La acumulación es la ecuación del libro, con los índices desde 0: el peso k / (n − 1) del fotograma k es el (k − 1) / (n − 1) de la ecuación, que cuenta desde 1.

```cpp
cv::Mat diff_acc = cv::Mat::zeros(frames[0].size(), CV_32F);
for (int k = 1; k < num_frames; ++k) {
  cv::absdiff(frames[0], frames[k], diff);
  diff.convertTo(diff, CV_32F);
  diff_acc += (static_cast<float>(k) / (num_frames - 1)) * diff;
}
```

Para verlo, `cv::normalize` lleva el resultado a [0, 255], se convierte a `CV_8U` y se colorea:

```cpp
void cv::applyColorMap(cv::InputArray src, cv::OutputArray dst, int colormap);
```

- `src`: la imagen de 8 bits, de un canal.
- `colormap`: la paleta. El ejemplo usa `cv::COLORMAP_JET`, de azul (bajo) a rojo (alto), que hace visibles los valores bajos que en gris se confunden con el negro.

### Para probar

1. Umbraliza `diff_acc` y aplica una apertura con un elemento de 5 × 5. ¿Qué umbral separa a las personas del ruido? ¿Sirve el mismo al cambiar n?
2. Da a todas las diferencias el mismo peso. ¿Cambia la forma del rastro?
3. Haz que los bloques se solapen: guarda los n últimos fotogramas en una cola y saca un resultado por cada fotograma leído. ¿Cómo cambia la velocidad de reproducción?
4. Sustituye `cv::NORM_MINMAX` por una escala fija, la misma para todos los resultados. ¿Qué se ve ahora cuando la escena apenas se mueve?

<a id="16_02"></a>
## 16_02 · Flujo disperso con Lucas-Kanade

Código: [`16_02_sparse_flow`](../../16_optical_flow_and_tracking/16_02_sparse_flow/main.cpp)

Detecta esquinas de Shi-Tomasi en el primer fotograma y las rastrea con Lucas-Kanade piramidal hasta el final del vídeo, dibujando la estela de cada punto. Es el proceso de la figura del libro sobre el flujo disperso, pero sin la comprobación adelante-atrás y con otros parámetros.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 16_02_sparse_flow   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./16_02_sparse_flow                   # el vídeo de la plaza
./16_02_sparse_flow mi_video.mp4      # cualquier vídeo
```

Se abre una sola ventana, *Frame*, con un círculo en cada punto rastreado y la estela que ha dejado desde el principio. `q` o `ESC` la cierran antes de tiempo. Al acabarse el vídeo (340 fotogramas después del primero) el programa termina y la ventana se cierra sola.

### Qué mirar

El programa no escribe nada en la consola. Si se repiten sus llamadas imprimiendo el número de puntos vivos, con el vídeo de la plaza `cv::goodFeaturesToTrack` llega al tope de 100 esquinas, quedan 87 a los 100 fotogramas, 57 a los 200 y 36 al final.

- **La cuenta solo baja.** Los puntos se detectan una sola vez, en el primer fotograma, y los que se pierden se descartan sin que nada los sustituya. Volver a detectar cuando la cuenta baja de un mínimo es uno de los ejercicios del capítulo.
- **Las estelas no se borran.** Las líneas se dibujan sobre una imagen aparte (`mask`) que se suma a cada fotograma y nunca se limpia, así que la estela de un punto perdido se queda en pantalla.
- **Sin comprobación adelante-atrás**, un punto que el método ha perdido sin darse cuenta sigue dando posiciones plausibles. La figura del libro la usa, junto con otros parámetros (90 puntos de calidad 0,05, ventana de 21 × 21 y `maxLevel` = 3).

### Cómo funciona

Los puntos de partida salen de `cv::goodFeaturesToTrack`, que se explica en [13_02](13_keypoints.md#13_02). Aquí pide como mucho 100 esquinas, con calidad 0,3 (las que superen el 30 % de la mejor), separadas al menos 7 píxeles y con bloques de 7 × 7. Después, en cada fotograma:

```cpp
void cv::calcOpticalFlowPyrLK(
    cv::InputArray prevImg, cv::InputArray nextImg,
    cv::InputArray prevPts, cv::InputOutputArray nextPts,
    cv::OutputArray status, cv::OutputArray err,
    cv::Size winSize = cv::Size(21, 21), int maxLevel = 3,
    cv::TermCriteria criteria = cv::TermCriteria(
        cv::TermCriteria::COUNT + cv::TermCriteria::EPS, 30, 0.01),
    int flags = 0, double minEigThreshold = 1e-4);
```

- `prevImg` y `nextImg`: los dos fotogramas, en gris.
- `prevPts` y `nextPts`: los puntos de partida y su posición estimada. El resultado es **subpíxel**, porque la solución de Lucas-Kanade no está restringida a valores enteros.
- `status`: vale 1 si el punto se ha encontrado y 0 si se ha perdido. Ignorarlo es el error más frecuente con esta función: los puntos perdidos conservan una posición sin sentido, y arrastrarlos convierte la estela en ruido. El ejemplo se queda solo con los que tienen `status` a 1.
- `err`: el error de cada punto. El ejemplo no lo usa.
- `winSize`: el tamaño de la ventana, el N × N del sistema de Lucas-Kanade. Aquí, 15 × 15. Las ventanas grandes son más robustas al ruido y toleran más movimiento, pero mezclan objetos distintos cerca de los bordes.
- `maxLevel`: el último nivel de la pirámide, contando desde 0. Aquí, 2, es decir, tres niveles. Cada nivel adicional duplica el desplazamiento admisible.
- `criteria`: cuándo para la iteración en cada nivel. Aquí, a las 10 iteraciones o cuando el punto se mueve menos de 0,03 píxeles entre una y la siguiente.
- `minEigThreshold`: umbral sobre el autovalor menor de la matriz de Lucas-Kanade, dividido por el número de píxeles de la ventana. Es el criterio de Shi-Tomasi, y es lo que hace que un punto sobre un borde recto se marque como perdido en lugar de devolver el flujo normal. El ejemplo deja el valor por omisión.

Al final de cada vuelta, el fotograma actual pasa a ser el anterior y los puntos encontrados pasan a ser los de partida.

### Para probar

1. Imprime `p0.size()` en cada fotograma y vuelve a llamar a `cv::goodFeaturesToTrack` cuando baje del 60 % del inicial (uno de los ejercicios del capítulo). ¿Cuántos fotogramas aguanta ahora el seguimiento?
2. Usa los parámetros de la figura del libro: calidad 0,05, distancia 12, ventana de 21 × 21 y `maxLevel` = 3. ¿Dónde aparecen los puntos nuevos?
3. Añade la comprobación adelante-atrás: rastrea también del fotograma nuevo al anterior y descarta los puntos que no vuelvan a menos de un píxel de donde salieron. ¿Cuántos descarta que `status` daba por buenos?
4. Pon `maxLevel` a 0. ¿Qué puntos se pierden primero?

<a id="16_03"></a>
## 16_03 · Flujo denso: Farnebäck y Horn-Schunck

Código: [`16_03_dense_flow`](../../16_optical_flow_and_tracking/16_03_dense_flow/main.cpp) y [`horn_schunck.cpp`](../../16_optical_flow_and_tracking/16_03_dense_flow/horn_schunck.cpp)

Calcula con el método de Farnebäck un vector de movimiento por píxel entre cada par de fotogramas consecutivos y lo representa en color con la convención del libro: el matiz codifica la dirección, y el brillo, el módulo. La carpeta trae otro programa, `horn_schunck.cpp`, con el método de Horn-Schunck. OpenCV no lo incluye, así que está programado con el esquema iterativo del libro, y se prueba sobre una escena sintética de la que se conoce el movimiento: un disco con textura que se desplaza sobre un fondo quieto.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 16_03_dense_flow 16_03_dense_flow_horn_schunck   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./16_03_dense_flow                         # el vídeo de la plaza, reducido a la mitad
./16_03_dense_flow --scale=1.0             # a resolución completa
./16_03_dense_flow mi_video.mp4 -s=0.25    # cualquier vídeo, a un cuarto
./16_03_dense_flow_horn_schunck            # Horn-Schunck, con el disco a 1,5 px
./16_03_dense_flow_horn_schunck --shift=10 # con un movimiento demasiado grande para él
```

`16_03_dense_flow` abre una sola ventana, *frame2*, con el flujo en color. `q` o `ESC` la cierran antes de tiempo, y al acabarse el vídeo el programa termina.

`16_03_dense_flow_horn_schunck` abre cuatro, una por cada α (*Horn-Schunck, alpha = 0.5*, *8* y *30*) y otra con *Farneback*. En todas, el círculo verde es el disco y las flechas, los vectores, dibujados cuatro veces más largos. Cualquier tecla las cierra. Sus opciones son `--shift`, el desplazamiento del disco en píxeles, y `--iterations` (300).

### Qué mirar

```
Flow computed at 960x540 (--scale=0.5)
```

Con `--scale=0.25` la línea dice `Flow computed at 480x270 (--scale=0.25)`, y con un valor fuera de (0, 1], como `--scale=0`, el programa se niega: `--scale must be greater than 0 and at most 1`.

- **El flujo se calcula sobre el fotograma reducido.** No es la reducción de la pantalla, sino una que cambia el resultado: los vectores se miden en píxeles del fotograma de 960 × 540. El motivo es el coste: según la ayuda del propio programa (`--help`), Farnebäck tarda 392 ms por fotograma a 1920 × 1080 y 132 ms a la mitad, frente a los 40 ms que deja un vídeo de 25 fps.
- **Cómo leer los colores.** El matiz da la dirección del movimiento y el brillo, su rapidez. Lo negro está quieto. La rueda de color de la figura del libro sobre el flujo denso es la leyenda, y la figura está hecha con los mismos parámetros que este ejemplo.
- **El brillo es relativo a cada par.** El módulo se normaliza con `cv::NORM_MINMAX`, así que el píxel más rápido de cada par sale siempre con brillo máximo, por despacio que vaya. Los colores de dos vídeos, o de dos instantes del mismo, no son comparables a menos que se fije el máximo a mano.

Salida de `./16_03_dense_flow_horn_schunck`:

```
Disk of radius 34 moving 1.5 px over a still background, 300 iterations

                              mean error (px)     mean flow
                              inside   outside    inside (px)
Horn-Schunck, alpha = 0.5       0.46      0.02          1.71
Horn-Schunck, alpha = 8         0.21      0.04          1.58
Horn-Schunck, alpha = 30        0.54      0.04          0.98
Farneback                       0.17      0.04          1.34
```

- **α reparte el peso entre los datos y la suavidad.** Con 0,5, cada píxel hace caso sobre todo a su propio gradiente, y donde la textura es débil salen flechas disparatadas. Con 30, manda la suavidad: el campo es liso, pero el fondo quieto frena al disco, que se queda en 0,98 px de los 1,5. Con 8 sale el menor error de los tres.
- **Fuera del disco el error es pequeño, aunque no cero**, y crece con la suavidad: el movimiento se derrama por el borde, porque el método no sabe que ahí empieza otro objeto.
- **Farnebäck consigue aquí un error algo menor que el mejor Horn-Schunck**, 0,17 px frente a 0,21, y sin elegir α.
- **Con `--shift=10` Horn-Schunck falla del todo:**

```
                              inside   outside    inside (px)
Horn-Schunck, alpha = 0.5      11.27      0.19          5.96
Horn-Schunck, alpha = 8         9.93      0.08          2.16
Horn-Schunck, alpha = 30        9.92      0.05          0.59
Farneback                       1.44      0.25          8.60
```

El error dentro del disco, unos 10 px, es el que tendría un flujo nulo. La restricción del flujo óptico es una aproximación lineal, válida si el desplazamiento es menor que los detalles de la textura, y este esquema no tiene pirámide. Farnebäck sí la usa: en su nivel más pequeño los 10 px son 2,5, y se equivoca en 1,44.

### Cómo funciona

```cpp
void cv::calcOpticalFlowFarneback(
    cv::InputArray prev, cv::InputArray next, cv::InputOutputArray flow,
    double pyr_scale, int levels, int winsize, int iterations,
    int poly_n, double poly_sigma, int flags);
```

- `prev` y `next`: los dos fotogramas, en gris.
- `flow`: imagen de dos canales (`CV_32FC2`) con el desplazamiento (u, v) de cada píxel, en píxeles y en coordenadas de imagen, es decir, con v positivo hacia abajo.
- `pyr_scale` y `levels`: la razón entre niveles de la pirámide (0,5 es la clásica, cada nivel a la mitad) y cuántos niveles se usan. Aquí, 0,5 y 3.
- `winsize`: el tamaño de la ventana de promediado. Aquí, 15. Aumentarlo hace el campo más robusto y más borroso, y es el equivalente aquí al α de Horn-Schunck.
- `iterations`: iteraciones en cada nivel de la pirámide. Aquí, 3.
- `poly_n` y `poly_sigma`: el tamaño de la vecindad sobre la que se ajusta el polinomio de segundo grado y la anchura de la gaussiana que la pondera. La documentación recomienda 5 y 1,1, o 7 y 1,5 para un campo más robusto pero más borroso. El ejemplo usa 5 y 1,2.
- `flags`: 0. `cv::OPTFLOW_USE_INITIAL_FLOW` parte del contenido de `flow` como estimación inicial, y `cv::OPTFLOW_FARNEBACK_GAUSSIAN` promedia con una gaussiana en lugar de con una caja.

Para pintarlo, el campo se separa en sus dos componentes con `cv::split` y se pasa a coordenadas polares:

```cpp
void cv::cartToPolar(cv::InputArray x, cv::InputArray y,
                     cv::OutputArray magnitude, cv::OutputArray angle,
                     bool angleInDegrees = false);
```

- `x`, `y`: las componentes u y v.
- `magnitude`, `angle`: el módulo y el ángulo de cada vector. Con `angleInDegrees = true`, como aquí, el ángulo sale en grados, en [0, 360).

El ángulo va al canal de matiz, que en 8 bits vive en [0, 180), así que se divide por dos. El módulo, normalizado a [0, 1], va al de valor, y la saturación se fija al máximo. Los tres canales se juntan con `cv::merge`, se pasan a 8 bits y se convierten de HSV a BGR.

`hornSchunck` parte de un flujo nulo y repite el esquema del libro. En cada iteración calcula la media del flujo de los vecinos y la corrige en la dirección del gradiente, lo justo para acercarla a la restricción:

```cpp
cv::filter2D(u, u_mean, -1, neighbors);
cv::filter2D(v, v_mean, -1, neighbors);
const cv::Mat common = (ix.mul(u_mean) + iy.mul(v_mean) + it) / denominator;
u = u_mean - ix.mul(common);
v = v_mean - iy.mul(common);
```

- `ix`, `iy`: las derivadas espaciales, la suma de los Sobel de los dos fotogramas dividida entre 16. Los valores absolutos de cada máscara de Sobel suman 8, y son dos imágenes.
- `it`: la derivada temporal, la diferencia entre los dos fotogramas.
- `neighbors`: la máscara de la media, con 1/6 en los cuatro vecinos laterales, 1/12 en las diagonales y 0 en el centro.
- `denominator`: α² + I<sub>x</sub>² + I<sub>y</sub>², que no cambia de una iteración a otra. Un α grande lo hace crecer y encoge la corrección.
- `mul` multiplica elemento a elemento. El operador `*` entre dos `cv::Mat` es el producto de matrices.

La textura es ruido gaussiano suavizado con σ = 2,2. El suavizado es necesario: con ruido puro, el gradiente cambiaría de signo de un píxel al siguiente y la aproximación lineal no valdría ni para un movimiento de un píxel.

### Para probar

1. Ejecútalo con `--scale=1.0` y mide con `cv::getTickCount` cuánto tarda `cv::calcOpticalFlowFarneback` por fotograma en tu máquina. ¿Llega a los 25 fps del vídeo a alguna escala?
2. Cambia `winsize` a 5 y a 41. ¿Qué les pasa a los contornos de las personas?
3. Fija el máximo del brillo a mano (por ejemplo, 10 píxeles) en lugar de normalizar cada par. ¿Qué se ve ahora en los fotogramas con poco movimiento?
4. Dibuja encima los vectores de una rejilla, uno cada 16 píxeles, con `cv::arrowedLine`. ¿Coinciden con lo que dicen los colores?
5. Prueba `./16_03_dense_flow_horn_schunck` con `--shift` de 1 a 5. ¿A partir de qué desplazamiento deja de servir? ¿Y qué cambia con `--iterations=30` y con `--iterations=3000`?

<a id="16_04"></a>
## 16_04 · Sustracción de fondo con MOG2

Código: [`16_04_background_subtraction`](../../16_optical_flow_and_tracking/16_04_background_subtraction/main.cpp)

Aprende el fondo de una escena de cámara fija con MOG2, obtiene la máscara de primer plano, descarta las sombras, limpia la máscara con morfología y encierra en cajas las regiones que superan un área mínima. Usa el mismo modelo que la figura del libro sobre la sustracción de fondo, y enseña además el fondo que ha aprendido.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 16_04_background_subtraction   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./16_04_background_subtraction                   # el vídeo de la plaza
./16_04_background_subtraction mi_video.mp4      # cualquier vídeo de cámara fija
```

Se abren cuatro ventanas:

- *1. Frame + detections*: el fotograma con una caja verde por objeto y el contador `Moving objects`.
- *2. Raw MOG2 mask (gray = shadow)*: la máscara tal como sale de MOG2, con el primer plano en blanco y las sombras en gris.
- *3. Cleaned foreground*: la máscara sin sombras y limpia.
- *4. Learned background model*: el fondo que ha aprendido el modelo.

La barra espaciadora pausa y `q` o `ESC` salen. El vídeo vuelve a empezar cuando se acaba, y el modelo sigue aprendiendo.

### Qué mirar

```
=== Background Subtraction (MOG2) ===
Video: ../../data/town_square.mp4
Press 'q' or ESC to exit, SPACE to pause
```

Lo demás está en las ventanas. Repitiendo las llamadas del ejemplo fuera de él sobre el mismo vídeo, y con los fotogramas numerados desde 0, el contador marca 0 objetos en el 1, 14 en el 25, 42 en el 75 y 24 en el último, el 340.

- **El contador no cuenta personas.** Cuenta regiones de más de 300 píxeles: dos personas juntas dan una región, y una persona partida, dos. Además, en los primeros fotogramas el modelo todavía está aprendiendo.
- **Las sombras ocupan más que los objetos.** En la ventana 2 el gris es sombra (127) y el blanco, primer plano (255). En el último fotograma del vídeo, la máscara tiene 95001 píxeles de primer plano y 126526 de sombra. Sin el umbral en 200, cada persona arrastraría la suya y las siluetas se fundirían.
- **La ventana 4 es el sitio donde mirar** si alguien que se queda quieto se está incorporando al fondo.

### Cómo funciona

```cpp
cv::Ptr<cv::BackgroundSubtractorMOG2> cv::createBackgroundSubtractorMOG2(
    int history = 500, double varThreshold = 16,
    bool detectShadows = true);
```

El ejemplo usa los tres valores por omisión:

- `history`: cuántos fotogramas influyen en el modelo. Corto significa adaptarse deprisa a los cambios de luz, pero también que un objeto que se detenga se incorpore al fondo y desaparezca.
- `varThreshold`: distancia de Mahalanobis al cuadrado por encima de la cual un píxel se declara primer plano. Subirlo reduce el ruido y adelgaza las siluetas.
- `detectShadows`: marca las sombras con el valor 127. Cuesta tiempo de cómputo y obliga a umbralizar por encima de 127 (aquí, 200) antes de usar la máscara, pero evita que cada objeto arrastre su sombra.

El modelo se usa con un solo método, que clasifica el fotograma y actualiza el modelo a la vez:

```cpp
void cv::BackgroundSubtractor::apply(cv::InputArray image,
                                     cv::OutputArray fgmask,
                                     double learningRate = -1);
```

- `fgmask`: la máscara, con 0 (fondo), 127 (sombra) y 255 (primer plano).
- `learningRate`: con un valor negativo, el de omisión, la tasa se elige sola a partir de `history`. Con 0 el modelo se congela, lo que sirve para comprobar qué ha aprendido.

Después, `cv::threshold` en 200 se queda con el primer plano, una apertura elimina los píxeles sueltos y un cierre rellena los huecos de las siluetas (`cv::morphologyEx` con una elipse de 5 × 5, capítulo 11). `cv::findContours` con `cv::RETR_EXTERNAL` da el contorno exterior de cada región (capítulo 8), y solo las de al menos 300 píxeles de área (`cv::contourArea`) reciben su caja (`cv::boundingRect`). `getBackgroundImage` devuelve el fondo aprendido.

### Para probar

1. Baja `HISTORY` a 50. ¿Qué pasa con las personas que se paran un rato?
2. Llama a `apply` con `learningRate = 0` a partir del fotograma 300. ¿Qué ocurre cuando el vídeo vuelve a empezar?
3. Pon `DETECT_SHADOWS` a `false`. ¿Cuántas cajas salen ahora, y de qué tamaño?
4. Cambia MOG2 por `cv::createBackgroundSubtractorKNN()`. ¿Qué máscara es más limpia en esta escena?

<a id="16_05"></a>
## 16_05 · Seguimiento con filtro de Kalman

Código: [`16_05_kalman_tracking`](../../16_optical_flow_and_tracking/16_05_kalman_tracking/main.cpp)

Sigue la posición del ratón, contaminada a propósito con ruido gaussiano de 8 píxeles, con un filtro de Kalman de velocidad constante. Una tecla oculta el objetivo: sin medidas, el filtro sigue prediciendo, que es la situación de una oclusión.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 16_05_kalman_tracking   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./16_05_kalman_tracking
```

No lee ningún archivo. Se abre una ventana negra de 800 × 600, *Kalman Tracking*, y hay que mover el ratón sobre ella. En rojo se dibujan la medida ruidosa y su rastro; en verde, la estimación del filtro y el suyo, con los 100 últimos puntos de cada uno. La tecla `h` oculta y vuelve a mostrar el objetivo, `c` borra los rastros y `q` o `ESC` salen.

### Qué mirar

```
=== Kalman Filter Tracking ===
Move the mouse over the window.
  h : toggle 'hidden' mode (predict without measurements)
  c : clear trails
  q/ESC : quit
```

Al pulsar `h` se escribe `Measurements suppressed (pure prediction)`, y al volver a pulsarla, `Measurements restored`.

- **Hasta que el ratón entra en la ventana no hay medidas.** El filtro predice desde el centro, con velocidad nula, y la estimación no se mueve.
- **El rastro verde es más suave que el rojo**: es el suavizado de la figura del libro, que usa el mismo Q y un ruido algo menor, de 7 píxeles de desviación típica en cada eje en lugar de 8.
- **Con `h`, el rastro rojo se congela y el verde sigue.** Sin medidas, la estimación avanza en línea recta con la última velocidad estimada, y se aleja del ratón en cuanto este cambia de dirección. Al volver a pulsar `h`, la primera corrección la devuelve hacia la medida.

### Cómo funciona

```cpp
cv::KalmanFilter kf(int dynamParams, int measureParams,
                    int controlParams = 0, int type = CV_32F);
const cv::Mat & cv::KalmanFilter::predict(const cv::Mat & control = cv::Mat());
const cv::Mat & cv::KalmanFilter::correct(const cv::Mat & measurement);
```

En el constructor, `dynamParams` y `measureParams` son las dimensiones del estado y de la medida. Aquí, 4 y 2: se estiman posición y velocidad, (x, y, v<sub>x</sub>, v<sub>y</sub>), pero solo se mide la posición. Sin control, `controlParams` es 0. El resto del modelo se fija asignando las matrices miembro del filtro:

- `transitionMatrix` (A): el modelo de movimiento. Para velocidad constante, la fila de la posición suma la velocidad, lo que equivale a tomar Δt = 1 entre iteraciones. La velocidad se mide, por tanto, en píxeles por vuelta del bucle.
- `measurementMatrix` (H): selecciona la posición, las dos primeras componentes del estado.
- `processNoiseCov` (Q): cuánto se desconfía del modelo. Aquí, 10⁻² en la diagonal, como en la figura del libro. Subirlo permite seguir maniobras bruscas a costa de un filtrado menos suave. Bajarlo tiene un riesgo mayor: con 10⁻³, el filtro confía tanto en la línea recta que, si el ratón describe un círculo cada 6 segundos, la estimación se queda atrás y se equivoca más que la propia medida.
- `measurementNoiseCov` (R): cuánto se desconfía de la medida. Aquí, 64 en la diagonal, la varianza del ruido que se añade. La relación entre Q y R es el único ajuste que importa, porque es la que fija la ganancia de Kalman.
- `errorCovPost` (P) y `statePost`: la incertidumbre y el estado iniciales, la identidad y el centro de la ventana en reposo.

El detalle de implementación que decide el comportamiento del filtro es este: `predict()` se llama **siempre**, en todas las iteraciones, y `correct()` solo cuando hay medida. Llamar a `correct()` con la última medida disponible durante una oclusión ancla el filtro a un punto fijo y destruye justamente la propiedad que se buscaba.

### Para probar

1. Cambia Q a 1 y a 10⁻⁴. ¿Con cuál sigue mejor los giros bruscos? ¿Con cuál suaviza más?
2. Pon R a 1, como si el sensor fuera muy preciso. ¿Qué rastro se parece ahora al rojo?
3. Durante la ocultación, llama a `correct()` con la última medida en lugar de no llamarla. ¿Qué hace la estimación?
4. Dibuja una elipse con la incertidumbre de la posición (las dos primeras componentes de la diagonal de `errorCovPre`). ¿Cómo crece mientras el objetivo está oculto?

<a id="16_06"></a>
## 16_06 · Seguimiento por color y por filtro

Código: [`16_06_object_tracking`](../../16_optical_flow_and_tracking/16_06_object_tracking/main.cpp)

Pone a competir dos de las familias de seguidores del libro sobre el mismo objeto y el mismo vídeo: CamShift, que solo conoce el histograma de color del objetivo, y CSRT, que aprende su apariencia. Los dos parten de la misma caja, y el ejemplo los cronometra y mide cuánto se separan sus respuestas, que es la única forma honesta de compararlos.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 16_06_object_tracking   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./16_06_object_tracking                          # pedestrians.avi, con la caja de una persona
./16_06_object_tracking --select                 # el objeto se elige con el ratón
./16_06_object_tracking mi_video.mp4 --select    # cualquier vídeo
```

`cv::TrackerCSRT` está en el módulo `tracking` de `opencv_contrib`, que en Ubuntu instala el paquete `libopencv-contrib-dev`. Sin él, el ejemplo no compila.

El vídeo por omisión es `pedestrians.avi`, no el de la plaza: el de la plaza es gris, y sin matiz CamShift no tiene nada que aprender. El ejemplo salta los 400 primeros fotogramas, toma la caja en el fotograma 400 y sigue hasta el 490: 90 fotogramas. Esos límites valen para cualquier vídeo, así que uno de menos de 401 fotogramas no sirve sin cambiar `START_FRAME`, y la caja por omisión, `[30 x 86 from (272, 200)]`, solo tiene sentido en este: con otro vídeo hay que usar `--select`. Con esa opción se abre antes la ventana *Select the object and press ENTER*: se arrastra el ratón y se confirma con `ENTER` o la barra espaciadora. Una región de menos de 5 píxeles de lado acaba con `Error: invalid region`.

Durante el seguimiento hay dos ventanas: *CamShift (green) vs CSRT (red)*, con el rectángulo girado de CamShift en verde y la caja de CSRT en rojo; y *CamShift back-projection*, el mapa sobre el que trabaja CamShift. `q` o `ESC` paran antes de tiempo. Al acabar, el resumen se escribe en la consola y el programa espera una tecla.

### Qué mirar

```
=== Tracking: CamShift vs CSRT ===
Video: ../../data/pedestrians.avi
Initial box: [30 x 86 from (272, 200)] at frame 400
Press 'q' or ESC to stop early

Frames tracked: 90
CamShift: 0.892187 ms/frame
CSRT:     12.2657 ms/frame  (13.7479x slower)
CSRT reported a loss in 0 frames
Mean distance between the two centers: 88.5502 px
CamShift window: 2580 px2 at the start, 8519.15 px2 at the end (3.30199x)

CSRT pays far more per frame and stays on the person. CamShift is
nearly free, but its window goes to whatever shares the hue of the
box: here, the gravel pile next to the person. Look at the back-
projection window: whatever is bright in it is what CamShift believes
the object to be. Color is enough only when the color is rare in the
scene, which is exactly the assumption to check before choosing this
family of tracker.
Press any key to exit...
```

- **Los tiempos dependen de la máquina, y lo demás no.** En cuatro ejecuciones, CamShift tardó entre 0,88 y 0,90 ms por fotograma, con la conversión a HSV incluida porque solo la necesita él; CSRT, entre 11,7 y 12,5 ms, unas catorce veces más. La distancia y el área salieron idénticas las cuatro veces.
- **CamShift abandona a la persona en menos de diez fotogramas.** Su ventana se desliza hasta el montón de grava que hay detrás, crece de 2580 a 8519 píxeles cuadrados, 3,3 veces, y ya no se mueve de allí. La ventana de la retroproyección enseña por qué: lo que brilla en ella es lo que CamShift cree que es el objeto. Los vaqueros son lo más brillante, pero la caja tenía también tonos cálidos, y esos los comparten la grava y la fachada de ladrillo. No es un defecto de la implementación, sino su hipótesis fallando: el color basta cuando el del objeto es raro en la escena, y solo entonces.
- **CSRT no se da por perdido en ningún fotograma** y sigue a la persona hasta el final. Los dos centros están separados 88,6 píxeles de media.
- **El párrafo final está escrito para el vídeo por omisión.** Se imprime igual con `--select` o con otro vídeo, aunque ya no haya grava.

### Cómo funciona

El modelo de color del objeto es el histograma de su matiz, con 30 bins, que calcula `hueHistogram` con `cv::calcHist` (como en [05_01](05_histogram.md#05_01)) y normaliza a [0, 255]. Una máscara de `cv::inRange` deja fuera los píxeles con saturación menor que 60 o con brillo fuera de [40, 250]: su matiz es ruido numérico y envenena el modelo. En cada fotograma, el histograma se lee al revés:

```cpp
void cv::calcBackProject(const cv::Mat * images, int nimages,
                         const int * channels, cv::InputArray hist,
                         cv::OutputArray backProject, const float ** ranges,
                         double scale = 1, bool uniform = true);
```

- `images`, `nimages`, `channels`: el fotograma en HSV y el canal 0, el matiz, que es el que menos cambia con la iluminación.
- `hist`: el histograma del objeto.
- `backProject`: la imagen convertida en mapa de probabilidad. Cada píxel se sustituye por la frecuencia con la que su matiz aparecía dentro del objeto. Es una operación de histograma más, de la familia del capítulo 5: el histograma de una región se usa como tabla que convierte cada nivel en la probabilidad de pertenecer a ella. El ejemplo le aplica la misma máscara de saturación y brillo.
- `ranges`: el rango del matiz, [0, 180).

Sobre ese mapa trepa CamShift:

```cpp
cv::RotatedRect cv::CamShift(cv::InputArray probImage, cv::Rect & window,
                             cv::TermCriteria criteria);
```

- `probImage`: la retroproyección.
- `window`: la ventana de búsqueda, que es entrada y salida. CamShift la **modifica**: además de moverla, la agranda o la encoge, que es justo lo que `cv::meanShift` no hace.
- `criteria`: cuántas iteraciones se permiten por fotograma y con qué desplazamiento mínimo se para. Aquí, 10 iteraciones o menos de 1 píxel.
- Devuelve un `cv::RotatedRect`, con el tamaño y el ángulo del objeto.

CSRT tiene la interfaz común de los seguidores de `opencv_contrib`: `cv::TrackerCSRT::create()` lo crea, `init(frame, roi)` se llama una vez y `update(frame, box)` en cada fotograma, y devuelve `false` cuando el seguidor se da por perdido. Cada mitad se cronometra con `cv::getTickCount`.

### Para probar

1. Ejecútalo con `--select` y encuadra solo los vaqueros de la misma persona. ¿Cuánto crece ahora la ventana de CamShift, y qué distancia media hay entre los dos centros? ¿Qué ha cambiado en el histograma?
2. Sube `S_MIN` a 120. ¿Cambia lo que brilla en la retroproyección?
3. Cambia `cv::CamShift` por `cv::meanShift`, que no cambia el tamaño de la ventana. ¿Cuál es ahora la distancia media entre los dos centros?
4. Sube `LAST_FRAME` a 560: la persona sale del encuadre hacia el fotograma 523. ¿Qué hacen las dos cajas después? ¿Lo detecta CSRT?

<a id="16_07"></a>
## 16_07 · Fusión de sensores con un EKF

Código: [`16_07_ekf_fusion`](../../16_optical_flow_and_tracking/16_07_ekf_fusion/main.cpp)

Reproduce el experimento de la figura del libro sobre la fusión de sensores. Un robot simulado da una vuelta a un rectángulo de 20 × 10 m (60 m en 132 s) y tres sensores miden su movimiento, cada uno mal a su manera:

| Sensor | Frecuencia | Mide | Qué falla |
|---|---|---|---|
| Ruedas | 50 Hz | v, ω | error de escala del 2 %, deslizamiento en los giros y un pequeño sesgo en ω |
| Giróscopo | 100 Hz | ω | un sesgo constante que queda tras calibrarlo |
| Odometría visual | 10 Hz | v, ω | sin sesgo, pero sin datos durante 15 s (un pasillo sin textura) |

El ejemplo ejecuta cuatro veces el mismo filtro de Kalman extendido con sensores distintos e imprime a qué distancia de la verdad acaba cada estimación.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 16_07_ekf_fusion   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./16_07_ekf_fusion                             # con los 15 s sin odometría visual
./16_07_ekf_fusion --no-gap                    # odometría visual todo el recorrido
./16_07_ekf_fusion --seed=3 --output=fusion.png
```

No lee ningún archivo: construye sus propios datos. `--seed` cambia la semilla del ruido simulado (7 por omisión), y `--output` guarda además el dibujo en una imagen. Con una extensión que no sea de imagen, el programa lo dice y termina con error. Una ventana muestra las cuatro trayectorias vistas desde arriba, junto con la verdadera, y cualquier tecla la cierra.

### Qué mirar

```
Route: 60 m in 132 s; visual odometry lost between 75 and 90 s

Sensors                          final error       heading     gyro bias
wheels                                6.08 m       32.68 deg
wheels + gyro                         2.47 m       13.27 deg
all three, bias as noise              2.09 m       11.74 deg
all three, bias in the state          0.36 m        2.79 deg        0.0014  (true 0.0015)
```

- **Las ruedas solas** son las que más derivan: cada giro suma su error de rumbo, y un rumbo equivocado tuerce todo lo que viene después.
- **Añadir el giróscopo** arregla los giros, pero su sesgo, integrado durante dos minutos, sigue desviando el rumbo.
- **Añadir la odometría visual con el sesgo tratado como ruido apenas ayuda.** El giróscopo mide diez veces más a menudo que la cámara, así que el filtro acaba creyéndole a él. Es la lección del recuadro del libro *El filtro solo corrige lo que modela*.
- **Con el sesgo en el estado**, la odometría visual le dice al filtro cuánto se equivoca el giróscopo, el filtro estima el sesgo (última columna) y sigue usando esa estimación durante los 15 s sin datos visuales.

Las cifras no son las de la figura del libro, porque el ruido aleatorio es otro, pero el orden y el tamaño de las diferencias sí.

### Cómo funciona

- `FusionEKF::predict` propaga el estado (x, y, θ, v, ω) con el modelo de movimiento no lineal completo, y la covarianza con su jacobiano `A`: eso es todo lo que lo convierte en un filtro de Kalman *extendido*.
- Cada `Sensor` lleva su propia `H` (una matriz de selección: qué componentes del estado mide), su propia `R` y sus propios datos. El bucle principal predice en cada paso y corrige solo con las medidas que han llegado en ese paso. Los sensores a distinta frecuencia no necesitan nada más.
- Con el sesgo en el estado, `correct` añade a `H` una columna que vale 1 solo para el giróscopo, que mide ω + b.
- La `R` de las ruedas es el error que se espera de ellas, deslizamiento incluido, no el ruido de los *encoders* (la desviación de `R_WHEEL_W` es veinte veces la del ruido simulado).

El filtro está escrito con `cv::Mat` en lugar de con `cv::KalmanFilter`, que está pensado para modelos lineales, y su corrección es la ecuación del libro línea a línea:

```cpp
const cv::Mat S = H * P_ * H.t() + s.R;
const cv::Mat K = P_ * H.t() * S.inv(cv::DECOMP_CHOLESKY);
x_ += K * (z - H * x_);
P_ = (cv::Mat::eye(n_, n_, CV_64F) - K * H) * P_;
```

`S` es simétrica y definida positiva, y por eso se invierte con `cv::DECOMP_CHOLESKY`, más rápido que la inversión general.

### Para probar

1. Pon `R_WHEEL_W` al ruido real de la simulación (0,01) y vuelve a ejecutarlo. ¿Qué estimación empeora, y por qué el filtro no se da cuenta?
2. Quita la odometría visual de la última ejecución. ¿Puede el filtro estimar todavía el sesgo? ¿Qué sensor haría falta?
3. Alarga el hueco (`GAP_END`) y representa el error final de la última ejecución frente a su duración. Compáralo con el de las ruedas y el giróscopo.
4. Añade un cuarto sensor que mida la posición absoluta cada 10 s (un GPS), con su propia `H`. ¿Qué le pasa a la deriva?
5. Ejecútalo con `--no-gap` y repite con varios valores de `--seed`, con el hueco y sin él. ¿Mejora siempre la última fila al tener la odometría visual todo el recorrido?

---

[Índice de guías](README.md) · [English version](../en/16_optical_flow_and_tracking.md)
