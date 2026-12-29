# Capítulo 12 · Descriptores de región

[English version](../en/12_region_descriptors.md) · [Índice de guiones](README.md)

Guion de prácticas del capítulo 12 del libro. Cada apartado corresponde a un ejemplo del directorio [`12_region_descriptors`](../../12_region_descriptors/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [12_01](#12_01) | Calcula la envolvente convexa, la solidez y los defectos de convexidad de una silueta | *Envolvente convexa y solidez* |
| [12_02](#12_02) | Describe tres texturas con su histograma, su matriz de co-ocurrencia y sus patrones binarios locales | *Textura* |
| [12_03](#12_03) | Extrae contornos con Canny y calcula sus momentos, su centroide, su área y su perímetro | *Momentos e invariantes de Hu* |
| [12_04](#12_04) | Comprueba la invarianza de los siete momentos de Hu y compara cuatro figuras con `cv::matchShapes` | *Momentos e invariantes de Hu* |

<a id="12_01"></a>
## 12_01 · Envolvente convexa y defectos

Código: [`12_01_convex_hull`](../../12_region_descriptors/12_01_convex_hull/main.cpp)

Binariza la silueta de un caballo con Otsu, toma su contorno exterior más grande, calcula su envolvente convexa y su solidez, y busca los defectos de convexidad, de los que se queda solo con los que superan una profundidad mínima. El caballo es fuertemente no convexo por las patas, el cuello y la cola.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_01_convex_hull   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_01_convex_hull                        # horse.png, profundidad mínima de 10 píxeles
./12_01_convex_hull --depth=5              # otra profundidad mínima
./12_01_convex_hull mi_silueta.png         # una región clara sobre fondo oscuro
```

Se abre una ventana, *Convex hull and convexity defects*, con la región en gris oscuro sobre negro, la envolvente en rojo y, para cada defecto que supera el umbral, las líneas naranjas que unen su entrada y su salida con el punto más profundo, marcado en verde. Cualquier tecla la cierra.

### Qué mirar

```
Region
  contour points        1695
  area                  29059.50 px
  convex hull area      56919.00 px
  hull vertices         27
  perimeter             1893.41 px
  solidity              0.5105   (area / hull area)

Convexity defects deeper than 10.0 px
  depth   38.06 px   farthest point (188, 73)
  depth   77.80 px   farthest point (51, 82)
  depth  120.34 px   farthest point (111, 136)
  depth   53.52 px   farthest point (268, 58)

  4 defect(s) kept, 18 discarded as contour noise.
  The discarded ones are shallower than the threshold: most are the
  sub-pixel steps every digital contour has, the rest small dents
  that this threshold treats as noise (try --depth).
```

- **Una solidez de 0.5105**: al caballo le falta casi la mitad de su envolvente, que se apoya en solo 27 de los 1695 puntos del contorno.
- **De 22 defectos, el umbral de 10 píxeles deja 4**, entre 38 y 120 píxeles de profundidad. Son los entrantes que se ven en la ventana.
- **No todos los descartados son escalones del contorno digital.** Con `--depth=1` pasan 8 y quedan 14 descartados: los cuatro nuevos miden 3.35, 4.57, 7.71 y 8.00 píxeles, y los dos últimos están juntos, en (292, 20) y (289, 15). Mira en la ventana si son forma o ruido antes de elegir el umbral.

### Cómo funciona

La imagen se lee en gris y se binariza con Otsu (`cv::THRESH_BINARY`), así que la región tiene que ser más clara que el fondo. `cv::findContours` con `cv::RETR_EXTERNAL` y `cv::CHAIN_APPROX_NONE` devuelve los contornos exteriores con todos sus puntos, y el ejemplo toma el de mayor área: el resto serían motas. La envolvente sale de:

```cpp
void cv::convexHull(cv::InputArray points, cv::OutputArray hull,
                    bool clockwise = false, bool returnPoints = true);
```

- `points`: el contorno, tal como lo devuelve `cv::findContours`.
- `clockwise`: el sentido en que se recorre la envolvente. El ejemplo usa el valor por defecto.
- `returnPoints`: decide qué sale en `hull`. Con `true` salen los **puntos** del polígono, que es lo que hace falta para medir su área y para dibujarlo. Con `false` salen los **índices** de esos puntos dentro del contorno, y esa es la forma que exige `cv::convexityDefects`. El ejemplo llama dos veces, una de cada manera, porque necesita las dos cosas.

La solidez es `cv::contourArea` del contorno dividida por `cv::contourArea` de la envolvente. Los defectos salen de:

```cpp
void cv::convexityDefects(cv::InputArray contour, cv::InputArray convexhull,
                          cv::OutputArray convexityDefects);
```

- `contour`: el mismo contorno.
- `convexhull`: la envolvente como índices, no como puntos.
- `convexityDefects`: un `cv::Vec4i` por defecto, con el índice del punto de entrada, el del de salida, el del punto más alejado de la envolvente y la **profundidad**. Esa cuarta componente viene en **coma fija con ocho bits decimales**, así que hay que dividirla entre 256 para leerla en píxeles. Es el error clásico con esta función, y pasa desapercibido porque no rompe nada: simplemente deja todas las profundidades 256 veces mayores.

El ejemplo solo la llama si la envolvente tiene más de tres vértices, y descarta los defectos con una profundidad menor que `--depth`.

### Para probar

1. Ejecútalo con `--depth=1`, `--depth=5` y `--depth=50`. ¿Dónde pondrías la frontera entre forma y ruido en esta silueta?
2. Ejecútalo sobre `../../data/shapes.png`, que tiene figuras negras sobre fondo blanco. ¿Qué región toma como la mayor, y qué solidez da? ¿Qué cambia si usas `cv::THRESH_BINARY_INV`?
3. Quita la división entre 256 y ejecútalo con el umbral por defecto. ¿Cuántos defectos pasan ahora?
4. Cambia `cv::CHAIN_APPROX_NONE` por `cv::CHAIN_APPROX_SIMPLE`. ¿Cambian el área, la solidez y el número de defectos descartados?

<a id="12_02"></a>
## 12_02 · Textura

Código: [`12_02_texture`](../../12_region_descriptors/12_02_texture/main.cpp)

Describe tres texturas (cielo, fachada y vista aérea) de tres maneras: con los estadísticos de su histograma, con la matriz de co-ocurrencia (GLCM) y con el histograma de patrones binarios locales (LBP). Son los mismos recortes de 256 × 256 que usa el libro, y sirven para ver qué distingue cada descriptor y qué se le escapa. Los módulos principales de OpenCV no traen ni la GLCM ni el LBP, así que el ejemplo programa los dos.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_02_texture   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_02_texture                       # vecino a 1 píxel
./12_02_texture --distance=16         # vecino a 16 píxeles
./12_02_texture mi_textura.png        # añade el centro de tu imagen como cuarta textura
```

Se abren tres ventanas: *Textures*, con los recortes; *Co-occurrence matrices*, con la matriz de cada uno en falso color y escala logarítmica, y *LBP codes and histograms*, con el código de cada píxel como nivel de gris y, debajo, el histograma de los códigos. Cualquier tecla las cierra. Vista aérea: obra derivada de PNOA 2023, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) scne.es.

### Qué mirar

```
First-order statistics (from the histogram)
                  mean   sigma   entropy
  sky             88.5     6.0      4.32
  facade         107.5    47.4      7.47
  aerial view    104.3    47.1      7.43

Co-occurrence matrix, neighbor 1 px to the right (32 levels)
                energy  contrast  homogeneity  correlation  entropy
  sky           0.3690       0.1        0.958        0.934     1.96
  facade        0.0124       9.1        0.486        0.871     7.72
  aerial view   0.0083       9.1        0.499        0.869     7.62

Correlation against the distance of the neighbor
  distance           1       2       4       8      16      32
  sky            0.934   0.914   0.877   0.800   0.696   0.563
  facade         0.871   0.716   0.656   0.581   0.481   0.419
  aerial view    0.869   0.705   0.531   0.379   0.237   0.174

Chi-square distance between LBP histograms (0 = same texture)
  sky - facade              0.210
  sky - aerial view         0.206
  facade - aerial view      0.041

Press any key to exit...
```

- **El histograma no distingue la fachada de la vista aérea.** Tienen casi la misma media, desviación y entropía, aunque a simple vista no se parecen en nada. El cielo sí se separa: apenas tiene contraste.
- **La GLCM a un píxel tampoco.** El contraste es 9.1 en las dos: de un píxel al siguiente son igual de ásperas. En la ventana, las dos matrices se reparten alrededor de la diagonal, y la del cielo se queda en unas pocas casillas pegadas a ella, porque sus vecinos casi siempre tienen niveles iguales.
- **La distancia es la que las separa.** A 16 píxeles la correlación de la fachada es 0.481 y la de la vista aérea, 0.237, la mitad. La fachada conserva estructura a esa escala, porque sus elementos se repiten. El desplazamiento es la pregunta que se le hace a la textura.
- **El LBP las separa sin elegir distancia**, aunque por poco: 0.041, frente a los 0.21 que las separan del cielo.

### Cómo funciona

```cpp
cv::Mat cooccurrence(const cv::Mat & gray, const cv::Point & offset);
Haralick describe(const cv::Mat & glcm);
cv::Mat localBinaryPatterns(const cv::Mat & gray);
double chiSquare(const cv::Mat & a, const cv::Mat & b);
```

- `cooccurrence` reduce la imagen de 256 a 32 niveles y recorre los píxeles. Por cada uno mira el nivel `i` del píxel y el nivel `j` del vecino que está en `offset`, y suma uno en la casilla (i, j) y otro en la (j, i): así la matriz es simétrica y da igual contar hacia la derecha que hacia la izquierda. Al final divide por el total, y cada casilla queda como una probabilidad. Con los 256 niveles la matriz tendría 65 536 casillas para otras tantas parejas, y saldría casi vacía.
- `describe` resume la matriz en los descriptores del libro. El contraste pesa cada casilla por su distancia al cuadrado a la diagonal, y la homogeneidad hace lo contrario. La correlación dice cuánto se sabe del vecino conociendo el píxel.
- `localBinaryPatterns` compara cada píxel con sus ocho vecinos y escribe un 1 por cada vecino mayor o igual. Los ocho bits, en sentido horario desde la esquina superior izquierda, forman un código de 0 a 255. Como solo usa comparaciones, aclarar u oscurecer la imagen no cambia los códigos mientras se conserve el orden de los niveles.
- `chiSquare` compara dos histogramas de códigos y va de 0 (iguales) a 1 (sin ningún código en común). Es la versión simétrica: `cv::compareHist` con `cv::HISTCMP_CHISQR` divide solo por el primer histograma, y da otro valor si se intercambian ([05_02](05_histogram.md#05_02)).

### Para probar

1. Ejecútalo con `--distance=16` y compara las matrices con las de un píxel. ¿Hacia dónde se mueve la masa de cada una?
2. Cambia `cv::Point(distance, 0)` por `cv::Point(0, distance)` para mirar en vertical. ¿Cuál de las texturas cambia más? ¿Qué tiene esa textura que no tengan las otras?
3. Haz una foto de una pared, un tejido o un suelo y pásasela al programa. ¿A cuál de las tres se parece más según el LBP? ¿Y según el contraste?
4. Suma 40 a uno de los recortes antes de calcular su LBP (`t.gray + 40`). ¿Cambia el histograma de códigos? Repítelo multiplicando por 0.5: ¿por qué ahora sí cambia, si el orden debería conservarse?
5. Sube `Config::LEVELS` a 256 y bájalo a 8. ¿Qué descriptores se mueven solo por cambiar el número de niveles? ¿Se pueden comparar matrices con cuantizaciones distintas?

<a id="12_03"></a>
## 12_03 · Momentos de una región

Código: [`12_03_region_moments`](../../12_region_descriptors/12_03_region_moments/main.cpp)

Pasa la imagen de monedas a gris, la suaviza, extrae sus bordes con Canny y busca los contornos. Descarta los que encierran 150 píxeles o menos y calcula, para cada uno de los demás, los momentos espaciales, centrales y centrales normalizados, el centroide, el área y el perímetro.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_03_region_moments   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_03_region_moments                   # coins.png
./12_03_region_moments mi_foto.jpg       # cualquier imagen, que se pasa a gris
```

Se abren seis ventanas: la original, la imagen en gris, la suavizada, los bordes de Canny, cada contorno relleno de un color (*Colored Contours*) y la original con los contornos en verde, los centroides en rojo y sus coordenadas (*Contours with Centroids*). Las imágenes de más de 800 píxeles de lado se reducen al mostrarlas, pero todo se calcula a resolución completa. Cualquier tecla las cierra.

### Qué mirar

Se reproduce solo el primero de los tres contornos que se detallan, y unas pocas filas del resumen final.

```
Image loaded: 1448x1086 pixels

Total contours found: 549
Contours after filtering (area > 150): 49

========================================
Detailed Moments Information
========================================

Contour #0:
  Centroid: (867.05, 769.19)
  Spatial moments:
    m00 = 24182.50, m10 = 20967400.83, m01 = 18600859.83
    m20 = 18226297905.75, m11 = 16127736854.71, m02 = 14354068558.08
    m30 = 15883794773265.45, m21 = 14019235953389.15, m12 = 12445504693779.98, m03 = 11112543843272.95
  Central moments:
    mu20 = 46544046.32, mu11 = -111133.31, mu02 = 46532673.07
    mu30 = -1742760.40, mu21 = 875448.54, mu12 = 1759989.22, mu03 = -878980.29
  Normalized central moments:
    nu20 = 0.08, nu11 = -0.00, nu02 = 0.08
    nu30 = -0.00, nu21 = 0.00, nu12 = 0.00, nu03 = -0.00
...
(Showing only first 3 of 49 contours)

========================================
Area and Perimeter Summary
========================================
Contour # 0 | Area (m00): 24182.50 | Area (cv): 24182.50 | Perimeter:   583.91
Contour # 1 | Area (m00): 24035.50 | Area (cv): 24035.50 | Perimeter:   581.57
...
Contour # 6 | Area (m00):   186.50 | Area (cv):   186.50 | Perimeter:  1656.97
...
Contour #48 | Area (m00):   585.50 | Area (cv):   585.50 | Perimeter:   210.33
========================================
```

- **Los contornos no son las monedas, sino sus bordes.** Canny deja trazos finos que no siempre se cierran, y `cv::findContours` rodea cada trazo por sus dos lados. El borde exterior de cada moneda sí se cierra y da dos contornos casi iguales, uno por cada lado del trazo: son los 16 que pasan de 18 000 píxeles. Los otros 33 rodean trazos del relieve, y encierran entre 169 y 1284 píxeles con perímetros de hasta 2255. Son 49 contornos para ocho monedas.
- **`m00` y `cv::contourArea` coinciden en los 49 contornos.** Sobre un contorno, `cv::moments` no cuenta píxeles: calcula los momentos del polígono que forman sus puntos, el mismo que mide `cv::contourArea`. De ahí las áreas como 24182.50, que ningún recuento de píxeles puede dar: un polígono de vértices enteros tiene un área múltiplo de 0,5.
- **Los momentos normalizados de un trazo fino son muy grandes.** El contorno 0 es una moneda entera y da `nu20 + nu02` de 0,16, lo mismo que el `h1` del círculo relleno de [12_04](#12_04). El contorno 2, que el programa detalla después, es un trazo del relieve y da 1,05. La normalización divide por una potencia del área, y un trazo tiene muy poca área para lo repartida que está.

### Cómo funciona

El preprocesado es el del Capítulo 8: gris, un suavizado gaussiano de 5 × 5 (con σ calculada a partir del tamaño) y Canny con umbrales 50 y 100. Los contornos salen de `cv::findContours` con `cv::RETR_TREE` (todos, con su jerarquía) y `cv::CHAIN_APPROX_SIMPLE`, y se quedan los de área mayor que 150. Los momentos de cada uno salen de una sola llamada:

```cpp
cv::Moments cv::moments(cv::InputArray array, bool binaryImage = false);
```

- `array`: un contorno (la lista de puntos) o una imagen de un canal. Con un contorno, los momentos son los del polígono que encierra, calculados a partir de sus vértices. Con una imagen, cada píxel suma su intensidad, como en la definición del libro. Sobre la misma región los dos resultados no tienen por qué coincidir: uno mide un polígono y el otro cuenta celdas.
- `binaryImage`: solo cuenta con una imagen. Con `true`, todo píxel no nulo pesa 1, de modo que los momentos no dependen de la intensidad.
- El valor devuelto, la estructura `cv::Moments`, trae los tres juegos hasta orden 3: `m00`…`m03` (espaciales), `mu20`…`mu03` (centrales, invariantes a la traslación) y `nu20`…`nu03` (normalizados, invariantes también a la escala).

El centroide es `(m10/m00, m01/m00)`, y la función `calculateCentroid` devuelve `(0, 0)` si `m00` vale 0, para no dividir por cero. El área y el perímetro salen de la misma lista de puntos:

```cpp
double cv::contourArea(cv::InputArray contour, bool oriented = false);
double cv::arcLength(cv::InputArray curve, bool closed);
```

- `oriented`, de `cv::contourArea`: con `true` da el área con signo, que indica el sentido en que se recorre el contorno. El ejemplo usa el valor por defecto.
- `closed`, de `cv::arcLength`: si la curva es cerrada, cuenta también el segmento que une el último punto con el primero. El ejemplo pasa `true`.

Sobre una máscara binaria, el área es el recuento de píxeles a 1, que da `cv::countNonZero`. El ejemplo no la calcula, pero es el área de la definición del libro.

### Para probar

1. Sustituye Canny por la binarización de Otsu invertida de [10_02](10_region_segmentation.md#10_02) (`cv::threshold` con `cv::THRESH_BINARY_INV | cv::THRESH_OTSU`). ¿Cuántos contornos pasan ahora el filtro, y se parecen sus áreas a las de las monedas?
2. Con esos contornos, rellena cada uno en una máscara (`cv::drawContours` con `cv::FILLED`) y compara `cv::countNonZero` con `cv::contourArea`. ¿Cuál da más, y por qué?
3. Cambia `cv::RETR_TREE` por `cv::RETR_EXTERNAL`. ¿Cuántos contornos quedan tras el filtro?
4. Calcula `cv::moments` sobre la imagen en gris con `binaryImage` a `true` y a `false`. ¿Qué momentos cambian, y en qué proporción?

<a id="12_04"></a>
## 12_04 · Invariantes de Hu

Código: [`12_04_hu_moments`](../../12_region_descriptors/12_04_hu_moments/main.cpp)

Hace dos comprobaciones. Primero calcula los siete invariantes de Hu de la imagen de figuras entera, tomando la intensidad de cada píxel como masa, y los de la misma imagen girada 90° y reducida al 25 %, y compara los dos juegos. Después extrae los contornos de las cuatro figuras, calcula los invariantes de cada una y compara todas las parejas con `cv::matchShapes`.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_04_hu_moments   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_04_hu_moments                    # shapes.png
./12_04_hu_moments mi_imagen.png      # cualquier imagen, que se pasa a gris
```

Se abren cuatro ventanas: la original, la imagen girada y reducida (*Rotated + Resized (1/4)*), los bordes de Canny y el análisis (*Hu Moments - Shape Analysis*), con el contorno de cada figura en un color, su centroide en rojo y la etiqueta `#i h1=`, con el primer invariante en escala logarítmica. Cualquier tecla las cierra.

### Qué mirar

Se reproducen solo los contornos 0 y 1. Los otros dos tienen el mismo formato.

```
Image loaded: 750x750 pixels

========================================
Hu Moments: Original vs Rotated+Resized
(Rotated 90° + Resized to 25%)
========================================
  Original image:
    h1 = 7.072777e-04  (log: 3.1504)
    ...
  Comparison (log-scale difference):
    h1: orig=3.1504  trans=3.1505  |diff|=0.0001  ✓ similar
    h2: orig=10.3879  trans=10.3908  |diff|=0.0029  ✓ similar
    h3: orig=14.5757  trans=14.6264  |diff|=0.0507  ✓ similar
    h4: orig=13.7781  trans=13.7870  |diff|=0.0089  ✓ similar
    h5: orig=-27.9762  trans=-28.0078  |diff|=0.0316  ✓ similar
    h6: orig=18.9731  trans=18.9831  |diff|=0.0100  ✓ similar
    h7: orig=-28.4697  trans=-28.5936  |diff|=0.1239  ✓ similar

Image similarity (cv::matchShapes):     0.000009
Total contours found: 4
Contours after filtering (area > 500): 4

========================================
Hu Invariant Moments per Contour
========================================

Contour #0:
  Centroid: (200.00, 563.90)
  Area: 4429.00  Perimeter: 314.59
  Hu moments:
    h1 = 1.924373e-01  (log: 0.7157)
    h2 = 1.749375e-06  (log: 5.7571)
    h3 = 4.557117e-03  (log: 2.3413)
    h4 = 4.899668e-08  (log: 7.3098)
    h5 = -7.321416e-13  (log: -12.1354)
    h6 = -6.480494e-11  (log: -10.1884)
    h7 = 5.070675e-25  (log: 24.2949)

Contour #1:
  Centroid: (550.00, 550.00)
  Area: 10078.00  Perimeter: 398.32
  Hu moments:
    h1 = 1.666042e-01  (log: 0.7783)
    h2 = 0.000000e+00  (log: 0.0000)
    h3 = 8.315175e-28  (log: 27.0801)
    h4 = 6.510556e-27  (log: 26.1864)
    h5 = -1.514826e-53  (log: -52.8196)
    h6 = 0.000000e+00  (log: 0.0000)
    h7 = 0.000000e+00  (log: 0.0000)
...
========================================
Shape Similarity (cv::matchShapes)
========================================
Method: CONTOURS_MATCH_I1 (lower = more similar)

                     C#0         C#1         C#2         C#3
         C#0    0.000000    0.112384    0.144271    0.112796
         C#1    0.112384    0.000000    0.031886    0.000412
         C#2    0.144271    0.031886    0.000000    0.031475
         C#3    0.112796    0.000412    0.031475    0.000000
```

Por sus centroides y por [`tools/data/create_shapes.py`](../../tools/data/create_shapes.py), el contorno 0 es el triángulo, el 1 el cuadrado girado 45° (un rombo), el 2 el círculo y el 3 el cuadrado.

- **La imagen girada y reducida conserva los siete invariantes**: la mayor diferencia en escala logarítmica es la de h7, 0,12, y `cv::matchShapes` entre las dos imágenes da 0.000009. Pero mira qué se mide: la imagen es un lienzo blanco con cuatro figuras negras, así que con la intensidad como masa los momentos describen sobre todo el lienzo, no las figuras. Y como cada píxel pesa hasta 255, h1 sale 255 veces menor que sobre una máscara de ceros y unos: el numerador de η20 crece con la intensidad y el denominador, con su cuadrado.
- **El rombo y el cuadrado son la misma forma para `cv::matchShapes`**: su distancia es 0.000412, frente a unos 0,03 de cualquiera de los dos con el círculo y más de 0,11 con el triángulo. La matriz es simétrica, con ceros en la diagonal.
- **Un invariante que debería ser cero da un logaritmo sin sentido.** El rombo es simétrico, y sus invariantes de tercer orden deberían anularse, como los del rectángulo del libro. Salen valores como `-1.514826e-53`, restos del redondeo, cuyo logaritmo es -52.8196. Su signo y su tamaño no dicen nada de la forma. Lo mismo vale para el h7 del triángulo, `5.070675e-25`.

### Cómo funciona

La primera parte trabaja sobre la imagen en gris, sin binarizar. `cv::moments(gray, false)` toma la intensidad de cada píxel como masa, y la versión girada sale de `cv::getRotationMatrix2D` (90° alrededor del centro, escala 1) y `cv::warpAffine` con el mismo tamaño, seguidos de `cv::resize` con un factor 0,25. Como la imagen es cuadrada, el giro de 90° no deja nada fuera. Los invariantes salen de los momentos con:

```cpp
void cv::HuMoments(const cv::Moments & m, double hu[7]);
```

- `m`: los momentos de la región, tal como los devuelve `cv::moments`.
- `hu`: recibe los siete invariantes, en orden, de φ1 a φ7.

Sus magnitudes son muy dispares (en esta salida, de `1.9e-01` a `1.5e-53`), así que el programa los imprime también como `-sign(h)·log10|h|`, la escala de la tabla del libro, y escribe 0 cuando el invariante es exactamente cero. La marca `✓ similar` aparece cuando la diferencia es menor que 0,5, un umbral elegido por el programa.

La segunda parte suaviza la imagen, aplica Canny con umbrales 50 y 150 y busca los contornos externos (`cv::RETR_EXTERNAL`), de los que se quedan los de área mayor que 500. Cada pareja se compara con:

```cpp
double cv::matchShapes(cv::InputArray contour1, cv::InputArray contour2,
                       int method, double parameter);
```

- `contour1`, `contour2`: los dos contornos que se comparan. También acepta imágenes en gris, y la primera parte del ejemplo la usa así.
- `method`: `cv::CONTOURS_MATCH_I1`, `I2` o `I3`, las tres formas de combinar las diferencias entre los siete invariantes en escala logarítmica. El ejemplo usa `I1`, que suma, en valor absoluto, las diferencias entre sus inversos.
- `parameter`: no se usa en la implementación actual, así que se pasa 0.
- El valor devuelto es una **distancia**: 0 significa formas idénticas, y cuanto mayor, más distintas. No está acotado por arriba.

### Para probar

1. Invierte la imagen en gris (`cv::bitwise_not`) antes de la primera parte, para que la masa sean las figuras y no el lienzo. ¿Siguen siendo tan pequeñas las diferencias?
2. Pasa `true` como segundo argumento de `cv::moments(gray, ...)`. ¿Qué invariantes cambian, y por qué?
3. Cambia `ROTATION_ANGLE` a 45. ¿Qué pasa con las esquinas del lienzo que `cv::warpAffine` deja fuera, y cómo afecta a la comparación?
4. Cambia `cv::CONTOURS_MATCH_I1` por `I2` y por `I3`. ¿Sigue siendo el rombo la figura más parecida al cuadrado? ¿Cambia el orden de las demás?
5. Recorta de `../../data/test_chart.png`, la carta de prueba del libro, la casilla de las formas canónicas (fila 3, columna 1: x de 0 a 255, y de 512 a 767), que tiene un círculo, un cuadrado girado, un triángulo y una estrella, y pásasela al ejemplo. ¿Qué pareja de formas da el valor más bajo de `cv::matchShapes`, y te lo esperabas?

---

[Índice de guiones](README.md) · [English version](../en/12_region_descriptors.md)
