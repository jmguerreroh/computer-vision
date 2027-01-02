<!-- source_digest: 98ef7fc57d7a -->
# Capítulo 15 · Visión 3D y nubes de puntos

[English version](../en/15_3d_and_point_clouds.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 15 del libro. Cada apartado corresponde a un ejemplo del directorio [`15_3d_and_point_clouds`](../../15_3d_and_point_clouds/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md). Los ejemplos de PCL (de 15_07 a 15_14) no traen `Makefile`: se compilan con el resto o, cada uno por su cuenta, con su propio `CMakeLists.txt`, como explica la [guía de instalación](installation.md#build). Sus ventanas son de PCL (VTK): se manejan con el ratón (arrastrar con el botón izquierdo gira, la rueda acerca, arrastrar con el central desplaza) y se cierran con `q` o cerrando la ventana.

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [15_01](#15_01) | Estima la matriz fundamental de un par y mide la restricción epipolar en píxeles | *Geometría epipolar* |
| [15_02](#15_02) | Calcula la disparidad de un par rectificado con BM o SGBM, la refina con el filtro WLS y la compara con la de referencia | *Algoritmos densos y el mapa de disparidad* |
| [15_03](#15_03) | Convierte la disparidad en una nube de puntos PLY, con un equipo supuesto o con la calibración de 14_03 | *De la disparidad a la nube de puntos* |
| [15_04](#15_04) | Reconstruye una escena con dos fotogramas de una sola cámara y mide el error, con la escala como protagonista | *Structure from Motion* |
| [15_05](#15_05) | Estima la trayectoria de una cámara RGB-D sobre una secuencia TUM y la compara con la real | *El pipeline de la odometría visual* |
| [15_06](#15_06) | Alinea dos nubes con el ICP de OpenCV | *El algoritmo ICP* |
| [15_07](#15_07) | Guarda en PCD una nube de cinco puntos, la lee y la recorre de tres maneras | *Estructuras básicas* |
| [15_08](#15_08) | Muestra una nube con `CloudViewer` e imprime su caja envolvente y su centroide | *Módulos principales* |
| [15_09](#15_09) | Recorre `PCLVisualizer` en siete modos: color, normales, primitivas, dos vistas y eventos | *Módulos principales* |
| [15_10](#15_10) | Aplica a una nube una transformación conocida y comprueba si el ICP de PCL la recupera | *El algoritmo ICP* |
| [15_11](#15_11) | Ajusta un plano o una esfera con RANSAC a una nube con puntos espurios | *El pipeline de percepción 3D* |
| [15_12](#15_12) | Registra por parejas una secuencia de cinco capturas con ICP no lineal | *Registro 3D* |
| [15_13](#15_13) | Submuestrea una captura real, quita el plano de la mesa y agrupa los objetos | *El pipeline de percepción 3D* |
| [15_14](#15_14) | Reconoce un objeto en una escena con descriptores SHOT y agrupamiento de correspondencias | *Con las correspondencias desconocidas* |

<a id="15_01"></a>
## 15_01 · Geometría epipolar

Código: [`15_01_epipolar_geometry`](../../15_3d_and_point_clouds/15_01_epipolar_geometry/main.cpp)

Empareja dos imágenes con ORB y el test del cociente del capítulo 13, estima la matriz fundamental con RANSAC y, en lugar de darla por buena, mide la restricción: la distancia de cada *inlier* a su recta epipolar, el residuo algebraico, la inclinación media de las rectas y dónde caen los dos epipolos. Conviene ejecutarlo con los dos pares del capítulo, uno sin rectificar y otro rectificado, porque la diferencia entre las dos salidas es lo que compra rectificar.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_01_epipolar_geometry   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./15_01_epipolar_geometry                                            # books_left.jpeg y books_right.jpeg, sin rectificar
./15_01_epipolar_geometry ../../data/aloe_left.jpg ../../data/aloe_right.jpg  # el par Aloe, rectificado
```

Se abre una ventana con las dos imágenes lado a lado y una decena de correspondencias: cada punto lleva el color de la recta epipolar que su homólogo dibuja en la otra imagen. Cualquier tecla la cierra.

### Qué mirar

Con el par sin rectificar:

```
=== Epipolar geometry ===
Pair: ../../data/books_left.jpeg / ../../data/books_right.jpeg
Matches after the ratio test: 174
Inliers accepted by RANSAC: 77 of 174
F =
[5.470642168955007e-08, 1.780149386474235e-06, -0.0001918972987494401;
 1.57727088266207e-06, 2.455316953003617e-07, -0.004389561739465466;
 -0.0003721324800860348, 0.001535455063195023, 0.9999890993468921]
Singular values of F: 1, 7.28735e-06, 2.20546e-22  (s3/s1 = 2.20546e-22, so rank 2)
Mean distance point-to-epiline: 0.409118 px
Mean |x'^T F x|: 0.00124858
Mean tilt of the epipolar lines: 9.855 deg
Left epipole:  (2779.53, 22.3798)  OUTSIDE the image
Right epipole: (-899.387, 267.129)  OUTSIDE the image
...
```

Con el par Aloe:

```
Matches after the ratio test: 1153
Inliers accepted by RANSAC: 940 of 1153
F =
[3.82652816459322e-22, -4.199997313457518e-17, 2.658449203220947e-14;
 4.185303445305479e-17, -2.048149200098521e-18, 0.7071067811865476;
 -2.651125742590869e-14, -0.7071067811865476, 8.289451935238589e-13]
Singular values of F: 0.707107, 0.707107, 3.82653e-22  (s3/s1 = 5.41153e-22, so rank 2)
Mean distance point-to-epiline: 0.0182299 px
Mean |x'^T F x|: 0.0128905
Mean tilt of the epipolar lines: 1.0831e-12 deg
Left epipole:  (-1.6895e+16, 633.437)  OUTSIDE the image
Right epipole: (-1.68359e+16, 632.964)  OUTSIDE the image
```

- **Sin rectificar, las rectas están inclinadas.** RANSAC acepta 77 de las 174 correspondencias, que caen a 0,41 px de su recta, y las rectas se inclinan 9,9° de media. Los dos epipolos quedan fuera del encuadre, el izquierdo en x = 2780 y el derecho en x = −899, sobre la dirección de la línea base. Son las cifras de la figura de la sección *Geometría epipolar* del libro, que usa este mismo par.
- **Rectificado, las rectas son filas.** La inclinación cae a 10⁻¹² grados y los dos epipolos se van a x = −1,7 × 10¹⁶, es decir, al infinito. La propia F lo dice: solo le quedan dos términos no nulos, ±0,707, los de dos cámaras que se diferencian en una traslación horizontal.
- **La distancia en píxeles es la cifra de fiar.** El residuo algebraico |x'ᵀ F x| es diez veces mayor en el par Aloe (0,0129) que en el otro (0,00125), aunque allí los puntos caen veinte veces más cerca de su recta. No tiene unidades, y por eso el programa imprime también la distancia.
- **F tiene rango 2.** El tercer valor singular está unos veinte órdenes de magnitud por debajo del primero: `cv::findFundamentalMat` impone el rango, y lo que queda es ruido de redondeo.

### Cómo funciona

La matriz sale de `cv::findFundamentalMat`:

```cpp
cv::Mat cv::findFundamentalMat(cv::InputArray points1, cv::InputArray points2,
                               int method = cv::FM_RANSAC, double ransacReprojThreshold = 3.0,
                               double confidence = 0.99, cv::OutputArray mask = cv::noArray());
```

- `points1`, `points2`: las correspondencias, en el mismo orden.
- `method`: `cv::FM_8POINT` resuelve el sistema lineal con todas las correspondencias, ocho o más, y supone que todas son correctas, mientras que `cv::FM_LMEDS` y `cv::FM_RANSAC` toleran emparejamientos erróneos. Con datos reales hace falta uno de los dos últimos.
- `ransacReprojThreshold`: la distancia en píxeles a la recta epipolar por debajo de la cual una correspondencia se acepta. El ejemplo la baja a 1 px.
- `confidence`: la probabilidad de haber muestreado al menos una hipótesis limpia, que fija el número de iteraciones (0,99).
- `mask`: qué correspondencias han resultado *inliers*. El ejemplo se queda solo con ellas para todo lo demás.
- Devuelve F, definida salvo un factor de escala: multiplicarla por cualquier número no cambia x'ᵀ F x = 0. El ejemplo la divide por su norma antes de imprimirla, para que el residuo algebraico se pueda comparar entre pares.

Las rectas salen de `cv::computeCorrespondEpilines`:

```cpp
void cv::computeCorrespondEpilines(cv::InputArray points, int whichImage,
                                   cv::InputArray F, cv::OutputArray lines);
```

- `whichImage`: 1 si los puntos son de la primera imagen, 2 si son de la segunda. Las rectas que devuelve están en la **otra**.
- `lines`: cada recta como (a, b, c), normalizada para que a² + b² = 1. Así, la distancia de un punto (x, y) a su recta es directamente |ax + by + c|.

El epipolo es el vector nulo de F (el izquierdo) o de Fᵀ (el derecho), y el ejemplo lo saca de la última fila de Vᵀ en la descomposición en valores singulares. La inclinación de cada recta se pliega a [0°, 90°], porque una recta no tiene sentido: 158° y 22° son la misma inclinación.

### Para probar

1. Devuelve `RANSAC_THRESHOLD` a 3 px, el valor por defecto de OpenCV. ¿Cuántos *inliers* más acepta y qué le pasa a la distancia media?
2. Cambia `cv::FM_RANSAC` por `cv::FM_8POINT`. ¿Cuánto empeora la distancia media en cada par, y por qué pasa también en el Aloe, que está rectificado?
3. Haz un par de fotos tuyas girando la cámara hacia un objeto entre una y otra. ¿Dónde caen ahora los epipolos?
4. Baja `NUM_FEATURES` a 500. ¿Cuántas correspondencias quedan, y cambia mucho la inclinación media?

<a id="15_02"></a>
## 15_02 · Disparidad estéreo

Código: [`15_02_stereo_disparity`](../../15_3d_and_point_clouds/15_02_stereo_disparity/main.cpp)

Calcula el mapa de disparidad del par Aloe con `cv::StereoBM` (por defecto) o con `cv::StereoSGBM`, lo calcula también en sentido contrario para la comprobación izquierda-derecha y refina el resultado con el filtro WLS. Como el par trae disparidad de referencia, mide el error antes y después de filtrar. El filtro está en el módulo `ximgproc` de `opencv_contrib`, que en Ubuntu instala el paquete `libopencv-contrib-dev`, y sin él el ejemplo no compila.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_02_stereo_disparity   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./15_02_stereo_disparity                                   # par Aloe, BM a media resolución
./15_02_stereo_disparity --algorithm=sgbm                  # SGBM
./15_02_stereo_disparity --algorithm=sgbm --no-downscale   # SGBM a resolución completa
./15_02_stereo_disparity --window_size=11 --max_disparity=128
```

Otras opciones: `--wls_lambda` y `--wls_sigma` ajustan el filtro, `--dst_path`, `--dst_raw_path` y `--dst_conf_path` guardan el mapa filtrado, el crudo y el de confianza, `--vis_mult` escala su visualización y `--no-display` no abre ventanas. La comparación con la referencia (`--GT`) solo se hace con el par Aloe: si se pasan otras imágenes, se omite. Deja `--filter` en su valor por defecto (`wls_conf`) para empezar. Con `wls_no_conf` el filtro no tiene mapa de confianza, y con BM el resultado empeora (MSE 17,463 → 20,155 y píxeles malos 18,3 → 30,5 %).

Se abren cinco ventanas a media escala: las dos vistas, la disparidad de referencia, la cruda y la filtrada. Cualquier tecla las cierra.

### Qué mirar

Con BM (por defecto):

```
Matching time:  0.02s
Filtering time: 0.053s

MSE before filtering: 21.267
MSE after filtering:  15.067

Percent of bad pixels before filtering: 22.1
Percent of bad pixels after filtering:  22.4
```

Con `--algorithm=sgbm`:

```
Matching time:  0.072s
Filtering time: 0.11s

MSE before filtering: 15.544
MSE after filtering:  10.104

Percent of bad pixels before filtering: 16.4
Percent of bad pixels after filtering:  16.6
```

Y con `--algorithm=sgbm --no-downscale`, un MSE de 14,066 antes y 8,5091 después, un 14,2 % y un 14,5 % de píxeles malos, y 0,51 s de emparejamiento.

- **SGBM es mejor que BM y más lento.** Su mapa crudo tiene un MSE de 15,5 frente a 21,3, a cambio de entre tres y cuatro veces el tiempo de emparejamiento. Los tiempos dependen de la máquina.
- **El mapa «crudo» no lleva comprobación izquierda-derecha.** `cv::ximgproc::createDisparityWLSFilter` desactiva en el emparejador que recibe la comprobación izquierda-derecha y el filtro de motas (pone `disp12MaxDiff` a 1000000 y `speckleWindowSize` a 0), porque el filtro construye su propia confianza a partir de los dos mapas; sin confianza, la rama de SGBM los desactiva a mano y en BM ya lo están por defecto. Por eso el mapa crudo de este ejemplo cubre más y tiene más errores grandes que los del libro, que sí hacen la comprobación.
- **El WLS baja el MSE, pero no el porcentaje de píxeles malos.** El MSE lo dominan los errores grandes, que el filtro corrige al propagar la disparidad de las zonas fiables a las dudosas. El porcentaje cuenta cuántos píxeles pasan de un umbral, y ese no mejora: incluso sube unas décimas.
- **La resolución completa mejora algo más**, con siete veces más tiempo de emparejamiento. Por eso el ejemplo reduce las vistas a la mitad por defecto.

### Cómo funciona

Los dos algoritmos son objetos que se configuran al crearlos. Para SGBM:

```cpp
static cv::Ptr<cv::StereoSGBM> cv::StereoSGBM::create(
    int minDisparity = 0, int numDisparities = 16, int blockSize = 3,
    int P1 = 0, int P2 = 0, int disp12MaxDiff = 0,
    int preFilterCap = 0, int uniquenessRatio = 0,
    int speckleWindowSize = 0, int speckleRange = 0,
    int mode = cv::StereoSGBM::MODE_SGBM);
```

- `minDisparity` y `numDisparities`: el intervalo de disparidades que se explora, y por tanto el de profundidades. `numDisparities` debe ser múltiplo de 16. Corto, los objetos cercanos no se miden. Largo, se multiplican el coste y las falsas correspondencias. El ejemplo usa `--max_disparity` (160), que reduce a la mitad cuando trabaja a media resolución.
- `blockSize`: el lado de la ventana de correlación, impar (`--window_size`). Por defecto, 3 en SGBM, 7 en BM a media resolución y 15 en BM a resolución completa.
- `P1` y `P2`: las penalizaciones de la regularización, para saltos de un nivel de disparidad y de más de uno. La documentación recomienda P1 = 8·c·b² y P2 = 32·c·b², con c el número de canales y b el `blockSize`, que es lo que pone el ejemplo para tres canales (24·b² y 96·b²). P2 debe ser mayor que P1: así los saltos grandes solo ocurren donde hay evidencia fuerte.
- `uniquenessRatio`: margen porcentual que el mejor coste debe sacarle al segundo para aceptarse. Subirlo deja más huecos y menos errores.
- `speckleWindowSize` y `speckleRange`: eliminan regiones pequeñas con disparidad incoherente con su entorno.
- `disp12MaxDiff`: tolerancia de la comprobación izquierda-derecha, que descarta los píxeles en los que las dos disparidades no coinciden.
- `mode`: el ejemplo usa `cv::StereoSGBM::MODE_SGBM_3WAY`, más rápido que el modo por defecto.

En el modo `wls_conf`, `uniquenessRatio` y los dos de *speckle* quedan a cero; `disp12MaxDiff`, a 1000000, que anula la comprobación: la confianza y el filtrado corren a cargo del WLS. BM se crea con `cv::StereoBM::create(numDisparities, blockSize)` y trabaja en gris. Los dos devuelven la disparidad en `CV_16S`, multiplicada por 16 para guardar la parte fraccionaria en un entero.

El filtro WLS se crea a partir del emparejador izquierdo:

```cpp
cv::Ptr<cv::ximgproc::DisparityWLSFilter>
    cv::ximgproc::createDisparityWLSFilter(cv::Ptr<cv::StereoMatcher> matcher_left);

void DisparityWLSFilter::filter(cv::InputArray disparity_map_left, cv::InputArray left_view,
                                cv::OutputArray filtered_disparity_map,
                                cv::InputArray disparity_map_right);
```

- `setLambda()`: cuánto se suaviza (`--wls_lambda`, 8000). Valores altos rellenan más y aplanan más.
- `setSigmaColor()`: cuánto respeta los bordes de la imagen de color (`--wls_sigma`, 1,5), entre 0,8 y 2,0. Es el principio del filtro bilateral, aplicado a la disparidad en lugar de a la intensidad.
- `left_view`: la vista izquierda a resolución completa. Aunque las disparidades se hayan calculado a media resolución, el filtro las devuelve a la resolución de la guía respetando sus bordes.
- `disparity_map_right`: la disparidad calculada en sentido contrario, con el emparejador que devuelve `cv::ximgproc::createRightMatcher()`. El filtro la usa para saber de qué píxeles no puede fiarse (`getConfidenceMap()`).

Las cifras salen de `cv::ximgproc::computeMSE` y `cv::ximgproc::computeBadPixelPercent`, que comparan con la referencia dentro de la región en la que el emparejador puede dar resultado (`getROI()`).

### Para probar

1. Prueba `--window_size` 5, 11 y 21 con BM, que no admite menos de 5. ¿Cómo cambian el MSE y el porcentaje de píxeles malos del mapa crudo?
2. Cambia `--wls_lambda` a 800 y a 80000, y `--wls_sigma` a 0,8 y a 2,0. ¿Qué zonas del mapa filtrado cambian?
3. Guarda el mapa de confianza con `--dst_conf_path=conf.png`. ¿Dónde es más baja la confianza, y coincide con los bordes de las hojas?
4. Baja `--max_disparity` a 96 y después a 64. ¿Qué parte de la escena deja de medirse, la cercana o la lejana?

<a id="15_03"></a>
## 15_03 · De la disparidad a la nube de puntos

Código: [`15_03_stereo_to_pointcloud`](../../15_3d_and_point_clouds/15_03_stereo_to_pointcloud/main.cpp)

Calcula la disparidad con SGBM, la reproyecta a 3D con `cv::reprojectImageTo3D` y guarda una nube de puntos con color en PLY, que se puede abrir en MeshLab o CloudCompare. Acepta con `--calib` el `stereo_calibration.yml` que escribe [14_03](14_camera_calibration.md#14_03): con él rectifica el par y la nube sale en las unidades del patrón de calibración. Sin él, construye la matriz de reproyección con un equipo supuesto.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_03_stereo_to_pointcloud   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./15_03_stereo_to_pointcloud                     # par Aloe, equipo supuesto
./14_03_stereo_calibration                       # escribe stereo_calibration.yml
./15_03_stereo_to_pointcloud ../../data/stereo_chessboard/left01.jpg \
    ../../data/stereo_chessboard/right01.jpg \
    --calib=stereo_calibration.yml --maxz=200    # par del tablero, calibrado
```

`--maxz` descarta los puntos más lejanos que ese valor, en las unidades de la matriz de reproyección (10 por defecto), y `--out` cambia el fichero de salida (`cloud.ply`, en la carpeta desde la que se ejecuta). Se abren dos ventanas, la imagen izquierda (rectificada, si hay calibración) y la disparidad, más clara cuanto más cerca. Cualquier tecla las cierra.

### Qué mirar

Sin calibración, con el par Aloe:

```
=== Stereo Disparity to Point Cloud ===
Pair: 1282x1110
No --calib given: using an assumed rig (focal 800 px, baseline 0.06 m).
  Neither the scale nor the depth is reliable. Run 14_03_stereo_calibration and pass its
  stereo_calibration.yml with --calib to get a metric cloud.
Points written to cloud.ply: 1101129
Open it with MeshLab or CloudCompare to inspect the 3D shape.
```

Con la calibración de 14_03 y el par del tablero:

```
=== Stereo Disparity to Point Cloud ===
Pair: 640x480
Pair rectified with the maps of stereo_calibration.yml
Q read from stereo_calibration.yml
  focal   = 520.493 px
  baseline= 3.34493 (calibration units)
Points written to cloud.ply: 155266
```

Y con esa calibración aplicada al par Aloe:

```
Error: the calibration was computed on 640x480 images and this pair is 1282x1110.
They are different rigs, so the result would be meaningless. Use the pair you
calibrated with, or drop --calib to fall back to the assumed rig.
```

- **Sin calibración, la escala es inventada.** La focal de 800 px y la línea base de 6 cm son supuestas: una línea base errónea solo cambia el tamaño, pero una focal errónea además estira o aplasta la nube en profundidad.
- **Con calibración, la nube está en las unidades del patrón.** 14_03 mide la línea base en lados de cuadro (imprime `Baseline |T| = 3.34493 square sides`), así que la nube sale en lados de cuadro y `--maxz=200` son 200 cuadros. Si el patrón se hubiera medido en milímetros, saldría en milímetros.
- **Una calibración solo vale para su equipo.** El ejemplo compara el tamaño guardado en el fichero con el del par y se niega a seguir si no coinciden.
- **Es un fichero grande**: un vértice por píxel válido en ASCII, más de un millón de líneas (unos 43 MB) con el par Aloe.

### Cómo funciona

La reproyección es una sola llamada:

```cpp
void cv::reprojectImageTo3D(cv::InputArray disparity, cv::OutputArray _3dImage,
                            cv::InputArray Q, bool handleMissingValues = false,
                            int ddepth = -1);
```

- `disparity`: el mapa de disparidad, en píxeles. `cv::StereoSGBM` devuelve enteros de 16 bits multiplicados por 16, así que el ejemplo convierte a `CV_32F` y divide entre 16 antes de reproyectar.
- `_3dImage`: una imagen de tres canales con (X, Y, Z) en cada píxel.
- `Q`: la matriz 4 × 4 de reproyección, que encierra la focal f, la línea base b y el punto principal (c<sub>x</sub>, c<sub>y</sub>). Con calibración, es la que `cv::stereoRectify` dejó en el fichero de 14_03. Sin ella, el ejemplo la construye con c<sub>x</sub> y c<sub>y</sub> en el centro de la imagen, f = 800 y 1/b en la última fila, con signo positivo: con −1/b toda la nube saldría detrás de la cámara, reflejada.
- `handleMissingValues`: con `true`, los píxeles sin correspondencia reciben una Z enorme (10 000) en lugar de la negativa que daría su disparidad de −1. El ejemplo los descarta, junto con los de disparidad no positiva y los de |Z| mayor que `--maxz`, antes de escribir.

Con `--calib`, el ejemplo lee del fichero `Q`, las matrices de las dos cámaras (`K1`, `D1`, `K2`, `D2`) y las de rectificación (`R1`, `R2`, `P1`, `P2`), comprueba el tamaño de imagen y rectifica el par con `cv::initUndistortRectifyMap` y `cv::remap`, los mismos mapas que aplica 14_03. Sin rectificar, buscar la disparidad a lo largo de una fila no tendría sentido. La focal se lee en Q(2,3) y la línea base es 1/Q(3,2).

El SGBM es mínimo: ventana de 5, 160 disparidades, P1 y P2 recomendados para tres canales, `uniquenessRatio` 10 y filtro de *speckle* de 100 píxeles con rango 2 ([15_02](#15_02) explora sus parámetros). El PLY se escribe a mano: una cabecera con el número de vértices y sus propiedades, y una línea `x y z r g b` por punto, con el color pasado de BGR a RGB.

### Para probar

1. Abre `cloud.ply` en MeshLab o CloudCompare. Cambia `FOCAL_PX` a 400 y a 1600: ¿qué le pasa a la forma de la nube y qué a su tamaño?
2. Pasa el par del tablero sin `--calib`. ¿Cuántos puntos salen, y por qué ya no puedes fiarte de sus distancias?
3. Ejecuta el par Aloe con `--maxz=1`. ¿Qué parte de la escena desaparece?
4. Pon `handleMissingValues` a `false`, quita el filtro de `valid_mask` y ejecútalo con `--maxz=100`. ¿Qué valores de Z aparecen en el PLY?

<a id="15_04"></a>
## 15_04 · Reconstrucción con dos vistas

Código: [`15_04_two_view_reconstruction`](../../15_3d_and_point_clouds/15_04_two_view_reconstruction/main.cpp)

Averigua cómo se ha movido una sola cámara entre dos de sus fotogramas y, con ese movimiento, sitúa en 3D los puntos que ve en los dos. Es el núcleo de *Structure from Motion*. Los fotogramas son de `freiburg1_desk`, una secuencia de TUM con el movimiento real de la cámara y la profundidad de un sensor: el ejemplo los usa para medir cuánto se equivoca y para enseñar lo único que dos imágenes no pueden decir, la escala.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_04_two_view_reconstruction   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./15_04_two_view_reconstruction                       # el par de data/tum_desk_pair
./15_04_two_view_reconstruction --features=1000       # con menos puntos
./15_04_two_view_reconstruction --out=mesa.ply        # otro fichero de salida
```

No hace falta descargar nada: los dos fotogramas, la profundidad del primero y las dos poses están en el repositorio. Se pueden usar otros pares de la misma cámara, con sus rutas como argumentos y con `--depth` (la profundidad de la primera imagen) y `--gt` (las poses, en el formato de TUM). Los nombres de los ficheros son marcas de tiempo, y con ellas el programa busca la pose de cada imagen; si no hay ninguna a menos de 0,02 s, lo dice y no mide el movimiento. La calibración es la de esa cámara, la misma que usa [15_05](#15_05), así que con fotos de otra el resultado no valdría.

Se abren dos ventanas: *Matches that agree with the motion*, con las dos imágenes y uno de cada cuatro emparejamientos; y *Depth of the triangulated points*, con cada punto en el color de su profundidad. Cualquier tecla las cierra. La nube se guarda con color en `two_view_cloud.ply`, en la carpeta desde la que se ejecuta.

### Qué mirar

```
Matches after the ratio test: 531
RANSAC inliers: 373, in front of both cameras: 373
Reprojection error (RMS): 0.35 px
Length of the estimated translation: 1.000, with no unit
Rotation: 13.4 degrees, estimated with an error of 0.28 degrees
Direction of the translation: error of 3.1 degrees
Scale from the depth of 359 points: 1 unit = 0.265 m
Real distance between the two cameras: 0.254 m
Median depth error with that scale: 2.2 %
Saved two_view_cloud.ply with 373 points
```

- **La traslación sale con longitud 1, siempre.** Una escena el doble de grande vista desde el doble de lejos da las mismas dos imágenes, así que de ellas solo sale la dirección del movimiento. Es la **ambigüedad de escala**, y no la arregla tener más puntos ni una cámara mejor.
- **Basta una distancia conocida para fijar toda la escena.** Aquí es la profundidad del sensor: 1 unidad son 0,265 m. Como la traslación mide 1, ese número es también la distancia estimada entre las dos cámaras, y se puede comparar con la real, 0,254 m.
- **El giro se estima mejor que la traslación**: 0,28° de error frente a 3,1°. La cámara se ha movido 25 cm delante de una escena a algo más de un metro, y un pequeño error en los puntos cambia más la dirección que el giro.
- **Un error de reproyección bajo no demuestra que la reconstrucción sea correcta.** Dice que los puntos y el movimiento son coherentes con las imágenes, no que coincidan con la realidad: por eso hacen falta las otras medidas.
- **En la ventana de profundidad**, los puntos del mando y de los libros salen en rojo y los de las bases de las pantallas, en azul. La leyenda da la profundidad de los dos extremos de la escala de color.

### Cómo funciona

**Emparejar.** ORB con 3000 puntos en cada imagen y el test del cociente con 0,8 ([13_04](13_keypoints.md#13_04)).

**Quitar la distorsión.** La geometría epipolar supone un modelo *pinhole*, y las lentes de esta cámara lo incumplen:

```cpp
void cv::undistortPoints(cv::InputArray src, cv::OutputArray dst,
                         cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                         cv::InputArray R = cv::noArray(), cv::InputArray P = cv::noArray());
```

- `src`, `dst`: los puntos, en píxeles, y su posición sin distorsión.
- `cameraMatrix`, `distCoeffs`: la calibración, K y los coeficientes de distorsión.
- `P`: sin él, la salida son coordenadas normalizadas. El ejemplo pasa otra vez K para que salga en píxeles, y así el umbral de RANSAC también está en píxeles.

**Estimar el movimiento.** La matriz esencial reúne el giro y la traslación entre las dos cámaras:

```cpp
cv::Mat cv::findEssentialMat(cv::InputArray points1, cv::InputArray points2,
                             cv::InputArray cameraMatrix, int method, double prob,
                             double threshold, cv::OutputArray mask);
int cv::recoverPose(cv::InputArray E, cv::InputArray points1, cv::InputArray points2,
                    cv::InputArray cameraMatrix, cv::OutputArray R, cv::OutputArray t,
                    cv::InputOutputArray mask = cv::noArray());
```

- `method`, `prob`, `threshold`: RANSAC, con una confianza de 0,999 y 1 píxel de distancia a la recta epipolar.
- `mask`: los emparejamientos que respetan la geometría. `recoverPose` la recibe y quita de ella los puntos que quedan detrás de alguna cámara.
- `R`, `t`: el movimiento, con el convenio X₂ = R·X₁ + t. De una matriz esencial salen cuatro soluciones, y `recoverPose` se queda con la que deja más puntos delante de las dos cámaras. Devuelve cuántos son.

**Triangular.** Cada pareja de píxeles define dos rayos, y el punto está donde se cruzan:

```cpp
void cv::triangulatePoints(cv::InputArray projMatr1, cv::InputArray projMatr2,
                           cv::InputArray projPoints1, cv::InputArray projPoints2,
                           cv::OutputArray points4D);
```

- `projMatr1`, `projMatr2`: las matrices de proyección, K·[I | 0] y K·[R | t]. La primera cámara es el origen.
- `points4D`: una matriz de 4 × N en coordenadas homogéneas. Hay que dividir por la cuarta para tener (X, Y, Z).

**Medir.** Las dos poses de la captura de movimiento dan el giro y la traslación reales. Sus cuaterniones se normalizan antes de pasarlos a matriz: el fichero solo guarda cuatro decimales, y ese redondeo falsearía un error de giro tan pequeño. La escala es la mediana del cociente entre la profundidad medida y la triangulada, porque el sensor falla en los contornos de los objetos, que es donde hay más puntos. La profundidad se lee en el píxel original, sin corregir la distorsión, porque así está registrada con la imagen de color.

### Para probar

1. Baja `--features` a 1000 y a 500. ¿Qué empeora antes, el giro o la dirección de la traslación?
2. Descarga la secuencia completa (en la carpeta de [15_05](#15_05), `bash download_data.sh`) y prueba el par `1305031456.127645` y `1305031456.627612`, con `--depth` y `--gt`. Solo 142 de los 198 *inliers* quedan delante de las cámaras y la dirección se equivoca en 96°. ¿Avisa de ello el error de reproyección? ¿Qué número usarías para detectar el fallo sin conocer la verdad?
3. Quita la llamada a `cv::undistortPoints` y usa los píxeles originales. ¿Cuántos *inliers* quedan, y cuánto crece el error de giro?
4. Comenta la línea que normaliza el cuaternión. ¿Cuánto cambia el error de giro que se imprime?

<a id="15_05"></a>
## 15_05 · Odometría visual RGB-D

Código: [`15_05_visual_odometry`](../../15_3d_and_point_clouds/15_05_visual_odometry/main.cpp)

Estima fotograma a fotograma la trayectoria de una Kinect llevada a mano, con la formulación 3D-2D del libro: características ORB, emparejamiento, puntos 3D tomados de la profundidad del fotograma anterior y el movimiento como un problema PnP con RANSAC. Al terminar, compara la trayectoria con la que midió un sistema de captura de movimiento.

### Datos

La secuencia `freiburg1_desk` del banco de pruebas TUM RGB-D (Sturm, Engelhard, Endres, Burgard y Cremers, *A Benchmark for the Evaluation of RGB-D SLAM Systems*, IROS 2012), con licencia CC BY 4.0: 23 s sobre una mesa, 613 imágenes de color y 595 de profundidad (596 de las de color tienen una de profundidad lo bastante cercana en el tiempo), y la pose de la cámara medida por captura de movimiento. Ocupa unos 350 MB y no está en el repositorio. Se descarga una vez:

```bash
cd 15_3d_and_point_clouds/15_05_visual_odometry
bash download_data.sh          # -> data/tum_rgbd/rgbd_dataset_freiburg1_desk
```

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_05_visual_odometry   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./15_05_visual_odometry                    # enseña cada fotograma con sus inliers
./15_05_visual_odometry --no-view          # solo el resultado
./15_05_visual_odometry --features=300     # menos características ORB
./15_05_visual_odometry --frames=100       # solo los 100 primeros fotogramas
```

Mientras corre, la ventana *Visual odometry (q to stop)* enseña cada fotograma con sus *inliers*: una línea verde desde la posición en el fotograma anterior y un punto rojo en el actual. `q` o Esc paran la secuencia. Al final se abre *Trajectory from above (any key to quit)*, con las dos trayectorias vistas desde arriba, la real en verde y la estimada en rojo. Cualquier tecla la cierra.

### Qué mirar

```
596 frames, 0 without a motion estimate; 477 PnP inliers per frame on average (min 77)
Path length (ground truth): 9.31 m
ATE: RMSE 0.090 m, worst 0.190 m (1.0 % of the path)
```

- **ATE** (error absoluto de trayectoria): la estimación se alinea primero con la real mediante la mejor transformación rígida (la solución de Kabsch del mismo capítulo: una cámara RGB-D es métrica, así que sin escala), y después se toma el RMSE de las posiciones.
- El **mínimo** de *inliers* dice dónde es difícil la secuencia: los giros rápidos emborronan la imagen y dejan menos emparejamientos buenos.
- Aquí nada corrige la deriva: no hay ajuste de haces ni cierre de bucle. El dibujo final enseña dónde se separan las dos trayectorias.

### Cómo funciona

1. `knnMatch` y el test del cociente (capítulo 13) emparejan los descriptores ORB.
2. Cada punto clave emparejado del fotograma anterior se convierte en un punto 3D: `cv::undistortPoints` da sus coordenadas normalizadas y la imagen de profundidad, su distancia.
3. `cv::solvePnPRansac` encuentra el movimiento que proyecta esos puntos 3D sobre los puntos clave actuales, y `cv::solvePnPRefineLM` lo pule con los *inliers*.
4. PnP devuelve la cámara anterior vista desde la actual, así que su inversa se compone por la derecha de la pose: `pose = pose * T.inv()`.

La función central es la de la estimación de pose del capítulo 14, con la escena en el papel del tablero:

```cpp
bool cv::solvePnPRansac(cv::InputArray objectPoints, cv::InputArray imagePoints,
                        cv::InputArray cameraMatrix, cv::InputArray distCoeffs,
                        cv::OutputArray rvec, cv::OutputArray tvec,
                        bool useExtrinsicGuess = false, int iterationsCount = 100,
                        float reprojectionError = 8.0, double confidence = 0.99,
                        cv::OutputArray inliers = cv::noArray(),
                        int flags = cv::SOLVEPNP_ITERATIVE);
```

- `objectPoints` e `imagePoints`: los puntos 3D del fotograma anterior y sus posiciones en el actual.
- `cameraMatrix` y `distCoeffs`: la calibración que TUM publica para la Kinect de freiburg1.
- `iterationsCount`, `reprojectionError` y `confidence`: el ejemplo usa 300 hipótesis, 3 px y 0,99.
- `inliers`: los índices de las correspondencias que encajan. Con menos de 8, el fotograma cuenta como sin estimación y la pose no se mueve.
- `flags`: `cv::SOLVEPNP_EPNP`, rápido para cada hipótesis.
- `rvec` y `tvec`: salidas, el giro (en forma de Rodrigues) y la traslación que llevan los puntos del sistema anterior al actual. La función devuelve si ha encontrado solución.

Los detalles de la secuencia: la profundidad de freiburg1 ya está registrada con el color, así que el píxel (u, v) tiene su profundidad en el mismo (u, v), guardada en unidades de 1/5000 m. Solo se usan profundidades entre 0,1 y 4 m, el cociente del test es 0,8, y el color, la profundidad y la pose real se emparejan por marca de tiempo con una tolerancia de 20 ms.

### Para probar

1. Ejecútalo con `--features=200`, `500` y `2000`. ¿Cómo cambian el tiempo, los *inliers* y el ATE?
2. Estima el movimiento cada 2 o 3 fotogramas en lugar de en cada uno (saltando fotogramas). ¿La deriva es menor o mayor, y por qué?
3. Sustituye PnP por la formulación 3D-3D: profundidad en los dos fotogramas y la transformación rígida entre los dos conjuntos de puntos. Compara el ATE.
4. Descarga otra secuencia TUM (`freiburg1_xyz`, `freiburg1_room`) y pasa su carpeta como argumento. ¿Cuál es la más difícil?

<a id="15_06"></a>
## 15_06 · ICP con OpenCV

Código: [`15_06_opencv_icp`](../../15_3d_and_point_clouds/15_06_opencv_icp/main.cpp)

Alinea dos nubes PLY con la implementación de ICP del módulo `surface_matching` de OpenCV y enseña el antes y el después con `cv::viz`. Los dos módulos están en `opencv_contrib`, que en Ubuntu instala el paquete `libopencv-contrib-dev`. Las nubes por defecto son las del parasaurolophus, el objeto de las figuras del ICP del libro, pero aquí la nube destino es la de origen solo trasladada.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_06_opencv_icp   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./15_06_opencv_icp                          # parasaurolophus_source.ply hacia parasaurolophus_target.ply
./15_06_opencv_icp origen.ply destino.ply   # PLY con normales y sin caras
```

Se abren dos ventanas 3D seguidas, *Before ICP* y *After ICP*, con el origen en rojo y el destino en verde. Cada una se cierra cerrando la ventana o con `q`. La nube alineada se guarda en `parasaurolophus_aligned_output.ply`, en la carpeta desde la que se ejecuta.

### Qué mirar

```
Loading point clouds...
Source: 6700 points
Target: 6700 points
...
Configuring ICP...
  Max iterations: 100
  Tolerance: 0.005
  Rejection scale: 2.5
  Pyramid levels: 8

Running ICP...

=== ICP Results ===
Elapsed time: 0.415796 seconds
Residual error: 1.95955e-06

Transformation matrix (4x4):
  [    1.0000    0.0000    0.0000  100.0000 ]
  [   -0.0000    1.0000   -0.0000 -100.0000 ]
  [   -0.0000    0.0000    1.0000 -300.0000 ]
  [    0.0000    0.0000    0.0000    1.0000 ]

Translation: [100.0000, -100.0000, -300.0000]
```

- **La transformación es una traslación pura**, (100, −100, −300), y el ICP la recupera exacta, con la rotación identidad y un residuo de 2 × 10⁻⁶.
- **No es el experimento de la figura del libro.** Allí la nube destino está girada 45° y el ICP sin inicializar falla. Aquí no hay giro, y la pirámide de ocho niveles basta para salvar la traslación.

### Cómo funciona

El ICP es un objeto que se configura al crearlo y se lanza con `registerModelToScene`:

```cpp
cv::ppf_match_3d::ICP icp(int iterations, float tolerance = 0.05f,
                          float rejectionScale = 2.5f, int numLevels = 6);

int ICP::registerModelToScene(const cv::Mat & srcPC, const cv::Mat & dstPC,
                              double & residual, cv::Matx44d & pose);
```

- `iterations`: tope de iteraciones (100). El algoritmo suele parar antes por `tolerance`.
- `tolerance`: mejora relativa mínima entre iteraciones para seguir (0,005). Es el criterio de parada del algoritmo.
- `rejectionScale`: el rechazo de correspondencias, en desviaciones típicas de la distancia (2,5). Con 2,5 se descartan las correspondencias que superan la distancia mediana en más de dos desviaciones y media.
- `numLevels`: niveles de la pirámide de submuestreo (8). El algoritmo alinea primero versiones muy reducidas de las nubes y va refinando, una forma de darse a sí mismo la inicialización aproximada que el ICP necesita.
- `srcPC` y `dstPC`: matrices de N × 6 con las coordenadas y las normales. Sin normales la función no funciona, así que `cv::ppf_match_3d::loadPLYSimple` las lee con el segundo argumento a 1.
- `residual` y `pose`: salidas, el error final y la transformación 4 × 4 acumulada, en un `cv::Matx44d`, la matriz de tamaño fijo que OpenCV usa cuando las dimensiones se conocen al compilar.
- Devuelve 0 si termina bien.

El ejemplo aplica la pose con `cv::ppf_match_3d::transformPCPose` y guarda el resultado con `cv::ppf_match_3d::writePLY`.

### Para probar

1. Gira la nube destino 45° alrededor de Z con `transformPCPose` antes de alinear. ¿Recupera el ICP el giro?
2. Pon `numLevels` a 1 con esa nube girada. ¿Cambia el resultado?
3. Pasa la misma nube como origen y como destino. ¿Qué pose devuelve? El residuo, `1e+10`, no es un fallo: es el valor del que parte OpenCV y, como no hay nada que corregir, no llega a actualizarse.
4. Baja `rejectionScale` a 1. ¿Qué le pasa al residuo con las nubes por defecto?

<a id="15_07"></a>
## 15_07 · Escritura y lectura de nubes en PCD

Código: [`15_07_pcl_io`](../../15_3d_and_point_clouds/15_07_pcl_io/main.cpp)

El ejemplo más simple de PCL. Crea una nube de cinco puntos con coordenadas pseudoaleatorias en [0, 1024), la guarda en PCD ASCII, la vuelve a leer del fichero y recorre sus puntos de las tres maneras que admite `pcl::PointCloud`: un bucle de rango, iteradores e índices.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_07_pcl_io
cd vision_examples/bin
./15_07_pcl_io                     # reescribe data/pcl_data/random_points.pcd, idéntico
./15_07_pcl_io mi_nube.pcd         # escribe los cinco puntos en otro sitio
./15_07_pcl_io -r otra_nube.pcd    # solo lee, cualquier PCD con x, y, z
```

No abre ventanas. Con `-r` no se escribe nada, así que se puede usar con una nube propia sin perderla.

### Qué mirar

```
Saved 5 points to ../../data/pcl_data/random_points.pcd

Loaded 5 points from ../../data/pcl_data/random_points.pcd
  Width:    5
  Height:   1
  Is dense: yes

=== Range-based for loop ===
  (383.529, 815.66, 973.531)
  (187.837, 749.562, 798.404)
  (613.026, 611.175, 159.763)
  (456.533, 159.738, 102.374)
  (59.4776, 470.271, 886.964)

=== Iterator-based loop ===
...
=== Index-based access ===
  [0] (383.529, 815.66, 973.531)
...
```

El fichero que escribe:

```
# .PCD v0.7 - Point Cloud Data file format
VERSION 0.7
FIELDS x y z
SIZE 4 4 4
TYPE F F F
COUNT 1 1 1
WIDTH 5
HEIGHT 1
VIEWPOINT 0 0 0 1 0 0 0
POINTS 5
DATA ascii
383.52908 815.66003 973.53143
187.83722 749.56177 798.40356
613.02631 611.17456 159.76309
456.53275 159.73839 102.37432
59.477619 470.27087 886.96436
```

Y con `-r` y un fichero que no existe:

```
[pcl::PCDReader::read] Could not find file 'nofile.pcd'.
Couldn't read file nofile.pcd
```

- **La cabecera describe la nube.** `FIELDS` dice qué lleva cada punto, `SIZE` y `TYPE` cuántos bytes ocupa cada campo y de qué tipo es (F, coma flotante), `WIDTH` y `HEIGHT` si la nube está organizada (aquí no: una sola fila), y `DATA` si los datos van en `ascii`, `binary` o `binary_compressed`.
- **El fichero guarda más cifras que la consola**: `std::cout` imprime seis cifras significativas, y el PCD, ocho.
- **Ejecutarlo no cambia el fichero del repositorio.** El generador lleva una semilla fija, así que sale idéntico byte a byte en cualquier máquina: `cmp` contra el original no encuentra diferencias.
- **La nube se lee densa aunque se creó con `is_dense = false`.** El PCD no tiene un campo para eso: el lector lo deduce de los datos, y aquí no hay ningún `NaN`.
- **Si la lectura falla, el programa para.** Seguir con una nube vacía produce fallos mucho más adelante, difíciles de rastrear.

### Cómo funciona

Escribir y leer es una llamada en cada sentido:

```cpp
int pcl::io::savePCDFileASCII(const std::string & file_name,
                              const pcl::PointCloud<PointT> & cloud);
int pcl::io::loadPCDFile(const std::string & file_name,
                         pcl::PointCloud<PointT> & cloud);
```

- `file_name`: la ruta del fichero. Al escribir, si la carpeta no existe, PCL lanza una `pcl::IOException`, que el ejemplo no captura.
- `cloud`: la nube, de cualquier tipo de punto. Al escribir, los campos de `PointT` deciden lo que va en `FIELDS`. Al leer, el tipo debe ser compatible con los del fichero: leer una nube con color en una `pcl::PointCloud<pcl::PointXYZ>` funciona y descarta el color en silencio, y hacerlo al revés deja el color en negro, con un aviso.
- `loadPCDFile` devuelve un número negativo si el fichero no existe o está mal formado, y hay que comprobarlo.

La variante ASCII es legible y sirve para depurar, pero ocupa más del doble y tarda mucho más en cargar. `pcl::io::savePCDFileBinary` guarda lo mismo en binario, y `pcl::io::savePCDFileBinaryCompressed`, comprimido: es lo que conviene para datos de trabajo.

La nube se configura antes de llenarla: `width` = 5 y `height` = 1 la declaran no organizada, y `points.resize` reserva los puntos. Los valores salen de un `std::mt19937` con semilla 42 en lugar de `rand()`: el generador está definido por el estándar, así que todas las máquinas producen los mismos cinco puntos. La que se lee se maneja con `pcl::PointCloud<pcl::PointXYZ>::Ptr`, un puntero compartido (`std::shared_ptr` en las versiones recientes de PCL), que es lo que reciben casi todas las funciones de la biblioteca.

### Para probar

1. Genera 100 000 puntos y guárdalos con las tres variantes. ¿Cuánto ocupa cada fichero, y cuánto tarda en leerse?
2. Cambia el tipo a `pcl::PointXYZRGB` y da color a los puntos. ¿Qué campos nuevos aparecen en `FIELDS` y cómo se guarda el color?
3. Lee `milk_carton.pcd`, que trae color, con `-r ../../data/pcl_data/milk_carton.pcd`. ¿Avisa PCL de que ha descartado algo?
4. Copia `random_points.pcd`, cambia `POINTS 5` por `POINTS 6` y léelo con `-r`. ¿Qué devuelve `loadPCDFile`?

<a id="15_08"></a>
## 15_08 · Visualización simple de nubes

Código: [`15_08_pcl_simple_visualizer`](../../15_3d_and_point_clouds/15_08_pcl_simple_visualizer/main.cpp)

Carga un PCD, imprime sus estadísticas (número de puntos, si está organizada, caja envolvente, dimensiones, centro de la caja y centroide) y lo muestra con `pcl::visualization::CloudViewer`, que enseña una nube con tres líneas de código y sirve para comprobar de un vistazo que un fichero contiene lo que se espera.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_08_pcl_simple_visualizer
cd vision_examples/bin
./15_08_pcl_simple_visualizer                                  # data/pcl_data/head.pcd
./15_08_pcl_simple_visualizer ../../data/pcl_data/milk_carton.pcd     # cualquier PCD
```

Se abre la ventana *PCL Simple Cloud Viewer*, con fondo negro y unos ejes de longitud 1. Además del ratón, `r` recoloca la cámara, `j` guarda una captura de pantalla, `+` y `-` cambian el tamaño de los puntos, y `q` o cerrar la ventana terminan. `g` muestra u oculta una rejilla de escala.

### Qué mirar

```
=== Point Cloud Statistics ===
Total points: 100000
Is organized: No

Bounding Box:
  Min: (-0.088, -0.134, -0.063)
  Max: (0.090, 0.127, 0.148)

Dimensions:
  Width (X):  0.178
  Depth (Y):  0.260
  Height (Z): 0.212

Bounding-box center: (0.001, -0.004, 0.043)
Centroid (mean of all points): (-0.000, -0.023, 0.049)
```

- **El centro de la caja no es el centroide.** El primero depende solo de los puntos extremos, y el segundo es la media de todos. Difieren sobre todo en Y, porque los puntos no se reparten por igual a los dos lados.
- **La nube no está organizada**: 100 000 puntos en una sola fila, así que no se imprimen anchura ni altura.
- **Los ejes miden 1 y la cabeza, unos 0,2**: al abrirse, la nube parece pequeña junto a ellos. Hay que acercarse con la rueda.

### Cómo funciona

Las estadísticas salen de dos funciones:

```cpp
void pcl::getMinMax3D(const pcl::PointCloud<PointT> & cloud, PointT & min_pt, PointT & max_pt);

unsigned int pcl::compute3DCentroid(const pcl::PointCloud<PointT> & cloud,
                                    Eigen::Vector4f & centroid);
```

- `getMinMax3D` devuelve las esquinas de la caja alineada con los ejes que encierra la nube.
- `compute3DCentroid` devuelve la media de los puntos en un vector de cuatro componentes, la última a 1, y el número de puntos válidos que ha usado.

El visor se crea con un título, `showCloud` le pasa la nube y `runOnVisualizationThreadOnce` registra una función que se ejecuta una vez en el hilo del visor, aquí para poner el fondo y los ejes. El visor corre en su propio hilo, así que el programa solo espera a que se cierre la ventana (`wasStopped`). `vtkObject::GlobalWarningDisplayOff()` silencia los avisos de VTK.

### Para probar

1. Cambia `addCoordinateSystem(1.0)` por `0.1`. ¿Qué ves al abrir la ventana?
2. Abre `tabletop_scene.pcd`. ¿Está organizada? ¿Qué anchura y altura tiene?
3. Compara el centro de la caja y el centroide de `milk_carton.pcd`. ¿En qué eje difieren más?
4. Pulsa `j` en el visor. ¿Dónde guarda la captura y con qué nombre?

<a id="15_09"></a>
## 15_09 · Visualización avanzada de nubes

Código: [`15_09_pcl_advanced_visualizer`](../../15_3d_and_point_clouds/15_09_pcl_advanced_visualizer/main.cpp)

Genera una nube sintética, una elipse extruida a lo largo de Z con un degradado de color de rojo a verde y a azul, y recorre `PCLVisualizer`, la herramienta de trabajo de PCL, en siete modos: nube simple, color por punto, color único, normales como flechas, primitivas geométricas, dos vistas lado a lado y eventos de ratón y teclado.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_09_pcl_advanced_visualizer
cd vision_examples/bin
./15_09_pcl_advanced_visualizer -s     # nube simple
./15_09_pcl_advanced_visualizer -r     # color de cada punto
./15_09_pcl_advanced_visualizer -c     # color único, verde
./15_09_pcl_advanced_visualizer -n     # normales como flechas
./15_09_pcl_advanced_visualizer -a     # recta, esfera, plano y cono
./15_09_pcl_advanced_visualizer -v     # dos vistas, dos radios de normales
./15_09_pcl_advanced_visualizer -i     # clic para poner etiquetas
```

Sin opción, imprime la ayuda y termina. Se abre una ventana *3D Viewer* (*Interactive Viewer* en el modo `-i`) que se cierra con `q`. En el modo `-i`, cada clic izquierdo pone una etiqueta *clicked here* donde se ha pulsado, y `r` las borra todas (y, como en cualquier visor de PCL, recoloca la cámara).

### Qué mirar

Con `-v`:

```
Mode: Dual Viewports
    Side-by-side comparison with different normal radii

Generating synthetic point cloud...
    Creating 3D elliptic cylinder
    Applying color gradient (R-G-B)
  Point cloud generated successfully!

=== Point Cloud Information ===
  Total points (XYZRGB): 2920
  Total points (XYZ):    2920
  Cloud width:           2920
  Cloud height:          1
  Is organized:          No

  Bounding Box:
    Min: (-0.500, -1.000, -1.000)
    Max: (0.500, 1.000, 0.950)
===============================

Computing surface normals...
    Computing normals with radius 0.05...
    Computing normals with radius 0.10...
  Normal computation complete!
```

- **La figura es un cilindro elíptico**: anillos de semiejes 0,5 y 1 apilados de Z = −1 en adelante.
- **La Z máxima es 0,95 y no 1**: el bucle suma 0,05 en `float`, y por redondeo el último paso se pasa de 1 y no entra.
- **Las dos vistas comparan dos radios de normales, 0,05 y 0,10.** El modo `-n` usa las de radio 0,10.

### Cómo funciona

Todo pasa por dos llamadas de `PCLVisualizer`:

```cpp
bool PCLVisualizer::addPointCloud(const typename pcl::PointCloud<PointT>::ConstPtr & cloud,
                                  const std::string & id = "cloud", int viewport = 0);

bool PCLVisualizer::setPointCloudRenderingProperties(int property, double value,
                                                     const std::string & id = "cloud",
                                                     int viewport = 0);
```

- `id`: cada nube se identifica por una cadena, y añadir dos con el mismo `id` falla: la función devuelve `false` y la segunda no aparece. Es el error más común al usar la clase.
- `viewport`: el índice de la vista que devuelve `createViewPort()`. El modo `-v` crea dos, cada una con su mitad de la ventana, su fondo y su texto.
- `property`: constantes como `PCL_VISUALIZER_POINT_SIZE` o `PCL_VISUALIZER_OPACITY`. Subir el tamaño de punto es imprescindible para que una nube submuestreada se vea.
- Entre `cloud` e `id` se puede pasar un manejador de color: `PointCloudColorHandlerRGBField` usa el color de cada punto (`-r`), y `PointCloudColorHandlerCustom`, uno fijo (`-c`).

Las normales se calculan con `pcl::NormalEstimation`, un `pcl::search::KdTree` para buscar los vecinos y `setRadiusSearch`, y se dibujan con `addPointCloudNormals(cloud, normals, 10, 0.05, "normals")`: una flecha de 0,05 cada diez puntos. Las primitivas se añaden con `addLine`, `addSphere`, `addPlane` y `addCone`, estas dos con sus coeficientes en un `pcl::ModelCoefficients`. Los eventos se registran con `registerKeyboardCallback` y `registerMouseCallback`, que reciben una función y un puntero a lo que necesite (aquí, el propio visor).

### Para probar

1. En el modo `-v`, cambia el segundo radio a 0,5. ¿Qué les pasa a las normales en los extremos estrechos de la elipse?
2. Añade dos veces la misma nube con el mismo `id`. ¿Qué devuelve `addPointCloud` y qué se ve?
3. Cambia el nivel de `addPointCloudNormals` de 10 a 1. ¿Se sigue entendiendo la figura?
4. En el modo `-a`, cambia los siete coeficientes del cono uno a uno. ¿Qué controla cada uno?

<a id="15_10"></a>
## 15_10 · ICP con PCL

Código: [`15_10_pcl_icp`](../../15_3d_and_point_clouds/15_10_pcl_icp/main.cpp)

Genera una nube de cinco puntos, le aplica una transformación conocida (un giro de 5° alrededor de Z y una traslación de (0,7, 0,3, 0)) y comprueba si el ICP de PCL la recupera. Como se conoce la respuesta, compara la matriz estimada con la verdadera y descompone la rotación en ángulos de Euler.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_10_pcl_icp
cd vision_examples/bin
./15_10_pcl_icp
```

No admite argumentos. Se abren dos ventanas *ICP Visualization* seguidas: la primera con el origen en azul y el destino en verde; la segunda, tras el ICP, con además la nube alineada en rojo, con puntos grandes y semitransparentes. Cada una se cierra con `q`.

### Qué mirar

```
=== Generating Source Point Cloud ===
Source cloud has 5 points:
  Point 0: (-0.93306,-0.340072,0.381271)
  Point 1: (-0.155027,-0.58747,-0.499743)
...
=== Configuring ICP Algorithm ===
ICP Parameters:
  Max iterations: 50
  Transformation epsilon: 1.000000e-08
  Euclidean fitness epsilon: 0.000001
  Max correspondence distance: 1000.000000

=== ICP Results ===
  ICP has CONVERGED successfully!
  Fitness Score: 0.000000
...
Euler Angles (degrees):
  Roll:  0.000002°
  Pitch: -0.000005°
  Yaw:   4.999986°
...
Transformation Error (estimated - expected, ~0 if converged):
     -0.000000   -0.000000    0.000000    0.000000
     -0.000000   -0.000000   -0.000000   -0.000000
      0.000000    0.000000   -0.000000    0.000000
      0.000000    0.000000    0.000000    0.000000
```

- **El ICP recupera la transformación**: 4,999986° de guiñada, traslación (0,7, 0,3, 0) y un error que no llega a la sexta cifra decimal.
- **Los puntos caen dentro del cubo de −1 a 1.** El tutorial de PCL del que sale el ejemplo escribe `1024 * rand()`, que desborda un entero y daba ese rango por accidente: el ejemplo lo genera de forma explícita.

### Cómo funciona

```cpp
pcl::IterativeClosestPoint<PointSource, PointTarget> icp;
icp.setInputSource(source_cloud);        // la nube que se mueve
icp.setInputTarget(target_cloud);        // la de referencia
icp.setMaximumIterations(int n);
icp.setTransformationEpsilon(double e);
icp.setEuclideanFitnessEpsilon(double e);
icp.setMaxCorrespondenceDistance(double d);
icp.align(pcl::PointCloud<PointSource> & output);
```

- `setMaxCorrespondenceDistance`: el parámetro más importante y el que más se descuida. Las parejas más separadas que d no entran en el cálculo. Demasiado grande, los puntos espurios arrastran la solución. Demasiado pequeño, no se converge desde una inicialización mala, porque se descartan las correspondencias correctas junto con las falsas. La estrategia habitual es empezar grande e ir reduciéndolo. Aquí vale 1000, porque con cinco puntos no hay espurios.
- `setTransformationEpsilon`: parada cuando la transformación de una iteración cambia menos que este valor (10⁻⁸).
- `setEuclideanFitnessEpsilon`: parada cuando el cambio relativo del error medio entre dos iteraciones baja de este valor (10⁻⁶).
- `setMaximumIterations`: tope de iteraciones (50).
- `align()`: deja la nube alineada en `output` y acepta como segundo argumento opcional una transformación inicial, que es donde se le da al ICP la estimación aproximada que necesita.
- `hasConverged()` y `getFitnessScore()`: hay que consultar los dos. Que haya convergido no significa que haya acertado, y el *fitness*, la distancia cuadrática media entre correspondencias, es lo que permite sospecharlo.
- `pcl::IterativeClosestPointWithNormals` implementa la métrica punto a plano. Exige un tipo de punto con normales y suele converger en menos iteraciones.

`getFinalTransformation()` devuelve la T tal que T · origen = destino. Como el destino se construyó como `known_transform` · origen, la estimación debe ser `known_transform`, no su inversa. Los ángulos de Euler se sacan de la matriz de rotación con el orden Z-Y-X (guiñada, cabeceo y alabeo).

### Para probar

1. Sube el giro de 5° en 5°. ¿A partir de qué ángulo deja el ICP de recuperar la transformación? ¿Y si antes alineas los centroides de las dos nubes?
2. Escala los puntos a [0, 1024). ¿Recupera el ICP el mismo giro de 5°? ¿Qué parámetro del ICP hay que cambiar, y por qué?
3. Baja `setMaxCorrespondenceDistance` a 0,1. ¿Converge? ¿Qué *fitness* da?
4. Genera 500 puntos y añade 50 espurios solo al destino. ¿Qué le pasa al error de la transformación?

<a id="15_11"></a>
## 15_11 · Ajuste de modelos con RANSAC

Código: [`15_11_pcl_ransac_model_fitting`](../../15_3d_and_point_clouds/15_11_pcl_ransac_model_fitting/main.cpp)

Genera una nube sintética de 500 puntos, un plano z = −(x + y) en el que la mitad de los puntos son espurios o una esfera de radio 1 en la que lo es uno de cada cinco, y recupera el modelo con RANSAC. Imprime los coeficientes que encuentra junto a los verdaderos, y la ventana enseña todos los puntos o solo los *inliers*.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_11_pcl_ransac_model_fitting
cd vision_examples/bin
./15_11_pcl_ransac_model_fitting        # los puntos del plano
./15_11_pcl_ransac_model_fitting -f     # los inliers del plano
./15_11_pcl_ransac_model_fitting -s     # los puntos de la esfera
./15_11_pcl_ransac_model_fitting -sf    # los inliers de la esfera
```

Se abre una ventana *3D Viewer* que se cierra con `q`.

### Qué mirar

Con `-f`:

```
Generated 500 points: 250 on the plane and 250 outliers
  True:   normal (0.577, 0.577, 0.577), d = 0.000
  RANSAC: normal (0.577, 0.577, 0.577), d = 0.000
Points within 0.01 of it: 259, 250 of the 250 of the plane and 9 outliers
```

Con `-sf`:

```
Generated 500 points: 400 on the sphere and 100 outliers
  True:   center (0.000, 0.000, 0.000), radius 1.000
  RANSAC: center (0.000, 0.000, 0.000), radius 1.000
Points within 0.01 of it: 404, 400 of the 400 of the sphere and 4 outliers
```

Sin opciones no se ajusta nada, y con `-s` tampoco:

```
Generated 500 points: 250 on the plane and 250 outliers
Nothing is fitted: use -f to fit the plane with RANSAC
```

- **Sin `-f`, el plano está rodeado de una nube de espurios**, y con `-f` solo quedan los puntos que están a menos de 0,01 de él. Lo mismo pasa con la esfera entre `-s` y `-sf`.
- **Las coordenadas van de −1 a 1**, y en la esfera x e y se toman dentro del disco unidad, para que la esfera de radio 1 tenga z en todos sus puntos.
- **RANSAC recupera el modelo exacto y todos sus puntos**, aunque en el plano la mitad de la nube sean espurios.
- **También acepta unos pocos espurios: 9 en el plano y 4 en la esfera.** Cayeron por azar a menos de 0,01 del modelo, y RANSAC no puede distinguirlos: solo mira la distancia.

### Cómo funciona

```cpp
pcl::SampleConsensusModelPlane<PointT>::Ptr model(
    new pcl::SampleConsensusModelPlane<PointT>(cloud));
pcl::RandomSampleConsensus<PointT> ransac(model);
ransac.setDistanceThreshold(double t);
ransac.computeModel();
ransac.getInliers(std::vector<int> & inliers);
ransac.getModelCoefficients(Eigen::VectorXf & coefficients);
```

- `setDistanceThreshold`: la tolerancia con la que un punto se considera del modelo (0,01 aquí). Es el parámetro crítico, y en datos reales se fija a partir del ruido del sensor y no a ojo: con un RGB-D a dos metros, un 2 % de 2 m son unos 4 cm, y pedir menos garantiza que el plano real no se detecte.
- Cambiar de modelo es cambiar de clase: `SampleConsensusModelSphere` para esferas, `...Cylinder` para cilindros, `...Line` para rectas. Cada uno necesita un número mínimo distinto de puntos por hipótesis: tres para un plano y cuatro para una esfera.
- `getInliers` devuelve los índices de los puntos que caen dentro de la tolerancia, y `pcl::copyPointCloud(*cloud, inliers, *final)` los copia a otra nube.
- `getModelCoefficients` devuelve el modelo: (a, b, c, d) para el plano ax + by + cz + d = 0, con la normal (a, b, c) de módulo 1, y el centro y el radio para la esfera. El signo de la normal es arbitrario, porque (a, b, c, d) y su opuesto son el mismo plano. El ejemplo lo cambia si hace falta para que apunte como la verdadera, (0,577, 0,577, 0,577), que es la de x + y + z = 0.
- Dentro de un *pipeline* se prefiere `pcl::SACSegmentation`, que envuelve lo mismo con la interfaz `setInputCloud()` / `segment()` del resto de la biblioteca y entrega además los coeficientes (a, b, c, d) del plano ([15_13](#15_13)).

### Para probar

1. Sube el umbral (`DISTANCE_THRESHOLD`) a 0,1 y bájalo a 0,001. ¿Cuántos espurios acepta en cada caso? ¿Siguen siendo exactos los coeficientes?
2. Añade a los puntos del plano un ruido de unas centésimas en z, como el de un sensor. ¿Cuántos recupera RANSAC con el umbral de 0,01? ¿Qué umbral pondrías?
3. Sube la proporción de espurios del plano al 80 % y al 95 %. ¿Hasta dónde encuentra RANSAC el plano?
4. Ajusta una esfera a los puntos del plano: en `main.cpp`, deja solo `-s` en la condición de `sphere` y ejecútalo con `-sf`. ¿Qué encuentra RANSAC?

<a id="15_12"></a>
## 15_12 · Registro incremental de varias nubes

Código: [`15_12_pcl_registration`](../../15_3d_and_point_clouds/15_12_pcl_registration/main.cpp)

Encadena el registro de una secuencia de capturas RGB-D para llevarlas todas al sistema de la primera: cada nube se alinea con la anterior con un ICP no lineal y la transformación se acumula. Por el camino aplica casi todo lo que el capítulo presenta: submuestreo con `VoxelGrid`, normales y curvatura, y una representación del punto en cuatro dimensiones, (x, y, z, curvatura), para que el emparejamiento tenga en cuenta la forma local y no solo la posición.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_12_pcl_registration
cd vision_examples/bin
./15_12_pcl_registration                            # data/pcl_data/room_scan_*.pcd
./15_12_pcl_registration a.pcd b.pcd c.pcd          # cualquier secuencia, en orden
```

Se abre una ventana partida en dos: a la izquierda, el origen (rojo) y el destino (verde) de cada pareja tal como llegan; a la derecha, la alineación iteración a iteración, coloreada por curvatura. **Hay que pulsar Intro en la ventana** para empezar cada pareja y otra vez para pasar a la siguiente. Cerrar la ventana o pulsar `q` termina el programa en cualquier momento. Cada pareja alineada se guarda en la carpeta actual como `result_00N.pcd` (ficheros que git ignora).

### Qué mirar

```
No files specified, using default pattern: /pcl_data/room_scan_*


=== Loading PCD Files ===
  Loading: ../../data/pcl_data/room_scan_1.pcd...  (249647 points)
  ...
Total files loaded: 5

Processing Pair 1 of 4
  Source: ../../data/pcl_data/room_scan_1.pcd (249647 points)
  Target: ../../data/pcl_data/room_scan_2.pcd (249931 points)
  - Downsampling clouds (leaf size: 0.05)... Done
    Source: 249647 - 5756 points
    Target: 249931 - 5649 points
  - Computing surface normals and curvature (K=30)... Done
  - Configuring ICP-NL algorithm...
    Transformation Epsilon: 1e-6
    Max Correspondence Distance: 0.1
  - Applying final transformation... Done

   Saved: result_001.pcd (499578 points)
...
   Saved: result_004.pcd (489550 points)

Registration Complete!
Total pairs processed: 4
```

- **El vóxel de 5 cm deja unos 5700 de los 250 000 puntos de cada captura.** El ICP trabaja sobre esas versiones reducidas, pero la transformación se aplica a las nubes completas.
- **Cada `result_00N.pcd` guarda una pareja, no el modelo entero**: entre 489 000 y 500 000 puntos, la suma de las dos capturas, ya en el sistema de la primera. El modelo es la unión de los cuatro ficheros.
- **El programa no imprime ningún error de alineación.** La calidad se juzga en la vista derecha, y sin cierre de bucle el error de cada pareja se arrastra a todas las siguientes.

### Cómo funciona

Cada pareja pasa por cuatro pasos:

1. `pcl::VoxelGrid` con hojas de 0,05 reduce las dos nubes.
2. `pcl::NormalEstimation` con los 30 vecinos más cercanos calcula la normal y la curvatura de cada punto, en nubes de `pcl::PointNormal`.
3. `MyPointRepresentation` hereda de `pcl::PointRepresentation` y le da al ICP cuatro coordenadas por punto, (x, y, z, curvatura), con `setPointRepresentation`.
4. `pcl::IterativeClosestPointNonLinear` alinea, con épsilon de transformación 10⁻⁶ y distancia máxima de correspondencia 0,1.

`IterativeClosestPointNonLinear` resuelve cada paso con Levenberg-Marquardt en lugar de con la solución cerrada de Kabsch. Es más lento por iteración y más estable cuando las correspondencias son ruidosas. El ejemplo lo ejecuta en 30 tandas de dos iteraciones (`setMaximumIterations(2)`), dibuja el estado tras cada tanda y, cuando la transformación deja de cambiar entre dos tandas, reduce la distancia máxima de correspondencia en 0,001: empezar tolerante e ir apretando. Las transformaciones de las tandas se acumulan en `Ti`.

El ICP alinea la nube i − 1 con la i, así que para llevar la i al sistema de la i − 1 se usa la inversa, `Ti.inverse()`. La transformación global se acumula con `GlobalTransform *= pairTransform`, y cada resultado se lleva al sistema de la primera nube antes de guardarlo. Ese es también el problema estructural del registro incremental: el error de cada pareja entra en `GlobalTransform` y la deriva crece sin límite a lo largo de la secuencia. Cerrar el bucle es lo que separa la odometría del SLAM.

### Para probar

1. Quita la curvatura de la representación (`nr_dimensions_ = 3`). ¿Se nota en la alineación de alguna pareja?
2. Cambia `IterativeClosestPointNonLinear` por `IterativeClosestPoint`. ¿Cambian el tiempo o el resultado?
3. Sube el lado del vóxel a 0,1. ¿Cuántos puntos quedan, y sigue saliendo bien la alineación?
4. Pasa las capturas en orden inverso. ¿En el sistema de cuál acaba el modelo?

<a id="15_13"></a>
## 15_13 · Segmentación de plano y agrupamiento

Código: [`15_13_pcl_plane_clustering`](../../15_3d_and_point_clouds/15_13_pcl_plane_clustering/main.cpp)

El *pipeline* de percepción 3D del libro, sobre una captura RGB-D real de una mesa con objetos encima: quita los puntos sin medida, submuestrea, extrae el plano dominante con RANSAC, lo separa y agrupa lo que queda en objetos, imprimiendo las cifras de cada paso. La figura del libro enseña los mismos pasos sobre una escena montada, y aquí las cifras salen de un sensor de verdad, con su ruido y sus huecos.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_13_pcl_plane_clustering
cd vision_examples/bin
./15_13_pcl_plane_clustering                 # tabletop_scene.pcd
./15_13_pcl_plane_clustering mi_escena.pcd   # cualquier captura
```

Se abre la ventana *3D perception pipeline*, con fondo blanco, el plano en gris claro y cada objeto de un color. Se cierra con `q`.

### Qué mirar

```
=== 3D perception pipeline ===
Loaded 307200 points, 241407 with a valid measurement
Voxel grid of 1 cm: 241407 -> 25248 points (10.4587 %)
Dominant plane: 22233 points (88.0585 % of the cloud)
  normal (-0.00531208, -0.820198, -0.572055)
Remaining after removing the plane: 3015 points
Clustering at 3 cm: 6 objects above 150 points
  object 1: 738 points
  object 2: 698 points
  object 3: 536 points
  object 4: 359 points
  object 5: 189 points
  object 6: 162 points
```

- **La mesa se lleva el 88 % de la nube.** Por eso este paso va antes que el agrupamiento: mientras está, todos los objetos quedan unidos a través de ella.
- **La normal apunta sobre todo hacia −Y**, que en el sistema de la cámara (Y hacia abajo) es hacia arriba: es la mesa, vista en diagonal, y no una pared.
- **El objeto más pequeño tiene 162 puntos, cerca del mínimo de 150.** Ese umbral es el que separa los objetos de las motas de ruido.
- **La salida es la misma en cada ejecución**: el RANSAC de PCL arranca siempre con la misma semilla.

### Cómo funciona

```cpp
pcl::VoxelGrid<PointT> voxel;
voxel.setInputCloud(cloud);
voxel.setLeafSize(float lx, float ly, float lz);
voxel.filter(pcl::PointCloud<PointT> & output);

pcl::SACSegmentation<PointT> seg;
seg.setModelType(pcl::SACMODEL_PLANE);
seg.setMethodType(pcl::SAC_RANSAC);
seg.setDistanceThreshold(double t);
seg.segment(pcl::PointIndices & inliers, pcl::ModelCoefficients & coefficients);

pcl::EuclideanClusterExtraction<PointT> ec;
ec.setClusterTolerance(double t);
ec.setMinClusterSize(int n);
ec.setMaxClusterSize(int n);
ec.extract(std::vector<pcl::PointIndices> & clusters);
```

- **Antes de nada**, `pcl::removeNaNFromPointCloud` quita los píxeles sin medida: un `NaN` envenena cada centroide y cada distancia en que participa.
- `setLeafSize`: el lado del vóxel, en metros (0,01). Los tres valores suelen ser iguales. Además de reducir los puntos, iguala la densidad entre lo cercano y lo lejano.
- `setDistanceThreshold`: la tolerancia del plano (0,015). El ejemplo pide además 500 hipótesis (`setMaxIterations`) y un reajuste final sobre los *inliers* (`setOptimizeCoefficients`).
- `coefficients`: los cuatro números (a, b, c, d) del plano ax + by + cz + d = 0. El vector (a, b, c) es la normal, y comprobar hacia dónde apunta es la manera de saber si el plano es el suelo o una pared.
- `pcl::ExtractIndices` separa las dos partes: con `setNegative(false)` se queda con el plano y con `setNegative(true)`, con todo lo demás, que es lo que alimenta al agrupamiento.
- `setClusterTolerance`: la distancia máxima entre puntos vecinos del mismo grupo (0,03). Decide si dos objetos que se tocan salen como uno o como dos.
- `setMinClusterSize` y `setMaxClusterSize`: descartan los grupos diminutos, que en una captura real son casi siempre ruido, y los enormes (150 y 100 000).
- `setSearchMethod`: el agrupamiento, igual que el ICP, necesita un `pcl::search::KdTree`, o la búsqueda de vecinos es cuadrática.

### Para probar

1. Cambia `CLUSTER_TOLERANCE` a 0,01 y a 0,1. ¿A partir de qué valor se funden dos objetos y por debajo de cuál se parte uno? ¿Qué relación tienen esos límites con el lado del vóxel?
2. Baja `MIN_CLUSTER` a 50 y a 100. ¿Cuántos objetos salen ahora?
3. Cambia `LEAF_SIZE` a 0,005 y a 0,02. ¿Qué pasa con el porcentaje del plano y con los objetos?
4. Llama otra vez a `seg.segment` sobre lo que queda tras quitar la mesa. ¿Qué segundo plano encuentra?

<a id="15_14"></a>
## 15_14 · Reconocimiento de objetos por correspondencias

Código: [`15_14_pcl_correspondence`](../../15_3d_and_point_clouds/15_14_pcl_correspondence/main.cpp)

Localiza un objeto conocido (un cartón de leche, `milk_carton.pcd`) dentro de una escena (`tabletop_scene.pcd`), con su pose completa de seis grados de libertad. Es el análogo tridimensional del emparejamiento del capítulo 13: puntos clave por muestreo uniforme, un descriptor SHOT para cada uno, emparejamiento por vecino más cercano en el espacio de descriptores y agrupamiento de las correspondencias geométricamente consistentes.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 15_14_pcl_correspondence
cd vision_examples/bin
./15_14_pcl_correspondence                         # milk_carton.pcd en la escena, con Hough3D
./15_14_pcl_correspondence --algorithm GC          # consistencia geométrica
./15_14_pcl_correspondence modelo.pcd escena.pcd -k -c --descr_rad 0.03
```

`-k` y `-c` arrancan con los puntos clave y las correspondencias a la vista, y `-r` escala todos los radios por la resolución del modelo. `--model_ss`, `--scene_ss`, `--rf_rad`, `--descr_rad`, `--cg_size` y `--cg_thresh` cambian los parámetros (el valor va separado por un espacio). Se abre una ventana con la escena y cada instancia encontrada en rojo. `k` muestra u oculta los puntos clave (azules) y `c`, las correspondencias (líneas verdes hacia una copia del modelo desplazada a un lado). `q` termina.

### Qué mirar

```
  Model: ../../data/pcl_data/milk_carton.pcd (12575 points)
  Scene: ../../data/pcl_data/tabletop_scene.pcd (307200 points)
...
Extracting keypoints via uniform sampling...
  Model keypoints: 686 / 12575
  Scene keypoints: 3747 / 307200

Computing SHOT352 descriptors... Done

Finding correspondences with KdTree... 1798 found

Performing correspondence grouping...
  Algorithm: Hough3D
...
=== Recognition Results ===
Model instances found: 1

Instance 1:
  Correspondences: 17

      |  0.969 -0.112  0.219 |
  R = |  0.108  0.994  0.031 |
      | -0.221 -0.006  0.975 |

  t = < -0.157, 0.218, -0.042 >
```

Con `--algorithm GC`:

```
Model instances found: 2

Instance 1:
  Correspondences: 31
...
  t = < -0.146, 0.214, -0.042 >

Instance 2:
  Correspondences: 5

      |  0.134 -0.829 -0.543 |
  R = | -0.699  0.310 -0.645 |
      |  0.703  0.465 -0.538 |

  t = < -0.306, -0.412, -1.069 >
```

- **De 1798 correspondencias, solo 17 sobreviven al agrupamiento.** Casi todas son falsas, y el agrupamiento es el filtro: solo se queda con las que concuerdan en una misma pose.
- **Los dos algoritmos coinciden en la primera instancia**, con poses casi iguales (t = (−0,157, 0,218, −0,042) frente a (−0,146, 0,214, −0,042)).
- **GC encuentra una segunda instancia con solo cinco correspondencias** y una pose sin relación con la primera. Cada grupo consistente da una hipótesis independiente, y así se detectan varias instancias, pero también se cuelan hipótesis débiles.

### Cómo funciona

Los pasos y sus parámetros:

- **Normales**: `pcl::NormalEstimationOMP` con los 10 vecinos más cercanos, en paralelo.
- **Puntos clave**: `pcl::UniformSampling` con radio `model_ss` (0,01) en el modelo y `scene_ss` (0,03) en la escena, más grueso porque la escena es mucho mayor.
- **Descriptores**: `pcl::SHOTEstimationOMP`, un histograma de orientaciones de 352 valores calculado en un sistema de referencia local, con radio `descr_rad` (0,02). Debe abarcar geometría suficiente para ser distintivo y no tanta que incluya el fondo. Es el parámetro que más afecta al resultado.
- **Emparejamiento**: un `pcl::KdTreeFLANN` sobre los descriptores del modelo busca, para cada descriptor de la escena, el más cercano, y se acepta si la distancia al cuadrado es menor que 0,25.
- **Agrupamiento**: `pcl::Hough3DGrouping` vota en un acumulador tridimensional de celdas de lado `cg_size` (0,01), igual que la transformada de Hough, y necesita un sistema de referencia por punto clave, que calcula `pcl::BOARDLocalReferenceFrameEstimation` con radio `rf_rad` (0,015). `pcl::GeometricConsistencyGrouping` acepta grupos de correspondencias cuyas distancias mutuas concuerdan. `cg_thresh` (5) es el mínimo de votos en Hough3D; en GC el grupo debe superarlo, pero el refinado final puede dejar menos.

`recognize()` devuelve una transformación 4 × 4 y las correspondencias de cada instancia.

### Para probar

1. Sube `--cg_thresh` a 8 con `--algorithm GC`. ¿Sigue apareciendo la segunda instancia?
2. Cambia `--descr_rad` a 0,01 y a 0,04. ¿Cuántas correspondencias quedan, y se sigue encontrando el cartón?
3. Ejecuta con `-r`. ¿Qué resolución tiene el modelo y qué radios resultan?
4. Baja el umbral de emparejamiento de 0,25 a 0,1. ¿Qué le pasa al número de correspondencias y al de instancias?

---

[Índice de guías](README.md) · [English version](../en/15_3d_and_point_clouds.md)
