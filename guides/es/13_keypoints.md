<!-- source_digest: 865c1f11c697 -->
# Capítulo 13 · Puntos de interés

[English version](../en/13_keypoints.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 13 del libro. Cada apartado corresponde a un ejemplo del directorio [`13_keypoints`](../../13_keypoints/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [13_01](#13_01) | Calcula la respuesta de Harris y marca los píxeles que superan un umbral ajustable | *Detector de Harris* |
| [13_02](#13_02) | Detecta esquinas con Shi-Tomasi o con Harris, con los parámetros en barras deslizantes | *La respuesta de Shi-Tomasi* |
| [13_03](#13_03) | Detecta puntos SIFT con su escala y mide cuántos se repiten al reducir la imagen | *El espacio de escalas: SIFT y SURF* |
| [13_04](#13_04) | Detecta y describe puntos ORB y muestra su escala, su orientación y su reparto por niveles | *ORB* |
| [13_05](#13_05) | Empareja puntos ORB de dos imágenes y estima con RANSAC la homografía que las alinea | *Registro basado en características* |

<a id="13_01"></a>
## 13_01 · Detector de Harris

Código: [`13_01_harris_corners`](../../13_keypoints/13_01_harris_corners/main.cpp)

Calcula la respuesta R de Harris en cada píxel de un tablero, la normaliza a [0, 255] y marca los píxeles que superan un umbral que se ajusta con una barra deslizante. Muestra la respuesta como imagen y los píxeles marcados sobre ella y sobre la original.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 13_01_harris_corners   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./13_01_harris_corners                  # chess.png
./13_01_harris_corners mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abren cuatro ventanas. *Harris Corner Detector - Controls* lleva la barra *Threshold* (de 0 a 255, empieza en 120) sobre la imagen original. *Corner Response Map* es la respuesta normalizada, y *Detected Corners (on Response)* y *Detected Corners (on Original)* marcan con un círculo cada píxel que supera el umbral. Esta última lleva el rótulo `Pixels above threshold: N | Threshold: T`. Cada movimiento de la barra recalcula todo, y cualquier tecla cierra las ventanas.

### Qué mirar

```
Image loaded: 1254x1254 pixels

========================================
Harris Corner Detector
========================================
Parameters:
  Block size: 2
  Aperture size: 3
  K value: 0.04
========================================
Instructions:
  Adjust the threshold slider to control
  corner sensitivity:
  - Higher threshold → fewer, stronger corners
  - Lower threshold → more corners (may include noise)
========================================
Press any key to exit...
```

La consola no da el recuento, que va en el rótulo de la ventana: con el umbral inicial de 120 sobre `chess.png`, `Pixels above threshold: 328 | Threshold: 120`.

- **Lo que se cuenta son píxeles, no esquinas.** El ejemplo umbraliza la respuesta, pero no busca sus máximos locales, el paso que el libro exige para pasar de la respuesta a una lista de esquinas. Cada esquina da un grupo de píxeles marcados: los 328 forman 115 grupos si se juntan los que están a pocos píxeles. Al bajar el umbral, los grupos crecen y el rótulo sube mucho más deprisa que el número de esquinas reales.
- **El umbral no es sobre R, sino sobre R normalizada.** `cv::NORM_MINMAX` lleva el valor más negativo de R a 0 y el más alto a 255. Los bordes dan R negativa, así que en *Corner Response Map* salen más oscuros que el fondo, y las zonas planas (R ≈ 0) quedan en un gris intermedio, en torno a 104 con esta imagen. Con un umbral por debajo de ese valor se marca casi toda la imagen.
- **El mismo umbral no significa lo mismo en otra imagen.** Como la escala la fijan el mínimo y el máximo de cada imagen, 120 es «el 47 % del camino entre la peor y la mejor respuesta», no un valor de R.
- **Con 120, casi ninguna marca cae en las esquinas de las casillas.** Están en las letras, los números y el marco, cuyos trazos negros tienen más contraste que dos casillas vecinas. Los cruces del tablero aparecen al bajar el umbral a entre 110 y 106, justo antes de que se marquen también las zonas planas.

### Cómo funciona

La imagen se pasa a gris con `cv::cvtColor` y la respuesta sale de una sola llamada:

```cpp
void cv::cornerHarris(cv::InputArray src, cv::OutputArray dst,
                      int blockSize, int ksize, double k,
                      int borderType = cv::BORDER_DEFAULT);
```

- `src`: imagen de un canal, en 8 bits o en coma flotante.
- `dst`: matriz `CV_32F` con la respuesta R de **cada** píxel. No es una lista de esquinas: hay que umbralizarla y buscar los máximos locales.
- `blockSize`: lado de la ventana W sobre la que se suma la matriz de estructura. Cuanto mayor, más contexto y menos esquinas, pero más estables. Aquí, 2.
- `ksize`: apertura del Sobel con el que se calculan I<sub>x</sub> e I<sub>y</sub>. Aquí, 3.
- `k`: la constante empírica de la respuesta R = det(M) − k·tr(M)², habitualmente entre 0,04 y 0,06. Aquí, 0,04.

Después, `cv::normalize` con `cv::NORM_MINMAX` lleva R a [0, 255] en coma flotante, `cv::convertScaleAbs` la pasa a 8 bits para mostrarla, y un doble bucle recorre la imagen normalizada y dibuja un círculo en cada píxel cuyo valor, truncado a entero, supera el umbral. La barra se crea con `cv::createTrackbar` y una función de respuesta (`cornerHarris_callback`) que recibe la posición de la barra y un puntero a los datos del ejemplo.

### Para probar

1. Sube el umbral poco a poco hasta 200. ¿Qué esquinas quedan al final? Bájalo después desde 120. ¿En qué valor se llena de círculos toda la imagen?
2. Añade la búsqueda de máximos locales: dilata la respuesta con `cv::dilate` y quédate solo con los píxeles en los que la respuesta coincide con su versión dilatada. ¿Cuántas esquinas quedan ahora con cada umbral?
3. Cambia `Config::BLOCK_SIZE` a 5 y `Config::K_VALUE` a `0.06`. ¿Qué esquinas desaparecen con el mismo umbral?
4. `cv::cornerHarris` se vuelve a calcular cada vez que se mueve la barra, aunque no depende del umbral. ¿Cómo lo sacarías de la función de respuesta?
5. Ejecútalo sobre `../../data/test_chart.png`, la carta de prueba del libro, y compara las esquinas que encuentra en el tablero (fila 1, columna 4 de la carta) con las de los rectángulos girados (fila 3, columna 4). ¿Se detectan igual las esquinas de los rectángulos sea cual sea su giro?

<a id="13_02"></a>
## 13_02 · Detector de Shi-Tomasi

Código: [`13_02_shi_tomasi_corners`](../../13_keypoints/13_02_shi_tomasi_corners/main.cpp)

Detecta esquinas con la respuesta de Shi-Tomasi, min(λ₁, λ₂), en lugar de la de Harris. A diferencia de [13_01](#13_01), la función de OpenCV devuelve directamente la lista de esquinas, ya ordenada y separada. Los parámetros se ajustan con barras deslizantes, y una tecla cambia a la respuesta de Harris con la misma función.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 13_02_shi_tomasi_corners   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./13_02_shi_tomasi_corners                  # chess.png
./13_02_shi_tomasi_corners mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abre una sola ventana, *Shi-Tomasi Corner Detection*, con cuatro barras:

- *Max Corners* (de 0 a 500, empieza en 100): número máximo de esquinas.
- *Quality Level (x100)* (de 0 a 100, empieza en 1): calidad mínima, en centésimas. OpenCV exige una calidad positiva, así que el 0 de la barra se toma como 1.
- *Min Distance* (de 0 a 100, empieza en 10): separación mínima, en píxeles.
- *Block Size* (de 0 a 31, empieza en 3): el programa la lleva siempre a un valor impar y mayor o igual que 1.

Cada esquina se marca con una cruz verde y un círculo rojo, y las 20 primeras llevan su número de orden. Las teclas `h` y `s` alternan entre Shi-Tomasi y Harris (las dos hacen lo mismo: cambiar al otro método), `r` vuelve a los valores iniciales y `ESC` cierra la ventana.

### Qué mirar

```
Image loaded: 1254x1254 pixels

========================================
Shi-Tomasi Corner Detection Demo
========================================
Controls:
  Trackbars - Adjust detection parameters
  h/s       - Toggle Harris/Shi-Tomasi
  r         - Reset to defaults
  ESC       - Exit
----------------------------------------
Algorithm Steps:
  1. Compute image derivatives (Ix, Iy)
  2. Structure tensor M = block sum of [Ix², IxIy; IxIy, Iy²]
  3. Shi-Tomasi: R = min(λ₁, λ₂)
  4. Harris: R = det(M) - k·trace(M)²
  5. Non-maximum suppression
========================================

Shi-Tomasi - Detected 100 corners (quality=0.01, distance=10, block=3)
```

La última línea se reescribe en el mismo sitio cada vez que cambia un parámetro, y la ventana lleva el mismo dato en los rótulos `Corners: 100/100` y `Method: Shi-Tomasi`.

- **Salen exactamente 100 porque ese es el límite.** Con `maxCorners` = 100 la función devuelve las 100 mejores y descarta el resto, aunque superen la calidad mínima. Lo que decide cuántas hay es el límite, no el umbral.
- **Los números indican el orden**, de mejor a peor respuesta. La lista ya sale ordenada de `cv::goodFeaturesToTrack`, sin que el ejemplo tenga que ordenarla.
- **Las esquinas no se amontonan.** Ninguna está a menos de 10 píxeles de otra: es lo que hace `minDistance`, y lo que faltaba en [13_01](#13_01), donde una sola esquina da varios píxeles marcados.

### Cómo funciona

```cpp
void cv::goodFeaturesToTrack(cv::InputArray image, cv::OutputArray corners,
                             int maxCorners, double qualityLevel,
                             double minDistance,
                             cv::InputArray mask = cv::noArray(),
                             int blockSize = 3,
                             bool useHarrisDetector = false, double k = 0.04);
```

- `image`: la imagen en gris.
- `corners`: aquí sí una **lista** de puntos (`std::vector<cv::Point2f>`), ya ordenada de mejor a peor, no un mapa de respuesta.
- `maxCorners`: cuántas se devuelven como máximo. Con 0 no hay límite.
- `qualityLevel`: calidad mínima, en **proporción** a la de la mejor esquina de la imagen. Con 0,01 se aceptan las que superen el uno por ciento de la mejor, de modo que el umbral se adapta solo a cada imagen.
- `minDistance`: separación mínima entre esquinas, en píxeles. Es lo que evita que todas se amontonen sobre el mismo detalle.
- `mask`: región opcional donde buscar. El ejemplo pasa `cv::Mat()`, toda la imagen.
- `blockSize`: lado de la ventana sobre la que se suma la matriz de estructura, como en [13_01](#13_01).
- `useHarrisDetector`: con `true` se usa la respuesta de Harris y el parámetro `k`, y con `false`, la de Shi-Tomasi.

Cada barra tiene su función de respuesta, que guarda el nuevo valor en el estado del ejemplo (`ShiTomasiApp`) y llama a `detectAndDrawCorners`, la que detecta, dibuja y escribe la línea de la consola. Las teclas se leen en un bucle con `cv::waitKey(50)`.

### Para probar

1. Lleva *Max Corners* a 0, sin límite. ¿Cuántas esquinas salen ahora con la calidad de 0,01? ¿Y con 0,10?
2. Pulsa `h` para pasar a Harris con los mismos parámetros. ¿Cambian las esquinas elegidas, o solo su orden?
3. Sube *Min Distance* a 50. ¿Qué esquinas del tablero se quedan sin marcar, y por qué esas?
4. Ejecútalo sobre `../../data/building_facade.png`. ¿Dónde se concentran las 100 mejores esquinas de una fachada?

<a id="13_03"></a>
## 13_03 · Puntos SIFT y escala

Código: [`13_03_sift_features`](../../13_keypoints/13_03_sift_features/main.cpp)

Repite la prueba de la figura del libro sobre la escala: detecta los puntos SIFT del tablero, reduce la imagen con una barra deslizante, vuelve a detectar y cuenta cuántos puntos reaparecen a menos de cuatro píxeles de donde deberían. Una segunda barra fija el diámetro mínimo de los puntos que se dibujan y se cuentan aparte.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 13_03_sift_features   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./13_03_sift_features                  # chess.png
./13_03_sift_features mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abren dos ventanas. *SIFT keypoints* es la imagen original con sus puntos y lleva las dos barras: *Scale %* (de 10 a 100, empieza en 50), el tamaño de la imagen reducida; y *Min diameter* (de 0 a 64, empieza en 16), el diámetro mínimo de los puntos que se dibujan. *SIFT on the shrunk image* es la imagen reducida con los suyos. Cada una lleva arriba una banda con sus recuentos. La tecla `r` vuelve a los valores iniciales y `ESC` cierra las ventanas.

### Qué mirar

```
Image loaded: 1254x1254 pixels

========================================
SIFT Keypoints and Scale
========================================
...
2488 keypoints, median diameter 5.7 px

[SIFT] scale  50 %: repeated 62.1 % of all, 79.4 % of diameter >= 16 px
```

La última línea se reescribe cada vez que se mueve una barra. La banda de la primera ventana dice `2488 keypoints, 436 with diameter >= 16 px`.

- **Los puntos pequeños se pierden y los grandes resisten.** Al reducir la imagen a la mitad se repite el 62,1 % de todos los puntos, pero el 79,4 % de los que miden 16 píxeles o más. La mediana del diámetro es de 5,7 píxeles: de la mitad que queda por debajo solo se repite el 41 %.
- **Cada punto lleva su escala.** Es lo que permite separar los dos grupos, y lo que Harris no puede hacer: sus esquinas no tienen tamaño.
- **Los círculos grandes no son esquinas.** Fíjate en dónde caen: los extremos del DoG responden a manchas, y en un tablero las manchas son las casillas.

### Cómo funciona

El detector se construye con una fábrica:

```cpp
cv::Ptr<cv::SIFT> cv::SIFT::create(int nfeatures = 0, int nOctaveLayers = 3,
                                   double contrastThreshold = 0.04,
                                   double edgeThreshold = 10,
                                   double sigma = 1.6);
```

- `nfeatures`: cuántos puntos se conservan, los de mayor respuesta. Con 0, el valor por defecto, se conservan todos.
- `nOctaveLayers`, `sigma`: niveles por octava en los que se buscan los extremos del DoG y σ de la gaussiana del primer nivel.
- `contrastThreshold`: descarta los extremos de poco contraste. Cuanto mayor, menos puntos.
- `edgeThreshold`: descarta los extremos que caen sobre un borde, con el cociente entre los autovalores de la Hessiana. Al revés que el anterior, cuanto mayor, menos se descartan.
- El valor devuelto, `cv::Ptr<cv::SIFT>`, indica que el detector no se construye directamente. La fábrica `create` devuelve un **puntero con conteo de referencias**, el mismo mecanismo con el que dos `cv::Mat` comparten sus datos. Se emplea como cualquier puntero, `sift->detect(...)`, y destruye el objeto cuando deja de haber referencias a él, de manera que no hay que liberarlo a mano.

El ejemplo usa todos los valores por defecto (`cv::SIFT::create()`) y solo detecta, sin describir:

```cpp
void cv::Feature2D::detect(cv::InputArray image,
                           std::vector<cv::KeyPoint> & keypoints,
                           cv::InputArray mask = cv::noArray());
```

Cada `cv::KeyPoint` guarda la posición (`pt`), el diámetro en píxeles (`size`), la orientación en grados (`angle`) y la respuesta (`response`). Para verlos, `cv::drawKeypoints` pinta cada punto sobre su imagen, y con la opción `cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS` lo dibuja como en la figura del libro: un círculo de su diámetro y un radio que marca la orientación.

La prueba de repetibilidad, en la función `update`:

1. `cv::getRotationMatrix2D` con ángulo 0 y el factor de la barra da la transformación afín que reduce la imagen alrededor de su centro. `cv::warpAffine` la aplica sobre un lienzo del mismo tamaño, relleno con el gris medio, para que el borde no añada esquinas propias.
2. SIFT vuelve a detectar sobre la imagen reducida.
3. `cv::invertAffineTransform` y `cv::transform` llevan los puntos nuevos al sistema de la imagen original, y un punto original cuenta como repetido si alguno de ellos cae a menos de 4 píxeles (`Config::TOLERANCE_PX`).

### Para probar

1. Mueve *Scale %* a 25 y después a 10. ¿Cómo bajan los dos porcentajes? ¿Hay un factor a partir del cual también se pierden los puntos grandes?
2. Sube *Min diameter* a 32 y a 64. ¿Cuántos puntos quedan, y se repiten mejor que los de 16?
3. Crea el detector con `cv::SIFT::create(0, 3, 0.08)`. ¿Cuántos puntos se pierden, y de qué tamaño son?
4. Sustituye la reducción por un giro (ángulo 30 y factor 1 en `cv::getRotationMatrix2D`). ¿Se repiten mejor o peor que al reducir?

<a id="13_04"></a>
## 13_04 · Detección y descripción con ORB

Código: [`13_04_orb_features`](../../13_keypoints/13_04_orb_features/main.cpp)

Detecta puntos ORB en una fachada y calcula sus descriptores binarios en una sola llamada. Dibuja cada punto con su escala y su orientación, y escribe sobre la imagen cuántos hay, el tamaño de su descriptor y su reparto por niveles de la pirámide. El número de puntos y el de niveles se ajustan con barras deslizantes.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 13_04_orb_features   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./13_04_orb_features                  # building_facade.png
./13_04_orb_features mi_foto.jpg      # cualquier imagen, que se pasa a gris
```

Se abre una sola ventana, *ORB Features*, con dos barras: *Max Features* (de 10 a 2000, empieza en 500) y *Pyramid Levels* (de 1 a 16). Un panel semitransparente arriba a la izquierda resume la detección y da los puntos de cada nivel. La tecla `i` escribe en la consola los datos y los primeros bytes del descriptor del primer punto de cada nivel de la pirámide, `r` vuelve a los valores iniciales y `ESC` cierra la ventana.

### Qué mirar

```
Image loaded: 1448x1086 pixels

========================================
ORB Feature Detector Demo
========================================
...
========================================

[ORB] Features: 500 | Levels: 8 | Scale: 1.2
```

- **Los puntos se reparten por los 8 niveles de la pirámide con una cuota fija.** El panel cuenta 109, 90, 75, 63, 52, 44, 36 y 31: cada nivel recibe 1,2 veces menos que el anterior, la misma razón que hay entre sus tamaños, sea cual sea el contenido de la imagen. Baja *Pyramid Levels* a 1 y compara: con un solo nivel todos los puntos son de la escala original.
- **Salen exactamente 500 puntos**, el valor de `nfeatures`. ORB detecta más candidatos y se queda, en cada nivel, con los de mayor respuesta de Harris hasta llenar su cuota. No son, por tanto, los 500 de mayor respuesta de toda la pirámide.
- **El descriptor ocupa 32 bytes**, como dice el panel: los 256 bits de rBRIEF empaquetados de ocho en ocho.

### Cómo funciona

```cpp
cv::Ptr<cv::ORB> cv::ORB::create(int nfeatures = 500,
                                 float scaleFactor = 1.2f,
                                 int nlevels = 8, int edgeThreshold = 31,
                                 int firstLevel = 0, int WTA_K = 2,
                                 cv::ORB::ScoreType scoreType = cv::ORB::HARRIS_SCORE,
                                 int patchSize = 31, int fastThreshold = 20);
```

- `nfeatures`: número máximo de puntos que se conservan. Se reparte entre los niveles, y en cada uno quedan los mejores según `scoreType`. Lo da la barra *Max Features*.
- `scaleFactor`, `nlevels`: razón entre niveles de la pirámide y cuántos niveles se construyen. De ellos depende el rango de escalas en el que ORB sigue reconociendo el mismo punto. `nlevels` lo da la barra *Pyramid Levels*.
- `edgeThreshold`, `patchSize`: margen que se descarta en el borde de la imagen y lado del parche del descriptor. Conviene que coincidan, porque un parche que se saliera de la imagen no podría calcularse.
- `WTA_K`: cuántos puntos se comparan para obtener cada elemento del descriptor. Con 2, cada comparación da un bit.
- `scoreType`: cómo se ordenan los candidatos de FAST, con la respuesta de Harris (`cv::ORB::HARRIS_SCORE`) o con la de FAST.
- `fastThreshold`: la diferencia de intensidad que exige el detector FAST.
- El valor devuelto es un `cv::Ptr<cv::ORB>`, el mismo tipo de puntero que devuelve `cv::SIFT::create` en [13_03](#13_03).

El ejemplo crea un detector nuevo cada vez que cambia una barra, con los demás parámetros en sus valores por defecto, y detecta y describe en una pasada:

```cpp
void cv::Feature2D::detectAndCompute(cv::InputArray image,
                                     cv::InputArray mask,
                                     std::vector<cv::KeyPoint> & keypoints,
                                     cv::OutputArray descriptors,
                                     bool useProvidedKeypoints = false);
```

- `image`, `mask`: la imagen en gris y una región opcional (`cv::Mat()`, toda).
- `keypoints`: los puntos. En ORB, `octave` es el nivel de la pirámide en el que se detectó cada uno, que es lo que cuenta el panel.
- `descriptors`: una fila por punto. Para ORB es una matriz `CV_8U` de 32 columnas, los 256 bits de rBRIEF empaquetados en bytes. Por eso se comparan con la distancia de Hamming y no con la euclídea.
- `useProvidedKeypoints`: con `true` no detecta y solo describe los puntos que se le pasan.

Detectar y describir en una sola llamada es más eficiente que hacerlo por separado, porque las dos operaciones reutilizan la pirámide. Los puntos se dibujan con `cv::drawKeypoints` y `DRAW_RICH_KEYPOINTS`, como en [13_03](#13_03).

### Para probar

1. Pulsa `i`, que escribe el primer punto de cada nivel de la pirámide. ¿Qué relación hay entre el nivel de un punto y su tamaño?
2. Sube *Max Features* a 2000. ¿Dónde aparecen los puntos nuevos?
3. Cambia `Config::DEFAULT_FAST_THRESHOLD` a 50. ¿Siguen saliendo 500 puntos?
4. Ejecútalo sobre `../../data/chess.png` y compara los puntos con los de SIFT de [13_03](#13_03). ¿Caen en las esquinas o en las casillas?
5. Ejecútalo sobre `../../data/test_chart.png`, la carta de prueba del libro, y mira los rectángulos girados (fila 3, columna 4 de la carta). ¿Cuántos puntos pone ORB en cada uno, y cambia la orientación que les asigna con el giro del rectángulo?

<a id="13_05"></a>
## 13_05 · Emparejamiento y RANSAC

Código: [`13_05_ransac_matching`](../../13_keypoints/13_05_ransac_matching/main.cpp)

Alinea dos imágenes del mismo formulario, una de referencia, en blanco, y una fotografía con el formulario ya relleno: detecta puntos ORB en ambas, los empareja, se queda con los mejores emparejamientos y estima con RANSAC la homografía que lleva la fotografía sobre la referencia. Encadena casi todo lo anterior del capítulo y enlaza con el registro del capítulo 7.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 13_05_ransac_matching   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./13_05_ransac_matching                                   # loan_form.png (referencia) y loan_form_photo.jpg
./13_05_ransac_matching referencia.jpg foto.jpg           # cualquier par: la segunda se alinea con la primera
```

Se abren cinco ventanas numeradas: la referencia (1), la imagen que se alinea (2), los emparejamientos que se conservan (3), el resultado alineado (4) y la referencia y el resultado lado a lado (5). Las imágenes de más de 800 píxeles de ancho se muestran a la mitad. Cualquier tecla las cierra.

El formulario es inventado y la fotografía es simulada: las dos imágenes están dibujadas por ordenador, la segunda con la perspectiva, la mesa, las sombras y el ruido de una foto. Con una impresión de `loan_form.png` y un móvil puedes hacer la tuya y pasarla como segundo argumento.

### Qué mirar

```
========================================
RANSAC-based Image Alignment
========================================
Reading reference image: ../../data/loan_form.png
Reading image to align: ../../data/loan_form_photo.jpg

Reference image size: [1000 x 1300]
Input image size: [1000 x 1333]

Performing feature-based alignment...
========================================
Detected 500 features in image 1
Detected 500 features in image 2
Found 500 initial matches
Keeping top 75 matches (15%)

RANSAC Results:
  Inliers:  49 (65.3333%)
  Outliers: 26 (34.6667%)

Estimated Homography Matrix:
[1.621899998445639, 0.02890562495363476, -190.5915672298094;
 0.2914686225863393, 1.776715520162111, -550.2086846881015;
 0.0001094203138754811, 0.0001853036581368887, 1]

========================================
Press any key to exit...
========================================
```

Aquí la imagen 1 es la fotografía y la imagen 2, la referencia.

- **Todo punto encuentra pareja.** `match` devuelve el descriptor más cercano de la otra imagen para cada uno de los 500, sea correcto o no: de ahí los 500 emparejamientos iniciales. El ejemplo los ordena por distancia y conserva el 15 % mejor, 75.
- **Ni siquiera los mejores son todos buenos.** De esos 75, RANSAC acepta 49 y descarta 26, más de un tercio. Ajustada por mínimos cuadrados con los 75, la homografía cargaría con el error de esos 26.
- **La última fila de la matriz no es (0, 0, 1).** Sus dos primeros valores son pequeños pero no nulos: la hoja se ve en perspectiva, y una transformación afín no bastaría para alinearla. El último elemento es 1 porque la homografía solo está definida salvo un factor de escala.
- **La salida se repite exacta.** En tres ejecuciones seguidas salió la misma matriz: el RANSAC de OpenCV es aleatorio, pero parte siempre de la misma semilla.

### Cómo funciona

Las dos imágenes se pasan a gris y se procesan con un mismo detector ORB de 500 puntos y `detectAndCompute`, como en [13_04](#13_04). El emparejador se crea por su nombre:

```cpp
cv::Ptr<cv::DescriptorMatcher> matcher =
    cv::DescriptorMatcher::create("BruteForce-Hamming");
matcher->match(descriptors_1, descriptors_2, matches, cv::Mat());
```

`"BruteForce-Hamming"` (o la constante `cv::DescriptorMatcher::BRUTEFORCE_HAMMING`) indica que el emparejador compara cada descriptor con todos los de la otra imagen, que es lo que hace `cv::BFMatcher`. Para ORB la norma debe ser **Hamming**, porque los descriptores son binarios, y usar la euclídea da resultados sin sentido. Cada `cv::DMatch` lleva el índice del punto en la primera imagen (`queryIdx`), el de la segunda (`trainIdx`) y su distancia.

El ejemplo no aplica el test del cociente: ordena las correspondencias por distancia (`std::sort`, porque `cv::DMatch` se compara por distancia) y se queda con el 15 % mejor (`Config::GOOD_MATCH_PERCENT`), un filtro más tosco que deja a RANSAC el trabajo de separar las buenas. Si quedan menos de 10, se rinde. `cv::drawMatches` pone las dos imágenes lado a lado y une con una línea cada pareja conservada: es la ventana 3.

La homografía se estima con:

```cpp
cv::Mat cv::findHomography(cv::InputArray srcPoints, cv::InputArray dstPoints,
                           int method = 0, double ransacReprojThreshold = 3,
                           cv::OutputArray mask = cv::noArray(),
                           const int maxIters = 2000,
                           const double confidence = 0.995);
```

- `srcPoints`, `dstPoints`: las correspondencias, que aquí pueden ser muchas más de cuatro. Es la diferencia con `cv::getPerspectiveTransform` de [07_03](07_geometric_and_registration.md#07_03), que exige exactamente cuatro y las da todas por buenas.
- `method`: con 0 se ajusta por mínimos cuadrados usando todas las parejas, y bastan unos pocos emparejamientos falsos para arruinar la estimación. Con `cv::RANSAC` se aplica el algoritmo del capítulo 9.
- `ransacReprojThreshold`: el umbral T con el que RANSAC cuenta el consenso, medido como error de reproyección en píxeles. Es lo que decide qué pareja cuenta como *inlier*: valores bajos son más estrictos y dejan menos. Aquí, 3.
- `mask`: máscara de salida que marca qué parejas resultaron *inliers*. Contarlas (`cv::countNonZero`) es la forma habitual de decidir si la alineación es de fiar, y es lo que imprime el ejemplo.
- `maxIters`, `confidence`: el número máximo de iteraciones de RANSAC y la probabilidad con la que se quiere haber sacado al menos una muestra sin *outliers*. El ejemplo deja los valores por defecto.

Con la homografía estimada, `cv::warpPerspective` lleva la fotografía sobre la referencia, con el tamaño de esta, igual que en la corrección de perspectiva de [07_03](07_geometric_and_registration.md#07_03). La diferencia es que allí las cuatro correspondencias venían fijadas en el código y aquí las encuentra el algoritmo.

### Para probar

1. Cambia `Config::RANSAC_THRESHOLD` a `1.5` y a `6.0`. ¿Cuántos *inliers* quedan en cada caso, y se nota en la ventana 5?
2. Pasa `0` en lugar de `cv::RANSAC` a `cv::findHomography`. ¿Cuánto se aleja la matriz de la de RANSAC, y cómo queda la alineación?
3. Sustituye el 15 % por el test del cociente: `knnMatch` con dos vecinos y una pareja solo si su distancia es menor que 0,75 veces la del segundo. ¿Cuántas parejas llegan a RANSAC, y cuántas acepta?
4. Llama a `cv::setRNGSeed` con distintos valores antes de `cv::findHomography`. ¿Cambia la matriz? ¿Por qué?

---

[Índice de guías](README.md) · [English version](../en/13_keypoints.md)
