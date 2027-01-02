<!-- source_digest: 453b22141475 -->
# Capítulo 10 · Segmentación de regiones

[English version](../en/10_region_segmentation.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 10 del libro. Cada apartado corresponde a un ejemplo del directorio [`10_region_segmentation`](../../10_region_segmentation/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [10_01](#10_01) | Compara sobre la misma imagen el umbral fijo, los de Otsu, Ridler-Calvard, el triángulo y el clasificador de Bayes gaussiano, y el adaptativo | *Umbralización* |
| [10_02](#10_02) | Binariza con Otsu, etiqueta las componentes conexas y descarta por área las que son ruido | *Etiquetado de componentes conexas* |
| [10_03](#10_03) | Hace crecer con un clic una región desde el punto que hay bajo el ratón, comparando con la semilla o con el vecino | *Crecimiento de regiones* |
| [10_04](#10_04) | Divide la imagen en bloques homogéneos con un *quadtree* y fusiona los vecinos que se parecen, con dos criterios | *División y fusión* |
| [10_05](#10_05) | Segmenta colores por su matiz con `cv::inRange`, con dos rangos para el rojo | *Segmentación por color* |

<a id="10_01"></a>
## 10_01 · Umbralización

Código: [`10_01_threshold`](../../10_region_segmentation/10_01_threshold/main.cpp)

Pasa una imagen a gris y la umbraliza de diez formas: los cinco tipos de umbral fijo de `cv::threshold` con T = 127, los dos umbrales automáticos de OpenCV (Otsu y el método del triángulo), los de Ridler-Calvard y el clasificador de Bayes gaussiano, que OpenCV no trae y están programados en el ejemplo, y el umbral adaptativo gaussiano. Muestra los resultados juntos en una rejilla, cada panel con el umbral que ha usado.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 10_01_threshold   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./10_01_threshold                  # coins.png
./10_01_threshold mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abre una sola ventana, *Threshold Methods Comparison (global + adaptive)*, con una rejilla de 3 × 4 paneles. En la primera fila están la original, BINARY, BINARY_INV y TRUNC. En la segunda, TOZERO, TOZERO_INV, TRIANGLE y el adaptativo. La tercera reúne los tres métodos que separan dos clases, OTSU, RIDLER y BAYES, junto al histograma con el que trabajan, que lleva marcados los umbrales de Otsu y de Bayes. Cualquier tecla la cierra.

### Qué mirar

```
Ridler-Calvard, from the mean: 208.79 -> 175.92 -> 171.82 -> 171.57 -> 171.57
Otsu: 171, Ridler-Calvard: 171.57, pixels that change: 0
Bayes, a normal for each class of Otsu:
  dark   (f <= 171): P = 0.1640, mean = 116.19, sigma = 25.50
  bright (f >  171): P = 0.8360, mean = 226.95, sigma =  6.38
  roots: 200.64 and 268.06
Otsu: 171, Bayes: 200.64, pixels that change: 20550
Dark part of the image: 16.4 % with Otsu, 17.7 % with Bayes
```

El rótulo de cada panel lleva el umbral usado, `T=127` en los cinco fijos y el calculado en los automáticos. Con `coins.png` son `OTSU (T=171)`, `RIDLER (T=171)`, `BAYES (T=200)` y `TRIANGLE (T=218)`. El rótulo muestra solo la parte entera.

- **Ridler-Calvard y Otsu llegan al mismo sitio por caminos distintos.** Otsu prueba los 256 umbrales y se queda con el que mejor separa las dos clases. Ridler-Calvard parte de la media de la imagen y salta al punto medio entre las medias de las dos clases, hasta que deja de moverse: aquí le bastan cuatro pasos. El umbral es 171,57 y no 171, pero los niveles son enteros, así que ningún píxel cambia de lado.
- **Bayes sube el umbral 30 niveles, de 171 a 200,64.** La causa es que las dos clases se dispersan de forma muy distinta: el fondo es muy compacto (σ = 6,38) y las monedas, muy dispersas (σ = 25,50). Un píxel de nivel 190 está a casi seis desviaciones de la media del fondo y a menos de tres de la de las monedas, así que lo más probable es que sea de una moneda, aunque su nivel esté más cerca del fondo. Otsu no mira la dispersión y lo da por fondo. Los 20 550 píxeles que cambian son sobre todo la sombra del borde de las monedas y parte del grabado.
- **En el histograma, los umbrales se entienden de un vistazo.** Las curvas son las dos normales ajustadas, y el umbral de Bayes está donde se cruzan. El eje vertical es logarítmico, porque en uno lineal el pico del fondo aplastaría todo lo demás, y por eso las normales se ven como parábolas. Tampoco encajan del todo con los datos: que cada clase sea normal es una suposición del método.
- **Otsu y el triángulo eligen umbrales muy distintos.** Otsu busca el umbral que mejor separa dos modas, las monedas y el fondo. El método del triángulo está pensado para un histograma con una sola moda y una cola, y aquí corta mucho más arriba, más cerca del pico del fondo claro.
- **Con BINARY las monedas salen negras.** Son lo oscuro de la imagen, así que quedan por debajo del umbral. Para tenerlas en blanco, como objeto, hace falta BINARY_INV, que es lo que usa [10_02](#10_02).
- **TRUNC, TOZERO y TOZERO_INV no binarizan**: conservan el nivel original a un lado del umbral y solo cambian el otro.
- **El adaptativo no rellena las monedas.** Con una iluminación uniforme como la de esta imagen basta un umbral global. El adaptativo compara cada píxel con su entorno de 11 × 11, mucho más pequeño que una moneda: marca los bordes y la textura, deja el interior a medias y salpica de puntos el fondo liso, donde el ruido basta para quedar por debajo de la media local. Su terreno es la iluminación desigual, donde ningún umbral global sirve en toda la imagen.

### Cómo funciona

Todos los umbrales globales salen de la misma función:

```cpp
double cv::threshold(cv::InputArray src, cv::OutputArray dst,
                     double thresh, double maxval, int type);
```

- `src`, `dst`: la imagen en gris y la umbralizada, del mismo tamaño.
- `thresh`: el umbral T. Aquí, 127 para los cinco tipos fijos.
- `maxval`: el valor que reciben los píxeles que pasan, 255.
- `type`: uno de los cinco tipos (`cv::THRESH_BINARY`, `cv::THRESH_BINARY_INV`, `cv::THRESH_TRUNC`, `cv::THRESH_TOZERO`, `cv::THRESH_TOZERO_INV`). Las banderas `cv::THRESH_OTSU` y `cv::THRESH_TRIANGLE` se combinan con el tipo mediante un *or* de bits, y entonces el argumento `thresh` se ignora.
- Devuelve el umbral usado. En los tipos fijos es el mismo `thresh`, y con Otsu o el triángulo, el que ha calculado el método. La función `applyThreshold` del ejemplo escribe ese valor en el rótulo de cada panel.

```cpp
double umbral = cv::threshold(gray, dst, 0, 255,
                              cv::THRESH_BINARY | cv::THRESH_OTSU);
```

El umbral adaptativo es otra función, porque no calcula un umbral, sino uno por píxel:

```cpp
void cv::adaptiveThreshold(cv::InputArray src, cv::OutputArray dst,
                           double maxValue, int adaptiveMethod,
                           int thresholdType, int blockSize, double C);
```

- `maxValue`: el valor de los píxeles que pasan, 255.
- `adaptiveMethod`: cómo se obtiene el umbral de cada vecindario, `cv::ADAPTIVE_THRESH_MEAN_C` (media) o `cv::ADAPTIVE_THRESH_GAUSSIAN_C` (media ponderada por una gaussiana). El ejemplo usa la gaussiana.
- `thresholdType`: `cv::THRESH_BINARY` o `cv::THRESH_BINARY_INV`.
- `blockSize`: lado del vecindario, impar y mayor que 1. Aquí, 11. Debe ser mayor que los objetos que se quieren separar, o el objeto se convierte en su propio fondo.
- `C`: constante que se resta al umbral local. Aquí, 2. Ajusta cuánto hay que destacar sobre el entorno para contar como objeto.

El umbral de Ridler-Calvard lo calcula `ridlerCalvard` sobre el histograma (`cv::calcHist`), y no sobre los píxeles: cada iteración son 256 sumas, sea cual sea el tamaño de la imagen. En cada una, los niveles hasta T forman una clase y los que lo superan, la otra, y el nuevo T es el punto medio entre sus dos medias. Se detiene cuando T cambia menos de 0,05.

El de Bayes lo calcula `bayesThreshold`, también sobre el histograma:

```cpp
BayesFit bayesThreshold(const cv::Mat & histogram, double split);
```

- `histogram`: los 256 niveles, tal como los devuelve `grayHistogram`.
- `split`: el umbral inicial, el de Otsu. Los niveles hasta él forman la clase oscura, y los demás, la clara.
- Devuelve las dos clases, las raíces y el umbral. Si no hay umbral, `problem` dice por qué.

De cada clase obtiene la proporción de píxeles P y su normal p, con la media μ y la varianza σ² de sus niveles. La frontera está en el nivel en el que las dos contribuyen lo mismo, P₁·p₁(T) = P₂·p₂(T). Al tomar logaritmos queda la ecuación de segundo grado del libro, A·T² + B·T + C = 0. De sus dos raíces sirve la que cae entre las dos medias: aquí 200,64, porque 268,06 ni siquiera es un nivel de gris. Hay tres casos especiales:

- Si las varianzas son iguales, A = 0 y la ecuación es de primer grado: T = −C/B.
- Si una clase está vacía o tiene un solo nivel, no se le puede ajustar una normal.
- Si ninguna raíz cae entre las medias, las normales no se cruzan ahí. Pasa cuando una clase es tan pequeña y dispersa que la otra domina en todos los niveles entre las dos medias.

En los dos últimos, el programa lo dice, deja el panel BAYES en negro y sigue con los demás.

El umbral se aplica siempre a la imagen a tamaño completo. Después, cada resultado se reduce una sola vez, con `cv::INTER_AREA`, para que la rejilla no pase de 1600 × 900 píxeles, y el rótulo se escribe sobre el panel ya reducido: escrito antes, encogería con él y no se leería. Los paneles se juntan con `cv::hconcat` (en fila) y `cv::vconcat` (una fila sobre otra).

### Para probar

1. Da a `cv::adaptiveThreshold` un `blockSize` mayor que una moneda (por ejemplo, 301) y sube `C` a 10. ¿Se rellenan ahora las monedas? ¿Qué pasa con los puntos del fondo?
2. Cambia `cv::ADAPTIVE_THRESH_GAUSSIAN_C` por `cv::ADAPTIVE_THRESH_MEAN_C`. ¿Se distingue alguna diferencia?
3. Fabrica una versión de `coins.png` con iluminación desigual (multiplícala por un degradado de izquierda a derecha) y ejecuta el ejemplo sobre ella. ¿Conserva algún umbral global todas las monedas? ¿Y el adaptativo?
4. Ejecútalo sobre `../../data/building_facade.png`, cuyo histograma no tiene dos modas claras. ¿Qué umbral eligen Otsu, Ridler-Calvard y Bayes, qué separan, y siguen coincidiendo los dos primeros?
5. Las dos clases de Bayes salen del umbral de Otsu. Llama otra vez a `bayesThreshold` con su propio resultado como `split`, y repítelo varias veces. ¿Se detiene el umbral? ¿Dónde?

<a id="10_02"></a>
## 10_02 · Componentes conexas

Código: [`10_02_connected_components`](../../10_region_segmentation/10_02_connected_components/main.cpp)

Binariza una imagen con el umbral de Otsu, etiqueta sus componentes conexas con 8-conectividad, imprime el área, el centroide y la caja envolvente de cada una, y descarta las que no llegan a un área mínima. Es el etiquetado del libro hecho con una sola llamada de OpenCV.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 10_02_connected_components   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./10_02_connected_components                          # coins.png, área mínima de 100 píxeles
./10_02_connected_components mi_foto.png 500          # otra imagen y otra área mínima
```

El segundo argumento es el área mínima en píxeles. Se abren seis ventanas numeradas: la original (1), la imagen en gris (2), la binaria (3), las etiquetas con el mapa de color *jet* (4), cada componente con un color al azar (5) y la original con las cajas, los centroides (círculos rojos), el nombre `C<n>` y el área de las componentes que pasan el filtro (6). Cualquier tecla las cierra.

### Qué mirar

Se reproducen solo las componentes 1 y 4. Las demás tienen el mismo formato.

```
========================================
Connected Components Analysis
========================================
Reading image: ../../data/coins.png
Minimum area filter: 100 pixels

Otsu threshold value: 171

Found 10 components (excluding background)

========================================
Component Statistics:
========================================

Component #1:
  Area: 18474 pixels
  Centroid: (741, 254)
  Bounding Box: [665, 178, 154 x 154]
  Status: VALID
...
Component #4:
  Area: 1 pixels
  Centroid: (535, 260)
  Bounding Box: [535, 260, 1 x 1]
  Status: FILTERED (too small)
...

========================================
Summary:
  Total components: 10
  Valid components (area >= 100): 8
  Filtered components: 2
========================================
```

- **Diez componentes, ocho monedas.** El número de componentes conexas no es el número de objetos. Las ocho válidas tienen entre 18 474 y 44 683 píxeles, y las otras dos son de un solo píxel: motas que deja la binarización.
- **El filtro por área es el que cuenta las monedas.** Con estas áreas, cualquier mínimo entre 2 y 18 474 píxeles deja las mismas ocho. Es la forma más rápida de descartar el ruido.
- **El fondo es la etiqueta 0.** El valor de retorno de `cv::connectedComponentsWithStats` lo cuenta como una componente más, y por eso el programa resta 1 antes de escribir `Found 10`.

### Cómo funciona

La binarización usa Otsu, como en [10_01](#10_01), pero invertida (`cv::THRESH_BINARY_INV`): las monedas son lo oscuro de la imagen, y el etiquetado toma como objeto los píxeles distintos de cero. Después, una sola llamada etiqueta y mide:

```cpp
int cv::connectedComponentsWithStats(cv::InputArray image,
                                     cv::OutputArray labels,
                                     cv::OutputArray stats,
                                     cv::OutputArray centroids,
                                     int connectivity = 8,
                                     int ltype = CV_32S);
```

- `image`: la imagen binaria de 8 bits.
- `labels`: matriz del tamaño de la imagen donde cada píxel lleva el número de su región. La etiqueta 0 es el fondo, así que los objetos empiezan en 1 y el valor de retorno cuenta uno de más.
- `stats`: una fila por región y cinco columnas, accesibles con `cv::CC_STAT_LEFT`, `cv::CC_STAT_TOP`, `cv::CC_STAT_WIDTH`, `cv::CC_STAT_HEIGHT` y `cv::CC_STAT_AREA`. El ejemplo las lee con `stats.at<int>(i, cv::CC_STAT_AREA)`.
- `centroids`: el centro de masas de cada región, en coma flotante (`centroids.at<double>(i, 0)` es la x). El programa lo imprime truncado a enteros.
- `connectivity`: 4 u 8. Dos objetos que solo se tocan en diagonal son uno con 8 y dos con 4. El ejemplo usa 8.
- `ltype`: el tipo de la matriz de etiquetas, `CV_32S`.

El bucle recorre las etiquetas desde la 1, imprime las estadísticas de cada una y salta las que tienen un área menor que el mínimo. Solo las que pasan se dibujan en la ventana 6. Los colores al azar salen de un `cv::RNG` con la semilla `i * 12345`, de modo que cada componente tiene el mismo color en las ventanas 5 y 6 y en todas las ejecuciones. La ventana 4 lleva las etiquetas a [0, 255] con `cv::normalize` y les aplica `cv::applyColorMap` con `cv::COLORMAP_JET`.

### Para probar

1. Cambia `Config::CONNECTIVITY_8` por `Config::CONNECTIVITY_4` en la llamada (y en la línea que lo imprime al final). ¿Cuántas componentes salen ahora? ¿Cambia el área de las monedas?
2. Ejecútalo sobre `../../data/coins_overlap.png`. ¿Cuántas monedas cuenta, y qué pasa con las que se tocan?
3. Pasa un área mínima de 20 000: `./10_02_connected_components ../../data/coins.png 20000`. ¿Qué monedas se pierden? ¿Por qué es arriesgado filtrar tan cerca del tamaño de los objetos?
4. Usa `cv::THRESH_BINARY` en lugar de `cv::THRESH_BINARY_INV`. ¿Qué componente pasa a ser la más grande?

<a id="10_03"></a>
## 10_03 · Crecimiento de regiones con `cv::floodFill`

Código: [`10_03_flood_fill`](../../10_region_segmentation/10_03_flood_fill/main.cpp)

Hace crecer una región desde el punto que hay bajo el ratón y la rellena de color. Es el crecimiento de regiones del libro, con el clic como semilla: un píxel entra si toca la región y se le parece lo suficiente. Las dos barras fijan la tolerancia, y el teclado elige con qué se compara cada píxel (con la semilla o con su vecino) y la conectividad, para ver hasta dónde llega la región en cada caso. Es también el etiquetado de componentes conexas de [10_02](#10_02) reducido a una sola región: `cv::floodFill` etiqueta la que contiene la semilla, y `cv::connectedComponents`, todas.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 10_03_flood_fill   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./10_03_flood_fill                  # fruits.jpg
./10_03_flood_fill mi_foto.jpg      # cualquier imagen, que se lee en color
```

Se abre una ventana, *Flood Fill Demo*, con dos barras, *Lower tolerance* y *Upper tolerance* (de 0 a 255, las dos a 20 al empezar). Un clic con el botón izquierdo rellena con un color al azar la región que contiene el punto. Las teclas son:

| Tecla | Efecto |
|-------|--------|
| `f` | Rango fijo: cada candidato se compara con la semilla (modo inicial) |
| `g` | Rango flotante: cada candidato se compara con su vecino ya aceptado |
| `s` | Simple: tolerancia 0, solo entra el color exacto de la semilla |
| `4`, `8` | Conectividad (4 al empezar) |
| `m` | Activa o desactiva la máscara, que se ve en la ventana *mask* |
| `c` | Alterna entre color y gris, y restaura la imagen |
| `r` | Restaura la imagen original y vacía la máscara |
| `Esc` | Sale |

### Qué mirar

Al arrancar, el programa escribe la ayuda, y cada clic añade una línea con el área rellenada. Estas son cuatro, en modo de rango fijo, conectividad 4 y tolerancias de 20:

```
=== Flood Fill Demo ===
Click on image to fill connected region with random color.

Keyboard controls:
  ESC  - Exit program
  c    - Toggle color/grayscale mode
  m    - Toggle mask visualization
  r    - Restore original image
  s    - Simple mode (exact color match)
  f    - Fixed range mode (compare to seed)
  g    - Floating range mode (compare to neighbors)
  4    - Use 4-connectivity
  8    - Use 8-connectivity

Filled 315 pixels at (256, 240)
Filled 1065 pixels at (100, 100)
Filled 19460 pixels at (400, 350)
Filled 7686 pixels at (50, 450)
```

- **El número es el valor que devuelve `cv::floodFill`**, el área de la región en píxeles. Es la forma de medir sin mirar cuánto ha cambiado el relleno al tocar la tolerancia o la conectividad.
- **Rango fijo frente a rango flotante.** Con rango fijo, todo lo que entra se parece a la semilla, y el relleno se detiene en cuanto la imagen se aleja de ella. Con rango flotante, cada píxel se compara con su vecino ya aceptado, de modo que el frente puede recorrer un degradado entero y acabar en un color que no se parece en nada al de partida. Es la deriva del libro: es más expresivo y, por lo mismo, se desborda con facilidad.
- **Con la máscara activada (`m`), los rellenos se bloquean entre sí.** Lo que rellena un clic queda vetado para los siguientes: un segundo relleno se detiene en la frontera del primero, y un clic sobre una zona ya rellenada no rellena nada. En la ventana *mask*, el último relleno sale en blanco y los anteriores en gris.

### Cómo funciona

```cpp
int cv::floodFill(cv::InputOutputArray image, cv::InputOutputArray mask,
                  cv::Point seedPoint, cv::Scalar newVal,
                  cv::Rect * rect = 0,
                  cv::Scalar loDiff = cv::Scalar(),
                  cv::Scalar upDiff = cv::Scalar(),
                  int flags = 4);
```

- `image`: se modifica **en el sitio**. El ejemplo conserva una copia aparte para poder restaurarla con `r`.
- `mask`: debe ser de tipo `CV_8U` y tener **dos píxeles más** en cada dimensión. Ese marco extra le sirve de pared al algoritmo, que así no tiene que comprobar los límites de la imagen en cada paso. Los píxeles no nulos de la máscara **bloquean** la expansión, así que la máscara es también la forma de limitar el relleno a una zona. Sin la tecla `m`, el ejemplo usa la otra versión de la función, la que no lleva máscara.
- `seedPoint`, `newVal`: la semilla y el color de relleno. La semilla es el punto del clic: `cv::setMouseCallback` le dice a OpenCV a qué función llamar en cada evento del ratón, y esa función, `onMouse`, solo atiende a la pulsación del botón izquierdo. En modo gris, el color al azar se convierte a luminancia con 0,299 R + 0,587 G + 0,114 B.
- `rect`: si se pasa, devuelve la caja envolvente de la región rellenada.
- `loDiff`, `upDiff`: cuánto puede diferir un píxel candidato para entrar en la región, por debajo y por encima. Salen de las dos barras, y en modo simple valen 0.
- `flags`: es un campo empaquetado. En los bits bajos va la conectividad (4 u 8). En los bits 8 a 15, el valor con el que se marca la máscara, de ahí el `mask_value << 8` del código. Y además `cv::FLOODFILL_FIXED_RANGE`, que compara cada candidato con la semilla en lugar de con el vecino ya aceptado, y `cv::FLOODFILL_MASK_ONLY`, que escribe solo en la máscara y deja intacta la imagen.
- Devuelve el **número de píxeles rellenados**, el área de la región.

```cpp
int flags = app.connectivity + (app.mask_value << 8) +
  (app.fill_mode == 1 ? cv::FLOODFILL_FIXED_RANGE : 0);
```

Con la máscara activada, antes de cada llamada el ejemplo rebaja a 128 lo que ya hay en ella (`cv::threshold(app.mask, app.mask, 1, 128, cv::THRESH_BINARY)`) y escribe el relleno nuevo a 255, de modo que en la ventana de la máscara se distingue lo recién rellenado de lo anterior. El 128 sigue sin ser cero y sigue bloqueando: para que un relleno pueda pasar por encima de otro hay que vaciar la máscara, con `r` o desactivándola y volviéndola a activar con `m`.

### Para probar

1. Haz clic en el mismo punto con `f` y con `g`, restaurando con `r` entre uno y otro. ¿Cuánto cambia el área? ¿En qué zonas se desborda el modo flotante?
2. Repite un clic con conectividad 4 y con 8. ¿Hay alguna región en la que la diferencia sea grande? ¿Por dónde se escapa el relleno?
3. Activa la máscara con `m`, rellena una región y haz clic al lado. ¿Dónde se detiene el segundo relleno?
4. Cambia el ejemplo para que use `cv::FLOODFILL_MASK_ONLY` y cuente regiones sin pintar la imagen. ¿Qué tendrías que hacer para etiquetar así todas las regiones de la imagen, como `cv::connectedComponents`?

<a id="10_04"></a>
## 10_04 · División y fusión

Código: [`10_04_split_and_merge`](../../10_region_segmentation/10_04_split_and_merge/main.cpp)

Segmenta un recorte de `coins.png` en dos pasos. Primero lo divide: un bloque cuyos píxeles no están todos cerca de su media se parte en cuatro, y así hasta un tamaño mínimo. Después fusiona las regiones vecinas que se parecen, con dos criterios distintos para comparar lo que hace cada uno. OpenCV no trae este método, así que el ejemplo lo programa entero.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 10_04_split_and_merge   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./10_04_split_and_merge                       # coins.png
./10_04_split_and_merge --split=40 --merge=15 # umbrales más permisivos
./10_04_split_and_merge mi_foto.jpg --min=8   # cualquier imagen, con hojas de 8 × 8 como mínimo
```

Opciones: `--split`, la distancia máxima de un píxel a la media de su bloque (20); `--merge`, la diferencia máxima entre las medias de dos regiones que se unen (8); y `--min`, el lado del bloque más pequeño, una potencia de dos (4). De la imagen se toma el mayor cuadrado central cuyo lado sea una potencia de dos, hasta 1024.

Se abren cuatro ventanas: el recorte (*1. Crop*), las hojas del árbol (*2. Split: leaves of the quadtree*) y las fronteras que quedan con cada criterio (*3. Merge with the same predicate* y *4. Merge by difference of means*). Cualquier tecla las cierra.

### Qué mirar

```
=== Split and merge ===
Crop of 1024x1024 pixels at (212, 31)

Split (threshold 20.0): 15985 leaves
     4 x 4     14056 blocks, 21.4 % of the crop
     8 x 8      1426 blocks,  8.7 % of the crop
    16 x 16      325 blocks,  7.9 % of the crop
    32 x 32      118 blocks, 11.5 % of the crop
    64 x 64       41 blocks, 16.0 % of the crop
   128 x 128      18 blocks, 28.1 % of the crop
   256 x 256       1 blocks,  6.2 % of the crop

Merge: 33657 pairs of neighboring leaves
  same predicate:             10146 regions in 4 passes, the largest one with 347344 pixels (33.1 %)
  difference of means:        4865 regions in 8 passes, the largest one with 745776 pixels (71.1 %)
```

- **El árbol gasta sus hojas donde hay detalle.** El 88 % de las hojas son de 4 × 4 y cubren la quinta parte del recorte, casi todas sobre las monedas y sus bordes. El fondo se resuelve con unas decenas de bloques grandes.
- **La división por sí sola corta el fondo en cuadrados**, porque un bloque solo puede partirse por la mitad. Arreglarlo es el trabajo de la fusión, que une vecinos aunque cuelguen de ramas distintas del árbol.
- **Con el mismo predicado, el fondo queda en varios trozos** (ventana 3). Cada unión ensancha el rango de niveles de la región, y llega un momento en el que una región grande ya no admite a nadie.
- **Con la diferencia de medias, el fondo queda en una sola región** (ventana 4), el 71 % del recorte. A cambio, el criterio encadena: cada paso es pequeño, pero los extremos de una región pueden ser muy distintos.
- **Con estos umbrales, ninguno de los dos entrega una región por moneda.** El relieve de las monedas tiene mucho contraste, y dentro de ellas quedan miles de regiones pequeñas. Al subir `--merge` se unen (propuesta 2).

### Cómo funciona

- **`Region`** guarda lo que los criterios necesitan de una región: el número de píxeles, su suma, el mínimo y el máximo. Con eso se calcula la media y la mayor distancia de un píxel a ella, y la unión de dos regiones se obtiene sin volver a mirar los píxeles.
- **`split`** usa una pila en lugar de recursión. De cada bloque que no es homogéneo entran sus cuatro cuadrantes (arriba a la izquierda, arriba a la derecha, abajo a la izquierda y abajo a la derecha), y sale siempre el último que entró. Las hojas se numeran en el orden en que salen.
- **`neighbors`** recorre la imagen de etiquetas y anota las parejas de hojas que se tocan, sin repetir y ordenadas.
- **`mergeRegions`** recorre la lista de parejas una y otra vez hasta que una pasada no une nada. Las uniones se guardan con la estructura *union-find* del etiquetado en dos pasadas: cada etiqueta apunta a otra de su región, y al unir se conserva la menor.

El resultado de la fusión **depende del orden** en que se miran las parejas, porque cada unión cambia la media y el rango de la región. Por eso el ejemplo fija el de la pila, el de la numeración y el de las parejas: con otro orden saldría un número de regiones parecido, pero no el mismo.

Para medir cada bloque se usan dos funciones de OpenCV:

```cpp
cv::Scalar cv::sum(cv::InputArray src);
void cv::minMaxLoc(cv::InputArray src, double * minVal, double * maxVal = 0,
                   cv::Point * minLoc = 0, cv::Point * maxLoc = 0,
                   cv::InputArray mask = cv::noArray());
```

- `src`: el bloque, una región de interés (`image(block)`), que no copia los píxeles.
- `minVal`, `maxVal`: el menor nivel y el mayor. Las posiciones y la máscara no hacen falta aquí.

### Para probar

1. Pasa `--split=40` y después `--split=10`. ¿Cómo cambian el número de hojas y el reparto por tamaños?
2. Sube `--merge` de 8 a 110 poco a poco. ¿Con qué valor queda una región por moneda, además del fondo? ¿Y a partir de cuál se unen las monedas al fondo?
3. Pasa `--min=1`. ¿Merece la pena llegar hasta el píxel? Mira cuántas hojas nuevas aparecen y cuántas regiones quedan después de fusionar.
4. Recorre las parejas en orden inverso (`pairs.rbegin()`). ¿Cuántas regiones salen con cada criterio, y cuál de los dos depende más del orden?

<a id="10_05"></a>
## 10_05 · Segmentación por color

Código: [`10_05_color_segmentation`](../../10_region_segmentation/10_05_color_segmentation/main.cpp)

Convierte una imagen a HSV y selecciona con `cv::inRange` los píxeles de cuatro colores: naranja, verde y azul con un intervalo de matiz cada uno, y rojo con dos, porque cae en la costura del matiz. Para cada color muestra la máscara y la imagen recortada por ella, e imprime qué parte de la imagen ocupa. Los rangos son los de las figuras del capítulo.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 10_05_color_segmentation   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./10_05_color_segmentation                  # smarties.png
./10_05_color_segmentation mi_foto.jpg      # cualquier imagen en color
```

Se abren nueve ventanas: la original y, para cada color, la máscara (*Mask Orange*, *Mask Green*, *Mask Blue*, *Mask Red (two ranges OR-ed)*) y la imagen segmentada (*Segmented Orange*, etc.). Cualquier tecla las cierra.

### Qué mirar

```
=== HSV Color Segmentation ===
Image: 1351x1164 pixels
  Orange: hue [6, 20] -> 2.14624% of the image
  Green: hue [58, 82] -> 2.68587% of the image
  Blue: hue [100, 130] -> 3.50599% of the image
  Red: hue [0, 2] U [172, 179] (wrap-around!) -> 3.051% of the image

Note: the masks still contain small speckles. Chapter 11
introduces the morphological operations (opening/closing)
that are the standard tool for cleaning them up.

Press any key to exit...
```

- **El rojo necesita dos rangos.** El matiz es un ángulo y el rojo está en 0, así que sus píxeles caen en los dos extremos del eje, [0, 2] y [172, 179]. Ninguna llamada a `cv::inRange` expresa ese intervalo, y el ejemplo hace dos y une las máscaras con `cv::bitwise_or`. Los demás colores se resuelven con una sola llamada.
- **Rojo y naranja son vecinos.** El tramo bajo del rojo acaba en 2 y el naranja empieza en 6. Con un rojo más ancho, como [0, 10], las bolas naranjas entran en la máscara roja: en el círculo del matiz no hay ningún corte que separe los dos colores sin equivocarse en algún píxel.
- **Los porcentajes cuentan píxeles, no objetos.** Las máscaras no están limpias, como avisa el propio programa, y para contar caramelos harían falta la morfología del capítulo 11 y las componentes conexas de [10_02](#10_02). Las bolas marrones no entran en ninguna máscara: su brillo queda por debajo del mínimo.

### Cómo funciona

La imagen se pasa a HSV con `cv::cvtColor` y `cv::COLOR_BGR2HSV`, como en 03_02. En 8 bits el matiz va de 0 a 179 (los grados divididos entre 2), con centros aproximados en 0 y 180 (rojo), 30 (amarillo), 60 (verde), 90 (cian), 120 (azul) y 150 (magenta). Cada color se selecciona con una caja en HSV:

```cpp
void cv::inRange(cv::InputArray src, cv::InputArray lowerb,
                 cv::InputArray upperb, cv::OutputArray dst);
```

- `src`: la imagen en HSV.
- `lowerb`, `upperb`: los dos extremos del rango, incluidos, un valor por canal. La máscara vale 255 solo donde todos los canales caen dentro, de modo que la operación define una caja en el espacio de color. Aquí el matiz va en un intervalo estrecho, y la saturación y el brillo en uno ancho y común a todos los colores, S en [120, 255] y V en [120, 255]. Esos mínimos dejan fuera los píxeles casi grises y los oscuros, cuyo matiz es ruido.
- `dst`: máscara de un canal, del tipo `CV_8U`, lista para usarse con `cv::bitwise_and` y recortar la imagen original.

```cpp
cv::inRange(hsv, cv::Scalar(range.hue_min, 120, 120),
                 cv::Scalar(range.hue_max, 255, 255), mask);
```

El recorte es `cv::bitwise_and(src, src, segmented, mask)`, el *and* de la imagen consigo misma limitado por la máscara (04_03), y el porcentaje sale de `cv::countNonZero(mask)` dividido por el número de píxeles. Para el rojo, el ejemplo llama dos veces a `cv::inRange`, con [0, 2] y [172, 179], y une las dos máscaras con `cv::bitwise_or`.

### Para probar

1. Calcula el histograma del matiz de los píxeles con S ≥ 120 y V ≥ 120 (`cv::calcHist` con una máscara, como en el capítulo 5). ¿Dónde están sus picos? ¿Coinciden con los rangos del ejemplo?
2. Ensancha el rojo a [0, 10] y [170, 179]. ¿Cuánto sube su porcentaje, y de qué bolas salen los píxeles nuevos?
3. Baja `Config::MIN_VALUE` a 0. ¿Qué entra en las máscaras que antes no entraba?
4. Haz la misma segmentación en BGR, con una caja alrededor del color de un caramelo azul. ¿Aguanta las sombras y los brillos igual que en HSV?

---

[Índice de guías](README.md) · [English version](../en/10_region_segmentation.md)
