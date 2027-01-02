<!-- source_digest: 21cb73fe4ae1 -->
# Capítulo 12 · Descriptores de región

[English version](../en/12_region_descriptors.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 12 del libro. Cada apartado corresponde a un ejemplo del directorio [`12_region_descriptors`](../../12_region_descriptors/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [12_01](#12_01) | Calcula la envolvente convexa, la solidez y los defectos de convexidad de una silueta | *Envolvente convexa y solidez* |
| [12_02](#12_02) | Mide el perímetro, la circularidad, la elongación, la orientación y el número de Euler de cinco piezas | *Propiedades topológicas*, *Propiedades métricas* |
| [12_03](#12_03) | Describe tres texturas con su histograma, su matriz de co-ocurrencia y sus patrones binarios locales | *Textura* |
| [12_04](#12_04) | Binariza unas monedas con Otsu y calcula de cada una sus momentos, su centroide, su área y su perímetro | *Momentos e invariantes de Hu* |
| [12_05](#12_05) | Comprueba la invarianza de los siete momentos de Hu y compara cuatro figuras con `cv::matchShapes` | *Momentos e invariantes de Hu* |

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
- `convexityDefects`: un `cv::Vec4i` por defecto, con el índice del punto de entrada, el del de salida, el del punto más alejado de la envolvente y la **profundidad**. Esa cuarta componente viene en **coma fija con ocho bits fraccionarios**, así que hay que dividirla entre 256 para leerla en píxeles. Es el error clásico con esta función, y pasa desapercibido porque no rompe nada: simplemente deja todas las profundidades 256 veces mayores.

El ejemplo solo la llama si la envolvente tiene más de tres vértices, y descarta los defectos con una profundidad menor que `--depth`.

### Para probar

1. Ejecútalo con `--depth=1`, `--depth=5` y `--depth=50`. ¿Dónde pondrías la frontera entre forma y ruido en esta silueta?
2. Ejecútalo sobre `../../data/shapes.png`, que tiene figuras negras sobre fondo blanco. ¿Qué región toma como la mayor, y qué solidez da? ¿Qué cambia si usas `cv::THRESH_BINARY_INV`?
3. Quita la división entre 256 y ejecútalo con el umbral por defecto. ¿Cuántos defectos pasan ahora?
4. Cambia `cv::CHAIN_APPROX_NONE` por `cv::CHAIN_APPROX_SIMPLE`. ¿Cambian el área, la solidez y el número de defectos descartados?

<a id="12_02"></a>
## 12_02 · Propiedades de una forma

Código: [`12_02_shape_properties`](../../12_region_descriptors/12_02_shape_properties/main.cpp)

Dibuja cinco piezas (un disco, una arandela con el mismo borde exterior, la misma elipse a 25° y a 115°, y una placa con dos agujeros) y mide en cada una las propiedades métricas y topológicas del libro: píxeles, perímetro, circularidad, elongación, orientación, agujeros y número de Euler. Casi todo se calcula a partir de la definición, para ver qué distingue cada propiedad y qué se le escapa.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_02_shape_properties   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_02_shape_properties          # no lee ningún fichero
```

Se abre una ventana, *Shape properties*, con las cinco piezas, el centroide de cada una en amarillo y los ejes de su elipse equivalente, el mayor en rojo y el menor en verde. Cualquier tecla la cierra.

### Qué mirar

```
              pixels  perimeter  circularity  elongation  orientation  holes  Euler
  disk         26565      609.5        0.890        1.00            -      0      1
  washer       21540      609.5        0.890        1.00            -      1      0
  ellipse 25   24343      781.0        0.495        3.75         25.0      0      1
  ellipse 115  24337      781.0        0.495        3.75        115.0      0      1
  plate        30269      780.0        0.698        1.88          0.0      2     -1

Press any key to exit...
```

- **El borde exterior no distingue el disco de la arandela.** Tienen el mismo perímetro, 609,5, y la misma circularidad, 0,890, porque su contorno exterior es el mismo. Los separan el número de píxeles y el número de Euler, y el segundo lo hace con un entero que no depende del tamaño.
- **La circularidad de un disco no llega a 1.** El perímetro de una cadena de píxeles sale algo más de un 5 % por encima del real, y aumentar el radio no lo corrige. Una circularidad de 0,89 es lo que da un círculo perfecto en una rejilla.
- **Girar la elipse solo cambia su orientación.** El perímetro, la circularidad y la elongación son iguales a 25° y a 115°, y los píxeles difieren en 6 de 24 000, por la rejilla. La elongación es de 3,75 y no de 170/45 = 3,78 porque la región incluye los píxeles del borde enteros, y eso suma medio píxel a cada semieje.
- **El ángulo crece en sentido horario.** En una imagen la y apunta hacia abajo, así que el eje de 25° baja hacia la derecha. En unos ejes con la y hacia arriba, el mismo eje estaría a 155°.
- **El disco y la arandela no tienen orientación.** Sus dos ejes miden lo mismo, y el ángulo que daría la fórmula no significa nada. El programa escribe un guion si la elongación es menor que 1,2.
- **La placa tiene dos agujeros y E = −1.** Una componente menos dos agujeros. Sus ejes se salen del borde: son los de la elipse con los mismos momentos de segundo orden, no los del rectángulo.

### Cómo funciona

`measureAxes` recorre la máscara una vez y acumula las sumas del libro: el número de píxeles, Σx, Σy, Σx², Σy² y Σxy. De ellas salen el centroide y, restando lo que aporta la posición, los tres momentos centrales M<sub>xx</sub>, M<sub>yy</sub> y M<sub>xy</sub>, que forman la matriz de inercia. Los ejes son 4·√(λ/A), con λ cada uno de sus dos autovalores y A el número de píxeles, la elongación es su cociente y la orientación, la del autovector del mayor:

```cpp
piece.orientation = 0.5 * std::atan2(2.0 * mxy, mxx - myy) * 180.0 / CV_PI;
```

`std::atan2` devuelve un ángulo entre −180° y 180°, la mitad queda entre −90° y 90°, y a los negativos se les suman 180°, porque un eje no tiene sentido y los dos ángulos son el mismo. `cv::moments` da esas mismas sumas en una llamada: es lo que usa [12_04](#12_04).

`measureContours` saca lo demás de los contornos:

```cpp
void cv::findContours(cv::InputArray image, cv::OutputArrayOfArrays contours,
                      cv::OutputArray hierarchy, int mode, int method,
                      cv::Point offset = cv::Point());
```

- `mode`: con `cv::RETR_CCOMP`, los contornos se ordenan en dos niveles, los exteriores de cada componente y los de sus agujeros. Contar cada nivel da los dos términos del número de Euler, E = CC − H.
- `hierarchy`: un `cv::Vec4i` por contorno. Su cuarta componente es el índice del contorno que lo encierra, o −1 si no hay ninguno, y por ella se sabe si es exterior o de un agujero.
- `method`: con `cv::CHAIN_APPROX_NONE` se guardan todos los puntos del contorno.

La función toma el objeto a 8 vecinos y el fondo a 4, una de las dos parejas coherentes. Con la contraria, una pieza unida solo por una esquina contaría como dos.

El perímetro es `cv::arcLength` del contorno exterior, y la circularidad, 4π·área/P² con el área de `cv::contourArea`. Esa área es la del polígono que pasa por los centros de los píxeles del borde, y no ve los agujeros: por eso el disco y la arandela dan lo mismo. Con el número de píxeles darían valores distintos.

### Para probar

1. Calcula la circularidad con `piece.pixels` en lugar de `cv::contourArea`. ¿Qué piezas cambian más, y por qué?
2. Corta la arandela con una línea negra desde el centro hasta el borde (`cv::line`, de 9 píxeles de grosor). ¿Qué pasa con los agujeros, con el número de Euler y con la circularidad?
3. Pon `MIN_ELONGATION` a 0 y dibuja la primera elipse con semiejes 48 y 45. ¿Recupera los 25°? ¿Qué orientación sale para el disco, y qué significa?
4. Añade una segunda pieza a una de las máscaras. ¿Qué número de Euler sale? ¿Qué propiedades dejan de tener sentido, y qué habría que hacer antes de medir?

<a id="12_03"></a>
## 12_03 · Textura

Código: [`12_03_texture`](../../12_region_descriptors/12_03_texture/main.cpp)

Describe tres texturas (cielo, fachada y vista aérea) de tres maneras: con los estadísticos de su histograma, con la matriz de co-ocurrencia (GLCM) y con el histograma de patrones binarios locales (LBP). Son los mismos recortes de 256 × 256 que usa el libro, y sirven para ver qué distingue cada descriptor y qué se le escapa. Los módulos principales de OpenCV no traen ni la GLCM ni el LBP, así que el ejemplo programa los dos.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_03_texture   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_03_texture                       # vecino a 1 píxel
./12_03_texture --distance=16         # vecino a 16 píxeles
./12_03_texture mi_textura.png        # añade el centro de tu imagen como cuarta textura
```

Se abren tres ventanas: *Textures*, con los recortes; *Co-occurrence matrices*, con la matriz de cada uno en falso color y escala logarítmica; y *LBP codes and histograms*, con el código de cada píxel como nivel de gris y, debajo, el histograma de los códigos. Cualquier tecla las cierra. Vista aérea: obra derivada de PNOA 2023, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) scne.es.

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

<a id="12_04"></a>
## 12_04 · Momentos de una región

Código: [`12_04_region_moments`](../../12_region_descriptors/12_04_region_moments/main.cpp)

Pasa la imagen de monedas a gris, la suaviza, la binariza con el umbral de Otsu y busca el contorno exterior de cada región. Descarta los que encierran 150 píxeles o menos y calcula, para cada uno de los demás, los momentos espaciales, centrales y centrales normalizados, el centroide, el área y el perímetro.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_04_region_moments   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_04_region_moments                   # coins.png
./12_04_region_moments mi_foto.jpg       # cualquier imagen, que se pasa a gris
```

Se abren seis ventanas: la original, la imagen en gris, la suavizada, la binaria (*Binary (Otsu)*), cada contorno relleno de un color (*Colored Contours*) y la original con los contornos en verde, los centroides en rojo y sus coordenadas (*Contours with Centroids*). Las imágenes de más de 800 píxeles de lado se reducen al mostrarlas, pero todo se calcula a resolución completa. Cualquier tecla las cierra.

### Qué mirar

Se reproduce solo el primero de los tres contornos que se detallan, y unas pocas filas del resumen final.

```
Image loaded: 1448x1086 pixels

Total contours found: 8
Contours after filtering (area > 150): 8

========================================
Detailed Moments Information
========================================

Contour #0:
  Centroid: (867.97, 770.56)
  Spatial moments:
    m00 = 24558.50, m10 = 21316136.33, m01 = 18923764.83
    m20 = 18549667321.25, m11 = 16425877329.71, m02 = 14630051969.42
    m30 = 16183630504709.20, m21 = 14294552498869.23, m12 = 12699346652632.73, m03 = 11347564570074.45
  Central moments:
    mu20 = 47817933.82, mu11 = 543896.18, mu02 = 48181111.37
    mu30 = -5497107.71, mu21 = 1542816.98, mu12 = 5590650.24, mu03 = -1405481.48
  Normalized central moments:
    nu20 = 7.93e-02, nu11 = 9.02e-04, nu02 = 7.99e-02
    nu30 = -5.82e-05, nu21 = 1.63e-05, nu12 = 5.92e-05, nu03 = -1.49e-05
...
(Showing only first 3 of 8 contours)

========================================
Area and Perimeter Summary
========================================
Contour # 0 | Area (m00): 24558.50 | Area (cv): 24558.50 | Perimeter:   585.91
Contour # 1 | Area (m00): 40794.00 | Area (cv): 40794.00 | Perimeter:   755.35
...
Contour # 6 | Area (m00): 45757.50 | Area (cv): 45757.50 | Perimeter:   798.57
Contour # 7 | Area (m00): 18486.50 | Area (cv): 18486.50 | Perimeter:   508.32
========================================
```

- **Ocho contornos para ocho monedas.** Los momentos describen una región, así que el contorno tiene que salir de una segmentación. `cv::RETR_EXTERNAL` devuelve solo la frontera exterior de cada región, y los huecos que el relieve deja en la binaria no cuentan. En [08_04](08_edge_detection.md#08_04), que parte de los bordes de Canny, la misma imagen da 549.
- **`m00` y `cv::contourArea` coinciden en los ocho.** Sobre un contorno, `cv::moments` no cuenta píxeles: calcula los momentos del polígono que forman sus puntos, el mismo que mide `cv::contourArea`. De ahí las áreas como 24558.50, que ningún recuento de píxeles puede dar: un polígono de vértices enteros tiene un área múltiplo de 0,5.
- **Los momentos normalizados no dependen del tamaño.** Las tres monedas que se detallan tienen áreas de 24 559, 40 794 y 27 200 píxeles, y las tres dan `nu20 + nu02` = 0,159. Es el valor de un círculo, 1/(2π), y el mínimo posible: cualquier otra forma está más repartida para la misma área. En los momentos centrales, `mu20` pasa del simple a casi el triple.

### Cómo funciona

Tras pasar a gris y un suavizado gaussiano de 5 × 5 (con σ calculada a partir del tamaño), la imagen se binariza con Otsu como en [10_02](10_region_segmentation.md#10_02), invertida porque las monedas son lo oscuro. Los contornos salen de `cv::findContours` con `cv::RETR_EXTERNAL` y `cv::CHAIN_APPROX_SIMPLE`, y se quedan los de área mayor que 150. Los momentos de cada uno salen de una sola llamada:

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

1. Ejecútalo sobre `../../data/coins_overlap.png`. ¿Cuántos contornos salen, y qué vale `nu20 + nu02` en uno que junta dos monedas?
2. Rellena cada contorno en una máscara (`cv::drawContours` con `cv::FILLED`) y compara `cv::countNonZero` con `cv::contourArea`. ¿Cuál da más, y por qué?
3. Cambia `cv::RETR_EXTERNAL` por `cv::RETR_LIST`. ¿Cuántos contornos salen antes y después del filtro, y qué rodean los nuevos?
4. Calcula `cv::moments` sobre la imagen en gris con `binaryImage` a `true` y a `false`. ¿Qué momentos cambian, y en qué proporción?

<a id="12_05"></a>
## 12_05 · Invariantes de Hu

Código: [`12_05_hu_moments`](../../12_region_descriptors/12_05_hu_moments/main.cpp)

Hace dos comprobaciones. Primero calcula los siete invariantes de Hu de la imagen de figuras entera, tomando la intensidad de cada píxel como masa, y los de la misma imagen girada 90° y reducida al 25 %, y compara los dos juegos. Después extrae los contornos de las cuatro figuras, calcula los invariantes de cada una y compara todas las parejas con `cv::matchShapes`.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 12_05_hu_moments   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./12_05_hu_moments                    # shapes.png
./12_05_hu_moments mi_imagen.png      # cualquier imagen, que se pasa a gris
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
    h1 = 7.598126e-03  (log: 2.1193)
    ...
  Comparison (log-scale difference):
    h1: orig=2.1193  trans=2.1199  |diff|=0.0006  ✓ similar
    h2: orig=5.4954  trans=5.4887  |diff|=0.0067  ✓ similar
    h3: orig=7.9741  trans=7.9876  |diff|=0.0135  ✓ similar
    h4: orig=8.5019  trans=8.5255  |diff|=0.0237  ✓ similar
    h5: orig=-16.7609  trans=-16.7945  |diff|=0.0336  ✓ similar
    h6: orig=-11.2537  trans=-11.2722  |diff|=0.0186  ✓ similar
    h7: orig=-17.2571  trans=-17.4098  |diff|=0.1526  ✓ similar

Image similarity (cv::matchShapes):     0.000125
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

Por sus centroides y por la imagen, el contorno 0 es el triángulo, el 1 el cuadrado girado 45° (un rombo), el 2 el círculo y el 3 el cuadrado.

- **La imagen girada y reducida conserva los siete invariantes**: la mayor diferencia en escala logarítmica es la de `h7`, 0,15, y `cv::matchShapes` entre las dos imágenes da 0.000125. Las diferencias vienen de los bordes, que la reducción a la cuarta parte vuelve a muestrear.
- **La masa son las figuras.** La imagen original es un lienzo blanco con cuatro figuras negras, y sin invertirla los momentos describirían el lienzo. Como cada píxel de las figuras pesa 255, `h1` sale 255 veces menor que sobre una máscara de ceros y unos: el numerador de η₂₀ crece con la intensidad y el denominador, con su cuadrado.
- **El rombo y el cuadrado son la misma forma para `cv::matchShapes`**: su distancia es 0.000412, frente a unos 0,03 de cualquiera de los dos con el círculo y más de 0,11 con el triángulo. La matriz es simétrica, con ceros en la diagonal.
- **Un invariante que debería ser cero da un logaritmo sin sentido.** El rombo es simétrico, y sus invariantes de tercer orden deberían anularse, como los del rectángulo del libro. Salen valores como `-1.514826e-53`, restos del redondeo, cuyo logaritmo es -52.8196. Su signo y su tamaño no dicen nada de la forma. Lo mismo vale para el `h7` del triángulo, `5.070675e-25`.

### Cómo funciona

La primera parte trabaja sobre la imagen en gris invertida con `cv::bitwise_not`, sin binarizar. `cv::moments(mass, false)` toma la intensidad de cada píxel como masa, y la versión girada sale de `cv::getRotationMatrix2D` (90° alrededor del centro, escala 1) y `cv::warpAffine` con el mismo tamaño, seguidos de `cv::resize` con un factor 0,25. Como la imagen es cuadrada, el giro de 90° no deja nada fuera. Los invariantes salen de los momentos con:

```cpp
void cv::HuMoments(const cv::Moments & m, double hu[7]);
```

- `m`: los momentos de la región, tal como los devuelve `cv::moments`.
- `hu`: recibe los siete invariantes, en orden, de φ₁ a φ₇ (de `h1` a `h7` en la salida).

Sus magnitudes son muy dispares (en esta salida, de `1.9e-01` a `1.5e-53`), así que el programa los imprime también como `-sign(h)·log10|h|`, la escala de la tabla del libro, y escribe 0 cuando el invariante es exactamente cero. La marca `✓ similar` aparece cuando la diferencia es menor que 0,5, un umbral elegido por el programa.

La segunda parte suaviza la imagen, aplica Canny con umbrales 50 y 150 y busca los contornos externos (`cv::RETR_EXTERNAL`), de los que se quedan los de área mayor que 500. Aquí basta con Canny porque las figuras son macizas: el borde de cada una se cierra, y `cv::RETR_EXTERNAL` se queda con su lado exterior. En una imagen real los bordes se rompen, y antes hay que segmentar el objeto, como en [12_04](#12_04). Cada pareja se compara con:

```cpp
double cv::matchShapes(cv::InputArray contour1, cv::InputArray contour2,
                       int method, double parameter);
```

- `contour1`, `contour2`: los dos contornos que se comparan. También acepta imágenes en gris, y la primera parte del ejemplo la usa así.
- `method`: `cv::CONTOURS_MATCH_I1`, `I2` o `I3`, las tres formas de combinar las diferencias entre los siete invariantes en escala logarítmica. El ejemplo usa `I1`, que suma, en valor absoluto, las diferencias entre sus inversos.
- `parameter`: no se usa en la implementación actual, así que se pasa 0.
- El valor devuelto es una **distancia**: 0 significa formas idénticas, y cuanto mayor, más distintas. No está acotado por arriba.

### Para probar

1. Quita la inversión (`cv::bitwise_not`), para que la masa sea el lienzo blanco y no las figuras. ¿Siguen siendo pequeñas las diferencias? ¿Qué forma describen ahora los invariantes?
2. Pasa `true` como segundo argumento en las dos llamadas a `cv::moments`, la de la imagen original y la de la transformada. ¿Qué invariantes cambian, y por qué?
3. Cambia `ROTATION_ANGLE` a 45. ¿Se queda alguna figura cortada por el borde del lienzo, y cómo afecta a la comparación?
4. Cambia `cv::CONTOURS_MATCH_I1` por `I2` y por `I3`. ¿Sigue siendo el rombo la figura más parecida al cuadrado? ¿Cambia el orden de las demás? ¿Y sigue siendo simétrica la matriz con las dos?
5. Recorta de `../../data/test_chart.png`, la carta de prueba del libro, la casilla de las formas canónicas (fila 3, columna 1: x de 0 a 255, y de 512 a 767), que tiene un círculo, un cuadrado girado, un triángulo y una estrella, y pásasela al ejemplo. ¿Qué pareja de formas da el valor más bajo de `cv::matchShapes`, y te lo esperabas?

---

[Índice de guías](README.md) · [English version](../en/12_region_descriptors.md)
