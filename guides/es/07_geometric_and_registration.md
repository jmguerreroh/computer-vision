<!-- source_digest: 6d107da8fb4a -->
# Capítulo 7 · Transformaciones geométricas y registro

[English version](../en/07_geometric_and_registration.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 7 del libro. Cada apartado corresponde a un ejemplo del directorio [`07_geometric_and_registration`](../../07_geometric_and_registration/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [07_01](#07_01) | Amplía un recorte y reduce unos anillos con cada método de interpolación, y mide lo que hace cada uno | *Interpolación* |
| [07_02](#07_02) | Traslada, gira y deforma una imagen con transformaciones afines | *Transformadas elementales* |
| [07_03](#07_03) | Rectifica la vista oblicua de un tablero con una homografía y compara con el intento afín | *Homografía* |

<a id="07_01"></a>
## 07_01 · Interpolación

Código: [`07_01_interpolation`](../../07_geometric_and_registration/07_01_interpolation/main.cpp)

Compara los métodos de interpolación de `cv::resize` en las dos situaciones en que importan. Primero amplía × 10 un recorte de 34 × 34 píxeles con el vecino más próximo, la bilineal y la bicúbica, y comprueba cuál se sale del rango de valores del recorte. Después reduce a 1/8 los anillos de la carta de prueba, copiando un píxel de cada bloque de 8 × 8 y promediando el área, para ver aparecer el *aliasing*.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 07_01_interpolation   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./07_01_interpolation                               # fruits.jpg y los anillos de test_chart.png
./07_01_interpolation --x=20 --y=150                # otra zona de la misma fotografía
./07_01_interpolation mi_foto.jpg --x=200 --y=120   # una zona de cualquier imagen en color
```

Se abren tres ventanas: *Photo and crop*, con el recorte marcado en rojo; *Enlarged x10*, con las tres ampliaciones; y *Shrunk to 1/8*, con los anillos y sus dos reducciones. Cualquier tecla las cierra.

### Qué mirar

```
Enlarging x10: 34x34 -> 340x340
                     min     max
  crop               0.0   235.0
  INTER_NEAREST      0.0   235.0
  INTER_LINEAR       0.1   233.7
  INTER_CUBIC      -25.7   243.7

Shrinking to 1/8: 248x248 -> 31x31
                    mean   sigma
  rings            127.0    90.1
  INTER_NEAREST    120.8    89.4
  INTER_AREA       127.0    16.5

Press any key to exit...
```

- **Solo la cúbica se sale del rango.** El recorte va de 0 a 235, y la cúbica devuelve valores de −25,7 a 243,7. El vecino más próximo copia píxeles y la bilineal los promedia con pesos positivos, así que ninguno puede dar un valor que no esté entre los de partida. Los pesos exteriores de la cúbica son negativos, y junto a un borde contrastado se pasa de largo: es la sobreoscilación del libro.
- **Cada método deja su artefacto.** En *Enlarged x10*, el vecino más próximo deja bloques de 10 × 10, la bilineal los emborrona y la cúbica da bordes más nítidos, con un halo oscuro alrededor de los brillos. Ninguno añade detalle: los tres reparten los mismos 1156 píxeles.
- **El vecino más próximo inventa un dibujo.** Los anillos de *Shrunk to 1/8* se convierten en una cuadrícula de discos que no existe en la imagen, y con el mismo contraste que el original (una desviación de 89,4 frente a 90,1). Nada en el resultado avisa de que es falso.
- **Promediar el área lo evita.** Con `cv::INTER_AREA` solo quedan los anillos centrales, que son los que caben en 31 × 31 píxeles. Los demás se funden en gris: la desviación baja a 16,5 y la media, 127,0, se conserva.

### Cómo funciona

Las dos partes usan la misma función:

```cpp
void cv::resize(cv::InputArray src, cv::OutputArray dst,
                cv::Size dsize, double fx = 0, double fy = 0,
                int interpolation = cv::INTER_LINEAR);
```

- `dsize`, `fx` y `fy`: dos formas de indicar el destino, que conviene no mezclar. O se pasa un `cv::Size()` vacío y los factores (la ampliación, `fx = fy = 10`), o se pasa el tamaño explícito y los factores se dejan a cero (la reducción, 31 × 31).
- `interpolation`: el método. Para ampliar se usan `cv::INTER_NEAREST`, `cv::INTER_LINEAR` o `cv::INTER_CUBIC`, que consultan 1, 4 y 16 píxeles. Para reducir, `cv::INTER_AREA`, que promedia todos los píxeles de origen que caen en cada píxel de destino.

La ampliación se calcula **en coma flotante**. Con una imagen de 8 bits, `cv::resize` satura el resultado a [0, 255] antes de devolverlo, y lo que la cúbica se sale por debajo de 0 se perdería sin dejar rastro. El ejemplo convierte el recorte a `CV_32F`, amplía, imprime el mínimo y el máximo y solo entonces vuelve a `CV_8U` para mostrarlo. `printRange` llama a `cv::minMaxLoc`, que trabaja con un solo canal: `reshape(1)` pone los tres canales en uno sin copiar los datos, de modo que el rango es el de los tres juntos.

Los anillos salen de la carta de prueba del libro con `cv::Rect(260, 4, 248, 248)`. Su frecuencia crece con el radio, así que la misma imagen tiene detalle que cabe en la nueva resolución, cerca del centro, y detalle que no. Las dos reducciones se amplían × 8 con `cv::INTER_NEAREST` para verlas: cada píxel de la imagen pequeña queda como un cuadrado liso, y ningún otro suavizado se mezcla con el resultado.

### Para probar

1. Lleva el recorte a la cáscara del plátano (`--x=20 --y=150`), que es casi lisa. ¿Cuánto se sale ahora la cúbica del rango, y por qué?
2. Quita la conversión a `CV_32F` de `enlarge`. ¿Qué mínimo y qué máximo imprime la cúbica? ¿Dónde han ido a parar los valores que faltan?
3. Añade `cv::INTER_LINEAR` y `cv::INTER_CUBIC` a la lista de `shrink`. ¿Se parecen más al vecino más próximo o al promedio del área? Relaciónalo con los píxeles que consulta cada una.
4. Suaviza los anillos con `cv::blur` de 8 × 8 y reduce después con `cv::INTER_NEAREST`. ¿Aparece la cuadrícula de discos?

<a id="07_02"></a>
## 07_02 · Transformaciones afines

Código: [`07_02_affine_transforms`](../../07_geometric_and_registration/07_02_affine_transforms/main.cpp)

Aplica a la misma imagen una traslación de (100, 100) píxeles con la matriz escrita a mano, una rotación de −50° alrededor del centro con factor de escala 0,6 y una deformación afín general fijada por tres pares de puntos, a la que después suma la misma rotación.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 07_02_affine_transforms   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./07_02_affine_transforms                  # starry_night.png
./07_02_affine_transforms mi_foto.jpg      # cualquier imagen en color
```

Se abren cinco ventanas: *Original*, *Translation*, *Rotation*, *Affine Warp (Deformation)* y *Warp + Rotate*. Cualquier tecla las cierra. Todo se calcula a resolución completa, pero la copia que va a pantalla se reduce hasta que su lado mayor mide 800 píxeles, para que las ventanas quepan.

### Qué mirar

```
=== Geometric Transformations Demo ===
Image loaded: 1405x1120 pixels

=== Translation ===
Shifting image by (100, 100) pixels

=== Rotation ===
Rotating -50 degrees with 0.6x scale

=== Affine Warp (General Deformation) ===
Applying general affine transformation + rotation

Press any key to exit...
```

- **La salida no crece con la transformación.** La traslación y la rotación devuelven una imagen del mismo tamaño que la original: lo que se sale del lienzo se pierde, y lo que queda sin origen (la franja superior e izquierda de *Translation*, el marco que rodea la imagen girada en *Rotation*) se rellena de negro.
- **El ángulo negativo gira en sentido horario.** En `cv::getRotationMatrix2D` un ángulo positivo gira en sentido antihorario en pantalla, así que −50° gira la imagen hacia la derecha.

### Cómo funciona

La traslación, la rotación y la deformación terminan en la misma llamada:

```cpp
void cv::warpAffine(cv::InputArray src, cv::OutputArray dst,
                    cv::InputArray M, cv::Size dsize,
                    int flags = cv::INTER_LINEAR,
                    int borderMode = cv::BORDER_CONSTANT,
                    const cv::Scalar & borderValue = cv::Scalar());
```

- `M`: la matriz de 2 × 3 de la transformación. Es la forma homogénea del libro sin su tercera fila: en una transformación afín siempre vale (0, 0, 1), así que OpenCV la omite. Las matrices de 3 × 3 se reservan para la perspectiva ([07_03](#07_03)).
- `dsize`: tamaño de la imagen de salida. No se deduce de la transformación, de modo que si el resultado se sale del lienzo, se recorta. El ejemplo pasa siempre `src.size()`.
- `flags`: el método de interpolación, que es el que decide la calidad del resultado ([07_01](#07_01)). Aquí, `cv::INTER_LINEAR` en todas las llamadas.
- `borderMode` y `borderValue`: qué poner en los píxeles de salida cuyo origen cae fuera de la imagen. Por defecto, un valor constante igual a cero: el negro de los bordes.

La matriz de la traslación se escribe a mano con la lista de inicialización de `cv::Mat_`, que deja ver su estructura:

```cpp
cv::Mat trans_mat = (cv::Mat_<float>(2, 3) <<
  1, 0, 100,
  0, 1, 100);
```

La de la rotación no se escribe a mano, porque tiene función propia:

```cpp
cv::Mat cv::getRotationMatrix2D(cv::Point2f center, double angle, double scale);
```

- `center` y `scale`: el centro de giro (aquí, el de la imagen) y el factor de escala (0,6).
- `angle`: el ángulo en grados. Su convenio es el contrario del de la matriz de rotación del libro: positivo gira en sentido antihorario en pantalla, porque construye la traspuesta de *R*, que equivale a girar −θ.

La deformación general sale de `cv::getAffineTransform`, que deduce la matriz de **tres** pares de puntos, los mismos tres que fijan los seis grados de libertad del modelo:

```cpp
cv::Mat cv::getAffineTransform(const cv::Point2f src[], const cv::Point2f dst[]);
```

El ejemplo lleva tres esquinas de la imagen (superior izquierda, superior derecha e inferior izquierda) a otros tres puntos del lienzo, y la cuarta esquina va donde la mandan las otras tres. Después gira el resultado con la misma matriz de rotación de antes: dos transformaciones afines seguidas siguen siendo una afín.

Conviene distinguir dos operaciones que usan la misma matriz. `cv::warpAffine` transforma una **imagen** y necesita interpolar, porque los píxeles de destino caen en posiciones fraccionarias del origen. Cuando lo que hay que transformar es una **lista de puntos**, por ejemplo las esquinas detectadas de un objeto, no hay nada que interpolar: basta multiplicar cada punto por la matriz, y de eso se encarga `cv::transform` con la misma `M` de 2 × 3 (`cv::perspectiveTransform` es su equivalente para las de 3 × 3). El ejemplo [07_03](#07_03) usa `cv::transform` para ver adónde va a parar una esquina.

### Para probar

1. Pasa `cv::BORDER_REFLECT` como `borderMode` en la traslación. ¿Con qué se rellena ahora la franja que antes salía negra?
2. Pon `ROTATION_SCALE` a 1,0. ¿Qué parte de la imagen se pierde? ¿Cómo calcularías un `dsize` y una corrección de la última columna de `rot_mat` para que la imagen girada quepa entera?
3. Completa con la fila (0, 0, 1) las matrices de la deformación y de la rotación, multiplícalas y aplica el producto con una sola llamada. ¿Sale lo mismo que en *Warp + Rotate*? ¿En qué orden hay que multiplicarlas?

<a id="07_03"></a>
## 07_03 · Corrección de perspectiva

Código: [`07_03_perspective_correction`](../../07_geometric_and_registration/07_03_perspective_correction/main.cpp)

Rectifica la fotografía de un tablero de ajedrez tomada en escorzo, de modo que sus casillas vuelvan a ser cuadradas. Empareja las cuatro esquinas de la cuadrícula con las de un rectángulo, obtiene la homografía y la aplica. Después intenta lo mismo con una transformación afín de tres puntos y mide cuánto se equivoca en el cuarto.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 07_03_perspective_correction   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./07_03_perspective_correction                 # left12.jpg
./07_03_perspective_correction otra.jpg        # otra imagen: hay que cambiar las esquinas en el código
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
- **En la vista rectificada las casillas son cuadradas.** La salida mide 290 × 464 píxeles, 5 × 8 casillas de 58 píxeles, la misma proporción que la cuadrícula interior del tablero. Si te fijas, algunos bordes se curvan unos píxeles: es la distorsión de la lente, que ninguna homografía puede quitar y que se corrige en [14_01](14_camera_calibration.md#14_01).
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

Los parámetros son los de `cv::warpAffine` ([07_02](#07_02)), con `M` de 3 × 3. `dsize` es aquí el tamaño del rectángulo de destino (290 × 464), y recorta la salida justo al tablero. Como `cv::warpAffine`, recorre los píxeles de **salida** y busca de dónde viene cada uno en la entrada (mapeo inverso), interpolando las posiciones fraccionarias.

Para comparar, el ejemplo ajusta una afín con `cv::getAffineTransform` usando las esquinas 1, 2 y 4, y lleva la esquina 3 con `cv::transform` para ver dónde cae. Ese hueco es la perspectiva que una afín no puede representar.

### Para probar

1. Intercambia dos esquinas consecutivas en `GRID_CORNERS`. ¿Qué le pasa a la imagen rectificada?
2. Cambia `OUTPUT_HEIGHT` a `5 * CELL_SIZE`, para que la salida sea cuadrada. ¿Siguen siendo cuadradas las casillas? ¿Qué dice eso de la homografía?
3. Desplaza una de las esquinas cinco píxeles y compara la matriz y la vista rectificada con las originales. ¿Cambiaría más el resultado si el cuadrilátero fuese una sola casilla?
4. Añade un `cv::setMouseCallback` que recoja cuatro clics y úsalos en lugar de `GRID_CORNERS`. ¿Rectifica igual de bien `left01.jpg` con las esquinas marcadas a mano?

---

[Índice de guías](README.md) · [English version](../en/07_geometric_and_registration.md)
