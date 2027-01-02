<!-- source_digest: 7f350a3a89ff -->
# Capítulo 5 · El histograma

[English version](../en/05_histogram.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 5 del libro. Cada apartado corresponde a un ejemplo del directorio [`05_histogram`](../../05_histogram/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [05_01](#05_01) | Ecualiza una imagen en color de tres formas y cuenta los niveles que deja cada una | *Ecualización de histograma* |
| [05_02](#05_02) | Compara histogramas de color con las cuatro métricas del libro | *Comparación de histogramas* |
| [05_03](#05_03) | Hace corresponder el histograma de una imagen con el de otra y mide si se acercan | *Correspondencia de histogramas* |

<a id="05_01"></a>
## 05_01 · Ecualización de histograma

Código: [`05_01_histogram_equalization`](../../05_histogram/05_01_histogram_equalization/main.cpp)

Dibuja el histograma de los tres canales de una imagen en color, ecualiza cada canal por separado, después ecualiza solo el canal V de la imagen convertida a HSV y, por último, aplica CLAHE a ese mismo canal. Termina contando cuántos niveles de gris distintos deja cada método.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 05_01_histogram_equalization   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./05_01_histogram_equalization                   # building_facade.png
./05_01_histogram_equalization mi_foto.jpg       # cualquier imagen en color
```

Se abren seis ventanas: la imagen y su histograma, antes y después de ecualizar los tres canales, y los resultados de ecualizar solo V y de CLAHE. Cualquier tecla las cierra.

### Qué mirar

```
=== Histogram Equalization Demo ===
Image: 1448x1086 pixels

Distinct gray levels
  original: 249
  global equalization: 162
  CLAHE: 256
```

- **Ecualizar los tres canales desvía los colores.** Cada canal recibe su propia transformación, así que cambian las proporciones entre ellos y se desplazan los matices. Compara *Equalized Image* con *Equalized V channel only*: la segunda gana el mismo contraste y conserva los colores.
- **La ecualización pierde niveles.** La transformación es monótona, pero no inyectiva: varios niveles de entrada acaban en el mismo de salida, y los 249 niveles se quedan en 162. El histograma ocupa todo el rango, con huecos entre las barras.
- **CLAHE no es una transformación, sino muchas.** Cada bloque recibe la suya, de modo que un mismo nivel de entrada puede acabar en niveles de salida distintos, y la cuenta puede incluso crecer (256 aquí).

### Cómo funciona

El histograma de cada canal sale de `cv::calcHist`:

```cpp
void cv::calcHist(const cv::Mat * images, int nimages, const int * channels,
                  cv::InputArray mask, cv::OutputArray hist, int dims,
                  const int * histSize, const float ** ranges,
                  bool uniform = true, bool accumulate = false);
```

- `images`, `nimages`, `channels`: las imágenes de entrada y qué canal de cada una se cuenta. La firma admite varias imágenes y varios canales porque la misma función construye histogramas de más de una dimensión.
- `mask`: opcional, para contar solo una región. Con `cv::Mat()` cuentan todos los píxeles.
- `dims` y `histSize`: el número de dimensiones y el de bins de cada una. Aquí, una dimensión y 256 bins, uno por nivel.
- `ranges`: el rango de cada dimensión, `[0, 256)` para 8 bits.
- `accumulate`: si es cierto, no se borra el histograma anterior, lo que suma los histogramas de varias imágenes.

La ecualización en sí es una sola llamada, y solo acepta imágenes de un canal:

```cpp
void cv::equalizeHist(cv::InputArray src, cv::OutputArray dst);
```

Por eso el ejemplo separa la imagen en planos (`cv::split`), ecualiza cada uno y los vuelve a juntar (`cv::merge`), y por eso la versión que conserva el color convierte antes a HSV y ecualiza solo V.

CLAHE es un objeto que se configura una vez y se aplica tantas veces como haga falta:

```cpp
cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.0, cv::Size(8, 8));
clahe->apply(v_channel, v_channel);
```

- `clipLimit` (2,0): no es un recuento, sino un múltiplo de la altura media de las barras del bloque. Con 2, lo que pasa del doble de esa media se recorta y se reparte antes de calcular el histograma acumulado, para que una zona plana (un cielo, una pared) no se estire sin límite. Valores habituales: de 2 a 4.
- `tileGridSize` (8 × 8): número de bloques. Con más bloques, la adaptación es más local.

### Para probar

1. Ecualiza el canal L de Lab en lugar del V de HSV. ¿Se nota alguna diferencia?
2. Cambia `clipLimit` a 1, 4 y 40, y `tileGridSize` a 2 × 2 y 16 × 16. ¿Con qué valores se hace visible el ruido de las zonas uniformes?
3. Ejecútalo sobre una imagen que ya esté bien contrastada. ¿Cuántos niveles pierde ahí la ecualización global?
4. Pasa a `cv::calcHist` una máscara que deje solo la mitad superior de la imagen y compara los dos histogramas.
5. Ejecútalo sobre `../../data/test_chart.png`, la carta de prueba del libro, y mira las cuñas de gris (fila 2, columna 1 de la carta): dieciséis escalones arriba y una rampa continua abajo. ¿Qué le hace la ecualización global a cada mitad, y qué hace CLAHE?
6. Mide el canal V con `cv::meanStdDev` antes de ecualizarlo, después de la ecualización global y después de CLAHE: la media dice cuánto brillo tiene la imagen, y la desviación típica, cuánto contraste. Repítelo con `hand_dark.jpg` y `coins.png`. ¿Por qué la ecualización global acaba casi con los mismos dos valores en las tres imágenes, y CLAHE no?

<a id="05_02"></a>
## 05_02 · Comparación de histogramas

Código: [`05_02_histogram_comparison`](../../05_histogram/05_02_histogram_comparison/main.cpp)

Compara el histograma de color de una imagen con el de ella misma, con el de su propia mitad inferior y con el de otras dos imágenes, con las cuatro métricas del libro, e imprime los resultados en forma de tabla.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 05_02_histogram_comparison   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./05_02_histogram_comparison                 # las tres hand_*.jpg de data/
./05_02_histogram_comparison mi_carpeta/     # una carpeta con tres imágenes con esos nombres
```

Se abren cinco ventanas: las cuatro imágenes y sus histogramas de matiz lado a lado. Cualquier tecla las cierra.

### Qué mirar

```
Comparison Results (Base vs Others):
-----------------------------------------------------------------
Method         Self        Half        Test1       Test2
-----------------------------------------------------------------
Correlation    1.0000      0.8804      0.2046      0.0665
Chi-Square     0.0000      0.3284      181.6744    80.1495
Intersection   1.0000      0.7500      0.3151      0.0908
Bhattacharyya  0.0000      0.2379      0.6798      0.8742
-----------------------------------------------------------------
```

- **La imagen frente a sí misma es el control**: cada métrica da su valor perfecto (correlación e intersección 1, chi-cuadrado y Bhattacharyya 0).
- **Su mitad inferior da un valor alto, pero no perfecto**: dos fragmentos de la misma escena comparten colores sin ser idénticos.
- **Dos métricas mejoran al crecer y dos al decrecer**, y en escalas muy distintas: el chi-cuadrado no tiene techo.
- **Tres de las cuatro ordenan las imágenes igual** (ella misma, la mitad, la prueba 1 y la prueba 2). El chi-cuadrado intercambia las dos últimas porque divide cada diferencia por el bin de la imagen base. En un solo bin, que en la base tiene un píxel y en la prueba 1 reúne el 6 % de la imagen, se acumulan 142 de los 182 puntos: un bin casi vacío basta para dominar la suma.
- **La intersección se lee como un porcentaje.** Con los histogramas normalizados para sumar 1, es la parte de los píxeles cuyo color comparten las dos imágenes: el 75 % con la mitad inferior y el 9 % con la prueba 2.
- **La mano oscura es la misma mano y, sin embargo, la que peor puntúa** en tres de las cuatro métricas. Con tan poca luz, el matiz y la saturación dejan de ser fiables: salen de valores muy pequeños, en los que el ruido pesa tanto como el color. El histograma H-S aguanta un cambio de luz moderado (propuesta 3), no una foto tan subexpuesta.

### Cómo funciona

Los histogramas no son de intensidad, sino bidimensionales de matiz y saturación: 50 × 60 bins sobre la imagen convertida a HSV (matiz en [0, 180), saturación en [0, 256)). Describen mejor el color que un histograma de gris y aguantan mejor los cambios de iluminación, que mueven sobre todo V.

```cpp
cv::calcHist(&hsv, 1, channels /* {0, 1} */, cv::Mat(), hist, 2, hist_size, ranges);
cv::normalize(hist, hist, 1, 0, cv::NORM_L1);     // los bins suman 1
```

La comparación es una sola llamada:

```cpp
double cv::compareHist(cv::InputArray H1, cv::InputArray H2, int method);
```

- `H1`, `H2`: los dos histogramas, del mismo tamaño y tipo, tal como los devuelve `cv::calcHist`, y normalizados de la misma forma.
- `method`: la métrica, una de `cv::HISTCMP_CORREL`, `cv::HISTCMP_CHISQR`, `cv::HISTCMP_INTERSECT` o `cv::HISTCMP_BHATTACHARYYA`.
- Devuelve la similitud o la distancia de la métrica elegida: la correlación y la intersección mejoran al crecer, y el chi-cuadrado y la distancia de Bhattacharyya, al decrecer.

### Para probar

1. Normaliza los histogramas por su bin más alto (`cv::normalize(hist, hist, 0, 1, cv::NORM_MINMAX)`) y vuelve a ejecutarlo. ¿Qué métricas cambian y cuáles no?
2. Usa solo el matiz (un histograma de una dimensión con 50 bins). ¿Cambia el orden de las imágenes?
3. Oscurece la imagen base a la mitad (`convertTo` con `alpha = 0.5`) y compárala con la original, primero con el histograma H-S y después con uno de gris. ¿Cuál de los dos aguanta mejor el cambio de luz?
4. Cambia el número de bins a 10 × 10 y a 180 × 256. ¿Qué le pasa al chi-cuadrado de la mitad inferior?

<a id="05_03"></a>
## 05_03 · Correspondencia de histogramas

Código: [`05_03_histogram_matching`](../../05_histogram/05_03_histogram_matching/main.cpp)

Transforma una imagen fuente para que su histograma se acerque al de una imagen de referencia, y después mide con las cuatro métricas de `cv::compareHist` si el resultado se parece de verdad más a la referencia que la fuente. OpenCV no trae la correspondencia hecha, así que el ejemplo la construye con tres piezas que sí trae.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 05_03_histogram_matching   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./05_03_histogram_matching                               # aerial_view_hazy.png hacia building_facade.png
./05_03_histogram_matching fuente.png referencia.png     # cualquier par de imágenes
```

Las dos imágenes se leen en gris. Se abren tres ventanas (fuente, referencia y resultado), y cualquier tecla las cierra.

### Qué mirar

```
Distance to the reference histogram:
----------------------------------------------------------
Metric          Source        Result        Better
----------------------------------------------------------
Correlation     0.0116        0.7028        higher
Chi-Square      145.4816      0.2276        lower
Intersection    0.3931        0.6407        higher
Bhattacharyya   0.6222        0.4419        lower
----------------------------------------------------------

Distinct gray levels: source 150 -> result 135 (reference has 249)
```

Es la tabla del libro. La fuente es la vista aérea con una neblina que comprime su histograma en una banda alta, de 100 a 249. Imagen aérea: obra derivada de PNOA 2023, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) scne.es.

- **Las cuatro métricas coinciden en que el resultado se acerca a la referencia, pero no en cuánto.** El chi-cuadrado se divide por más de 600, porque la fuente tiene casi vacíos muchos niveles que la referencia sí ocupa, mientras que la distancia de Bhattacharyya solo pasa de 0,62 a 0,44. Esta compara raíces de probabilidades, así que los bins vacíos que deja la correspondencia (el peine del histograma del resultado) le pesan mucho.
- **La correspondencia junta niveles y nunca crea otros nuevos**: 150 niveles en la fuente, 135 en el resultado.

### Cómo funciona

La correspondencia es T = CDF<sub>ref</sub>⁻¹ ∘ CDF<sub>src</sub>, construida en tres pasos:

1. `cv::calcHist` da el histograma de cada imagen. Los dos se dividen por su número de píxeles antes de acumularlos, para poder comparar imágenes de distinto tamaño.
2. Para cada nivel `r` de la fuente, la tabla toma el nivel `z` de la referencia cuyo valor acumulado está más cerca del de `r`. Los histogramas acumulados discretos son funciones escalonadas sin inversa exacta: de ahí lo de «más cerca».
3. `cv::LUT` aplica la tabla, una consulta por píxel.

```cpp
cv::Mat buildMatchingLUT(const cv::Mat & source, const cv::Mat & reference);
```

Devuelve una tabla de 1 × 256 de tipo `CV_8U`, la que espera `cv::LUT`. Como el resultado es una tabla, transformar la imagen cuesta lo mismo que cualquier otra operación píxel a píxel, por mucho que haya costado calcularla.

La comparación usa `cv::compareHist` con los cuatro métodos (`cv::HISTCMP_CORREL`, `cv::HISTCMP_CHISQR`, `cv::HISTCMP_INTERSECT` y `cv::HISTCMP_BHATTACHARYYA`). Sus parámetros se explican en [05_02](#05_02).

### Para probar

1. Usa la vista aérea original, sin neblina, que ya se parece a la referencia: `./05_03_histogram_matching ../../data/aerial_view.png ../../data/building_facade.png`. ¿Coinciden ahora las cuatro métricas? ¿Por qué la de Bhattacharyya es la que más se resiente?
2. Intercambia las imágenes: haz corresponder la fachada con la vista aérea. ¿Es la tabla la inversa de la anterior?
3. Haz corresponder una imagen consigo misma. ¿Qué tabla sale, y por qué?
4. Sustituye el «nivel más cercano» del paso 2 por el primer nivel de la referencia cuyo valor acumulado no sea menor (`>=`). ¿Cambia el resultado?
5. Compara los histogramas con 32 bins en lugar de 256. ¿Qué métricas cambian más, y por qué?

---

[Índice de guías](README.md) · [English version](../en/05_histogram.md)
