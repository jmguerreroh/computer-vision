# Capítulo 17 · Aprendizaje automático clásico

[English version](../en/17_classical_ml.md) · [Índice de guiones](README.md)

Guion de prácticas del capítulo 17 del libro. Cada apartado corresponde a un ejemplo del directorio [`17_classical_ml`](../../17_classical_ml/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica el [README principal](../../README.md#building). Todos menos el último usan el módulo `ml` de OpenCV.

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [17_01](#17_01) | Pinta las regiones de decisión de k-NN con K = 3 y K = 15 sobre puntos que pones con el ratón | *Los k vecinos más próximos* |
| [17_02](#17_02) | Entrena una SVM lineal de margen blando sobre dos clases que se mezclan en una franja | *Máquinas de vectores soporte* |
| [17_03](#17_03) | Clasifica los dígitos manuscritos de `digits.png` con k-NN y SVM y calcula la matriz de confusión | *Métricas de evaluación* |
| [17_04](#17_04) | Genera nubes de puntos al azar y las agrupa con k-means++ | *k-means* |
| [17_05](#17_05) | Compara las fronteras de diez clasificadores del módulo `ml` sobre los mismos puntos | *Aprendizaje supervisado* |
| [17_06](#17_06) | Implementa a mano un mapa auto-organizado de 12 × 12 neuronas sobre los dígitos | *Mapas auto-organizados* |

<a name="17_01"></a>
## 17_01 · Clasificación con k-NN

Código: [`17_01_knn_classification`](../../17_classical_ml/17_01_knn_classification/main.cpp)

Pones con el ratón puntos de dos clases sobre un lienzo negro y el programa entrena con ellos dos k-NN, uno con K = 3 y otro con K = 15, y pinta las regiones de decisión de cada uno. Las características de cada punto son sus coordenadas (x, y) en píxeles.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 17_01_knn_classification   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./17_01_knn_classification          # no lee ningún fichero
```

Se abre una ventana, *points*, con un lienzo negro de 640 × 480. Los controles son:

| Entrada | Efecto |
|---------|--------|
| `0`, `1` | Elige la clase de los puntos siguientes: 0 (verde, la inicial) o 1 (rojo) |
| Clic izquierdo | Añade un punto de la clase activa (al soltar el botón) |
| `r` | Entrena los dos k-NN y abre *kNN 3* y *kNN 15* con sus regiones de decisión |
| `i` | Borra todos los puntos |
| `Esc` | Sale |

Las regiones se pintan en una rejilla de un píxel de cada cinco en x y en y, así que se ven como una trama de puntos de color sobre el fondo negro, con los puntos de entrenamiento encima. Puedes añadir más puntos y volver a pulsar `r` tantas veces como quieras.

### Qué mirar

Al arrancar, el programa solo escribe la ayuda:

```
Use:
  key 'Esc' - exit the program;
  key '0' .. '1' - switch to class #n
  left mouse button - to add new point;
  key 'r' - to run the ML model;
  key 'i' - to init (clear) the data.
```

Si pulsas `r` sin ningún punto de la clase 1, escribe `Each class should have at least 1 point` y no entrena.

- **K = 3 respeta los puntos aislados y K = 15 los borra.** Pon un punto rojo en medio de un grupo de verdes: en *kNN 3* puede ganar una pequeña isla roja, y en *kNN 15* sus votos se pierden entre los de los catorce vecinos verdes. Es el sobreajuste de la figura del libro sobre el efecto de k, visto en vivo.
- **Con menos de 15 puntos, *kNN 15* pinta todo el lienzo de un color.** Si hay menos puntos que vecinos, OpenCV consulta todos, y todos los píxeles reciben la clase mayoritaria del conjunto.
- **La frontera sigue la distancia euclídea en píxeles.** Las dos coordenadas tienen la misma escala, así que ninguna domina a la otra (ver la cuarta propuesta de *Para probar*).

### Cómo funciona

Los puntos se guardan en un `std::vector<cv::Point>` y se convierten en la matriz que espera el módulo `ml`, con una muestra por fila y en `CV_32F`:

```cpp
cv::Mat samples;
cv::Mat(app.trained_points).reshape(1, N).convertTo(samples, CV_32F);   // N x 2
cv::Ptr<cv::ml::TrainData> train_data = cv::ml::TrainData::create(
    samples, cv::ml::ROW_SAMPLE, cv::Mat(app.trained_points_markers));
```

`cv::Mat(vector<cv::Point>)` da una matriz N × 1 de dos canales enteros (`CV_32SC2`), `reshape(1, N)` la convierte en N × 2 de un canal y `convertTo` la pasa a `float`. El clasificador se crea, se configura y se entrena:

```cpp
cv::Ptr<cv::ml::KNearest> knn = cv::ml::KNearest::create();
knn->setDefaultK(K);          // 3 o 15
knn->setIsClassifier(true);   // voto por mayoría, no regresión
knn->train(train_data);
```

`train()` no calcula nada más allá de guardar las muestras: en k-NN todo el coste está en clasificar. Por defecto la búsqueda es por fuerza bruta (`cv::ml::KNearest::BRUTE_FORCE`), que compara cada consulta con todas las muestras guardadas. El ejemplo clasifica cada píxel de la rejilla con `knn->predict(test_sample)`, que llama a `findNearest` con el K fijado por `setDefaultK()`:

```cpp
float cv::ml::KNearest::findNearest(cv::InputArray samples, int k,
                                    cv::OutputArray results,
                                    cv::OutputArray neighborResponses = cv::noArray(),
                                    cv::OutputArray dist = cv::noArray()) const;
```

- `samples`: las muestras por clasificar, una por fila y en `CV_32F`. Todas las características deben estar en escalas comparables: k-NN mide distancias, así que una característica con un rango mil veces mayor que otra domina el resultado por completo.
- `k`: el número de vecinos. Puede fijarse aquí o con `setDefaultK()`.
- `results`: la clase predicha para cada muestra.
- `neighborResponses` y `dist`: las clases y las distancias de los k vecinos encontrados. Son las que permiten implementar la ponderación por distancia del libro, que OpenCV no aplica por su cuenta.

### Para probar

1. Pon un punto de una clase en medio de la otra y pulsa `r`. ¿En cuál de las dos ventanas sobrevive?
2. Cambia `TEST_STEP` a 1 para clasificar todos los píxeles. ¿Cuánto tarda ahora en aparecer el mapa?
3. Sustituye `predict()` por `findNearest()` con `neighborResponses` y `dist`, y haz que cada vecino vote con peso 1/d². ¿Cambia la frontera de *kNN 15*?
4. Multiplica la coordenada y por 100 antes de entrenar y de clasificar. ¿Qué forma toman las regiones?

<a name="17_02"></a>
## 17_02 · Clasificación con SVM

Código: [`17_02_svm_classification`](../../17_classical_ml/17_02_svm_classification/main.cpp)

Genera dos clases de 100 puntos cada una: el 90 % de cada clase cae en su propia banda vertical, a la izquierda o a la derecha del lienzo, y el 10 % restante, en una franja central donde las dos se mezclan. Entrena con ellas una SVM lineal de margen blando, pinta píxel a píxel la región de decisión y marca los vectores soporte.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 17_02_svm_classification   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./17_02_svm_classification                     # escribe svm_result.png en el directorio actual
./17_02_svm_classification -o=/tmp/svm.png     # en otra ruta
```

El programa tarda unos segundos en mostrar nada (unos siete en nuestras ejecuciones, casi todos de entrenamiento). Después guarda la imagen y abre una ventana, *SVM for Non-Linear Training Data*, de 512 × 512, que se cierra con cualquier tecla.

### Qué mirar

```

--------------------------------------------------------------------------
This program shows Support Vector Machines for Non-Linearly Separable Data.
--------------------------------------------------------------------------

Starting training process
Finished training process
```

- **La salida es la misma en cada ejecución.** Los puntos salen de `cv::RNG rng(100)`, con la semilla fija, y dos ejecuciones dan la misma imagen bit a bit.
- **La frontera es una recta.** El fondo verde oscuro es la región de la clase 1 y el azul oscuro, la de la clase 2. Con el kernel lineal no hay otra forma posible, por mucho que la franja central mezcle las clases.
- **En la franja central hay puntos en el lado equivocado.** Son los que el margen blando tolera: con C = 0,1, equivocarse con unos pocos cuesta menos que estrechar el margen para acertar con todos.
- **Los anillos grises son los vectores soporte.** Son las únicas muestras que definen la recta: las demás se podrían quitar sin que cambiara.

### Cómo funciona

Los datos se generan con `rng.fill` en tres bandas de x: [0, 0,4·W) para los 90 primeros puntos de la clase 1, (0,6·W, W] para los 90 últimos de la clase 2 y [0,4·W, 0,6·W] para los 10 restantes de cada clase. La SVM se configura antes de entrenar:

```cpp
cv::Ptr<cv::ml::SVM> svm = cv::ml::SVM::create();
svm->setType(cv::ml::SVM::C_SVC);
svm->setC(0.1);
svm->setKernel(cv::ml::SVM::LINEAR);
svm->setTermCriteria(cv::TermCriteria(cv::TermCriteria::MAX_ITER, static_cast<int>(1e7), 1e-6));
svm->train(train_data, cv::ml::ROW_SAMPLE, labels);
```

- `setType(C_SVC)`: clasificación con **margen blando**, la variante utilizable en la práctica, porque permite que algunas muestras violen el margen en lugar de exigir separabilidad perfecta.
- `setC()`: el precio de esas violaciones. Un C grande obliga a clasificar bien el entrenamiento y produce márgenes estrechos, con riesgo de sobreajuste, mientras que un C pequeño tolera errores a cambio de un margen más ancho. El ejemplo usa C = 0,1 precisamente por la franja central, donde las dos clases se mezclan y exigir que todo quede bien clasificado no tiene sentido.
- `setKernel()`: `LINEAR` cuando las clases se separan con un hiperplano, que es el caso del ejemplo salvo en esa franja, de modo que su frontera es una recta. `RBF` es la opción cuando la frontera tiene que curvarse, como en la figura de los anillos concéntricos del libro.
- `setGamma()`, solo con `RBF`: la anchura del kernel. Es el parámetro delicado: con valores altos cada muestra influye solo en su entorno inmediato y la frontera se fragmenta alrededor de los datos de entrenamiento. Aquí las coordenadas van en píxeles, así que los valores útiles son pequeños.
- `setTermCriteria()`: el ejemplo detiene el optimizador solo por número de iteraciones (`MAX_ITER`), con un tope alto, 10⁷. El 1e-6 no interviene, porque el criterio no incluye `EPS`. Con topes bajos el optimizador se para antes de converger y la frontera queda mal colocada.
- `trainAuto()`, que el ejemplo no usa, busca C y gamma por validación cruzada y es lo recomendable cuando no se tiene un criterio previo.

El entrenamiento es la llamada común a todos los modelos del módulo `ml`:

```cpp
bool cv::ml::StatModel::train(cv::InputArray samples, int layout, cv::InputArray responses);
```

- `samples`: las muestras, aquí una matriz 200 × 2 en `CV_32F`.
- `layout`: `cv::ml::ROW_SAMPLE` si cada fila es una muestra.
- `responses`: las etiquetas, una por muestra, en `CV_32S` (1 y 2 aquí).

Después, cada píxel (x, y) se clasifica con `svm->predict()` y se pinta de verde o de azul. Los vectores soporte salen de `svm->getUncompressedSupportVectors()`, que devuelve las muestras originales. Con el kernel lineal, `getSupportVectors()` devolvería otra cosa: OpenCV comprime todos los vectores soporte en el único vector de pesos **w**.

### Para probar

1. Cambia C a 1, 10 y 100. ¿Cuántos anillos grises quedan en cada caso, y cómo se mueve la recta?
2. Cambia el kernel a `RBF` y prueba `setGamma()` con 1e-4, 1e-3 y 1e-2. ¿Con qué valor empieza a fragmentarse la frontera?
3. Baja el tope de iteraciones a 100. ¿Cuánto tarda ahora, y dónde queda la recta?
4. Pon `FRAC_LINEAR_SEP` a 1 para que no haya franja central. ¿Cuántos vectores soporte quedan?

<a name="17_03"></a>
## 17_03 · Clasificación de dígitos

Código: [`17_03_digits_classification`](../../17_classical_ml/17_03_digits_classification/main.cpp)

Construye un conjunto de datos real a partir del mosaico `data/digits.png`, 5000 dígitos manuscritos de 20 × 20 píxeles, 500 de cada clase. Lo parte en 2500 muestras de entrenamiento y 2500 de test, entrena el k-NN de [17_01](#17_01) y la SVM lineal de [17_02](#17_02) y calcula la exactitud, la matriz de confusión y la precisión y la exhaustividad de cada dígito.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 17_03_digits_classification   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./17_03_digits_classification                 # ../../data/digits.png
./17_03_digits_classification mosaico.png     # otro mosaico con la misma disposición
```

Tarda menos de un segundo. Se abre una ventana, *digits.png (5000 samples)*, con el mosaico, y cualquier tecla la cierra.

### Qué mirar

```
=== Digit Classification with Metrics ===
Train samples: 2500   Test samples: 2500   Features per sample: 400

[KNN] training (K = 5)...
[KNN] accuracy on TEST set: 91.76%

Confusion matrix (rows = truth, cols = predicted):

         0    1    2    3    4    5    6    7    8    9  | recall
-----------------------------------------------------------------
  0 |  242    0    0    1    0    4    3    0    0    0  | 96.8%
  1 |    0  248    1    0    0    0    0    0    0    1  | 99.2%
  2 |    6   14  216    3    1    1    1    3    4    1  | 86.4%
  3 |    2    3    4  230    0    3    1    4    2    1  | 92.0%
  4 |    0    8    0    0  217    1    3    0    0   21  | 86.8%
  5 |    1    1    1   10    3  222    5    1    1    5  | 88.8%
  6 |    2    1    0    0    0    1  246    0    0    0  | 98.4%
  7 |    0    4    1    0    4    0    0  232    0    9  | 92.8%
  8 |    1    2    2   11    5    6    4    0  210    9  | 84.0%
  9 |    3    2    1    1    7    0    1    4    0  231  | 92.4%
prec:   94   88   96   90   92   93   93   95   97   83  (%)

[SVM] training (linear kernel)...
[SVM] accuracy on TEST set: 90.40%

Confusion matrix (rows = truth, cols = predicted):

         0    1    2    3    4    5    6    7    8    9  | recall
-----------------------------------------------------------------
  0 |  247    0    1    0    1    0    1    0    0    0  | 98.8%
  1 |    0  245    1    0    0    0    0    3    0    1  | 98.0%
  2 |    6    2  224    2    4    1    4    2    4    1  | 89.6%
  3 |    3    2    6  208    0   15    3    5    3    5  | 83.2%
  4 |    1    1    3    0  227    0    2    1    1   14  | 90.8%
  5 |    2    3    2   19    2  215    2    0    3    2  | 86.0%
  6 |    3    0    6    1    2    3  235    0    0    0  | 94.0%
  7 |    1    1    2    2    6    1    0  230    0    7  | 92.0%
  8 |    1    4    4   12    2    9    4    0  211    3  | 84.4%
  9 |    1    1    3    2    4    3    0   18    0  218  | 87.2%
prec:   93   95   89   85   92   87   94   89   95   87  (%)
...
```

La salida es la misma en cada ejecución: no hay nada aleatorio, ni en la partición ni en los clasificadores.

- **Con los 400 píxeles en bruto, sin descriptor alguno, el k-NN acierta el 91,76 % y la SVM lineal el 90,4 %.** Son la **línea base** contra la que hay que comparar cualquier método más sofisticado: antes de montar una red profunda para un problema, conviene saber cuánto se consigue con k-NN sobre los píxeles.
- **La confusión más frecuente del k-NN es tomar cuatros por nueves** (21 de los 250 cuatros), el mismo par que el mapa auto-organizado de [17_06](#17_06) coloca en zonas contiguas. Que dos métodos tan distintos se equivoquen igual indica que la dificultad está en los datos, no en el algoritmo.
- **La precisión y la exhaustividad cuentan cosas distintas.** El 9 tiene la peor precisión del k-NN (83 %) sin tener mala exhaustividad (92,4 %): se reconocen bien los nueves, pero muchos cuatros, sietes y ochos acaban también en la columna del 9.
- **La SVM se equivoca en otros pares.** Sus errores mayores son cincos tomados por treses (19) y nueves por sietes (18), y los cuatros tomados por nueves bajan a 14.

### Cómo funciona

El mosaico tiene 100 × 50 celdas, y cada cinco filas de celdas son un dígito. Cada celda se recorta como una ROI y se aplana en una fila de 400 `float` en [0, 1]:

```cpp
mosaic(cell_rect).clone().reshape(1, 1).convertTo(feature_row, CV_32F, 1.0 / 255.0);
```

La partición es **por columnas**: las 50 columnas de la izquierda van al entrenamiento y las 50 de la derecha, al test (`TRAIN_RATIO = 0.5`), de modo que los dos conjuntos tienen 250 muestras de cada dígito. Evaluar sobre las mismas muestras del entrenamiento daría una cifra engañosamente alta, porque el modelo ya ha visto esas imágenes.

El k-NN usa K = 5. La SVM es `C_SVC` lineal con C = 1, con un criterio de parada de 1000 iteraciones o un cambio menor que 1e-6 (`MAX_ITER + EPS`). Con diez clases, OpenCV entrena una SVM por cada par de clases y decide por votación. Las dos clasifican todo el test de una vez:

```cpp
float cv::ml::StatModel::predict(cv::InputArray samples, cv::OutputArray results = cv::noArray(),
                                 int flags = 0) const;
```

- `samples`: las muestras, una por fila. Aquí la matriz 2500 × 400 del test.
- `results`: la clase predicha de cada muestra, una por fila, en `CV_32F`.
- `flags`: opciones del modelo, por ejemplo `cv::ml::StatModel::RAW_OUTPUT` para obtener el valor de la función de decisión en lugar de la clase.
- Devuelve la predicción de la primera muestra, que aquí no se usa.

`evaluate` llena la matriz de confusión con la fila de la clase verdadera y la columna de la predicha, y `printConfusionMatrix` calcula la exhaustividad de cada fila (diagonal entre suma de la fila) y la precisión de cada columna (diagonal entre suma de la columna).

### Para probar

1. Cambia `TRAIN_RATIO` a 0,2 y a 0,8. ¿Cuánto pierde o gana cada clasificador?
2. Evalúa el k-NN con K = 1 sobre el propio conjunto de entrenamiento. ¿Qué exactitud da, y por qué no dice nada de cómo generaliza?
3. Cambia la SVM a kernel `RBF` y entrénala con `trainAuto()`. ¿Cuánto tarda y cuánto gana?
4. Calcula el índice κ de cada matriz de confusión con la ecuación del libro. ¿Ordena los dos clasificadores igual que la exactitud?

<a name="17_04"></a>
## 17_04 · Agrupamiento con k-means

Código: [`17_04_kmeans_clustering`](../../17_classical_ml/17_04_kmeans_clustering/main.cpp)

Genera entre 2 y 5 nubes gaussianas de puntos en posiciones al azar, con entre 1 y 1000 puntos en total, y las agrupa con `cv::kmeans` pidiéndole tantos grupos como nubes ha generado. Dibuja cada punto del color de su grupo y un círculo alrededor de cada centroide.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 17_04_kmeans_clustering   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./17_04_kmeans_clustering          # no lee ningún fichero
```

Se abre una ventana, *clusters*, de 500 × 500. Cualquier tecla genera un conjunto nuevo y lo agrupa, y `Esc` o `q` salen.

### Qué mirar

Cada conjunto escribe una línea con su compacidad. Estas son las tres primeras:

```
K-Means Clustering Demo
  Press any key : generate new random clustering
  Press ESC / q : exit

Compactness: 801575
Compactness: 171295
Compactness: 359643
...
```

- **La secuencia se repite en cada ejecución.** Los datos salen de `cv::RNG rng(12345)`, con semilla fija, y la siembra k-means++ usa el generador global de OpenCV, que también arranca siempre en el mismo estado.
- **K es el número real de nubes.** Cuando dos nubes caen cerca, k-means puede fundirlas en un grupo y partir otra en dos: es el mínimo local de la figura del codo del libro. Los tres intentos (`attempts = 3`) lo hacen menos probable.
- **La compacidad no sirve para comparar una pantalla con otra.** Es una suma sobre todos los puntos, y cada pantalla tiene un número distinto de puntos y de grupos. Sirve para comparar distintos K sobre los mismos datos.

### Cómo funciona

Los puntos se guardan en una matriz N × 1 de tipo `CV_32FC2`, un punto (x, y) por fila. Cada nube se rellena con `rng.fill(..., cv::RNG::NORMAL, centro, desviación)`, con una desviación típica del 5 % del lienzo (25 píxeles), y después `cv::randShuffle` baraja las filas para que el orden no delate a qué nube pertenece cada punto.

```cpp
double cv::kmeans(cv::InputArray data, int K, cv::InputOutputArray bestLabels,
                  cv::TermCriteria criteria, int attempts, int flags,
                  cv::OutputArray centers = cv::noArray());
```

- `data`: las muestras en `CV_32F`, una por fila (aquí, de dos canales).
- `K`: el número de grupos, que hay que decidir de antemano con el criterio del codo o con conocimiento del problema. Aquí se le da el número de nubes.
- `bestLabels`: el grupo asignado a cada muestra, de 0 a K − 1.
- `criteria`: cuándo parar, por número de iteraciones o por desplazamiento mínimo de los centroides. Aquí, 10 iteraciones o menos de 1 píxel (`EPS + COUNT`).
- `attempts`: cuántas veces se repite el agrupamiento con inicializaciones distintas, quedándose con el mejor. Es la defensa directa contra los mínimos locales. Aquí, 3.
- `flags`: la inicialización de los centroides, aleatoria con `cv::KMEANS_RANDOM_CENTERS` o separada con `cv::KMEANS_PP_CENTERS`, que es k-means++ y la opción preferible salvo que se quiera reproducir el comportamiento clásico. El ejemplo usa k-means++.
- `centers`: los centroides finales. Aquí, un `std::vector<cv::Point2f>`.
- Devuelve la **compacidad**, la suma de las distancias al cuadrado de cada muestra a su centroide, que es exactamente la inercia J del libro.

### Para probar

1. Pídele a `cv::kmeans` un grupo más de los que se generan. ¿Qué nube parte en dos?
2. Pon `attempts` a 1 y `flags` a `cv::KMEANS_RANDOM_CENTERS`, y recorre varias pantallas. ¿Aparece alguna con dos nubes en el mismo grupo?
3. Escribe la compacidad dividida por el número de puntos. ¿Se parecen más los valores de una pantalla a otra?
4. Sube la desviación típica de las nubes al 15 % del lienzo. ¿Cuándo dejan los grupos de coincidir con las nubes?

<a name="17_05"></a>
## 17_05 · Comparación de clasificadores

Código: [`17_05_classifier_comparison`](../../17_classical_ml/17_05_classifier_comparison/main.cpp)

Sobre el mismo conjunto de puntos dibujado con el ratón, entrena diez clasificadores del módulo `ml` y muestra la frontera de decisión de cada uno: Bayes normal, k-NN con K = 3 y K = 15, SVM con C = 1 y C = 10, árbol de decisión, *boosting*, bosque aleatorio, perceptrón multicapa y maximización de la esperanza (EM). Es la forma más rápida de formarse una intuición de qué frontera produce cada familia de métodos. Los árboles, el *boosting*, el bosque aleatorio y EM no se desarrollan en el libro: están para comparar.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 17_05_classifier_comparison   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./17_05_classifier_comparison          # no lee ningún fichero
```

Los controles son los de [17_01](#17_01): `0` y `1` eligen la clase (verde o roja), el clic izquierdo añade un punto, `i` borra todo y `Esc` sale. Al pulsar `r` se abren diez ventanas, una por clasificador: *NormalBayesClassifier*, *kNN3*, *kNN15*, *classificationSVM1*, *classificationSVM10*, *DT*, *BT*, *RF*, *ANN* y *EM*. Como en [17_01](#17_01), las regiones se pintan en una rejilla de un píxel de cada cinco.

### Qué mirar

Al arrancar, el programa solo escribe la ayuda:

```
Use:
  key '0' .. '1' - switch to class #n
  left mouse button - to add new point;
  key 'r' - to run the ML model;
  key 'i' - to init (clear) the data.

  ESC - to quit the demo.
```

- **Los árboles dibujan escaleras.** Cada nodo de un árbol de decisión parte el plano con un corte paralelo a un eje, así que las fronteras de *DT*, *BT* y *RF* están hechas de segmentos horizontales y verticales.
- **Bayes normal dibuja una cónica.** Modela cada clase con una sola gaussiana, y la frontera entre dos gaussianas es una elipse, una parábola o una hipérbola. Si una clase forma dos grupos separados, no puede representarla bien.
- **Los puntos blancos de las SVM son los vectores soporte.** Compara cuántos hay con C = 1 y con C = 10.

### Cómo funciona

Todos los clasificadores del módulo `ml` derivan de `cv::ml::StatModel` y comparten su interfaz: se entrenan con un `cv::ml::TrainData` y clasifican con `predict()`. Por eso una sola función, `predictAndPaint`, pinta la frontera de cualquiera de ellos.

```cpp
static cv::Ptr<cv::ml::TrainData> cv::ml::TrainData::create(
    cv::InputArray samples, int layout, cv::InputArray responses,
    cv::InputArray varIdx = cv::noArray(), cv::InputArray sampleIdx = cv::noArray(),
    cv::InputArray sampleWeights = cv::noArray(), cv::InputArray varType = cv::noArray());

virtual bool cv::ml::StatModel::train(const cv::Ptr<cv::ml::TrainData> & trainData,
                                      int flags = 0);
```

- `samples`, `layout`, `responses`: las muestras (N × 2 en `CV_32F`), su disposición (`cv::ml::ROW_SAMPLE`) y las etiquetas, como en [17_02](#17_02).
- `varIdx`, `sampleIdx`, `sampleWeights`, `varType`: opcionales, para usar solo algunas características o muestras, pesarlas o declarar variables categóricas. El ejemplo no los usa.

La configuración de cada clasificador:

- **Bayes normal**: sin parámetros, entrenado con `cv::ml::StatModel::train<cv::ml::NormalBayesClassifier>(datos)`.
- **k-NN**: como en [17_01](#17_01), con K = 3 y K = 15.
- **SVM**: `C_SVC` con kernel polinómico (`POLY`) de grado 0,5, `gamma = 1` y `coef0 = 1`, es decir, K(x, y) = (x·y + 1)^0,5, con C = 1 y C = 10.
- **Árbol de decisión** (`cv::ml::DTrees`): profundidad máxima 8, al menos 2 muestras para partir un nodo y sin poda por validación cruzada (`setCVFolds(0)`).
- ***Boosting*** (`cv::ml::Boost`): AdaBoost discreto con 100 árboles de profundidad 2, cada uno un clasificador débil, y `setWeightTrimRate(0.95)`, que descarta en cada ronda las muestras de menos peso.
- **Bosque aleatorio** (`cv::ml::RTrees`): 5 árboles de profundidad 4, cada uno entrenado con una muestra *bootstrap* y una sola característica al azar en cada corte (`setActiveVarCount(1)`).
- **Perceptrón multicapa** (`cv::ml::ANN_MLP`): capas 2-5-2, sigmoide simétrica, retropropagación con tasa 0,001 y 300 iteraciones. Necesita las etiquetas en codificación *one-hot*: una matriz N × 2 con un 1 en la columna de la clase.
- **EM** (`cv::ml::EM`): es no supervisado, así que se entrena una mezcla de 3 gaussianas de covarianza diagonal por clase, cada una solo con los puntos de su clase, y cada píxel va a la clase cuya mezcla le da mayor verosimilitud (`predict2()` devuelve el logaritmo de la verosimilitud en su primer elemento).

Las macros `USE_NBC`, `USE_KNN`, etc., al principio del fichero, activan o desactivan cada clasificador.

### Para probar

1. Dibuja una clase en un anillo alrededor de la otra. ¿Qué clasificadores consiguen separarlas?
2. Cambia la profundidad máxima del árbol de decisión a 2 y a 20. ¿Cómo cambia la escalera?
3. Sube el número de árboles del bosque aleatorio de 5 a 100. ¿Se suaviza su frontera?
4. Cambia el kernel de la SVM a `RBF`. ¿Qué valor de gamma necesitas, sabiendo que las coordenadas van en píxeles?

<a name="17_06"></a>
## 17_06 · Mapa auto-organizado

Código: [`17_06_som_digits`](../../17_classical_ml/17_06_som_digits/main.cpp)

OpenCV no trae mapas auto-organizados, así que este ejemplo implementa a mano el algoritmo de Kohonen del libro: son unas pocas decenas de líneas. Entrena una rejilla de 12 × 12 neuronas con los mismos 2500 dígitos de entrenamiento de [17_03](#17_03), con la misma partición, de modo que sus cifras se pueden poner al lado de las del k-NN y la SVM. Después rotula cada neurona, la usa como clasificador y dibuja el mapa.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 17_06_som_digits   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./17_06_som_digits                 # ../../data/digits.png
./17_06_som_digits mosaico.png     # otro mosaico con la misma disposición
```

El entrenamiento tarda unos segundos (el programa escribe cuántos). Después se abre una ventana, *SOM: prototype of every neuron (its label in orange)*, de 720 × 720, y cualquier tecla la cierra.

### Qué mirar

```
=== Self-organizing map over the digits ===
Train: 2500 samples of 400 features   Map: 12x12 = 144 neurons
Trained in 17.7 s (50 epochs)

Map of labels (- is a neuron nobody voted for):
  6 6 6 2 2 2 0 0 0 0 0 0 
  6 6 6 2 2 2 3 0 0 0 0 0 
  6 6 2 2 2 2 3 5 5 0 0 5 
  6 6 2 2 2 3 3 3 5 5 5 3 
  4 4 8 2 2 2 3 3 8 8 8 3 
  9 4 4 4 2 2 8 8 8 8 8 3 
  9 4 4 4 4 8 8 8 8 8 8 3 
  9 9 9 4 4 4 8 5 5 5 8 3 
  4 9 9 9 9 4 5 5 5 5 4 1 
  4 7 9 9 9 9 5 5 2 3 8 1 
  7 7 7 7 7 9 7 1 2 7 1 1 
  7 7 7 7 7 7 1 1 1 1 1 1 

Mean quantization error: 3.212
Accuracy on the TEST set (label of the winning neuron): 80.60 %
Neighboring neurons with different digits: 103 of 264
The digits that touch the most on the map: 4 and 9 (12 frontiers)
...
```

La semilla es fija (`SEED = 7`), y dos ejecuciones dan la misma salida salvo el tiempo de entrenamiento (17,7 s y 15,2 s en las nuestras).

- **Cada dígito ocupa una zona del mapa.** Los seises arriba a la izquierda, los ceros arriba a la derecha, los sietes abajo a la izquierda y los unos abajo a la derecha. El SOM no ha visto ninguna etiqueta: solo se usan al final, para rotular cada neurona con el dígito mayoritario de las muestras que la eligen.
- **Los dígitos parecidos salen juntos.** De las 264 parejas de neuronas contiguas, 103 tienen dígitos distintos, y la frontera más frecuente es la del 4 con el 9, el mismo par que el k-NN de [17_03](#17_03) confunde más.
- **Como clasificador acierta el 80,60 %, frente al 91,76 % del k-NN.** La comparación no es justa a propósito: el k-NN guarda las 2500 muestras y el SOM las ha comprimido en 144 prototipos. Esa compresión, y el orden que impone sobre ella, es lo que se está comprando.
- **En la ventana, el mapa es un atlas de prototipos.** Cada vector de pesos tiene 400 componentes, exactamente una imagen de 20 × 20, así que la rejilla de pesos se puede mirar tal cual, con cada rótulo en naranja en su esquina inferior izquierda.

### Cómo funciona

El conjunto se construye como en [17_03](#17_03). Los pesos se inicializan copiando muestras reales elegidas al azar en lugar de con ruido: no cuesta nada y evita las neuronas muertas, las que quedan tan lejos de todo que no ganan nunca y por tanto no aprenden. En cada una de las 50 épocas se barajan las muestras, porque el mosaico está ordenado por dígito y presentarlas siempre en el mismo orden sesgaría el mapa hacia el último. Para cada muestra hay dos pasos.

**Competición**: la neurona ganadora (BMU) es la más próxima a la muestra en el espacio de las características, una búsqueda del vecino más próximo:

```cpp
int bestMatchingUnit(const cv::Mat & weights, const cv::Mat & sample, double & distance);
```

- `weights`: un vector de referencia por fila, 144 × 400 en `CV_32F`.
- `sample`: la muestra, una fila de 400 valores.
- `distance`: salida, la distancia euclídea a la ganadora, que se acumula para el error de cuantificación.
- Devuelve el índice de la ganadora, de 0 a 143.

**Cooperación**: la ganadora y su vecindad se acercan a la muestra:

```cpp
const double h = std::exp(-grid_distance2 / (2.0 * sigma * sigma));
weights.row(j) += static_cast<float>(alpha * h) * (sample - weights.row(j));
```

- La distancia que entra en la gaussiana es la de la **rejilla**, no la del espacio de características. Ahí está toda la diferencia con k-means: arrastrar a los vecinos de la ganadora es lo que hace que neuronas contiguas acaben pareciéndose. Las neuronas a más de 3σ se saltan, porque su `h` es despreciable.
- La tasa `alpha` baja de 0,5 a 0,01 y el radio `sigma`, de 6 (media rejilla) a 0,6 celdas, los dos de forma exponencial con el avance del entrenamiento. Empezar cubriendo media rejilla es lo que despliega el mapa de forma global, y terminar por debajo de una celda es lo que afina cada neurona por separado. Si el radio no decreciera, el mapa nunca se afinaría, y si empezara pequeño, saldría desordenado.

Al final, cada neurona se rotula con el dígito mayoritario de las muestras de entrenamiento que la eligen (`-` si no la elige ninguna), cada muestra de test recibe el rótulo de su ganadora y se cuentan las parejas de neuronas contiguas (a la derecha y debajo) con rótulos distintos.

### Para probar

1. Deja el radio fijo en 6 durante todo el entrenamiento. ¿Siguen formándose zonas por dígito? ¿Qué le pasa al error de cuantificación?
2. Empieza con un radio de 1 en lugar de 6. ¿Cuántas fronteras entre dígitos aparecen ahora?
3. Cambia el mapa a 6 × 6 y a 20 × 20. ¿Cómo cambian el error de cuantificación, el acierto y el número de neuronas sin rótulo?
4. Inicializa los pesos con ruido uniforme en [0, 1]. ¿Aparecen neuronas con `-`?

---

[Índice de guiones](README.md) · [English version](../en/17_classical_ml.md)
