<!-- source_digest: 9e5c799a6316 -->
# Capítulo 4 · Operaciones sobre el píxel y filtrado espacial

[English version](../en/04_pixel_and_filtering.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 4 del libro. Cada apartado corresponde a un ejemplo del directorio [`04_pixel_and_filtering`](../../04_pixel_and_filtering/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [04_01](#04_01) | Calcula el negativo y una umbralización binaria recorriendo la imagen píxel a píxel | *Transformaciones píxel a píxel* |
| [04_02](#04_02) | Filtra con una máscara de media y con las dos de Sobel mediante `cv::filter2D` | *Convolución* |
| [04_03](#04_03) | Combina dos círculos binarios con AND, OR, XOR y NOT | *Transformaciones lógicas* |
| [04_04](#04_04) | Aplica la gamma, la logarítmica y el negativo con una tabla de consulta y mide lo que ahorra | *Transformaciones de intensidad no lineales* |
| [04_05](#04_05) | Recorre los cuatro filtros de suavizado con máscaras crecientes y los compara sobre ruido de sal y pimienta | *Suavizado* |
| [04_06](#04_06) | Introduce y corrige los tres defectos típicos de un sensor: bandeado, líneas perdidas y píxeles muertos o calientes | *Corrección de defectos radiométricos* |

<a id="04_01"></a>
## 04_01 · Operaciones píxel a píxel

Código: [`04_01_point_operations`](../../04_pixel_and_filtering/04_01_point_operations/main.cpp)

Lee una imagen en gris y le aplica las dos operaciones píxel a píxel más sencillas: el negativo y una umbralización binaria con T = 128. Las dos se programan con un doble bucle explícito, para que se vea que cada píxel de salida depende solo del píxel de entrada que ocupa su misma posición.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 04_01_point_operations   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./04_01_point_operations                  # starry_night.png
./04_01_point_operations mi_foto.jpg      # cualquier imagen, que se lee en gris
```

Se abren tres ventanas: *Original*, *Inverse (Negative)* y *Binary Threshold*. Cualquier tecla las cierra. Las imágenes grandes se muestran reducidas a 800 píxeles de lado como máximo, pero se procesan a resolución completa.

### Qué mirar

```
=== Pixel-to-Pixel Transformations ===
Image size: 1405x1120

1. Applying inverse transformation...
   Formula: output = 255 - input

2. Applying binary threshold...
   Threshold value: 128
   Formula: output = (input > 128) ? 255 : 0
```

- **El negativo invierte el orden de los niveles, pero no pierde información.** Aplicarlo dos veces devuelve la imagen original, y los detalles claros sobre fondo oscuro pasan a ser oscuros sobre fondo claro.
- **La umbralización sí la pierde.** De 256 niveles quedan dos, y lo que separa lo blanco de lo negro es solo el valor de T. El criterio es estricto (`input > 128`): un píxel que valga exactamente 128 queda en negro.
- **Ninguna de las dos mira a los vecinos.** Por eso el bucle podría recorrer los píxeles en cualquier orden, y por eso las dos se pueden tabular, como hace [04_04](#04_04).

### Cómo funciona

Los dos bucles leen cada píxel con `src.at<uchar>(y, x)`, que exige una imagen de un canal de 8 bits: de ahí que se lea con `cv::IMREAD_GRAYSCALE`. En la práctica ninguna de las dos operaciones se programa así. El negativo se escribe en una línea, `cv::Mat inverse = 255 - src;`, y la umbralización tiene función propia:

```cpp
double cv::threshold(cv::InputArray src, cv::OutputArray dst,
                     double thresh, double maxval, int type);
```

- `thresh`: el valor del umbral.
- `maxval`: el valor que se asigna a los píxeles que lo superan (255 para obtener una imagen binaria).
- `type`: `cv::THRESH_BINARY` deja en `maxval` lo que supera el umbral, y su versión invertida, `cv::THRESH_BINARY_INV`, lo que no lo supera. Hay también `cv::THRESH_TRUNC`, que recorta los valores altos, y `cv::THRESH_TOZERO`, que anula los bajos.
- Añadiendo `cv::THRESH_OTSU` al tipo (`cv::THRESH_BINARY | cv::THRESH_OTSU`), el umbral se calcula a partir del histograma (capítulo 5) por el método de Otsu, que se desarrolla en el capítulo 10 ([10_01](10_region_segmentation.md#10_01)), y el valor de `thresh` se ignora.
- Devuelve el umbral usado: el que se pasó o, con Otsu, el calculado.

La llamada equivalente al bucle del ejemplo es `cv::threshold(src, thresholded, 128, 255, cv::THRESH_BINARY)`. Para la gamma o el contraste tampoco hace falta recorrer la imagen: basta con tabular los 256 resultados posibles con `cv::LUT`, como en [04_04](#04_04).

### Para probar

1. Sustituye `applyInverse` por `255 - src` y `applyThreshold` por `cv::threshold`, y compara cada par de resultados con `cv::norm(a, b, cv::NORM_INF)`. ¿Son idénticos?
2. Mide con `cv::getTickCount` lo que tarda el doble bucle y lo que tarda `cv::threshold`. ¿Cuántas veces más rápida es la función de OpenCV?
3. Prueba los umbrales 64 y 192. ¿Qué partes del cuadro aparecen y desaparecen?
4. Usa `cv::THRESH_BINARY | cv::THRESH_OTSU` e imprime el valor que devuelve `cv::threshold`. ¿Se parece al 128 elegido a mano?

<a id="04_02"></a>
## 04_02 · Convolución

Código: [`04_02_convolution`](../../04_pixel_and_filtering/04_02_convolution/main.cpp)

Pasa una imagen en gris a coma flotante y la filtra con tres máscaras de 3 × 3 mediante `cv::filter2D`: un filtro de media, que la emborrona, y las dos máscaras de Sobel, que responden a los cambios de intensidad en horizontal y en vertical y son la base de la detección de bordes del capítulo 8.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 04_02_convolution   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./04_02_convolution                  # starry_night.png
./04_02_convolution mi_foto.jpg      # cualquier imagen, que se lee en gris
```

Se abren cuatro ventanas: *Original*, *Box Filter (Blur)*, *Sobel Y (Horizontal Edges)* y *Sobel X (Vertical Edges)*. Cualquier tecla las cierra.

### Qué mirar

```
=== Neighborhood Transformations (Spatial Filtering) ===
Image size: 1405x1120

Kernels applied:
1. Box filter (3x3 averaging) - Smoothing
2. Sobel Y - Horizontal edge detection
3. Sobel X - Vertical edge detection
```

- **Con 3 × 3 la media apenas se nota.** Emborrona, pero el vecindario es tan pequeño que hay que fijarse en los detalles finos para ver la diferencia. [04_05](#04_05) muestra lo que pasa al agrandar la máscara.
- **Las respuestas de Sobel tienen signo.** El programa muestra `0,5 + 0,5·r`, de modo que una zona uniforme sale gris medio, un aumento de intensidad hacia la derecha (Sobel X) o hacia abajo (Sobel Y) sale claro, y una disminución sale oscura. Las respuestas grandes se ven blancas o negras, porque `cv::imshow` recorta a [0, 1] las imágenes en coma flotante.
- **Cada máscara ve una sola orientación.** Sobel X responde a los bordes verticales (cambios en horizontal), y Sobel Y, a los horizontales. Un borde diagonal aparece en las dos.

### Cómo funciona

La imagen se lee en gris y se convierte a `CV_32F` en el rango [0, 1] (`src.convertTo(src, CV_32F, 1.0 / 255.0)`), un tipo con signo en el que caben las respuestas negativas. Las tres máscaras se aplican con la misma función:

```cpp
void cv::filter2D(cv::InputArray src, cv::OutputArray dst, int ddepth,
                  cv::InputArray kernel, cv::Point anchor = cv::Point(-1, -1),
                  double delta = 0, int borderType = cv::BORDER_DEFAULT);
```

- `ddepth`: profundidad de la salida. Con -1 se conserva la de entrada, pero con coeficientes negativos, como los de Sobel, hace falta un tipo con signo: en 8 bits sin signo las respuestas negativas se saturarían a 0. Por eso el ejemplo convierte antes la imagen y pasa `src.depth()`, que ya es `CV_32F`.
- `kernel`: la máscara, en coma flotante y de un canal. La de media se divide entre 9 para que sume 1 y conserve el brillo medio.
- `anchor` y `delta`: el punto de la máscara que se apoya sobre el píxel (por defecto, el centro) y un valor que se suma al resultado, útil para centrar en un gris medio las respuestas con signo. El ejemplo hace ese centrado después, con `convertTo(dst, CV_32F, 0.5, 0.5)`, que además escala.
- `borderType`: la estrategia de bordes, de la sección *El suavizado como convolución*. Por defecto, reflejar.

`cv::filter2D` aplica la máscara tal como está escrita, sin voltearla: calcula una correlación, no una convolución estricta (el recuadro *Convolución frente a correlación* del libro). Por eso las máscaras de Sobel se escriben con el signo que se quiere ver en el resultado: la columna derecha positiva en Sobel X y la fila de abajo positiva en Sobel Y, porque el eje *y* de la imagen apunta hacia abajo. Es el mismo convenio de `cv::Sobel`.

```
Sobel X          Sobel Y
-1  0  1         -1 -2 -1
-2  0  2          0  0  0
-1  0  1          1  2  1
```

Las máscaras se declaran con el **inicializador por comas**, que las rellena por filas:

```cpp
cv::Mat kernel = (cv::Mat_<float>(3, 3) <<
  1, 1, 1,
  1, 1, 1,
  1, 1, 1);
return kernel / 9.0f;    // que sume 1
```

`cv::Mat_<T>` fija el tipo de elemento en la propia declaración, que es lo que permite el mecanismo: el operador `<<` escribe el primer coeficiente y devuelve un objeto auxiliar, y cada coma, una sobrecarga de `operator,`, deposita el siguiente. Los paréntesis son obligatorios: sin ellos, las comas separarían declaradores y la sobrecarga no llegaría a aplicarse. Es la forma canónica de escribir una matriz pequeña con coeficientes literales.

### Para probar

1. Voltea las máscaras de Sobel con `cv::flip(kernel, kernel, -1)` antes de filtrar. ¿Qué cambia en las ventanas, y qué no cambia?
2. Quita la conversión a `CV_32F` y filtra la imagen de 8 bits con `ddepth = -1`. ¿Qué queda de las respuestas negativas?
3. Combina las dos respuestas con `cv::magnitude(edges_x, edges_y, mag)`, que calcula la raíz cuadrada de la suma de sus cuadrados, y muestra el resultado. ¿Qué bordes recoge que cada máscara por separado no recogía?
4. Compara `edges_x` con el resultado de `cv::Sobel(src, dst, CV_32F, 1, 0, 3)` usando `cv::norm`. ¿Coinciden?

<a id="04_03"></a>
## 04_03 · Operaciones lógicas

Código: [`04_03_bitwise_operations`](../../04_pixel_and_filtering/04_03_bitwise_operations/main.cpp)

Genera dos imágenes binarias de 400 × 400, cada una con un círculo blanco de radio 100, con los centros separados 40 píxeles en horizontal, y las combina con las cuatro operaciones lógicas. No lee ninguna imagen.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 04_03_bitwise_operations   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./04_03_bitwise_operations
```

No admite más argumento que `--help`. Se abren seis ventanas: *Circle 1*, *Circle 2*, *AND (Intersection)*, *OR (Union)*, *XOR (Difference)* y *NOT (Inverted)*. Cualquier tecla las cierra.

### Qué mirar

```
=== Logical (Bitwise) Operations ===
Created two overlapping circles (offset: 40px)
AND: Intersection of circles
OR: Union of circles
XOR: Symmetric difference (non-overlapping regions)
NOT: Inverted circle 1
```

- **AND y OR son la intersección y la unión.** AND deja en blanco solo la zona en la que se solapan los círculos, y OR, la silueta de los dos juntos.
- **XOR es la unión menos la intersección**: dos medias lunas, las partes de cada círculo que no comparte con el otro. Es la operación que marca dónde difieren dos imágenes binarias.
- **NOT tiene un solo operando**: invierte el círculo 1, que queda negro sobre fondo blanco.

### Cómo funciona

Cada círculo se dibuja sobre una imagen negra de un canal (`cv::Mat::zeros(size, CV_8UC1)`) con `cv::circle` y el grosor `cv::FILLED`, que lo rellena. Los píxeles valen, por tanto, 0 o 255.

```cpp
void cv::bitwise_and(cv::InputArray src1, cv::InputArray src2,
                     cv::OutputArray dst, cv::InputArray mask = cv::noArray());
```

- `src1`, `src2`: imágenes del mismo tamaño y tipo, operadas canal a canal.
- `dst`: el resultado, del mismo tamaño y tipo.
- `mask`: máscara opcional de un canal. Solo se calculan los píxeles en los que no vale cero. El resto de `dst` queda como estaba, o a cero si `dst` se crea en la llamada.
- Existen igualmente `cv::bitwise_or`, `cv::bitwise_xor` y `cv::bitwise_not`, esta última con un solo operando.

Las operaciones son **bit a bit**. Con imágenes que solo valen 0 y 255 (los ocho bits a 0 o los ocho a 1), operar bit a bit equivale a operar con valores lógicos. Con niveles intermedios ya no es así: 200 AND 100 vale 64, porque solo comparten un bit.

### Para probar

1. Separa más los centros, hasta 200 píxeles o más. ¿Qué queda del AND? ¿En qué se convierte el XOR?
2. Cuenta los píxeles blancos de cada resultado con `cv::countNonZero`. ¿Se cumple que el área del OR es la suma de las de los dos círculos menos la del AND?
3. Usa el círculo 2 como máscara para invertir solo esa zona de una fotografía. La máscara debe tener el tamaño de la imagen, así que recorta antes la fotografía a 400 × 400: `cv::bitwise_not(foto(cv::Rect(0, 0, 400, 400)), salida, circle2)`. ¿Qué vale `salida` fuera del círculo?
4. Sustituye uno de los círculos por una imagen en gris con niveles intermedios. ¿Sigue teniendo sentido leer el AND como una intersección?

<a id="04_04"></a>
## 04_04 · Transformaciones de intensidad

Código: [`04_04_intensity_transforms`](../../04_pixel_and_filtering/04_04_intensity_transforms/main.cpp)

Lee una imagen en color y le aplica tres curvas de intensidad (la gamma, con exponentes 0,45 y 2,2, la logarítmica y el negativo) a través de una tabla de consulta de 256 entradas. Termina aplicando la misma gamma de dos formas, evaluando la potencia en cada valor de la imagen y con la tabla, y compara el tiempo y el resultado de los dos caminos.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 04_04_intensity_transforms   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./04_04_intensity_transforms                  # building_facade.png
./04_04_intensity_transforms mi_foto.jpg      # cualquier imagen, que se lee en color
```

Se abren cinco ventanas: *Original*, *Gamma 0.45 (brighter)*, *Gamma 2.2 (darker)*, *Logarithmic* y *Negative*. Cualquier tecla las cierra.

### Qué mirar

```
=== Intensity Transforms Demo ===
Image loaded: 1448x1086 pixels

=== Cost of applying the same gamma ===
Pixel by pixel: 4717584 calls to std::pow, 69.9067 ms
Look-up table:  256 calls to std::pow, 0.640149 ms
Largest difference between both results: 0
```

- **El resultado es el mismo hasta el último bit**: la mayor diferencia entre los dos caminos es 0. La tabla no aproxima nada, guarda exactamente los 256 valores que el bucle calcularía una y otra vez.
- **Se cuentan valores, no píxeles.** 4 717 584 es 1448 × 1086 × 3: la imagen está en color, y el bucle evalúa `std::pow` una vez por canal. La tabla lo hace 256 veces en total, y `cv::LUT` la aplica a los tres canales.
- **Los tiempos dependen de la máquina, el orden de magnitud no.** En cuatro ejecuciones, el bucle tardó entre 65 y 81 ms, y la tabla, alrededor de 0,6 ms: más de cien veces menos.
- **0,45 aclara y 2,2 oscurece.** Con *r* en [0, 1], *r*^0,45 ≥ *r*: los tonos medios suben, y el negro y el blanco no se mueven. Con 2,2 ocurre lo contrario.

### Cómo funciona

La tabla se construye muestreando la curva en los 256 niveles:

```cpp
cv::Mat buildLut(const std::function<double(double)> & curve)
{
  cv::Mat lut(1, Config::LEVELS, CV_8U);
  for (int i = 0; i < Config::LEVELS; i++) {
    const double r = i / (Config::LEVELS - 1.0);
    lut.at<uchar>(i) = cv::saturate_cast<uchar>(curve(r) * 255.0);
  }
  return lut;
}
```

Cada nivel se normaliza a [0, 1], se evalúa la curva y se vuelve a escalar a [0, 255], saturando con `cv::saturate_cast` por si la curva se sale del rango. Las curvas son funciones lambda: `std::pow(r, 0.45)`, `std::pow(r, 2.2)`, `std::log1p(r) / std::log(2.0)` (dividida entre log 2 para que el blanco siga siendo blanco) y `1.0 - r`. La misma `buildLut` sirve para todas, porque el coste de rellenar la tabla no depende de la curva.

La tabla se aplica con una sola llamada:

```cpp
void cv::LUT(cv::InputArray src, cv::InputArray lut, cv::OutputArray dst);
```

- `src`: imagen de entrada, de 8 bits. Puede tener varios canales.
- `lut`: la tabla, una matriz de 1 × 256 con la salida de cada nivel. Con un canal se aplica a todos, y con tantos como `src`, cada canal usa el suyo, lo que permite corregir una dominante de color.
- `dst`: el resultado, del mismo tamaño y número de canales que `src`, y con la profundidad de `lut`.

La comparación de coste (`compareCost`) recorre cada fila con `per_pixel.ptr<uchar>(y)` y un índice plano de `cols × channels` elementos, y evalúa `std::pow` en cada uno. Los tiempos se miden con `cv::getTickCount` y `cv::getTickFrequency`, y la diferencia entre los dos resultados con `cv::norm(per_pixel, with_lut, cv::NORM_INF)`, que da el mayor valor absoluto.

### Para probar

1. Construye una tabla de tres canales (`CV_8UC3`, de 1 × 256) con una gamma distinta para cada canal. ¿Se puede corregir así una dominante de color?
2. Sustituye en `compareCost` la potencia por una función más cara, por ejemplo `std::pow` seguida de `std::log1p`. ¿Cuál de los dos tiempos cambia?
3. Ejecútalo con una imagen pequeña y con una grande. ¿Cómo crece cada tiempo con el número de píxeles?
4. Escribe la tabla de un estiramiento lineal de contraste entre dos niveles *a* y *b*. ¿Qué hace `cv::saturate_cast` con los valores que caen fuera de [0, 255]?
5. Ejecútalo sobre `../../data/test_chart.png`, la carta de prueba del libro, y mira la esfera sombreada (fila 2, columna 2 de la carta). ¿Qué valor de gamma deja ver mejor la zona en sombra, y qué le pasa entonces al degradado del fondo?

<a id="04_05"></a>
## 04_05 · Suavizado

Código: [`04_05_smoothing`](../../04_pixel_and_filtering/04_05_smoothing/main.cpp)

Recorre los cuatro filtros de suavizado del capítulo (media, gaussiano, mediana y bilateral) con máscaras de tamaño creciente, de 1 × 1 a 29 × 29, para ver cómo se degrada la imagen a medida que la vecindad se ensancha. Termina con la comparación más instructiva: el mismo ruido de sal y pimienta tratado con un gaussiano y con una mediana.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 04_05_smoothing   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./04_05_smoothing                  # starry_night.png
./04_05_smoothing mi_foto.jpg      # cualquier imagen, que se lee en color
```

La secuencia transcurre en una sola ventana, *Smoothing Demo*: el nombre de cada filtro durante 1,5 s y, después, sus 15 resultados (k = 1, 3, ..., 29), de 100 ms cada uno, con el tamaño de la máscara en verde en la esquina. Al terminar se abren tres ventanas más, *Noisy (salt & pepper 5%)*, *Gaussian 5x5 on noisy (smudges remain)* y *Median 5x5 on noisy (noise removed)*, que quedan abiertas hasta que se pulsa una tecla. Una tecla pulsada durante la secuencia salta al filtro siguiente.

### Qué mirar

```
=== Smoothing Filters Demo ===
Image: ../../data/starry_night.png (1405x1120)
Press any key to skip to next filter...
  Homogeneous Blur (normalized box filter)...
  Gaussian Blur (weighted average)...
  Median Blur (good for salt-and-pepper noise)...
  Bilateral Filter (edge-preserving)...
  Noise comparison (salt-and-pepper, 5% of pixels)...
    PSNR against the original: noisy 18.2 dB, Gaussian 5x5 24.3 dB, median 5x5 24.6 dB
Demo completed. Press any key on an image window to exit.
```

- **La media y el gaussiano emborronan a ritmos distintos.** Con el mismo tamaño de máscara, la media pesa igual a todos los vecinos y el gaussiano concentra el peso en el centro, así que a igual k el gaussiano emborrona menos.
- **La mediana no promedia, elige.** Cada píxel toma un valor que ya existía en su vecindario, y los bordes entre regiones no se difuminan como con la media.
- **El bilateral suaviza las zonas uniformes y respeta los contornos**, porque los vecinos con un nivel muy distinto apenas pesan.
- **Sal y pimienta: el gaussiano reparte, la mediana descarta.** El gaussiano extiende cada píxel corrupto entre sus vecinos y deja manchas grises donde antes había puntos. La mediana los elimina, porque un valor extremo nunca gana una votación por la mediana. El ruido se genera con semilla fija, así que es el mismo en cada ejecución.
- **El PSNR le pone un número, y ve menos que el ojo.** Mide cuánto se parece una imagen a la original, y cuanto más alto, más se parece. La ruidosa se queda en 18,2 dB y los dos filtros la suben casi lo mismo, a 24,3 y 24,6 dB, aunque solo la mediana ha quitado los puntos. La razón es que el PSNR promedia sobre todos los píxeles: el gaussiano deja manchas, pero conserva más las pinceladas, y la mediana no deja puntos, pero borra más detalle.

### Cómo funciona

Cada filtro se aplica en un bucle con `k = 1, 3, ..., 29`. Las cuatro llamadas comparten estructura:

```cpp
void cv::blur(cv::InputArray src, cv::OutputArray dst, cv::Size ksize);
void cv::GaussianBlur(cv::InputArray src, cv::OutputArray dst,
                      cv::Size ksize, double sigmaX, double sigmaY = 0);
void cv::medianBlur(cv::InputArray src, cv::OutputArray dst, int ksize);
void cv::bilateralFilter(cv::InputArray src, cv::OutputArray dst, int d,
                         double sigmaColor, double sigmaSpace);
```

- `ksize`, de `cv::blur`, `cv::GaussianBlur` y `cv::medianBlur`: el tamaño de la máscara. En `cv::GaussianBlur` y `cv::medianBlur` debe ser impar, mientras que `cv::blur` admite valores pares, pero desplaza la imagen medio píxel. El ejemplo usa `cv::Size(k, k)` y `k`.
- `sigmaX`, `sigmaY`, de `cv::GaussianBlur`: las anchuras de la campana. Con valor 0 OpenCV las deduce del tamaño de la máscara, que es lo que hace el ejemplo, y si se indica solo `sigmaX` se usa el mismo valor en los dos ejes.
- `d`, `sigmaColor`, `sigmaSpace`, de `cv::bilateralFilter`: el diámetro de la vecindad y las dos desviaciones, la de rango y la espacial, de la sección *Filtro bilateral*. El ejemplo usa `d = k`, `sigmaColor = 2k` y `sigmaSpace = k/2`. Aumentar `sigmaColor` hace que se mezclen píxeles cada vez más distintos, con lo que el filtro deja de respetar los bordes y se parece cada vez más al gaussiano.

Con `k = 1` ninguno de los cuatro cambia la imagen: es el punto de partida de cada secuencia.

La comparación final (`demoNoiseComparison`) pone a blanco o a negro, de forma alterna, tantos píxeles como el 5 % del total, en posiciones aleatorias generadas con `cv::RNG(12345)`, y aplica sobre esa imagen `cv::GaussianBlur(noisy, gaussian_result, cv::Size(5, 5), 0)` y `cv::medianBlur(noisy, median_result, 5)`. El PSNR de las tres imágenes respecto a la limpia es 10 log₁₀(R² / MSE), en decibelios, donde MSE es el error cuadrático medio:

```cpp
double cv::PSNR(cv::InputArray src1, cv::InputArray src2, double R = 255.);
```

- `src1`, `src2`: dos imágenes del mismo tamaño y tipo. Con imágenes en color, el error se promedia también entre los tres canales.
- `R`: el valor más alto que puede tomar un píxel, 255 en las imágenes de 8 bits, que es el valor por defecto.

### Para probar

1. Sube `DELAY_BLUR` a 1000 para ver cada tamaño con calma. ¿A partir de qué tamaño de máscara pierde cada filtro los detalles finos?
2. En el bilateral, fija `sigmaSpace` y prueba `sigmaColor` = 50, 150 y 300. ¿Se parece cada vez más al gaussiano?
3. Repite la comparación final con ruido gaussiano (`cv::randn`) en lugar de sal y pimienta. ¿Cuál de los dos filtros sale ganando ahora?
4. Pasa a `cv::blur` un tamaño par, 4 × 4, y compáralo con 3 × 3 y con 5 × 5. ¿Se aprecia el desplazamiento de medio píxel?

<a id="04_06"></a>
## 04_06 · Defectos de un sensor

Código: [`04_06_sensor_defects`](../../04_pixel_and_filtering/04_06_sensor_defects/main.cpp)

Introduce en una imagen aérea los tres defectos típicos de un sensor (bandeado, líneas perdidas y píxeles muertos o calientes) y los corrige uno a uno. Como los defectos los pone el propio programa, la imagen original se conoce y se puede medir el error que queda.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 04_06_sensor_defects   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./04_06_sensor_defects                  # aerial_view.png
./04_06_sensor_defects mi_foto.jpg      # cualquier imagen de 100 × 100 o más, que se lee en color
```

Se abren cinco ventanas: la imagen con los tres defectos (*1. With the three defects*), el resultado de cada corrección (*2. Banding corrected*, *3. Lost lines rebuilt* y *4. Dead and hot pixels replaced*) y los píxeles sanos que marca cada criterio (*Healthy pixels marked: one condition (left) and both (right)*). Cualquier tecla las cierra.

### Qué mirar

```
=== Sensor defects ===
Image: 1448x1086 pixels
Banding: columns 579 to 714, 14.0 % of the band saturated by the gain
Lost lines: 2 groups of 7 rows
Dead and hot pixels: 3838

Corrected: 197 columns (61 of them outside the band), 14 rows and 3429 pixels
Healthy pixels marked as dead or hot:
  far from the median:               189595 (12.1 % of the image)
  far from the median and saturated: 102
Mean error against the original: 1.60 levels outside the band, 7.41 inside
```

- **Una condición no basta para encontrar los píxeles muertos.** Apartarse de la mediana también lo hacen los bordes y los detalles finos: con ese único criterio se marcaría el 12,1 % de la imagen, toda ella sana. Un píxel muerto o caliente está además en un extremo del rango en los tres canales, y al exigir las dos cosas quedan 102.
- **Lo que se satura no se recupera.** La ganancia de 1,55 lleva a 255 el 14 % de los valores de la banda. Dividir por la ganancia los devuelve a un mismo nivel, no al que tenían, y por eso el error de dentro es más de cuatro veces el de fuera.
- **La corrección del bandeado también toca columnas sanas**: 61, a la derecha de la banda, donde el contenido de la escena es más claro que su entorno. Para el método, una zona clara y una columna con más ganancia son lo mismo. El umbral de 0,25 limita ese daño, pero no lo elimina.
- **De los 3838 píxeles muertos y calientes se sustituyen 3429, contando los 102 sanos.** Los que faltan tienen un vecindario parecido a ellos, por ejemplo un bloque negro sobre una sombra, o los tapa otro defecto.

### Cómo funciona

Cada defecto se busca donde deja huella: el bandeado, en la media de las columnas; las líneas perdidas, en la de las filas; y los píxeles muertos, en su vecindario.

- **Bandeado (`correctBanding`).** La ganancia de cada columna es su media dividida entre la mediana de las medias de su entorno. El radio de ese entorno es tres veces el ancho de la banda: con uno más estrecho que el defecto, la propia banda pasaría por el contenido de la escena y la ganancia saldría 1. La columna se divide por su ganancia solo si se aparta de 1 más de 0,25.
- **Líneas perdidas (`correctLines`).** Una fila está perdida si su media difiere en más de 25 niveles de la mediana de su entorno. Se reconstruye interpolando entre la fila sana de arriba y la de abajo, y la más cercana pesa más: es lo que calcula `cv::addWeighted`, una suma ponderada de dos imágenes.
- **Píxeles muertos y calientes (`correctStuckPixels`).** Se sustituyen por la mediana de su vecindario (la firma de `cv::medianBlur` está en [04_05](#04_05)) los que se apartan de ella más de 40 niveles en algún canal y están saturados en todos (≤ 2 o ≥ 253). Comparar una imagen entera con un número (`worst > 40`) da una máscara, blanca donde se cumple la condición, y las dos máscaras se juntan con `&`. La ventana es de 9 × 9 porque los bloques son de 4 × 4: tienen que ser minoría dentro de ella para que la mediana salga de los píxeles sanos.

La ganancia se aplica con el método que convierte y escala a la vez:

```cpp
void cv::Mat::convertTo(cv::OutputArray m, int rtype,
                        double alpha = 1, double beta = 0) const;
```

- `m`: la salida. Aquí es la misma región de la imagen (`bad.colRange(...)`), así que se modifica en su sitio.
- `rtype`: el tipo de salida. Con un valor negativo se conserva el de entrada.
- `alpha`, `beta`: calcula `alpha · píxel + beta`, redondea y **satura**: en 8 bits, todo lo que pasa de 255 se queda en 255. Es lo mismo que le ocurre al sensor.

El orden de las correcciones importa. Las líneas perdidas se detectan comparando medias y la mediana mezcla los valores de una ventana, así que las dos necesitan que la banda ya esté corregida.

### Para probar

1. Cambia el orden: corrige primero los píxeles muertos y deja el bandeado para el final. ¿Cuántos se sustituyen, y cómo queda el error de dentro de la banda?
2. Baja `BAND_GAIN` a 1,2. ¿Se corrige la banda? ¿Qué pasa con las columnas sanas si, para encontrarla, bajas también `GAIN_TOLERANCE` a 0,1?
3. Cambia `STUCK_SIDE` a 1, el tamaño de un píxel muerto de verdad, con lo que `MEDIAN_SIZE` pasa a 3. ¿Cuántos píxeles sanos se marcan ahora con las dos condiciones?
4. Aumenta `LINE_THICKNESS` hasta 0,03. ¿A partir de qué grosor se nota la interpolación en los edificios?

---

[Índice de guías](README.md) · [English version](../en/04_pixel_and_filtering.md)
