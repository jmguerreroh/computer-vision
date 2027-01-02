<!-- source_digest: 8f85187974c9 -->
# Capítulo 14 · Geometría y calibración de la cámara

[English version](../en/14_camera_calibration.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 14 del libro. Cada apartado corresponde a un ejemplo del directorio [`14_camera_calibration`](../../14_camera_calibration/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [14_01](#14_01) | Calibra una cámara con 21 vistas de un tablero, mide el error vista a vista, descarta las malas y corrige la distorsión | *Calibración de la cámara* |
| [14_02](#14_02) | Estima con PnP la pose de un tablero ChArUco a partir de una calibración guardada y la valida reproyectando | *Estimación de pose: el problema PnP* |
| [14_03](#14_03) | Calibra un par estéreo, rectifica las dos imágenes y mide cuánto se alinean sus filas | *Calibración estéreo y rectificación* |

<a id="14_01"></a>
## 14_01 · Calibración de la cámara

Código: [`14_01_camera_calibration`](../../14_camera_calibration/14_01_camera_calibration/main.cpp)

Recorre el proceso completo de calibración sobre las 21 imágenes de `data/calibration_images`: detecta las esquinas del tablero de 24 × 17 esquinas interiores con casillas de 15 mm, las refina, estima la matriz intrínseca y los coeficientes de distorsión, calcula el error de reproyección de cada vista, descarta las que pasan de 1,5 px y vuelve a calibrar con el resto. Guarda el resultado en un fichero YAML y termina corrigiendo la distorsión de dos formas, con `cv::undistort` y con mapas precalculados para `cv::remap`, y cronometra las dos.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 14_01_camera_calibration   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./14_01_camera_calibration                                   # data/calibration_images/chessboard_*.png
./14_01_camera_calibration "mis_fotos/*.jpg" --out=mi_camara.yml   # tus propias vistas del tablero
```

El argumento es un patrón de nombres (entre comillas, para que no lo expanda la shell), y `--out` elige dónde se escribe la calibración. Va con `=`, como todas las opciones de `cv::CommandLineParser`: con un espacio (`-o mi_camara.yml`) el nombre se toma como patrón de imágenes y el programa responde `No calibration images found`. Por defecto es `calibration.yml`, en el directorio desde el que se ejecuta: con los comandos de arriba, `vision_examples/bin/calibration.yml`. Si pruebas con tu propio tablero, cambia en el código `chess_board_size` (esquinas interiores, no casillas) y `square_size`.

El programa no espera ninguna tecla: avanza solo, con una pausa de 400 ms por imagen (una tecla la acorta), y termina después de la última. La ventana *chessboard detection* enseña las esquinas detectadas en cada vista, a la mitad de tamaño. *Distortion corrected with undistort()* muestra la primera vista antes y después de `cv::undistort`, y *Distortion corrected with remap()* recorre todas las vistas corregidas con `cv::remap`, con los ejes del tablero dibujados encima.

### Qué mirar

```
[1/21] ../../data/calibration_images/chessboard_01.png
...
Calibrating...
Reprojection error = 1.86648
K =
[1195.5952, 0, 719.5;
 0, 1195.5952, 539.5;
 0, 0, 1]
dist_coeffs =
[-0.229509, 0.0722342, 0, 0, 0]

Reprojection error per view:
  [1] 0.317559 px
  [2] 0.331494 px
  [3] 1.7568 px   <-- discarded
  [4] 1.0268 px
  [5] 1.44562 px
  ...
  [13] 2.38564 px   <-- discarded
  [14] 5.28664 px   <-- discarded
  [15] 0.954877 px
  [16] 4.89965 px   <-- discarded
  ...
  [20] 2.60089 px   <-- discarded
  [21] 0.257919 px

Discarding 5 of 21 views above 1.5 px:
  reprojection error 1.86648 -> 0.594043 px
  fx 1195.6 -> 1203.13

Calibration written to calibration.yml
undistort time: 24.2241 ms
...
Average remap time: 2.47457 ms
```

Los dos tiempos dependen de la máquina y cambian de una ejecución a otra.

- **El error global esconde lo que pasa en cada vista.** Un RMS de 1,87 px parece una calibración mediocre, pero la mayoría de las vistas quedan en torno a 0,3 px. Son cinco vistas, la peor por encima de 5 px, las que suben la media. Al quitarlas el RMS baja a 0,59 px y la focal se mueve casi 8 px: las vistas malas no solo inflan el error, también sesgan los parámetros.
- **La matriz K lleva la huella de las banderas.** `fx` y `fy` son iguales y el punto principal es exactamente `cx` = 719,5 y `cy` = 539,5, el centro de una imagen de 1440 × 1080. Los coeficientes tangenciales y `k3` valen 0. Nada de eso se ha estimado: lo imponen las cuatro banderas de la calibración (ver *Cómo funciona*).
- **K y los coeficientes que se imprimen son los de la primera calibración.** Los que se guardan en `calibration.yml` son los de la segunda, sin las vistas descartadas (`views_used: 16`, `fx` de 1203,13).
- **`cv::remap` es unas diez veces más rápido que `cv::undistort`** en esta ejecución, porque no recalcula los mapas de corrección en cada imagen.

### Cómo funciona

Para cada imagen, el ejemplo busca el tablero en la versión en gris:

```cpp
bool cv::findChessboardCorners(cv::InputArray image, cv::Size patternSize,
                               cv::OutputArray corners,
                               int flags = cv::CALIB_CB_ADAPTIVE_THRESH
                                         + cv::CALIB_CB_NORMALIZE_IMAGE);
```

- `patternSize`: el número de esquinas **interiores**, no de casillas. Un tablero de 25 × 18 cuadros tiene 24 × 17 esquinas interiores, y equivocarse aquí es la causa más frecuente de que la detección falle sin dar ningún error.
- `corners`: las esquinas ya **ordenadas** por filas, lo que permite emparejarlas con los puntos 3D generados en el mismo orden. `cv::drawChessboardCorners` las superpone sobre la imagen unidas por una polilínea de colores, y comprobar que ese recorrido es el esperado es la forma rápida de detectar que `patternSize` está mal.
- `flags`: `cv::CALIB_CB_ADAPTIVE_THRESH` umbraliza por vecindarios y salva la iluminación desigual (capítulo 10), `cv::CALIB_CB_NORMALIZE_IMAGE` ecualiza antes de umbralizar y `cv::CALIB_CB_FAST_CHECK` hace una comprobación rápida que descarta enseguida las imágenes sin tablero, útil al procesar vídeo. El ejemplo activa las tres.

La posición que devuelve el detector se refina con precisión subpíxel:

```cpp
void cv::cornerSubPix(cv::InputArray image, cv::InputOutputArray corners,
                      cv::Size winSize, cv::Size zeroZone,
                      cv::TermCriteria criteria);
```

- `winSize`: el semilado de la ventana de búsqueda, (11, 11) en el ejemplo, de modo que la ventana mide 23 × 23 píxeles. Debe ser menor que la mitad de una casilla, o la ventana abarcará dos esquinas y el refinado las promediará.
- `zeroZone`: el semilado de una zona central que se excluye del cálculo, para evitar singularidades. Con (-1, -1) no se excluye nada.
- `criteria`: la condición de parada del refinado, que es iterativo. Un `cv::TermCriteria` se construye con tres datos: qué se vigila (`cv::TermCriteria::EPS | cv::TermCriteria::MAX_ITER` vigila a la vez la precisión alcanzada y el número de iteraciones), el máximo de iteraciones y el desplazamiento por debajo del cual la esquina se da por estabilizada. En el ejemplo, 30 iteraciones y 0,001 px. El mismo tipo reaparece en toda función de OpenCV que itere hasta converger.

Con las correspondencias de todas las vistas ya reunidas, la estimación es una sola llamada:

```cpp
double cv::calibrateCamera(cv::InputArrayOfArrays objectPoints,
                           cv::InputArrayOfArrays imagePoints,
                           cv::Size imageSize,
                           cv::InputOutputArray cameraMatrix,
                           cv::InputOutputArray distCoeffs,
                           cv::OutputArrayOfArrays rvecs,
                           cv::OutputArrayOfArrays tvecs,
                           int flags = 0);
```

- `objectPoints`: un vector de vectores, con los puntos 3D del patrón **repetidos** para cada vista, (j · 15, i · 15, 0) en milímetros. Es siempre el mismo tablero, pero la función espera una copia por imagen.
- `imagePoints`: las esquinas detectadas en cada vista, en píxeles y en el mismo orden.
- `cameraMatrix`, `distCoeffs`: entradas y salidas a la vez. Si se pasan inicializadas y se activa la bandera correspondiente, la estimación parte de ellas. El ejemplo inicializa K con la identidad, y no por casualidad: con `cv::CALIB_FIX_ASPECT_RATIO`, la proporción `fx/fy` que se conserva es la de la matriz de entrada.
- `rvecs`, `tvecs`: los extrínsecos de cada vista, con la rotación en formato de Rodrigues.
- El **valor devuelto** es el RMS del error de reproyección sobre todas las vistas, en píxeles. Es la primera cifra que hay que mirar, aunque no basta por sí sola.

Las banderas son la forma de **simplificar el modelo** cuando no hay datos suficientes para estimarlo entero. El ejemplo activa las cuatro de la tabla de banderas del libro:

| Bandera | Impone | Parámetros que ahorra |
|---------|--------|-----------------------|
| `cv::CALIB_FIX_ASPECT_RATIO` | `fx = fy` | 1 |
| `cv::CALIB_FIX_PRINCIPAL_POINT` | `(cx, cy)` en el centro | 2 |
| `cv::CALIB_ZERO_TANGENT_DIST` | `p1 = p2 = 0` | 2 |
| `cv::CALIB_FIX_K3` | `k3 = 0` | 1 |

Cada una quita parámetros y estabiliza el ajuste a costa de imponer una hipótesis, y por eso la focal y el punto principal del ejemplo no coinciden con los del texto del libro, que los estima libremente.

El error vista a vista sale de volver a proyectar los puntos 3D de cada vista con la pose estimada para ella y compararlos con las esquinas detectadas:

```cpp
void cv::projectPoints(cv::InputArray objectPoints, cv::InputArray rvec,
                       cv::InputArray tvec, cv::InputArray cameraMatrix,
                       cv::InputArray distCoeffs, cv::OutputArray imagePoints);
```

- Es la ecuación de proyección completa del libro, con la distorsión incluida: dado un punto 3D y una pose, dice a qué píxel corresponde.
- Tiene dos usos y los dos aparecen en el capítulo: medir el error de reproyección, que es esto, y dibujar sobre la imagen cualquier geometría 3D, que es lo que hace `cv::drawFrameAxes` por dentro.

La distancia entre las esquinas proyectadas y las detectadas la da `cv::norm` con `cv::NORM_L2`, la raíz de la suma de los cuadrados. Dividida por la raíz del número de esquinas, es el error RMS de la vista. Las vistas que pasan de 1,5 px se descartan y `cv::calibrateCamera` se llama otra vez con las demás.

El resultado se guarda con `cv::FileStorage`, en el formato YAML que OpenCV vuelve a leer con la misma clase. Es el tipo de fichero que lee [14_02](#14_02), aunque ese ejemplo trae el de su propia cámara, porque una calibración solo vale para la cámara con la que se obtuvo.

Por último, la corrección de la distorsión, de dos maneras:

```cpp
void cv::undistort(cv::InputArray src, cv::OutputArray dst,
                   cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                   cv::InputArray newCameraMatrix = cv::noArray());

void cv::initUndistortRectifyMap(cv::InputArray cameraMatrix,
                                 cv::InputArray distCoeffs, cv::InputArray R,
                                 cv::InputArray newCameraMatrix, cv::Size size,
                                 int m1type, cv::OutputArray map1,
                                 cv::OutputArray map2);
```

`cv::undistort` es cómoda, pero recalcula los mapas de corrección en cada llamada, de modo que sobre vídeo repite el mismo trabajo en cada fotograma. `cv::initUndistortRectifyMap` junto con `cv::remap` separan las dos partes: los mapas se calculan **una sola vez** y cada fotograma se corrige con una interpolación. Es la forma adecuada en tiempo real, y la misma que se usa para rectificar un par estéreo en [14_03](#14_03).

- `newCameraMatrix`, común a las dos funciones: permite cambiar el encuadre del resultado. Con `cv::getOptimalNewCameraMatrix` se elige entre conservar todos los píxeles válidos, con bordes negros, o recortar hasta que no quede ninguno. El ejemplo pasa la misma K.
- `R`, de `cv::initUndistortRectifyMap`: la rotación de rectificación. Con una `cv::Mat()` vacía se toma la identidad, que es lo que corresponde a una sola cámara. El ejemplo la pasa explícitamente.
- `m1type`: el tipo de los mapas. `CV_32FC1` da dos mapas de coordenadas en coma flotante, uno para x y otro para y.

### Para probar

1. Quita de `flags` las cuatro banderas y vuelve a ejecutarlo. ¿Cuánto cambian la focal, el punto principal y el error de reproyección?
2. Cambia `ERROR_THRESHOLD` a 1,0 y a 3,0. ¿Cuántas vistas se descartan en cada caso, y qué pasa con la focal?
3. Pon `chess_board_size` a 25 × 18, el número de casillas. ¿Qué mensajes da el programa?
4. Calcula la nueva matriz con `cv::getOptimalNewCameraMatrix` y `alpha` igual a 0 y a 1, y pásala como `newCameraMatrix`. ¿Qué cambia en *Distortion corrected with remap()*?

<a id="14_02"></a>
## 14_02 · Estimación de pose con ChArUco

Código: [`14_02_pose_estimation`](../../14_camera_calibration/14_02_pose_estimation/main.cpp)

Lee una calibración guardada en YAML, detecta un tablero **ChArUco** en una imagen y estima la pose del tablero respecto a la cámara, el problema PnP. Después valida esa pose reproyectando las esquinas, comprueba que `cv::solvePnP` da la misma y dibuja el sistema de referencia recuperado.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 14_02_pose_estimation   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./14_02_pose_estimation                                # data/aruco/charuco_board.jpg con su calibración
./14_02_pose_estimation foto.jpg mi_camara.yml         # otra imagen y la calibración de su cámara
```

Necesita el módulo `aruco` de **opencv_contrib**. Hasta OpenCV 4.6, todo `cv::aruco` estaba ahí. Desde la 4.7, la detección de marcadores y tableros ChArUco está en el núcleo, dentro de `objdetect`, con clases nuevas como `cv::aruco::CharucoDetector`. Las tres funciones del ejemplo son las de la API anterior, que solo se conservan en opencv_contrib, así que el ejemplo lo necesita con cualquier versión. En Ubuntu lo instala el paquete `libopencv-contrib-dev`. A cambio, compila con las dos versiones, porque lo único que cambia en él es cómo se crean el diccionario y el tablero.

El segundo argumento es el fichero de calibración, con las claves `camera_matrix` y `distortion_coefficients`, las mismas que escribe [14_01](#14_01). La geometría del tablero (5 × 7 casillas de 4 cm, marcadores de 2 cm) está fija en `Config`, y su diccionario (`DICT_6X6_250`), en `main`: con otro tablero hay que cambiarlos en el código.

Se abren dos ventanas: *Original* y *Detected markers + corners + pose axes*, con los marcadores detectados, las esquinas ChArUco y los tres ejes en el origen del tablero (X en rojo, Y en verde, Z en azul). Cualquier tecla las cierra.

### Qué mirar

```
=== ChArUco Pose Estimation (PnP) ===
K =
[452.5107221963767, 0, 317.7029731735328;
 0, 456.7670793514689, 277.7515591913599;
 0, 0, 1]
ArUco markers detected: 17
ChArUco corners interpolated: 24

Pose of the board in the camera frame:
  rvec (Rodrigues) = [-0.417863, -0.00866186, 0.163903]
  tvec (meters)    = [-0.0907479, -0.188701, 0.398912]
  Distance camera-board: 0.450527 m

R =
[0.9867550923144657, -0.1566730307879089, -0.04204698818228658;
 0.1602321133082744, 0.9009439341600614, 0.4032687656699379;
 -0.02529936078707734, -0.404664785870876, 0.9141150657438282]

Reprojection error of the pose: 0.209471 px
Same pose with cv::solvePnP: tvec = [-0.0907479, -0.188701, 0.398912]  (difference 0 m, rvec 0 rad)

Axes: X = red, Y = green, Z = blue
Press any key to exit...
```

- **La pose sale en las unidades del tablero.** Las casillas se declararon en metros, así que `tvec` está en metros: el origen del tablero está a 0,45 m de la cámara.
- **`rvec` y `tvec` son la pose del tablero en el sistema de la cámara**, no la de la cámara en el mundo. Las columnas de `R` son los ejes del tablero vistos desde la cámara. La tercera, el eje Z, tiene componente z positiva: apunta hacia delante, alejándose de la cámara.
- **Una pose sale siempre, y el error de reproyección dice si es fiable.** Aquí, 0,21 px sobre 24 esquinas.
- **`cv::solvePnP` da exactamente la misma pose** (diferencia 0), porque `estimatePoseCharucoBoard` se limita a llamarla.

### Cómo funciona

El ejemplo usa un ChArUco y no un tablero de ajedrez porque cada marcador lleva su identificador: las esquinas se reconocen una a una y la pose se estima aunque parte del patrón quede fuera de la imagen o tapada. El flujo tiene tres pasos:

1. `cv::aruco::detectMarkers` encuentra los marcadores y lee su identificador (17 en la imagen de ejemplo).
2. `cv::aruco::interpolateCornersCharuco` usa los marcadores para localizar las esquinas del tablero que quedan entre ellos (24). Son más precisas que las esquinas de los propios marcadores.
3. `cv::aruco::estimatePoseCharucoBoard` empareja cada esquina con su posición 3D en el tablero y resuelve el PnP, que internamente es una llamada a `cv::solvePnP`.

```cpp
bool cv::solvePnP(cv::InputArray objectPoints, cv::InputArray imagePoints,
                  cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                  cv::OutputArray rvec, cv::OutputArray tvec,
                  bool useExtrinsicGuess = false,
                  int flags = cv::SOLVEPNP_ITERATIVE);
```

- `objectPoints`, `imagePoints`: las correspondencias 3D-2D. Sus unidades mandan: si los puntos 3D están en metros, `tvec` sale en metros.
- `distCoeffs`: hay que pasarlos. Con una lente distorsionada, resolver el PnP sobre los píxeles sin corregir sesga la pose entera.
- `rvec`, `tvec`: la pose del **objeto respecto a la cámara**, con `rvec` en formato de Rodrigues. Para obtener la pose de la cámara en el mundo hay que invertirla. `cv::Rodrigues` convierte `rvec` en la matriz `R` que imprime el ejemplo.
- `useExtrinsicGuess`: con `true` parte de los valores que ya traigan `rvec` y `tvec`. En seguimiento, arrancar de la pose del fotograma anterior acelera la convergencia y la estabiliza.
- `flags`: el algoritmo. `cv::SOLVEPNP_ITERATIVE`, el valor por defecto, refina la pose de forma no lineal, `cv::SOLVEPNP_EPNP` es eficiente con muchos puntos y `cv::SOLVEPNP_IPPE_SQUARE` está pensado para las cuatro esquinas de un marcador cuadrado.

La validación usa `cv::projectPoints` y `cv::norm` igual que el error por vista de [14_01](#14_01). El dibujo de los ejes es otra proyección:

```cpp
void cv::drawFrameAxes(cv::InputOutputArray image,
                       cv::InputArray cameraMatrix,
                       cv::InputArray distCoeffs, cv::InputArray rvec,
                       cv::InputArray tvec, float length, int thickness = 3);
```

- `length`: la longitud de los ejes, en las mismas unidades que los puntos 3D. Aquí 0,1, es decir, 10 cm.

### Para probar

1. Pasa como segundo argumento el `calibration.yml` que escribe [14_01](#14_01). ¿Qué distancia sale ahora, y por qué no se puede confiar en ella?
2. Tapa con un rectángulo negro (`cv::rectangle` relleno) la mitad del tablero antes de detectar. ¿Cuántas esquinas quedan, y cuánto cambian la pose y el error de reproyección? Prueba con cada una de las cuatro mitades: con alguna no quedan esquinas suficientes para calcular la pose.
3. Resuelve el PnP con `cv::SOLVEPNP_EPNP` y con `cv::SOLVEPNP_IPPE`. ¿Cuánto se separan las poses de la que da el método por defecto?
4. Invierte la pose para obtener la posición de la cámara en el sistema del tablero (`-Rᵀ · tvec`). ¿Coincide su norma con la distancia que imprime el ejemplo?

<a id="14_03"></a>
## 14_03 · Calibración estéreo y rectificación

Código: [`14_03_stereo_calibration`](../../14_camera_calibration/14_03_stereo_calibration/main.cpp)

Calibra las dos cámaras de un par estéreo con los 13 pares `left`/`right` de las muestras de OpenCV que hay en `data/`, estima la transformación entre ellas con `cv::stereoCalibrate` y rectifica el par con `cv::stereoRectify`. Después mide la ganancia: la diferencia vertical media de la misma esquina del tablero en las dos imágenes, antes y después de rectificar.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 14_03_stereo_calibration   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./14_03_stereo_calibration                                  # data/stereo_chessboard/left??.jpg y sus right??.jpg
./14_03_stereo_calibration "mis_pares/left*.png" --out=mi_par.yml   # otro par
```

El argumento es un patrón de nombres de las imágenes **izquierdas**: cada derecha se busca cambiando `left` por `right` en el nombre. El tablero es de 9 × 6 esquinas interiores (`BOARD_SIZE` en `Config`). La calibración se escribe en `stereo_calibration.yml` (o en lo que diga `--out=`), en el directorio desde el que se ejecuta: con los comandos de arriba, `vision_examples/bin`. Ahí lo lee el ejemplo `15_03` del capítulo 15 con `--calib=stereo_calibration.yml`.

Se abren dos ventanas con el primer par, una al lado de la otra y cruzadas por las mismas líneas horizontales: *Original pair (lines do NOT match)* y *Rectified pair (lines match)*. Cualquier tecla las cierra.

### Qué mirar

```
=== Stereo calibration and rectification ===
Usable pairs: 13
Reprojection error: left 0.408696 px, right 0.458634 px
Stereo reprojection error: 0.447771 px
Baseline |T| = 3.34493 square sides
Relative rotation: 0.311663 degrees
T = [-3.344247036525896, 0.04172118452011298, 0.05296020541248098]

Vertical mismatch of the same corner in both images (13 pairs):
  before rectifying: 12.8349 px
  after rectifying:  0.127494 px
That is what turns the disparity search into a 1D scan along
the row, which is what chapter 15 assumes.

Written to stereo_calibration.yml
Press any key to exit...
```

- **La línea base sale en lados de casilla.** El tamaño real del tablero de estas imágenes no está documentado, así que `SQUARE_SIZE` vale 1 y todas las distancias salen en esa unidad. Con el lado medido en milímetros, saldrían en milímetros.
- **`T` es casi un desplazamiento puro en x**: las cámaras están una al lado de la otra, con un giro relativo de apenas 0,31°.
- **Rectificar baja la diferencia vertical de 12,83 a 0,13 px.** Antes, buscar la correspondencia de un píxel recorriendo su fila fallaría. Después, la búsqueda unidimensional que asume el capítulo 15 es correcta. Las dos cifras son medias sobre los mismos pares con los que se calibra: el libro mide aparte un par que deja fuera de la calibración.

### Cómo funciona

Primero calibra cada cámara por su cuenta con `cv::calibrateCamera`, como en [14_01](#14_01) pero sin banderas. Una vista solo se usa si el tablero se ve entero en las dos imágenes del par. Después estima la pose relativa:

```cpp
double cv::stereoCalibrate(cv::InputArrayOfArrays objectPoints,
                           cv::InputArrayOfArrays imagePoints1,
                           cv::InputArrayOfArrays imagePoints2,
                           cv::InputOutputArray cameraMatrix1,
                           cv::InputOutputArray distCoeffs1,
                           cv::InputOutputArray cameraMatrix2,
                           cv::InputOutputArray distCoeffs2,
                           cv::Size imageSize,
                           cv::OutputArray R, cv::OutputArray T,
                           cv::OutputArray E, cv::OutputArray F,
                           int flags = cv::CALIB_FIX_INTRINSIC);
```

- `imagePoints1`, `imagePoints2`: las esquinas vistas por cada cámara, que tienen que venir de capturas **simultáneas**, porque lo que se estima es la relación entre lo que ve una y lo que ve la otra en el mismo instante.
- `R`, `T`: la rotación y la traslación que llevan un punto del sistema de la primera cámara al de la segunda. La norma de `T` es la **línea base**. El ejemplo saca el ángulo del giro de la traza de `R`, con `acos((tr R - 1) / 2)`.
- `E`, `F`: las matrices esencial y fundamental, que codifican la geometría epipolar del par y se usan en el capítulo 15.
- `cv::CALIB_FIX_INTRINSIC`: mantiene las cuatro matrices de entrada como están y estima **solo** la pose relativa. Es lo recomendable cuando cada cámara ya se ha calibrado bien por su cuenta: menos incógnitas y un resultado más estable.
- Devuelve el RMS del error de reproyección sobre las dos cámaras.

Con `R` y `T`, la rectificación:

```cpp
void cv::stereoRectify(cv::InputArray cameraMatrix1, cv::InputArray distCoeffs1,
                       cv::InputArray cameraMatrix2, cv::InputArray distCoeffs2,
                       cv::Size imageSize, cv::InputArray R, cv::InputArray T,
                       cv::OutputArray R1, cv::OutputArray R2,
                       cv::OutputArray P1, cv::OutputArray P2,
                       cv::OutputArray Q, int flags = cv::CALIB_ZERO_DISPARITY,
                       double alpha = -1);
```

- `R1`, `R2`, `P1`, `P2`: las rotaciones que convierten cada cámara en una virtual y las matrices de proyección de esas cámaras virtuales. La función **no toca las imágenes**: solo calcula la transformación.
- `Q`: la matriz que después convierte disparidad en coordenadas 3D.
- `cv::CALIB_ZERO_DISPARITY`: hace que los puntos principales de las dos cámaras virtuales tengan las mismas coordenadas de píxel.
- `alpha`: cuánto del campo original se conserva. Con 0, que es lo que usa el ejemplo, se recorta hasta que no queda ningún píxel inválido, y con 1 se conservan todos a costa de dejar bordes negros.

Los mapas de rectificación se construyen con la misma `cv::initUndistortRectifyMap` de [14_01](#14_01), pero ahora la rotación que se le pasa no es la identidad sino `R1` o `R2`, y la nueva matriz de cámara es `P1` o `P2`: la misma interpolación corrige la distorsión y rectifica, en una sola pasada de `cv::remap`.

Para medir la ganancia, el ejemplo usa que las esquinas del tablero están en correspondencia conocida: la esquina k de la imagen izquierda es la esquina k de la derecha. Vuelve a detectar las esquinas en los pares rectificados y, sobre los pares en los que encuentra el tablero entero (aquí, los 13), promedia `|y_izq - y_der|` con las esquinas originales y con las nuevas.

### Para probar

1. Cambia `alpha` a 1 y a -1. ¿Qué aparece en los bordes del par rectificado?
2. Quita `cv::CALIB_FIX_INTRINSIC` para que `cv::stereoCalibrate` reajuste también los intrínsecos. ¿Cuánto cambian la línea base y el error estéreo?
3. Calibra con solo cuatro pares (patrón `"../../data/stereo_chessboard/left1?.jpg"`, con las comillas). ¿Sigue bajando la diferencia vertical a una décima de píxel?
4. Pon `SQUARE_SIZE` al lado real de una casilla, si lo conoces o lo estimas. ¿Qué valores del YAML cambian y cuáles no?

---

[Índice de guías](README.md) · [English version](../en/14_camera_calibration.md)
