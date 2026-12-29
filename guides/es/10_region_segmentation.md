# Capítulo 10 · Segmentación de regiones

[English version](../en/10_region_segmentation.md) · [Índice de guiones](README.md)

Guion de prácticas del capítulo 10 del libro. Cada apartado corresponde a un ejemplo del directorio [`10_region_segmentation`](../../10_region_segmentation/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [10_01](#10_01) | Compara sobre la misma imagen el umbral fijo, el de Otsu, el del triángulo y el adaptativo | *Umbralización* |
| [10_02](#10_02) | Binariza con Otsu, etiqueta las componentes conexas y descarta por área las que son ruido | *Etiquetado de componentes conexas* |
| [10_03](#10_03) | Segmenta colores por su matiz con `cv::inRange`, con dos rangos para el rojo | *Segmentación por color* |

El otro camino del capítulo, el crecimiento de regiones desde una semilla, está en [11_05](11_morphological_operations.md#11_05): lo hace `cv::floodFill`, con un clic del ratón como semilla.

<a id="10_01"></a>
## 10_01 · Umbralización

Código: [`10_01_threshold`](../../10_region_segmentation/10_01_threshold/main.cpp)

Pasa una imagen a gris y la umbraliza de ocho formas: los cinco tipos de umbral fijo de `cv::threshold` con T = 127, los dos umbrales automáticos (Otsu y el método del triángulo) y el umbral adaptativo gaussiano. Muestra los resultados juntos en una rejilla, cada panel con el umbral que ha usado.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 10_01_threshold   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./10_01_threshold                  # coins.png
./10_01_threshold mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abre una sola ventana, *Threshold Methods Comparison (global + adaptive)*, con una rejilla de 2 × 5 paneles. En la primera fila están la original, BINARY, BINARY_INV, OTSU y TRIANGLE. En la segunda, TRUNC, TOZERO, TOZERO_INV, el adaptativo y otra vez OTSU, para compararlo con el adaptativo. Cualquier tecla la cierra.

### Qué mirar

El programa no escribe nada en la consola: todo está en la rejilla. El rótulo de cada panel lleva el umbral usado, `T=127` en los cinco fijos y el calculado en los dos automáticos. Con `coins.png` son `OTSU (T=171)` y `TRIANGLE (T=218)`.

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

El umbral se aplica siempre a la imagen a tamaño completo. Después, cada resultado se reduce una sola vez, con `cv::INTER_AREA`, para que la rejilla no pase de 1600 píxeles de ancho, y el rótulo se escribe sobre el panel ya reducido: escrito antes, encogería con él y no se leería. Los paneles se juntan con `cv::hconcat` (en fila) y `cv::vconcat` (una fila sobre otra).

### Para probar

1. Da a `cv::adaptiveThreshold` un `blockSize` mayor que una moneda (por ejemplo, 301) y sube `C` a 10. ¿Se rellenan ahora las monedas? ¿Qué pasa con los puntos del fondo?
2. Cambia `cv::ADAPTIVE_THRESH_GAUSSIAN_C` por `cv::ADAPTIVE_THRESH_MEAN_C`. ¿Se distingue alguna diferencia?
3. Fabrica una versión de `coins.png` con iluminación desigual (multiplícala por un degradado de izquierda a derecha) y ejecuta el ejemplo sobre ella. ¿Conserva algún umbral global todas las monedas? ¿Y el adaptativo?
4. Ejecútalo sobre `../../data/building_facade.png`, cuyo histograma no tiene dos modas claras. ¿Qué umbral elige Otsu, y qué separa?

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
## 10_03 · Segmentación por color

Código: [`10_03_color_segmentation`](../../10_region_segmentation/10_03_color_segmentation/main.cpp)

Convierte una imagen a HSV y selecciona con `cv::inRange` los píxeles de cuatro colores: naranja, verde y azul con un intervalo de matiz cada uno, y rojo con dos, porque cae en la costura del matiz. Para cada color muestra la máscara y la imagen recortada por ella, e imprime qué parte de la imagen ocupa. Los rangos son los de las figuras del capítulo.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 10_03_color_segmentation   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./10_03_color_segmentation                  # smarties.png
./10_03_color_segmentation mi_foto.jpg      # cualquier imagen en color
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

[Índice de guiones](README.md) · [English version](../en/10_region_segmentation.md)
