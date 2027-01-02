<!-- source_digest: 610989878fc6 -->
# Capítulo 8 · Detección de bordes

[English version](../en/08_edge_detection.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 8 del libro. Cada apartado corresponde a un ejemplo del directorio [`08_edge_detection`](../../08_edge_detection/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [08_01](#08_01) | Calcula el gradiente de Sobel a mano con `cv::filter2D` y con `cv::Sobel`, y comprueba que coinciden | *Operador Sobel* |
| [08_02](#08_02) | Aplica Canny a la imagen en gris con y sin un suavizado gaussiano previo | *Detector de Canny* |
| [08_03](#08_03) | Calcula el Laplaciano a mano y con `cv::Laplacian`, saca los bordes de sus cruces por cero y detecta puntos y líneas con máscaras | *Operador Laplaciano* y *Detección de puntos y líneas* |
| [08_04](#08_04) | Extrae con `cv::findContours` los contornos de un mapa de Canny y cuenta cuántos salen | *Códigos de cadena* |
| [08_05](#08_05) | Construye el código de Freeman de cada contorno de una imagen binaria y su primera diferencia | *Códigos de cadena* |

<a id="08_01"></a>
## 08_01 · Operador Sobel

Código: [`08_01_sobel_edges`](../../08_edge_detection/08_01_sobel_edges/main.cpp)

Calcula el gradiente de una imagen en gris de dos formas: a mano, pasando las dos máscaras de Sobel del libro con `cv::filter2D`, y con la función optimizada `cv::Sobel`. Muestra las dos derivadas por separado y su combinación, y además la derivada cruzada (`dx = 1, dy = 1`), que no es un detector de bordes diagonales.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 08_01_sobel_edges   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./08_01_sobel_edges                  # building_facade.png
./08_01_sobel_edges mi_foto.jpg      # cualquier imagen, que se lee en gris
```

Se abren ocho ventanas, reducidas para que quepan en pantalla (el cálculo se hace a resolución completa): la original, las tres del método manual (*Manual: Gradient X*, *Gradient Y* y *Combined Edges*) y las cuatro de `cv::Sobel`, que añaden *Sobel: Mixed derivative d2/dxdy*. Cualquier tecla las cierra.

### Qué mirar

La consola muestra una sola línea, y lo demás está en las ventanas:

```
Largest difference between the manual masks and cv::Sobel: 0 in x, 0 in y
```

- **Las dos vías dan exactamente lo mismo.** La diferencia máxima entre los dos gradientes es 0 en las dos direcciones, así que las ventanas *Manual* y *Sobel* son idénticas, píxel a píxel. Detrás de `cv::Sobel` no hay nada distinto de un filtrado con la máscara del libro, solo una implementación más rápida (separable).
- **Cada derivada ve una orientación.** En *Gradient X* solo aparecen los bordes verticales de la fachada, como los laterales de las ventanas, y en *Gradient Y* solo los horizontales. La combinación responde a los dos.
- **Los bordes claro-oscuro y oscuro-claro salen igual de blancos.** El gradiente tiene signo, pero `cv::convertScaleAbs` toma el valor absoluto antes de pasar a 8 bits. También satura: en esta imagen G<sub>x</sub> va de −756 a 786, y todo lo que pasa de 255 se ve igual de blanco.
- **La derivada cruzada se anula en los bordes horizontales y verticales, y responde en las esquinas y en los bordes inclinados.** Por eso no sirve de detector de esquinas ni de bordes diagonales: no distingue unas de otros.

### Cómo funciona

El método manual define las dos máscaras como matrices de 3 × 3 y las pasa con `cv::filter2D` a profundidad `CV_16S`. La función de OpenCV hace lo mismo en una llamada:

```cpp
void cv::Sobel(cv::InputArray src, cv::OutputArray dst, int ddepth,
               int dx, int dy, int ksize = 3, double scale = 1,
               double delta = 0, int borderType = cv::BORDER_DEFAULT);
```

- `ddepth`: profundidad de la salida. Debe ser con signo, `CV_16S` o `CV_32F`: el gradiente es negativo en los bordes que van de claro a oscuro, y con `CV_8U` esa mitad se perdería al recortarse a cero.
- `dx`, `dy`: orden de la derivada en cada eje. Con `dx = 1, dy = 0` se obtiene G<sub>x</sub> y con `dx = 0, dy = 1`, G<sub>y</sub>. No tiene sentido poner ambos a cero. Con los dos a 1 se obtiene la derivada cruzada ∂²f/∂x∂y.
- `ksize`: lado de la máscara, impar. Con 3 se usan las matrices del libro, y con −1 (`cv::FILTER_SCHARR`) se aplica el kernel de Scharr, más preciso a ese mismo tamaño.
- `scale`, `delta`: factor y desplazamiento que se aplican al resultado, útiles para llevarlo a un rango visualizable.

Para ver el gradiente hay que volver a 8 bits:

```cpp
cv::convertScaleAbs(grad_x, abs_grad_x);      // |Gx|, saturado a [0, 255]
cv::addWeighted(abs_grad_x, 0.5, abs_grad_y, 0.5, 0, combined);
```

`cv::convertScaleAbs` toma el valor absoluto y satura, así que los bordes en los dos sentidos se vuelven claros. La magnitud se aproxima con 0,5·|G<sub>x</sub>| + 0,5·|G<sub>y</sub>|, que es la norma L1 escalada: mucho más rápida que la raíz cuadrada y suficiente para umbralizar. Los pesos de 0,5 evitan que la suma pase de 255. En los bordes más fuertes la aproximación no es exacta: cada valor absoluto satura en 255 antes de sumarse.

La comparación entre los dos métodos usa la norma infinito de la diferencia, que es el mayor valor absoluto:

```cpp
double cv::norm(cv::InputArray src1, cv::InputArray src2, int normType = cv::NORM_L2);
```

Se comparan los gradientes `CV_16S`, con su signo y antes de `cv::convertScaleAbs`: el valor absoluto igualaría 300 y −300, y la saturación, 300 y 700.

### Para probar

1. Cambia `CV_16S` por `CV_8U` en las llamadas a `cv::Sobel` que calculan G<sub>x</sub> y G<sub>y</sub>, y quita la línea que imprime la diferencia, porque `cv::norm` exige que las dos matrices sean del mismo tipo. ¿Qué bordes desaparecen de *Sobel: Gradient X*?
2. Calcula la magnitud euclídea con `cv::magnitude` sobre los gradientes en `CV_32F` y compárala con la aproximación L1. ¿En qué orientaciones de borde se separan más?
3. Pasa `ksize = -1` en las llamadas de G<sub>x</sub> y G<sub>y</sub> para usar Scharr, con `scale = 0.25`, porque sus pesos suman cuatro veces más y sin él satura la cuarta parte de la imagen. ¿Se nota en los bordes inclinados?
4. Sustituye las máscaras de Sobel por las de Prewitt del libro en el método manual. ¿Qué cambia en las zonas con textura?

<a id="08_02"></a>
## 08_02 · Detector de Canny

Código: [`08_02_canny_edges`](../../08_edge_detection/08_02_canny_edges/main.cpp)

Pasa una imagen en color a gris y le aplica Canny dos veces con los mismos umbrales (50 y 150): directamente, y después de un suavizado gaussiano de 5 × 5 con σ = 1,4. Así se ve el efecto de la primera etapa del algoritmo, que `cv::Canny` no hace por su cuenta.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 08_02_canny_edges   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./08_02_canny_edges                  # building_facade.png
./08_02_canny_edges mi_foto.jpg      # cualquier imagen en color
```

Se abren cinco ventanas numeradas: la original en color, la gris, *3. Canny Edges (Direct)*, la imagen suavizada y *5. Canny Edges (After Blur)*. Cualquier tecla las cierra. Los umbrales están fijos en el código: no hay barras deslizantes.

### Qué mirar

El programa no escribe nada en la consola. Compara las ventanas 3 y 5.

- **Sin suavizar, la textura se convierte en bordes.** Los detalles finos y el ruido de la fachada pasan el umbral alto en muchos puntos, y la histéresis los conserva porque forman cadenas conectadas. Si cuentas los píxeles blancos de los dos mapas con `cv::countNonZero`, salen 275 322 sin suavizar y 151 103 después del gaussiano, sobre 1 572 528 píxeles.
- **Los bordes que sobreviven al suavizado son los de la estructura**: las molduras, los arcos y las ventanas. Siguen teniendo un píxel de ancho, porque la supresión de no máximos actúa después del suavizado.

### Cómo funciona

```cpp
void cv::Canny(cv::InputArray image, cv::OutputArray edges,
               double threshold1, double threshold2,
               int apertureSize = 3, bool L2gradient = false);
```

- `image`: imagen de 8 bits. El ejemplo le pasa la gris.
- `edges`: el mapa de bordes, binario (0 o 255), del mismo tamaño.
- `threshold1`, `threshold2`: los umbrales bajo y alto de la histéresis (50 y 150 en el ejemplo). El orden no importa, OpenCV toma el menor como T<sub>L</sub>. La relación recomendada T<sub>H</sub>/T<sub>L</sub> está entre 2:1 y 3:1, y aquí es 3:1.
- `apertureSize`: tamaño de la máscara de Sobel interna, 3, 5 o 7.
- `L2gradient`: con `true` la magnitud se calcula como √(G<sub>x</sub>² + G<sub>y</sub>²) y con `false`, el valor por omisión, como |G<sub>x</sub>| + |G<sub>y</sub>|.

`cv::Canny` **no suaviza la imagen**. La primera etapa del algoritmo original es un filtrado gaussiano, pero la función de OpenCV solo aplica el Sobel de `apertureSize`. Si la imagen tiene ruido, hay que pasarle antes un `cv::GaussianBlur`, como hace la segunda versión del ejemplo:

```cpp
cv::GaussianBlur(gray, blurred, cv::Size(5, 5), 1.4);
cv::Canny(blurred, edges_blurred, 50, 150, 3, false);
```

Sin ese paso el ruido genera bordes espurios que la histéresis ya no puede distinguir de los verdaderos, porque también forman cadenas conectadas. `cv::Canny` no suaviza por su cuenta, y la diferencia entre las ventanas 3 y 5 lo muestra.

### Para probar

1. Prueba en la versión suavizada los pares (25, 75) y (100, 300), que guardan la misma razón 3:1. ¿Qué bordes de la fachada se pierden primero?
2. Añade una barra con `cv::createTrackbar` para el umbral alto y deja el bajo en un tercio. ¿A partir de qué valor empiezan a partirse los contornos de las ventanas?
3. Sube la σ del gaussiano a 3, con `cv::Size()` en lugar de `cv::Size(5, 5)` para que el kernel crezca con ella, y baja los umbrales a (15, 45), porque el suavizado debilita el gradiente. ¿Qué detalles desaparecen y cuánto se desplazan los bordes que quedan?
4. Pasa `L2gradient = true`. ¿Cambia el mapa en los bordes inclinados?

<a id="08_03"></a>
## 08_03 · Operador Laplaciano

Código: [`08_03_laplacian_edges`](../../08_edge_detection/08_03_laplacian_edges/main.cpp) y [`points_lines.cpp`](../../08_edge_detection/08_03_laplacian_edges/points_lines.cpp)

Repite el esquema de [08_01](#08_01) con el operador de segundo orden: aplica a mano la máscara del Laplaciano de 4 vecinos y la de 8 vecinos con `cv::filter2D`, y después llama a `cv::Laplacian`. Muestra el valor absoluto de cada resultado y, a partir de la respuesta con signo, el mapa de bordes que dan sus cruces por cero. La carpeta trae otro programa, `points_lines.cpp`, que detecta puntos aislados y líneas en cuatro orientaciones con máscaras de 3 × 3.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 08_03_laplacian_edges 08_03_laplacian_edges_points_lines   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./08_03_laplacian_edges                  # building_facade.png
./08_03_laplacian_edges mi_foto.jpg      # cualquier imagen en color
./08_03_laplacian_edges_points_lines     # puntos y líneas, sobre una escena sintética
```

`08_03_laplacian_edges` abre siete ventanas: la original en color, la gris, *Manual: Laplacian 4-connected*, *Manual: Laplacian 8-connected*, *OpenCV: Laplacian (ksize=1)* y los dos mapas de bordes, *Zero crossings* y *Zero crossings after smoothing (sigma = 1, 5x5)*. Cualquier tecla las cierra.

`08_03_laplacian_edges_points_lines` abre una, *Points and lines*, con la escena y los píxeles que marca cada una de las cinco máscaras. Los círculos amarillos solo señalan dónde están los puntos, que son de un píxel. Sus umbrales se cambian con `--point` (1000) y `--line` (800).

### Qué mirar

Salida de `./08_03_laplacian_edges`:

```
Zero crossings, sigma = 0, window 3x3: t = 91.0, 2.48 % of the pixels
Zero crossings, sigma = 1, window 3x3: t = 23.2, 0.40 % of the pixels
Zero crossings, sigma = 1, window 5x5: t = 23.2, 3.56 % of the pixels
```

Salida de `./08_03_laplacian_edges_points_lines`:

```
Absolute response of each mask (rows) on each structure (columns)
                   point  horizontal    vertical  45 degrees 135 degrees
point               1120         840         840         840         840
horizontal           280         840           0           0           0
vertical             280           0         840           0           0
45 degrees           280           0           0         840           0
135 degrees          280           0           0           0         840
Mask point,       threshold 1000: 4 pixels
Mask horizontal,  threshold  800: 156 pixels
Mask vertical,    threshold  800: 156 pixels
Mask 45 degrees,  threshold  800: 98 pixels
Mask 135 degrees, threshold  800: 98 pixels
Mask point,       threshold  800: 520 pixels
```

- **La máscara manual de 4 vecinos y `cv::Laplacian` coinciden.** El ejemplo usa la máscara con el centro positivo (+4) y OpenCV la de centro negativo (−4) del libro, así que los resultados con signo son opuestos. Tras el valor absoluto, las dos ventanas son idénticas.
- **El Laplaciano marca los dos lados de cada borde.** Un escalón da un lóbulo positivo y otro negativo, y con el valor absoluto los dos se ven blancos, con el cruce por cero, que es donde está el borde, en oscuro entre ellos.
- **La versión de 8 vecinos responde más**, porque suma también las diagonales: los bordes y el ruido de las zonas lisas salen más brillantes. Su respuesta media es más del doble que la de 4 vecinos.
- **El ruido se nota más que en Sobel.** Las cinco primeras ventanas no suavizan antes de derivar, y la segunda derivada amplifica las altas frecuencias más que la primera.
- **Los cruces por cero convierten la respuesta en bordes.** Un píxel se marca si está por debajo de −t y algún vecino por encima de +t, o al revés. Exigir contraste a los dos lados descarta los cruces del ruido, que oscila alrededor de cero sin alejarse.
- **Al suavizar, la ventana tiene que crecer.** Con σ = 1 los dos lóbulos se separan, y una ventana de 3 × 3 ya no alcanza del uno al otro: se queda con el 0,40 % de los píxeles. Con 5 × 5 marca el 3,56 %, y los contornos salen más continuos que sin suavizar.
- **Cada máscara de línea responde solo a su orientación**: 840 sobre la suya y 0 sobre las otras tres. Sobre un punto aislado también responde, pero la tercera parte.
- **La máscara de puntos no es selectiva.** Da 1120 en un punto y 840 en una línea, porque es el Laplaciano de 8 vecinos. Lo que separa los puntos es el umbral: con 1000 quedan los cuatro, y con 800 entran las líneas enteras y son 520 píxeles.

### Cómo funciona

```cpp
void cv::Laplacian(cv::InputArray src, cv::OutputArray dst, int ddepth,
                   int ksize = 1, double scale = 1, double delta = 0,
                   int borderType = cv::BORDER_DEFAULT);
```

- `ddepth`: como en `cv::Sobel`, con signo (`CV_16S` en el ejemplo). Aquí importa aún más, porque lo que localiza el borde es el **cruce por cero**, y sin valores negativos no hay cruce que detectar.
- `ksize`: con 1, el valor por omisión, se usa la máscara 3 × 3 de 4 vecinos del libro. Con valores mayores, impares, OpenCV deriva dos veces con máscaras de Sobel de ese tamaño.
- `scale`, `delta`, `borderType`: como en `cv::Sobel`.

Las dos máscaras manuales son:

```cpp
// 4 vecinos          // 8 vecinos
//  0 -1  0           // -1 -1 -1
// -1  4 -1           // -1  8 -1
//  0 -1  0           // -1 -1 -1
```

El signo es un convenio: con el centro positivo se calcula −∇²f, y el cruce por cero cae en el mismo sitio. Conviene suavizar antes, porque la segunda derivada amplifica el ruido más que la primera. Esa combinación es el LoG del libro.

Los cruces por cero se buscan sobre el Laplaciano con signo, en `CV_32F`. `zeroCrossings` descarta primero los píxeles cuyo valor absoluto no pasa de t. En los que quedan, saca con `cv::minMaxLoc` el mínimo y el máximo de su vecindario:

```cpp
cv::minMaxLoc(laplacian(around), &lowest, &highest);
if (value < 0 ? highest > threshold : lowest < -threshold) {
  edges.at<uchar>(y, x) = 255;
}
```

- `around`: la ventana de 3 × 3 o de 5 × 5 centrada en el píxel, sin la parte que se sale de la imagen.
- `lowest`, `highest`: si el píxel es negativo hace falta un vecino por encima de +t, y basta con mirar el máximo. Si es positivo, el mínimo.
- `threshold` es t, el percentil 95 del valor absoluto de la respuesta. Un umbral fijo no serviría para comparar, porque suavizar reduce la respuesta: t baja de 91 a 23.

En `points_lines.cpp`, cada máscara de línea tiene doses en su orientación y −1 en el resto, y la de puntos, un 8 rodeado de −1. Todas suman cero, y por eso no responden en las zonas lisas. Se aplican con `cv::filter2D` y salida `CV_32F`, para que nada se sature.

### Para probar

1. Suaviza con `cv::GaussianBlur` (σ = 1 y σ = 2) antes de `cv::Laplacian`. ¿Qué pasa con el ruido de las zonas lisas, y con el grosor de los bordes?
2. Muestra el resultado con signo en lugar del valor absoluto (`lap.convertTo(out, CV_8U, 0.5, 128)`). ¿De qué lado de cada borde queda el lóbulo positivo?
3. Cambia el percentil de los cruces por cero de 95 a 90 y a 99. ¿Qué bordes de la fachada son los primeros en desaparecer? Prueba después `./08_03_laplacian_edges_points_lines --line=200`: ¿qué más marca cada máscara?
4. Prueba `ksize = 3` y `ksize = 5`. ¿Se parece el resultado a haber suavizado antes?

<a id="08_04"></a>
## 08_04 · Extracción de contornos

Código: [`08_04_contour_extraction`](../../08_edge_detection/08_04_contour_extraction/main.cpp)

Suaviza la imagen de monedas, saca su mapa de bordes con Canny (umbrales 50 y 100) y extrae los contornos de ese mapa con `cv::findContours`, que convierte los píxeles sueltos de un detector en listas de puntos. Los dibuja sobre negro y sobre la imagen original, y cuenta cuántos ha encontrado.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 08_04_contour_extraction   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./08_04_contour_extraction                  # coins.png
./08_04_contour_extraction mi_foto.jpg      # cualquier imagen en color
```

Se abren seis ventanas: la original, la gris, la suavizada, *Canny Edges*, *Contours Only* (contornos en rojo sobre negro) y *Contours Overlay* (contornos en verde sobre la imagen). Cualquier tecla las cierra.

### Qué mirar

```
Image loaded: 1448x1086 pixels

Total contours found: 549

Press any key to exit...
```

- **Más de quinientos contornos para ocho monedas.** `cv::findContours` rastrea la frontera de cada región **blanca**, y un borde de Canny es un trazo blanco de un píxel de ancho, no una región rellena: el contorno rodea el trazo por sus dos lados, y un trazo cerrado da dos contornos, el exterior y el del agujero. Cualquier detalle que Canny marque dentro de una moneda suma los suyos.
- **Para contar objetos hay que partir de regiones, no de bordes.** Con una imagen umbralizada, cada moneda es una región maciza y da un solo contorno exterior. Es lo que hacen [08_05](#08_05) y el ejemplo 10_02 del capítulo 10.

### Cómo funciona

```cpp
void cv::findContours(cv::InputArray image,
                      cv::OutputArrayOfArrays contours,
                      cv::OutputArray hierarchy, int mode, int method,
                      cv::Point offset = cv::Point());
```

- `image`: imagen binaria de un canal (aquí, el mapa de Canny). Todo píxel distinto de cero cuenta como blanco, y la función rastrea la frontera de cada región blanca.
- `contours`: un vector de vectores de `cv::Point`, con la lista de puntos de cada contorno.
- `hierarchy`: un `cv::Vec4i` por contorno con los índices del siguiente, el anterior, el primer hijo y el padre (−1 si no hay). Dice qué contorno es el agujero de cuál.
- `mode`: qué contornos se devuelven. `cv::RETR_EXTERNAL` solo los exteriores, `cv::RETR_LIST` todos sin jerarquía y `cv::RETR_TREE`, el del ejemplo, todos con su jerarquía completa.
- `method`: cómo se guardan los puntos. `cv::CHAIN_APPROX_SIMPLE`, el del ejemplo, comprime los tramos rectos a sus extremos, y `cv::CHAIN_APPROX_NONE` conserva todos los píxeles.

El algoritmo es el seguimiento de bordes de Suzuki y Abe (1985), que además de trazar cada contorno establece la jerarquía de anidamiento. Para dibujarlos:

```cpp
cv::drawContours(img, contours, -1, cv::Scalar(0, 0, 255), 2, cv::LINE_8, hierarchy, 5);
```

El índice −1 pide todos los contornos, y `maxLevel` dice cuántos niveles de la jerarquía se dibujan, contando como primero el de los contornos más externos. En `coins.png` hay cinco, así que con 5 salen los 549. Con 4 faltarían los siete más profundos, y con 1 solo se verían los círculos de las monedas: su borde exterior es un trazo cerrado, y los contornos del relieve quedan anidados más adentro. Eso es lo que hace OpenCV 4.6. En la 4.10, el índice −1 los dibuja todos y `maxLevel` no influye.

### Para probar

1. Cambia `cv::RETR_TREE` por `cv::RETR_EXTERNAL`. ¿Cuántos contornos quedan?
2. Sustituye Canny por `cv::threshold` con un umbral de 170 y `cv::THRESH_BINARY_INV`. ¿Cuántos contornos salen ahora, y cuántos tienen un área mayor que la de una moneda pequeña (`cv::contourArea`)?
3. Recorre `hierarchy` y cuenta los contornos sin padre y los que sí lo tienen. ¿Cuadra con la idea de que cada trazo cerrado da dos?
4. Cambia `cv::CHAIN_APPROX_SIMPLE` por `cv::CHAIN_APPROX_NONE` y suma los puntos de todos los contornos en los dos casos. ¿Cuánto ahorra la compresión?

<a id="08_05"></a>
## 08_05 · Código de cadena

Código: [`08_05_chain_code`](../../08_edge_detection/08_05_chain_code/main.cpp)

Binariza una imagen con cuatro figuras (un cuadrado, un círculo, un triángulo y un rombo), extrae sus contornos exteriores y construye el código de Freeman de 8 direcciones de cada uno, con su primera diferencia. Imprime ambos y dibuja las direcciones como flechas sobre el contorno.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 08_05_chain_code   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./08_05_chain_code                  # shapes.png
./08_05_chain_code mi_silueta.png   # cualquier imagen con objetos oscuros sobre fondo claro
```

La imagen por defecto es `data/shapes.png`, cuatro figuras negras sobre blanco. Se abren cinco ventanas: la original, la gris, la binaria (umbral de 127, invertida), *Contours with Landmarks* y *Chain Code Directions*. En las dos últimas, el círculo rojo es el punto de partida de cada contorno y el azul, su centroide (la media de sus puntos). En la última, las flechas rojas, una cada pocos puntos, son las direcciones del código. Cualquier tecla las cierra.

### Qué mirar

```
Total contours found: 4

--- Contour #1 ---
  Points: 272
  Area: 4300.00 pixels²
  Chain Code Length: 272
  Chain Code: 56565655656556565655656556565655656556565655656565... (272 total)
  First Diff: 21717170171701717170171701717170171701717170171717... (272 total)

--- Contour #2 ---
  Points: 280
  Area: 9800.00 pixels²
  Chain Code Length: 280
  Chain Code: 55555555555555555555555555555555555555555555555555... (280 total)
  First Diff: 20000000000000000000000000000000000000000000000000... (280 total)

--- Contour #3 ---
  Points: 280
  Area: 7704.00 pixels²
  Chain Code Length: 280
  Chain Code: 54444444454444544545454545455455555555556556565656... (280 total)
  First Diff: 27000000017000170171717171710710000000001701717171... (280 total)

--- Contour #4 ---
  Points: 400
  Area: 10000.00 pixels²
  Chain Code Length: 400
  Chain Code: 66666666666666666666666666666666666666666666666666... (400 total)
  First Diff: 20000000000000000000000000000000000000000000000000... (400 total)
...
```

Los contornos salen en orden inverso al de lectura de sus puntos de partida: el 1 es el triángulo, el 2 el rombo, el 3 el círculo y el 4 el cuadrado. Al final se imprime la leyenda de las ocho direcciones.

- **Cada lado recto es una racha de un solo dígito.** El cuadrado empieza en su esquina superior izquierda y baja por el lado izquierdo (6), y el rombo arranca en su vértice superior y baja en diagonal hacia la izquierda (5). El recorrido va en sentido antihorario tal como se ve en pantalla.
- **Una recta que no es horizontal, vertical ni diagonal alterna dos direcciones contiguas**: el lado del triángulo es 5656565565..., con el 6 suelto entre los 5. El círculo pasa por todas las direcciones.
- **La primera diferencia es cero a lo largo de un lado horizontal, vertical o diagonal** y solo cambia en los giros. Como girar la figura 90° suma la misma constante a todos los dígitos, la primera diferencia no cambia con esos giros. Con 45° sí cambia: la rejilla vuelve a dibujar la figura, y los 400 saltos del cuadrado pasan a ser los 280 del rombo.
- **Hay un dígito por punto del contorno**: 400 saltos el cuadrado y 280 el rombo, como dice el libro. El último salto vuelve del último punto al primero, y por eso la primera diferencia, que también es circular, empieza en 2: el giro de 90° de la esquina de partida. El área es la del polígono que pasa por los centros de los píxeles: 10000 para un cuadrado que ocupa 101 × 101 píxeles.

### Cómo funciona

No hay función de OpenCV que calcule el código de cadena: se recorre la lista de puntos que devuelve `cv::findContours` y se traduce cada salto a una de las ocho direcciones.

```cpp
std::vector<int> computeChainCode(const std::vector<cv::Point> & contour);
```

Para cada par de puntos consecutivos calcula `dx` y `dy`, que siempre valen −1, 0 o 1, y los traduce a un dígito: 0 al este y el resto en sentido antihorario (2 arriba, 4 al oeste, 6 abajo). El eje y de la imagen crece hacia abajo, así que «arriba» es `dy = -1`. Un `CV_Assert` comprueba que ningún salto sea mayor que un píxel.

El contorno debe extraerse con `cv::CHAIN_APPROX_NONE`:

```cpp
cv::findContours(binary, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
```

Con `cv::CHAIN_APPROX_SIMPLE`, la opción habitual, solo se guardan los extremos de cada tramo recto, los saltos dejan de ser de un píxel y el código de cadena pierde su sentido. `cv::RETR_EXTERNAL` se queda con la silueta de cada figura.

`computeFirstDifference` resta a cada dígito el anterior, módulo 8, también de forma circular (el primero se compara con el último), y el área se calcula con la fórmula del área de Gauss (*shoelace*) sobre los mismos puntos, que es lo que hace `cv::contourArea` por dentro. Antes de todo, `cv::threshold` con un umbral fijo de 127 y `cv::THRESH_BINARY_INV` deja las figuras en blanco, que es lo que espera `cv::findContours`.

### Para probar

1. Quita de `computeChainCode` el salto que cierra el contorno (que el bucle llegue solo hasta el penúltimo punto). ¿Desaparece algún giro de la primera diferencia del cuadrado? ¿Y qué cambia en la del triángulo?
2. Calcula el histograma de direcciones de cada contorno. ¿Tienen el cuadrado y el rombo el mismo perfil desplazado una casilla?
3. Normaliza el código respecto al punto de partida: de todas sus rotaciones circulares, quédate con la menor. ¿Da el mismo código el cuadrado si empiezas a recorrerlo desde otra esquina?
4. Cambia `cv::CHAIN_APPROX_NONE` por `cv::CHAIN_APPROX_SIMPLE`. Imprime `contours[i].size()` antes de llamar a `computeChainCode`: ¿cuántos puntos quedan en el cuadrado, y qué hace el `CV_Assert`?

---

[Índice de guías](README.md) · [English version](../en/08_edge_detection.md)
