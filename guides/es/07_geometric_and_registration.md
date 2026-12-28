# Capítulo 7 · Transformaciones geométricas y registro

[English version](../en/07_geometric_and_registration.md) · [Índice de guiones](README.md)

Guion de prácticas del capítulo 7 del libro. Cada apartado corresponde a un ejemplo del directorio [`07_geometric_and_registration`](../../07_geometric_and_registration/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [07_01](#07_01) | Traslada, gira, cambia de tamaño y deforma una imagen con transformaciones afines | *Transformadas elementales*, *Interpolación* |
| [07_02](#07_02) | Rectifica la vista oblicua de un tablero con una homografía y compara con el intento afín | *Homografía* |

<a id="07_01"></a>
## 07_01 · Transformaciones afines

Código: [`07_01_affine_transforms`](../../07_geometric_and_registration/07_01_affine_transforms/main.cpp)

Aplica a la misma imagen una traslación de (100, 100) píxeles con la matriz escrita a mano, una rotación de −50° alrededor del centro con factor de escala 0,6, una ampliación × 2 con dos interpolaciones, una reducción a la mitad y una deformación afín general fijada por tres pares de puntos, a la que después suma la misma rotación.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 07_01_affine_transforms   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./07_01_affine_transforms                  # starry_night.png
./07_01_affine_transforms mi_foto.jpg      # cualquier imagen en color
```

Se abren ocho ventanas: *Original*, *Translation*, *Rotation*, las dos ampliaciones (*Resize x2 (INTER_LINEAR)* y *Resize x2 (INTER_CUBIC)*), la reducción (*Resize /2 (INTER_AREA)*), *Affine Warp (Deformation)* y *Warp + Rotate*. Cualquier tecla las cierra. Todo se calcula a resolución completa, pero la copia que va a pantalla se reduce hasta que su lado mayor mide 800 píxeles, para que las ventanas quepan.

### Qué mirar

```
=== Geometric Transformations Demo ===
Image loaded: 1405x1120 pixels

=== Translation ===
Shifting image by (100, 100) pixels

=== Rotation ===
Rotating -50 degrees with 0.6x scale

=== Resize ===
Upscale x2 using INTER_LINEAR: 1405x1120 -> 2810x2240
Downscale /2 using INTER_AREA: 1405x1120 -> 702x560

=== Affine Warp (General Deformation) ===
Applying general affine transformation + rotation

Press any key to exit...
```

- **La salida no crece con la transformación.** La traslación y la rotación devuelven una imagen del mismo tamaño que la original: lo que se sale del lienzo se pierde, y lo que queda sin origen (la franja superior e izquierda de *Translation*, el marco que rodea la imagen girada en *Rotation*) se rellena de negro.
- **El ángulo negativo gira en sentido horario.** En `cv::getRotationMatrix2D` un ángulo positivo gira en sentido antihorario en pantalla, así que −50° gira la imagen hacia la derecha.
- **La reducción trunca.** 1405 columnas entre 2 dan 702 y no 702,5: el tamaño explícito es entero, de modo que el factor real queda un poco por debajo de 0,5.
- **Las dos ampliaciones apenas se distinguen en pantalla.** Las imágenes de 2810 × 2240 se muestran reducidas a 800 píxeles de lado, y esa reducción borra casi toda la diferencia entre la interpolación bilineal y la bicúbica. Para verla hay que mirar un recorte a tamaño real (ejercicio 3).

### Cómo funciona

La traslación, la rotación y la deformación terminan en la misma llamada:

```cpp
void cv::warpAffine(cv::InputArray src, cv::OutputArray dst,
                    cv::InputArray M, cv::Size dsize,
                    int flags = cv::INTER_LINEAR,
                    int borderMode = cv::BORDER_CONSTANT,
                    const cv::Scalar & borderValue = cv::Scalar());
```

- `M`: la matriz de 2 × 3 de la transformación. Es la forma homogénea del libro sin su tercera fila: en una transformación afín siempre vale (0, 0, 1), así que OpenCV la omite. Las matrices de 3 × 3 se reservan para la perspectiva ([07_02](#07_02)).
- `dsize`: tamaño de la imagen de salida. No se deduce de la transformación, de modo que si el resultado se sale del lienzo, se recorta. El ejemplo pasa siempre `src.size()`.
- `flags`: el método de interpolación, que es el que decide la calidad del resultado. Aquí, `cv::INTER_LINEAR` en todas las llamadas.
- `borderMode` y `borderValue`: qué poner en los píxeles de salida cuyo origen cae fuera de la imagen. Por defecto, un valor constante igual a cero: el negro de los bordes.

La matriz de la traslación se escribe a mano con la lista de inicialización de `cv::Mat_`, que deja ver su estructura:

```cpp
cv::Mat trans_mat = (cv::Mat_<float>(2, 3) <<
  1, 0, 100,
  0, 1, 100);
```

La de la rotación no se escribe a mano, y los cambios de tamaño ni siquiera pasan por una matriz. Para las dos cosas hay función propia:

```cpp
cv::Mat cv::getRotationMatrix2D(cv::Point2f center, double angle, double scale);
void cv::resize(cv::InputArray src, cv::OutputArray dst,
                cv::Size dsize, double fx = 0, double fy = 0,
                int interpolation = cv::INTER_LINEAR);
```

En `cv::getRotationMatrix2D`:

- `center` y `scale`: el centro de giro (aquí, el de la imagen) y el factor de escala (0,6).
- `angle`: el ángulo en grados. Su convenio es el contrario del de la matriz de rotación del libro: positivo gira en sentido antihorario en pantalla, porque construye la traspuesta de *R*, que equivale a girar −θ.

En `cv::resize`:

- `dsize`, `fx` y `fy`: dos formas de indicar el destino, que conviene no mezclar. O se pasa un `cv::Size()` vacío y los factores (la ampliación, `fx = fy = 2`), o se pasa el tamaño explícito y los factores se dejan a cero (la reducción, `cv::Size(src.cols / 2, src.rows / 2)`).
- `interpolation`: el ejemplo amplía × 2 con `cv::INTER_LINEAR` y con `cv::INTER_CUBIC` para comparar, y reduce a la mitad con `cv::INTER_AREA`, que promedia los píxeles de origen que caen en cada píxel de destino y es la indicada para reducir.

La deformación general sale de `cv::getAffineTransform`, que deduce la matriz de **tres** pares de puntos, los mismos tres que fijan los seis grados de libertad del modelo:

```cpp
cv::Mat cv::getAffineTransform(const cv::Point2f src[], const cv::Point2f dst[]);
```

El ejemplo lleva tres esquinas de la imagen (superior izquierda, superior derecha e inferior izquierda) a tres puntos interiores, y la cuarta esquina va donde la mandan las otras tres. Después gira el resultado con la misma matriz de rotación de antes: dos transformaciones afines seguidas siguen siendo una afín.

Conviene distinguir dos operaciones que usan la misma matriz. `cv::warpAffine` transforma una **imagen** y necesita interpolar, porque los píxeles de destino caen en posiciones fraccionarias del origen. Cuando lo que hay que transformar es una **lista de puntos**, por ejemplo las esquinas detectadas de un objeto, no hay nada que interpolar: basta multiplicar cada punto por la matriz, y de eso se encarga `cv::transform` con la misma `M` de 2 × 3 (`cv::perspectiveTransform` es su equivalente para las de 3 × 3). El ejemplo [07_02](#07_02) usa `cv::transform` para ver adónde va a parar una esquina.

### Para probar

1. Pasa `cv::BORDER_REFLECT` como `borderMode` en la traslación. ¿Con qué se rellena ahora la franja que antes salía negra?
2. Pon `ROTATION_SCALE` a 1,0. ¿Qué parte de la imagen se pierde? ¿Cómo calcularías un `dsize` y una corrección de la última columna de `rot_mat` para que la imagen girada quepa entera?
3. Recorta una zona de 100 × 100 píxeles, amplíala × 8 con `cv::INTER_NEAREST`, `cv::INTER_LINEAR` y `cv::INTER_CUBIC`, y muéstrala con `cv::imshow` sin pasar por `showFit`. ¿Cuál deja bloques, y cuál halos junto a los bordes?
4. Completa con la fila (0, 0, 1) las matrices de la deformación y de la rotación, multiplícalas y aplica el producto con una sola llamada. ¿Sale lo mismo que en *Warp + Rotate*? ¿En qué orden hay que multiplicarlas?
5. Ejecútalo sobre `../../data/test_chart.png`, la carta de prueba del libro, y mira los *chirps* (fila 4, columna 3 de la carta), cuya frecuencia crece a lo largo de la casilla, en la reducción a la mitad. ¿A partir de qué punto aparece el *aliasing* con cada interpolación?

<a id="07_02"></a>
## 07_02 · Corrección de perspectiva

Código: [`07_02_perspective_correction`](../../07_geometric_and_registration/07_02_perspective_correction/main.cpp)

Rectifica la fotografía de un tablero de ajedrez tomada en escorzo, de modo que sus casillas vuelvan a ser cuadradas. Empareja las cuatro esquinas de la cuadrícula con las de un rectángulo, obtiene la homografía y la aplica. Después intenta lo mismo con una transformación afín de tres puntos y mide cuánto se equivoca en el cuarto.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 07_02_perspective_correction   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./07_02_perspective_correction                 # left12.jpg
./07_02_perspective_correction otra.jpg        # otra imagen: hay que cambiar las esquinas en el código
```

Las cuatro esquinas no se eligen con el ratón: se midieron una vez con `cv::findChessboardCorners` (ver `14_01_camera_calibration`) y están escritas en el código para `left12.jpg`. Con otra imagen el programa corre, pero rectifica el cuadrilátero equivocado. Se abren tres ventanas: *Original with selected corners* (el cuadrilátero en rojo, con las esquinas numeradas del 1 al 4), *Perspective corrected (4 points)* y *Affine attempt (3 points)*. Cualquier tecla las cierra.

### Qué mirar

```
=== Perspective Correction Demo ===
Image loaded: 640x480 pixels
The four corners are hardcoded for data/stereo_chessboard/left12.jpg; with another image they must be updated

=== Homography ===
[1.740210935100934, 0.1533600231339299, -408.2994779175301;
 0.1167602830215813, 2.062765347811754, -195.6980461670232;
 0.0002405664713552164, 0.0009730999364052913, 1]
Note the last row: it is not (0, 0, 1), so this transformation is not affine

=== Affine attempt (3 points) ===
Fourth corner lands at [372.796, 483.124] instead of [290, 464], an error of 84.9755 px

Press any key to exit...
```

- **La última fila no es (0, 0, 1).** Sus dos primeros términos son pequeños, pero se multiplican por coordenadas de cientos de píxeles, de modo que la tercera coordenada homogénea cambia de un punto a otro. Esa división, distinta en cada píxel, es la que deja converger las rectas paralelas.
- **El último elemento vale exactamente 1.** La homografía está definida salvo un factor de escala, y `cv::getPerspectiveTransform` lo fija así. Quedan ocho incógnitas para las ocho ecuaciones de las cuatro correspondencias.
- **En la vista rectificada las casillas son cuadradas.** La salida mide 290 × 464 píxeles, 5 × 8 casillas de 58 píxeles, la misma proporción que la cuadrícula interior del tablero.
- **La afín falla en el cuarto punto.** Fijada por tres esquinas, la cuarta va a parar a 84,9755 píxeles de su sitio, fuera incluso de la imagen de salida. En *Affine attempt (3 points)* el tablero sigue torcido y las casillas no son cuadradas.

### Cómo funciona

La homografía sale de cuatro pares de puntos:

```cpp
cv::Mat cv::getPerspectiveTransform(cv::InputArray src, cv::InputArray dst,
                                    int solveMethod = cv::DECOMP_LU);
```

- `src`, `dst`: los cuatro puntos de partida y sus cuatro correspondientes en el destino, en el mismo orden (aquí, superior izquierda, superior derecha, inferior derecha e inferior izquierda). Cuatro, y no tres, porque la homografía tiene ocho grados de libertad.
- `solveMethod`: cómo se resuelve el sistema lineal. Con cuatro puntos el sistema está determinado y no hay nada que ajustar.
- Devuelve la matriz de 3 × 3 de tipo `CV_64F`. Si hay más de cuatro correspondencias, quizá con errores, la función es `cv::findHomography` con RANSAC, que usa `13_05_ransac_matching`.

La matriz se aplica con:

```cpp
void cv::warpPerspective(cv::InputArray src, cv::OutputArray dst,
                         cv::InputArray M, cv::Size dsize,
                         int flags = cv::INTER_LINEAR,
                         int borderMode = cv::BORDER_CONSTANT,
                         const cv::Scalar & borderValue = cv::Scalar());
```

Los parámetros son los de `cv::warpAffine` ([07_01](#07_01)), con `M` de 3 × 3. `dsize` es aquí el tamaño del rectángulo de destino (290 × 464), y recorta la salida justo al tablero. Como `cv::warpAffine`, recorre los píxeles de **salida** y busca de dónde viene cada uno en la entrada (correspondencia inversa), interpolando las posiciones fraccionarias.

Para comparar, el ejemplo ajusta una afín con `cv::getAffineTransform` usando las esquinas 1, 2 y 4, y lleva la esquina 3 con `cv::transform` para ver dónde cae. Ese hueco es la perspectiva que una afín no puede representar.

### Para probar

1. Intercambia dos esquinas consecutivas en `GRID_CORNERS`. ¿Qué le pasa a la imagen rectificada?
2. Cambia `OUTPUT_HEIGHT` a `5 * CELL_SIZE`, para que la salida sea cuadrada. ¿Siguen siendo cuadradas las casillas? ¿Qué dice eso de la homografía?
3. Desplaza una de las esquinas cinco píxeles y compara la matriz y la vista rectificada con las originales. ¿Cambiaría más el resultado si el cuadrilátero fuese una sola casilla?
4. Añade un `cv::setMouseCallback` que recoja cuatro clics y úsalos en lugar de `GRID_CORNERS`. ¿Rectifica igual de bien `left01.jpg` con las esquinas marcadas a mano?

---

[Índice de guiones](README.md) · [English version](../en/07_geometric_and_registration.md)
