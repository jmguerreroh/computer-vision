<!-- source_digest: 0a4cf1eb8043 -->
# Capítulo 9 · Ajuste de modelos

[English version](../en/09_model_fitting.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 9 del libro. Cada apartado corresponde a un ejemplo del directorio [`09_model_fitting`](../../09_model_fitting/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [09_01](#09_01) | Detecta rectas con la transformada de Hough estándar y con la probabilística, y compara qué devuelve cada una | *Hough para rectas* |
| [09_02](#09_02) | Detecta círculos con `cv::HoughCircles` y el método basado en gradiente | *Hough para círculos* |
| [09_03](#09_03) | Ajusta una recta a los bordes de una cornisa por mínimos cuadrados y por RANSAC, con un pájaro que estorba | *Mínimos cuadrados* y *RANSAC* |
| [09_04](#09_04) | Ajusta un contorno deformable con el algoritmo voraz, sin y con esquinas | *Contornos deformables* |

<a id="09_01"></a>
## 09_01 · Transformada de Hough para rectas

Código: [`09_01_hough_lines`](../../09_model_fitting/09_01_hough_lines/main.cpp)

Calcula el mapa de bordes de Canny de una imagen y busca rectas en él con las dos variantes de la transformada de Hough que trae OpenCV: la estándar, que devuelve rectas infinitas, y la probabilística, que devuelve segmentos. Dibuja cada resultado en rojo sobre el mapa de bordes para comparar qué da cada una.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 09_01_hough_lines   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./09_01_hough_lines                  # chess.png
./09_01_hough_lines mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abren cinco ventanas numeradas: la original (1), la imagen en gris (2), el mapa de bordes (3), las rectas de la transformada estándar (4) y los segmentos de la probabilística (5). Las ventanas se reducen a 800 píxeles de lado para que quepan en la pantalla, pero el proceso se hace a tamaño completo. Cualquier tecla las cierra.

### Qué mirar

```
Standard Hough: 28 lines
Probabilistic Hough: 144 segments
```

- **Las rectas de la ventana 4 son infinitas, y los segmentos de la 5, no.** La transformada estándar solo da la recta, sin saber dónde empieza ni dónde acaba el borde que la ha votado. La probabilística devuelve los extremos de cada tramo de borde, y por eso sus trazos se quedan sobre los bordes.
- **Las rectas de la ventana 4 cruzan toda la imagen.** El dibujo parte del pie de la perpendicular desde el origen y avanza en cada sentido tanto como la diagonal de la imagen, así que los dos extremos quedan siempre fuera.
- **No todas las rectas encontradas son del tablero.** De las 28, 18 son sus nueve líneas verticales y sus nueve horizontales, una por cada una. Las otras diez son las bases de las piezas: están alineadas en una fila, así que sus píxeles de borde votan a la misma celda y juntos superan el umbral. Todas son exactamente horizontales o verticales.
- **Hay más segmentos que rectas.** Un borde largo con huecos de más de `maxLineGap` píxeles sale partido en varios segmentos, y la mayoría de los demás son bordes cortos de las piezas, que la transformada estándar no detecta uno a uno.

### Cómo funciona

La imagen se pasa a gris y se calcula su mapa de bordes con `cv::Canny(gray, edges, 50, 200, 3)`. Las dos transformadas trabajan sobre ese mapa:

```cpp
void cv::HoughLines(cv::InputArray image, cv::OutputArray lines,
                    double rho, double theta, int threshold,
                    double srn = 0, double stn = 0);

void cv::HoughLinesP(cv::InputArray image, cv::OutputArray lines,
                     double rho, double theta, int threshold,
                     double minLineLength = 0, double maxLineGap = 0);
```

Los parámetros comunes a las dos funciones son:

- `image`: mapa de bordes binario de un canal, no la imagen original.
- `rho`, `theta`: resolución del acumulador en cada eje, en píxeles y en radianes. El ejemplo usa 1 y `CV_PI/180`, es decir, una celda por píxel y por grado. Celdas más finas afinan la recta, pero reparten los votos entre más celdas, y entonces ninguna alcanza el umbral.
- `threshold`: votos mínimos para aceptar una celda. Es el parámetro que se ajusta: depende del número de píxeles de borde, y por tanto del tamaño de la imagen. El ejemplo usa 200 en la estándar y 50 en la probabilística.

El resto es propio de cada una:

- `srn`, `stn` (en `cv::HoughLines`): divisores de `rho` y `theta` para la versión multiescala. Con 0, el valor del ejemplo, es la transformada clásica.
- `minLineLength`, `maxLineGap` (en `cv::HoughLinesP`): la longitud mínima de un segmento y el hueco máximo que se tolera dentro de él sin partirlo en dos. El ejemplo usa 50 y 10 píxeles.

La diferencia práctica está en la salida. `cv::HoughLines` devuelve pares `(ρ, θ)` en un `std::vector<cv::Vec2f>`, es decir, rectas **infinitas** que hay que convertir a dos puntos para dibujarlas. El ejemplo toma el pie de la perpendicular, `(ρ cos θ, ρ sin θ)`, y se desplaza a lo largo de la dirección de la recta, `(-sin θ, cos θ)`. `cv::HoughLinesP` devuelve directamente los extremos `(x1, y1, x2, y2)` de **segmentos** en un `std::vector<cv::Vec4i>`, que suele ser lo que interesa, y además es más rápida porque no vota con todos los píxeles de borde.

### Para probar

1. Cambia `reach`, el recorrido del dibujo de las rectas, por 1000 píxeles. ¿Qué rectas de `chess.png` (1254 × 1254) dejan de cruzar la imagen, y por qué?
2. Baja el umbral de `cv::HoughLines` a 150 y súbelo a 300. ¿Cuántas rectas salen, y cuáles desaparecen antes?
3. Cambia `maxLineGap` a 0 y a 50. ¿Qué les pasa a los segmentos que cruzan varias casillas del tablero?
4. Ejecútalo sobre `../../data/test_chart.png`. ¿Cuántas rectas encuentra cada variante con los mismos umbrales?

<a id="09_02"></a>
## 09_02 · Transformada de Hough para círculos

Código: [`09_02_hough_circles`](../../09_model_fitting/09_02_hough_circles/main.cpp)

Busca círculos en una imagen de caramelos con `cv::HoughCircles` y el método basado en gradiente, que vota primero los centros y después estima el radio de cada uno. Dibuja cada círculo y su centro sobre la imagen original.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 09_02_hough_circles   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./09_02_hough_circles                  # smarties.png
./09_02_hough_circles mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abren cuatro ventanas numeradas: la original (1), la imagen en gris (2), la misma tras un filtro de mediana (3) y los círculos detectados (4), con el contorno en magenta y el centro marcado con un punto. Las ventanas se reducen a 800 píxeles de lado. Cualquier tecla las cierra.

### Qué mirar

```
Circles found: 16
Radii from 65.7 to 68.9 px
```

Son tantos como en la detección de la sección *Hough para círculos* del libro.

- **Los radios se dan como fracción del alto de la imagen.** `smarties.png` tiene 1164 filas, así que la distancia mínima entre centros es 72 píxeles y el radio se busca entre 29 y 97. Un rango fijo en píxeles solo vale para una resolución: el comentario del código avisa de que con 1 a 30 píxeles no se encuentra nada en esta imagen.
- **Los radios encontrados caen todos en pocos píxeles**, muy lejos de los extremos del rango: el rango acota la búsqueda, pero no fija el resultado.
- **La entrada es la imagen en gris, no un mapa de bordes.** El ejemplo solo la suaviza con una mediana de 5 × 5: el Canny lo hace la propia función.

### Cómo funciona

La imagen se pasa a gris y se suaviza con `cv::medianBlur(gray, blurred, 5)`, que quita ruido sin emborronar tanto los bordes como un filtro gaussiano. Después, una sola llamada:

```cpp
void cv::HoughCircles(cv::InputArray image, cv::OutputArray circles,
                      int method, double dp, double minDist,
                      double param1 = 100, double param2 = 100,
                      int minRadius = 0, int maxRadius = 0);
```

- `image`: aquí sí es la imagen en escala de grises, no un mapa de bordes: la función aplica Canny internamente y necesita el gradiente para votar.
- `method`: `cv::HOUGH_GRADIENT`, el del ejemplo, que reduce el acumulador de tres dimensiones a dos usando la dirección del gradiente, y su variante `cv::HOUGH_GRADIENT_ALT`, más precisa.
- `dp`: razón inversa de resolución del acumulador. Con 1, el valor del ejemplo, tiene el tamaño de la imagen, y con 2, la mitad.
- `minDist`: distancia mínima entre centros, aquí `rows/16`. Si es pequeña aparecen varios círculos sobre el mismo objeto, y si es grande, se pierden los objetos contiguos.
- `param1`, `param2`: umbral alto del Canny interno (100, y el bajo es la mitad) y votos mínimos para aceptar un centro (30). Con `cv::HOUGH_GRADIENT_ALT`, `param2` deja de ser un número de votos y pasa a medir lo perfecto que debe ser el círculo, entre 0 y 1.
- `minRadius`, `maxRadius`: rango de radios que se busca, aquí `rows/40` y `rows/12`. Acotarlo es la forma más eficaz de eliminar falsos positivos.

Cada círculo sale como un `cv::Vec3f` con el centro y el radio, `(x, y, r)`.

### Para probar

1. Quita el filtro de mediana y pasa la imagen en gris directamente. ¿Aparecen círculos falsos?
2. Baja `param2` a 5 y súbelo a 150. ¿Cuántos círculos salen en cada caso? Prueba también con 15 y 60: ¿qué te dice eso de lo claros que son estos círculos?
3. Pon `minDist` a 5 píxeles y después a 300. ¿En qué caso aparecen varios círculos sobre el mismo caramelo, y en cuál se pierden caramelos?
4. Cambia a `cv::HOUGH_GRADIENT_ALT` con `dp = 1.5` y `param2 = 0.9`. ¿Cambian los círculos o sus radios?

<a id="09_03"></a>
## 09_03 · Mínimos cuadrados frente a RANSAC

Código: [`09_03_least_squares_ransac`](../../09_model_fitting/09_03_least_squares_ransac/main.cpp)

Ajusta una recta a los píxeles de borde de una cornisa de la fachada, con y sin los de un pájaro que vuela sobre ella, por mínimos cuadrados y por RANSAC. Reproduce las cifras del capítulo. El ajuste no usa ninguna función de OpenCV: las dos funciones clave están escritas en el ejemplo con las fórmulas del libro.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 09_03_least_squares_ransac   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./09_03_least_squares_ransac                     # building_facade.png, T = 4, e = 0,5, p = 0,99
./09_03_least_squares_ransac --threshold=2       # otro umbral de consenso, en píxeles
./09_03_least_squares_ransac --outliers=0.7 --confidence=0.999
```

Las opciones `--threshold`, `--outliers` y `--confidence` fijan el umbral `T`, la fracción esperada de espurios `e` y la probabilidad `p`. La posición de la cornisa y del pájaro está fijada en el código para `building_facade.png`, así que el ejemplo no sirve para otras imágenes. Se abren tres ventanas: el recorte del mapa de bordes que rodea la cornisa (1) y ese mismo recorte en gris, ampliado tres veces, con los puntos de la cornisa en verde, los del pájaro en rojo y la recta ajustada en magenta, por mínimos cuadrados (2) y por RANSAC (3). Cualquier tecla las cierra.

### Qué mirar

```
Edge pixels: 260 of the cornice and 105 of the bird
Least squares, cornice only:  angle -0.04 deg, error 0.51 px
Least squares, with the bird: angle 17.88 deg, error 63.12 px
RANSAC (17 iterations, threshold 4.00 px): angle -0.04 deg, error 0.51 px
  consensus of 260 points, 0 of them from the bird
```

La semilla del generador aleatorio es fija, así que la salida es la misma en cada ejecución.

- **El pájaro arrastra los mínimos cuadrados.** Sus 105 píxeles son menos de un tercio del total, pero están lejos de la cornisa, y cada punto pesa por el cuadrado de su distancia: la recta se inclina 17,88° y el error pasa de 0,51 a 63,12 píxeles.
- **El consenso de RANSAC es exactamente la cornisa**: sus 260 puntos y ninguno del pájaro. Por eso el ajuste final, que es un ajuste por mínimos cuadrados sobre el consenso, da la misma recta que la cornisa sola, con -0,04° y 0,51 píxeles. Nadie le ha dicho qué píxeles son del pájaro.
- **Bastan 17 iteraciones**, las que da la expresión del libro para el número de iteraciones N con `e = 0,5` y `p = 0,99`.

### Cómo funciona

Los puntos salen de un Canny (umbrales 60 y 140) tras un suavizado gaussiano de 5 × 5 con σ = 1,4. Los de la cornisa son, en cada columna de la 240 a la 500, el primer píxel de borde de una banda de diez filas alrededor de la fila 530. Los del pájaro son todos los píxeles de borde de un rectángulo fijo encima de ella. Las dos listas se juntan en una sola, sin nada que diga de dónde viene cada punto.

```cpp
Line fitLeastSquares(const std::vector<cv::Point2f> & points);
double distanceToLine(const cv::Point2f & p, const cv::Point2f & q,
                      const cv::Point2f & r);
```

- `fitLeastSquares`: acumula los cinco sumatorios (el número de puntos, Σx, Σy, Σx² y Σxy) y aplica la fórmula directa de `m` y `b`. Devuelve también la raíz del error cuadrático medio de los residuos verticales, `y - (m x + b)`, que son los que minimiza.
- `distanceToLine`: distancia perpendicular del punto `r` a la recta que pasa por `p` y `q`, la que decide si un punto entra en el consenso. Es el producto vectorial de `q - p` y `r - p` (el área del paralelogramo) dividido por la longitud de `q - p` (su base).

RANSAC repite cuatro pasos:

1. **Muestrear**: dos puntos distintos al azar, la muestra mínima de una recta. El generador es `cv::RNG rng(12345)`, con semilla fija.
2. **Estimar**: la recta que pasa por ellos.
3. **Contar**: los puntos a menos de `T` píxeles de esa recta.
4. **Quedarse con el mejor**: el consenso más grande hasta el momento.

El número de iteraciones sale de las opciones: la parte entera de `log(1 - p) / log(1 - (1 - e)²)` más uno. Con los valores por omisión, 4 píxeles, 0,5 y 0,99, salen 17. El modelo final no es la recta que pasa por los dos puntos sorteados: es el ajuste por mínimos cuadrados de todo el consenso.

### Para probar

1. Ejecútalo con `--threshold=1`, con `--threshold=40` y con `--threshold=100`. ¿En qué casos sigue el consenso siendo exactamente la cornisa, y cuándo entra el pájaro?
2. Cambia la semilla `12345` por otras. ¿Cambia el resultado con 17 iteraciones? ¿Y con muchas menos, por ejemplo con `--confidence=0.1`, que deja solo una?
3. Ejecútalo con `--outliers=0.8`. ¿Cuántas iteraciones pide ahora? Compáralo con el segundo ejercicio del capítulo.
4. Sustituye el residuo vertical por la distancia perpendicular, por ejemplo con `cv::fitLine` y `cv::DIST_L2`. ¿Cambia la recta de la cornisa? ¿Y la que arrastra el pájaro?

<a id="09_04"></a>
## 09_04 · Contornos deformables

Código: [`09_04_active_contours`](../../09_model_fitting/09_04_active_contours/main.cpp)

Ajusta un contorno deformable con el algoritmo voraz de Williams y Shah al rombo de `shapes.png`, partiendo de una circunferencia que lo rodea. Lo hace dos veces: con el mismo β en todos los puntos, que redondea las esquinas, y anulando β en las esquinas que detecta, una vez que la curva ya está sobre el contorno.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 09_04_active_contours   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./09_04_active_contours                              # shapes.png, circunferencia de centro (550, 550) y radio 100
./09_04_active_contours --beta=2 --gamma=2           # otros pesos
./09_04_active_contours --cx=200 --cy=200 --radius=80
```

Las opciones `--cx`, `--cy` y `--radius` fijan la circunferencia de partida; `--alpha`, `--beta` y `--gamma`, los pesos de continuidad, curvatura e imagen (por omisión, 1, 1 y 1,2). El ejemplo no es interactivo ni anima la evolución: calcula las dos curvas, escribe cuántas iteraciones ha necesitado cada una y muestra tres ventanas con el resultado final. La primera es el módulo del gradiente suavizado (1). Las otras dos son la imagen con la circunferencia de partida en gris y la curva final en magenta, sin esquinas (2) y con esquinas (3). En la tercera, un círculo verde marca cada punto con β = 0. Cualquier tecla las cierra.

### Qué mirar

```
Without corners: converged in 33 iterations
With corners: 8 more iterations, 11 points with zero curvature weight
```

- **Sin esquinas, la curva redondea los vértices del rombo** (ventana 2). Una esquina es un punto de curvatura alta, justo lo que penaliza el término de curvatura.
- **Con esquinas, la curva se dobla más, pero no llega a los vértices** (ventana 3). Sigue desde donde se paró la primera y, en 8 iteraciones más, cierra el giro de los puntos marcados, pero sigue cortando cada vértice por dentro. El suavizado de σ = 10 que hace notar el borde desde lejos también redondea sus esquinas: cerca de un vértice, el máximo de la fuerza del borde queda unos píxeles hacia dentro del rombo, y ahí se queda la curva.
- **Salen 11 puntos con β = 0, no cuatro.** El rombo tiene cuatro vértices, pero alrededor de cada uno el giro de la curva redondeada tiene dos o tres máximos locales, separados por unos pocos puntos, y cada uno de ellos pasa la prueba de esquina.
- **La ventana 1 muestra lo que atrae la curva**: el borde del rombo, convertido por el suavizado de σ = 10 en una franja ancha y difusa. Con un σ pequeño la franja sería estrecha, y una curva que empezara lejos de ella no notaría el borde.

### Cómo funciona

La fuerza del borde es el módulo del gradiente de Sobel tras un suavizado gaussiano de σ = 10 (núcleo de 61 × 61, unas tres σ a cada lado), normalizado a [0, 1]. La curva de partida son 80 puntos sobre la circunferencia.

```cpp
int greedyIteration(std::vector<cv::Point2f> & curve,
                    const cv::Mat & edge_strength, double alpha,
                    const std::vector<double> & beta, double gamma);
```

- `curve`: los puntos de la curva, que la función mueve uno tras otro. Cada punto examina su vecindad de 5 × 5 y se va a la casilla de energía mínima. El punto anterior ya se ha movido en esta iteración y el siguiente todavía no.
- `edge_strength`: módulo del gradiente tras el suavizado gaussiano de σ = 10, normalizado a [0, 1]. La σ fija desde qué distancia nota la curva el borde.
- `alpha`, `beta`, `gamma`: los tres pesos. El de curvatura va uno por punto, para poder anularlo en las esquinas.
- Devuelve cuántos puntos se han movido. La curva se detiene cuando son menos del 2 % (`T1`), o tras 400 iteraciones.

Los tres términos de cada casilla son:

- **Continuidad**: `(d̄ - |c - p(i-1)|)²`, la diferencia entre la distancia al punto anterior y la separación media de la curva. No empuja la curva hacia ningún sitio: solo reparte los puntos por igual.
- **Curvatura**: `|p(i-1) - 2c + p(i+1)|²`, la segunda diferencia, pequeña cuando la casilla está a medio camino entre sus dos vecinos.
- **Imagen**: menos la fuerza del borde, para que los bordes fuertes tengan energía baja.

Cada término se lleva a [0, 1] dentro de la vecindad antes de aplicar su peso, porque se miden en unidades distintas. El de la imagen no se estira si su rango es menor que 0,02: lejos de los bordes el gradiente solo varía con el ruido, y estirado a [0, 1] pesaría tanto como un borde de verdad.

La curva también se detiene si vuelve a la posición de dos iteraciones antes. El algoritmo voraz puede acabar en un ciclo en el que unos pocos puntos saltan entre dos casillas vecinas, y entonces el número de puntos que se mueven nunca baja de `T1 N`.

Las esquinas se buscan una sola vez, cuando la primera curva ya se ha parado. Un punto es esquina si su giro (la diferencia entre los vectores unitarios del tramo que llega y del que sale, unos 1,41 en un ángulo recto) es un máximo local, supera `T2 = 0,25` y está sobre un borde de fuerza mayor que `T3 = 0,35`. Esos puntos reciben β = 0 y la curva evoluciona de nuevo.

### Para probar

1. Ejecútalo con `--beta=0` y con `--beta=1.5`. ¿Qué les pasa a los vértices en la ventana 2?
2. Ejecútalo con `--gamma=0.1`. ¿Llega la curva al rombo?
3. Cambia `SIGMA` a 2 (y `KERNEL` a 13). ¿Llega ahora a los vértices la curva con esquinas? Si la curva no se mueve, está demasiado lejos para notar el borde: prueba con `--radius=70`. ¿Desde qué radio de partida deja de notar el rombo?
4. Llama a `findCorners` en cada iteración, dentro de `evolve`, en lugar de una sola vez. ¿Se sigue deteniendo la curva?

---

[Índice de guías](README.md) · [English version](../en/09_model_fitting.md)
