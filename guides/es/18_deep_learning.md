<!-- source_digest: fc4b0b688ed1 -->
# Capítulo 18 · Aprendizaje profundo

[English version](../en/18_deep_learning.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 18 del libro. Cada apartado corresponde a un ejemplo del directorio [`18_deep_learning`](../../18_deep_learning/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

Todos los ejemplos se ejecutan en la CPU. [18_01](#18_01) entrena una red pequeña, que viene ya entrenada en el repositorio. Los otros cinco usan redes que entrenaron otros: cuatro las ejecutan con el módulo `dnn` de OpenCV, y [18_05](#18_05), el único escrito en Python, con `ultralytics`. Esas cinco redes no vienen en el repositorio. La compilación las descarga o las exporta la primera vez que construye cada ejemplo, así que **la primera compilación necesita conexión a internet**, y 18_03, 18_04 y 18_05 necesitan además paquetes de Python, que se instalan como explica la [guía de instalación](installation.md#models). Si no tienes una tarjeta de NVIDIA, instala PyTorch desde ahí antes de usar las órdenes de `pip` de más abajo: la versión para la CPU ocupa varios GB menos. Si falta algo, la compilación avisa y termina igual, y es el ejemplo el que dice, al ejecutarlo, qué modelo le falta. Los modelos quedan en `data/models/`. Si compilas con `make` en la carpeta del ejemplo, el modelo no se descarga solo: ejecuta antes `bash download_model.sh` en esa carpeta. Los tiempos de inferencia cambian de una máquina a otra, y también con la carga de la misma máquina, así que aquí se dan como órdenes de magnitud.

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [18_01](#18_01) | Entrena una red convolucional pequeña con los dígitos de 17_04 y la ejecuta desde C++ | *Redes neuronales convolucionales* y *Entrenamiento* |
| [18_02](#18_02) | Detecta objetos en un vídeo con YOLOv4-tiny, en formato Darknet | *YOLO* |
| [18_03](#18_03) | Hace lo mismo con YOLO11n exportado a ONNX (necesita OpenCV 4.9 o posterior) | *Las versiones modernas: YOLO11* |
| [18_04](#18_04) | Asigna a cada píxel una de las 21 clases de PASCAL VOC con DeepLabV3 | *Segmentación semántica y de instancias* |
| [18_05](#18_05) | Segmenta el objeto que hay debajo de un clic con MobileSAM, con tres máscaras por clic (en Python) | *Transformers y modelos fundacionales* y *Modelos fundacionales* |
| [18_06](#18_06) | Estima la profundidad a partir de una sola imagen con MiDaS y la compara con la disparidad medida | *Profundidad a partir de una sola imagen* |

<a id="18_01"></a>
## 18_01 · Una CNN para dígitos

Código: [`18_01_cnn_digits`](../../18_deep_learning/18_01_cnn_digits/main.cpp) y [`train.py`](../../18_deep_learning/18_01_cnn_digits/train.py)

El único ejemplo del capítulo que entrena una red. `train.py` entrena con PyTorch una red convolucional pequeña sobre los dígitos de [17_04](17_classical_ml.md#17_04) y la exporta a ONNX. `main.cpp` la carga con `cv::dnn` y clasifica con ella el mismo conjunto de test de aquel ejemplo, para poder comparar los aciertos. La red ya entrenada, `data/digits_cnn.onnx` (228 KB), está en el repositorio: PyTorch solo hace falta para volver a entrenarla.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 18_01_cnn_digits   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_01_cnn_digits                                  # data/digits_cnn.onnx sobre data/digits.png
```

Para entrenarla tú, en la carpeta del ejemplo:

```bash
pip install --user --break-system-packages torch onnx opencv-python   # una sola vez
python3 train.py                                    # escribe digits_cnn.onnx en la carpeta actual
python3 train.py --no-regularization --out=sin_reg.onnx   # sin dropout ni desplazamientos
./18_01_cnn_digits --model=digits_cnn.onnx          # con la red recién entrenada (tras un make)
```

El entrenamiento tarda unos 15 segundos en una CPU de sobremesa. Otras opciones de `train.py`: `--epochs` (30), `--batch` (32), `--lr` (0,001) y `--seed` (0). El programa en C++ abre una ventana, *Failures (truth as predicted)*, con los 40 fallos en los que la red estaba más segura. Cualquier tecla la cierra.

### Qué mirar

Salida de `python3 train.py`:

```
Digits: 2000 for training, 500 for validation, 2500 for test
Parameters of the network: 56714
epoch   training loss   validation loss   validation accuracy
    1          2.0880            1.3402                68.8 %  *
    2          1.1240            0.6324                82.4 %  *
    3          0.7481            0.3929                89.8 %  *
...
   20          0.1655            0.0998                97.2 %  *
...
   29          0.1332            0.1133                96.4 %
   30          0.1225            0.1072                97.0 %
Kept: epoch 20, the lowest validation loss (0.0998)
Accuracy on the test set: 96.12 %
Saved digits_cnn.onnx (228 KB)
```

Salida de `./18_01_cnn_digits`:

```
2500 digits classified in 36 ms
Accuracy on the test set: 96.12 % (2403 of 2500)

Confusion matrix (rows = truth, columns = predicted):

         0    1    2    3    4    5    6    7    8    9  | recall
  0 |  247    0    1    0    0    0    2    0    0    0  | 98.8 %
  1 |    0  244    2    0    0    0    0    3    1    0  | 97.6 %
  2 |    0    0  237    6    1    0    0    1    5    0  | 94.8 %
  3 |    0    0    3  238    0    4    0    2    2    1  | 95.2 %
  4 |    1    0    0    0  238    0    2    1    0    8  | 95.2 %
  5 |    1    0    1    1    0  243    0    1    1    2  | 97.2 %
  6 |    1    1    0    0    0    3  245    0    0    0  | 98.0 %
  7 |    0    0    5    0    0    0    0  235    2    8  | 94.0 %
  8 |    0    1    3    1    1    0    0    0  236    8  | 94.4 %
  9 |    2    1    0    0    1    1    0    3    2  240  | 96.0 %

Most confused pair: 7 and 9, 11 errors (7 taken for 9: 8, 9 taken for 7: 3)
```

- **La red acierta el 96,1 %; en 17_04, el k-NN acierta el 91,8 % y la SVM el 90,4 %**, sobre los mismos 2500 dígitos. Y eso que la red ha visto menos ejemplos: 2000, porque 500 se apartan para la validación. La ventaja viene de las convoluciones, que buscan el mismo trazo en cualquier sitio, mientras que para el k-NN y la SVM cada píxel es una característica independiente.
- **La misma red da el mismo acierto en PyTorch y en OpenCV**: 96,12 % en los dos. El fichero ONNX lleva la arquitectura y los pesos, y `cv::dnn` solo tiene que recorrerlos.
- **La validación decide y el test solo mide.** Se guarda la época con menor pérdida de validación, la 20, no la última. Si la elección se hiciera con el test, su acierto dejaría de decir cómo se portará la red con dígitos nuevos.
- **Sin regularizar se ve el sobreajuste.** Con `--no-regularization`, la pérdida de entrenamiento cae a 0,002, casi cero, y la de validación deja de bajar: llega a 0,129 en la época 15 y termina en 0,143. La red se está aprendiendo los ejemplos de memoria. El acierto en el test baja al 94,2 %.
- **Con regularización, la pérdida de entrenamiento queda por encima de la de validación.** No es un error: la primera se mide con el *dropout* activo y los dígitos desplazados, y la segunda, sin nada de eso.
- **Mira los fallos.** Muchos son dudosos también para una persona, como los cuatros cerrados que parecen nueves.

### Cómo funciona

**La red** son dos bloques de convolución de 3 × 3, ReLU y *max pooling*, con 16 y 32 filtros, y dos capas densas. Un dígito de 20 × 20 pasa a 16 mapas de 10 × 10, después a 32 de 5 × 5 y, al aplanarlos, a 800 valores que llegan a la capa de 64. De los 56 714 parámetros, 51 264 están en esa capa y solo 4800 en las convoluciones. La salida son 10 puntuaciones, una por dígito.

**El entrenamiento** repite, para cada lote de 32 dígitos, los cuatro pasos de siempre:

```python
loss = nn.functional.cross_entropy(model(inputs), labels[batch])   # propagación y pérdida
optimizer.zero_grad()    # los gradientes se acumulan si no se ponen a cero
loss.backward()          # retropropagación
optimizer.step()         # Adam mueve los pesos
```

- `cross_entropy` recibe las puntuaciones sin normalizar y aplica dentro el *softmax*. Por eso la red no lo lleva como última capa.
- `model.train()` y `model.eval()` encienden y apagan el *dropout*. Olvidar el segundo al validar o al exportar deja la red apagando neuronas al azar.
- `shift` mueve cada dígito un píxel como mucho en cada dirección, de manera distinta en cada época: es el aumento de datos.
- El entrenamiento usa un solo hilo. Con varios, el orden de las sumas cambia los últimos decimales y, tras 30 épocas, sale otra red aunque la semilla sea la misma.

**La exportación** usa `torch.onnx.export` con `dynamo=False`, como en [18_04](#18_04), porque OpenCV no sabe leer el grafo del exportador nuevo. `dynamic_axes` deja libre el tamaño del lote: sin él, la red solo aceptaría un dígito cada vez.

**En C++**, los dígitos se clasifican de cien en cien. Las imágenes se empaquetan en un tensor de [100, 1, 20, 20]:

```cpp
cv::Mat cv::dnn::blobFromImages(cv::InputArrayOfArrays images, double scalefactor = 1.0,
                                cv::Size size = cv::Size(),
                                const cv::Scalar & mean = cv::Scalar(),
                                bool swapRB = false, bool crop = false, int ddepth = CV_32F);
```

- `images`: un vector de imágenes del mismo tamaño y número de canales.
- `scalefactor`: 1/255, la misma escala que en el entrenamiento. Los demás parámetros son los de `cv::dnn::blobFromImage`, que explica [18_02](#18_02).

`net.forward()` devuelve una matriz de 100 × 10, con una fila por dígito, y la columna de mayor puntuación es la respuesta. El *softmax* se calcula aparte, solo para ordenar los fallos por la probabilidad que la red les daba.

### Para probar

1. Entrena con `--seed=1` y `--seed=2`. ¿Cuánto cambia el acierto en el test? ¿Qué diferencia entre dos redes empezarías a tomar en serio?
2. Entrena con `--epochs=100`, con y sin `--no-regularization`. ¿En qué época se queda cada una, y qué hacen las dos pérdidas a partir de ahí?
3. Quita las dos convoluciones y deja solo las capas densas. ¿Cuántos parámetros tiene ahora la red, y cuánto acierta?
4. En `main.cpp`, cambia `1.0 / 255.0` por `1.0`. ¿Da algún error? ¿Qué acierto sale? Haz el mismo cambio en [18_02](#18_02): ¿cuál de las dos redes lo tolera?

<a id="18_02"></a>
## 18_02 · Detección con YOLOv4-tiny

Código: [`18_02_yolov4_darknet`](../../18_deep_learning/18_02_yolov4_darknet/main.cpp)

Carga YOLOv4-tiny en su formato original de Darknet (un `.cfg` con la arquitectura y un `.weights` con los pesos) y lo ejecuta fotograma a fotograma sobre un vídeo. Cada fotograma pasa por el mismo flujo: preparar la entrada, ejecutar la red, quedarse con las predicciones que superan el umbral de confianza, suprimir las cajas repetidas y dibujar las que quedan.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 18_02_yolov4_darknet   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_02_yolov4_darknet                          # pedestrians.avi
./18_02_yolov4_darknet mi_video.mp4             # cualquier vídeo
./18_02_yolov4_darknet ../../data/fruits.jpg    # una imagen (ver más abajo)
```

La primera compilación descarga unos 24 MB de `github.com/AlexeyAB/darknet` (`yolov4-tiny.cfg`, `yolov4-tiny.weights` y `coco.names`) en `data/models/yolov4/`, y para ello necesita red y `wget` o `curl`.

Se abre una ventana, *YOLO v4-tiny*, con cada fotograma, las cajas detectadas, la etiqueta `clase: XX%` de cada una y, arriba a la izquierda, el tiempo de inferencia de la red. `q` o `Esc` la cierran, y si no, el programa termina al acabarse el vídeo. Con una imagen suelta, la ventana espera a que se pulse una tecla.

### Qué mirar

```
=== YOLO v4-tiny Object Detection ===
Input: ../../data/pedestrians.avi
Classes loaded: 80
Press 'q' or ESC to exit
```

- **La consola solo confirma que el modelo ha cargado.** Todo lo demás está en la ventana. El tiempo que se dibuja es el de la red, sin la preparación ni el postprocesado, y en la CPU de un ordenador de sobremesa es del orden de algunas decenas de milisegundos por fotograma. Con una sola imagen es mayor, porque es el de la primera pasada, que además prepara la red.
- **Las cajas parpadean.** Cada fotograma se procesa por separado, sin memoria del anterior, así que una persona cuya confianza ronda el umbral (0,5) aparece en unos fotogramas y desaparece en otros. Seguirla de un fotograma al siguiente es otro problema, el del seguimiento.
- **Las etiquetas de `coco.names` son las de Darknet**, que difieren en algunas clases de las de COCO (`motorbike`, `aeroplane`, `sofa`, `tvmonitor`).

### Cómo funciona

`cv::dnn::readNetFromDarknet` lee el `.cfg` para construir el grafo de capas y el `.weights` para rellenarlo. El ejemplo pide el motor propio de OpenCV en la CPU (`DNN_BACKEND_OPENCV`, `DNN_TARGET_CPU`).

La entrada se prepara con una sola llamada:

```cpp
cv::Mat cv::dnn::blobFromImage(
    cv::InputArray image, double scalefactor = 1.0,
    const cv::Size & size = cv::Size(), const cv::Scalar & mean = cv::Scalar(),
    bool swapRB = false, bool crop = false, int ddepth = CV_32F);
```

- `scalefactor` y `mean`: la normalización que espera el modelo. Aquí, `1/255` y media cero, que llevan los valores a [0, 1]. Equivocarse no da ningún error: la red se ejecuta igual y devuelve detecciones sin sentido.
- `size`: la resolución de entrada de la red, 416 × 416 en YOLOv4-tiny. La imagen se reescala, de modo que después hay que devolver las cajas a las coordenadas originales.
- `swapRB`: intercambia los canales rojo y azul. OpenCV trabaja en BGR y la red se entrenó en RGB.
- `crop`: con `false`, la imagen se estira hasta el tamaño de entrada sin recortarse, aunque cambie su proporción.
- Devuelve un tensor de 4 dimensiones, [1, 3, 416, 416].

`net.forward(outputs, out_names)` pide la salida de las dos cabezas de detección, las capas que `getUnconnectedOutLayersNames()` devuelve: una rejilla de 13 × 13 y otra de 26 × 26, con tres *anchors* por celda. Cada fila de cada salida es una predicción de 85 valores: la caja (centro, ancho y alto, normalizados a [0, 1]), la *objectness* y las 80 puntuaciones de clase, que OpenCV entrega ya multiplicadas por la *objectness*. `postprocess` busca con `cv::minMaxLoc` la clase de mayor puntuación de cada fila, se queda con las que superan `CONF_THRESHOLD` (0,5) y pasa sus cajas a píxeles. Después elimina las cajas repetidas:

```cpp
void cv::dnn::NMSBoxes(
    const std::vector<cv::Rect> & bboxes, const std::vector<float> & scores,
    const float score_threshold, const float nms_threshold,
    std::vector<int> & indices, const float eta = 1.f, const int top_k = 0);
```

- `bboxes` y `scores`: las cajas candidatas y su confianza, en el mismo orden.
- `score_threshold`: descarta antes las cajas poco fiables. Aquí es el mismo `CONF_THRESHOLD`, así que no quita nada que no se hubiera quitado ya.
- `nms_threshold`: el umbral de IoU (0,4 aquí). Si dos cajas se solapan más, se queda la de mayor confianza.
- `indices`: los índices de las cajas que sobreviven, que son las únicas que se dibujan.
- `eta` y `top_k`: un umbral de IoU adaptativo y un tope de cajas, que el ejemplo deja en sus valores por defecto.

La supresión se aplica a todas las cajas juntas, sin mirar la clase: una caja de una clase puede eliminar a otra de otra clase que se le solape mucho. El color de cada caja sale de una fórmula sobre el número de clase, de modo que una clase tiene siempre el mismo color.

### Para probar

1. Baja `CONF_THRESHOLD` a 0,25, el de [18_03](#18_03), y súbelo a 0,7. ¿Qué detecciones aparecen o desaparecen?
2. Cambia `NMS_THRESHOLD` a 0,1 y a 0,9. ¿En qué caso ves cajas duplicadas sobre la misma persona, y en cuál se pierde una de dos personas que se cruzan?
3. Cambia la entrada a 320 × 320 y a 608 × 608 (múltiplos de 32). ¿Cómo cambian el tiempo y las detecciones de las personas pequeñas del fondo?
4. Ejecútalo sobre `../../data/fruits.jpg`. ¿Qué detecta, y qué frutas no puede nombrar porque no están en `coco.names`?

<a id="18_03"></a>
## 18_03 · Detección con YOLO11

Código: [`18_03_yolo_ultralytics`](../../18_deep_learning/18_03_yolo_ultralytics/main.cpp)

Hace lo mismo que [18_02](#18_02) con un modelo de otra generación: YOLO11n, de Ultralytics, exportado a ONNX y cargado con `cv::dnn::readNetFromONNX`. OpenCV se limita a ejecutar la red: el entrenamiento y la exportación se hacen fuera, con las herramientas del fabricante del modelo. Lo que cambia respecto a 18_02 es la forma de la salida.

### Compilar y ejecutar

```bash
pip install --user --break-system-packages ultralytics onnx onnxruntime onnxslim   # una sola vez
cmake --build vision_examples/build --target 18_03_yolo_ultralytics   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_03_yolo_ultralytics                          # pedestrians.avi
./18_03_yolo_ultralytics mi_video.mp4             # cualquier vídeo
```

El modelo no se descarga hecho: la primera compilación ejecuta `export_model.py`, que descarga de Ultralytics los pesos de YOLO11n (`yolo11n.pt`), los exporta a `data/models/yolo11/yolo11n.onnx`, escribe `coco.names` y borra el `.pt`. Necesita red y los cuatro paquetes de Python de la primera línea. Sin ellos, la compilación avisa y se salta la exportación. El paquete `ultralytics` y los pesos de YOLO11 se publican bajo **AGPL-3.0**, no bajo MIT como este repositorio: quien los incluya en un producto o servicio debe cumplirla o recurrir a la licencia comercial de Ultralytics.

**Necesita OpenCV 4.9 o posterior.** Las versiones anteriores no saben leer el nodo `Split` del bloque de atención de YOLO11, y `readNetFromONNX` falla.

Con un OpenCV que lo admita se abre la ventana *YOLO11 (Ultralytics)*, con las cajas y el tiempo de la red precedido de `YOLO11n:`. Las teclas y el comportamiento con imágenes sueltas son los de [18_02](#18_02).

### Qué mirar

Con OpenCV 4.6, el programa no llega a abrir la ventana:

```
[ERROR:0@0.046] global ./modules/dnn/src/onnx/onnx_importer.cpp (1018) handleNode DNN/ONNX: ERROR during processing node with 2 inputs and 3 outputs: [Split]:(onnx_node!/model.10/m/m.0/attn/Split) from domain='ai.onnx'
Error: cannot load ../../data/models/yolo11/yolo11n.onnx
The file is there, so this is almost certainly the OpenCV version: YOLO11 needs >= 4.9 and you have 4.6.0
```

Con OpenCV 4.9 o posterior, la consola muestra una cabecera como la de 18_02 con una línea más, `Model: yolo11n.onnx (nano)`, y el resto está en la ventana.

- **El error distingue las dos causas posibles.** `readNetFromONNX` no devuelve una red vacía, sino que lanza una excepción, y el ejemplo mira si el fichero existe: si existe, el problema es la versión de OpenCV, y si no, falta exportarlo.
- **Los umbrales son más permisivos que los de 18_02**: confianza 0,25 y supresión con IoU 0,45, frente a 0,5 y 0,4. Fíjate en las cajas de baja confianza que sobreviven y en si son objetos de verdad.
- **Compara el tiempo por fotograma con el de 18_02.** YOLO11n tiene menos parámetros que YOLOv4-tiny, pero eso solo no dice cuál de los dos es más rápido (el libro lo plantea como ejercicio).

### Cómo funciona

La carga va dentro de un `try`, porque `readNetFromONNX` lanza una excepción si no puede leer el modelo:

```cpp
cv::dnn::Net cv::dnn::readNetFromONNX(const cv::String & onnxFile);
```

- `onnxFile`: la ruta del `.onnx`, que lleva en un solo fichero la arquitectura y los pesos.
- Devuelve la red lista para `setInput` y `forward`.

La entrada se prepara con `cv::dnn::blobFromImage` igual que en [18_02](#18_02), con `1/255`, `swapRB` y sin media, pero a 640 × 640. La imagen se estira hasta ese tamaño sin conservar su proporción, de modo que el ancho y el alto necesitan factores de escala distintos (`x_scale`, `y_scale`) para devolver las cajas a la imagen original. Ultralytics, en Python, rellena la imagen con bandas para conservar la proporción (*letterbox*), y por eso sus confianzas pueden diferir un poco de las de este ejemplo.

La salida es un solo tensor de [1, 84, 8400]: 8400 predicciones, una por celda de las tres rejillas, y para cada una cuatro valores de caja y las 80 puntuaciones de clase, sin *objectness*. `postprocess` lo reorganiza como [84, 8400] con `reshape` y lo traspone a [8400, 84] para que cada fila sea una predicción. A partir de ahí todo es como en 18_02: la mejor clase de cada fila con `cv::minMaxLoc`, el umbral de confianza, el paso a píxeles (las cajas vienen ya en píxeles de la entrada de 640 × 640, no normalizadas) y `cv::dnn::NMSBoxes`.

### Para probar

1. Ejecuta 18_02 y 18_03 sobre el mismo vídeo. ¿Cuál tarda más por fotograma en tu máquina, y detecta los mismos objetos?
2. Sube `CONF_THRESHOLD` a 0,5, el de 18_02. ¿Qué cajas desaparecen?
3. Sustituye el estiramiento por un *letterbox*: reescala conservando la proporción, rellena hasta 640 × 640 y corrige las cajas. ¿Cambian las confianzas?
4. Exporta `yolo11s.pt` en lugar de `yolo11n.pt` (en `export_model.py`, y la ruta en `main.cpp`). ¿Cuánto más tarda, y qué detecta que antes no?
5. Desenfoca cada fotograma con `cv::GaussianBlur` (σ = 5) antes de la red y después, en su lugar, oscurécelo diez veces (`convertTo` con `alpha = 0.1`). Cuenta las cajas que quedan tras la NMS: ¿cuál de los dos cambios pierde más personas?

<a id="18_04"></a>
## 18_04 · Segmentación semántica

Código: [`18_04_semantic_segmentation`](../../18_deep_learning/18_04_semantic_segmentation/main.cpp)

Ejecuta DeepLabV3 con *backbone* MobileNetV3, exportado de `torchvision` a ONNX, sobre una imagen o un vídeo. La red no devuelve cajas, sino una puntuación por clase y por píxel, y la etiqueta de cada píxel es la clase de mayor puntuación. El resultado se colorea con la paleta de PASCAL VOC y se mezcla con la foto.

### Compilar y ejecutar

```bash
pip install --user --break-system-packages torch torchvision onnxscript   # una sola vez
cmake --build vision_examples/build --target 18_04_semantic_segmentation   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_04_semantic_segmentation                          # football_player.png
./18_04_semantic_segmentation ../../data/pedestrians.avi     # un vídeo, fotograma a fotograma
./18_04_semantic_segmentation mi_foto.jpg              # cualquier imagen
```

Como en [18_03](#18_03), el modelo se exporta en local: la primera compilación ejecuta `export_model.py`, que descarga de `torchvision` los pesos de DeepLabV3-MobileNetV3, los exporta a `data/models/deeplabv3/deeplabv3_mobilenetv3.onnx` con la entrada fija de 384 × 384 y escribe `voc.names`. Necesita red y los paquetes de la primera línea. La exportación se ha probado con torch 2.3.1 y 2.14. Desde torch 2.5, `torch.onnx.export` acepta el argumento `dynamo`, y desde la 2.9 el exportador dynamo es el predeterminado; siempre que el argumento existe, el guion pide el exportador clásico, porque el de dynamo produce un grafo que el importador ONNX de OpenCV no sabe leer.

Se abren dos ventanas, reducidas a 800 píxeles de lado como mucho: *Semantic segmentation (DeepLabV3)*, la foto con la máscara encima y una leyenda con las clases presentes, y *Label map*, solo las etiquetas en color. Con una imagen, cualquier tecla las cierra. Con un vídeo, `q` o `Esc`.

### Qué mirar

```
=== Semantic segmentation with DeepLabV3 ===
Input: ../../data/football_player.png   Classes: 21
Press 'q' or ESC to exit

Inference: 74 ms
  background   82.2 %
  person       17.8 %

Every pixel carries one label, so two objects of the same class
melt into a single region: that is the line between semantic and instance
segmentation.
```

- **El fondo es una clase más**, y suele ser la mayor: aquí, el 82 % de la imagen. Solo se listan las clases que ocupan al menos el 0,5 %.
- **Los jugadores salen como persona y el balón se queda en el fondo**, porque entre las 21 clases de la red no hay ninguna para él: lo que no tiene clase es fondo.
- **Una región no es una persona.** Con una etiqueta por píxel no hay manera de saber cuántas personas hay, solo qué píxeles son de persona: las cuatro personas de la foto forman una sola región. Separarlas es la segmentación de instancias.
- **El tiempo es solo el de `forward`**, e incluye la preparación interna de la red, porque es la primera vez que se ejecuta. Va de unas decenas de milisegundos en una CPU de sobremesa desocupada a algo más de cien con la máquina ocupada (aquí, entre 60 y 131 ms en varias ejecuciones).

### Cómo funciona

`makeBlob` prepara la entrada con `cv::dnn::blobFromImage` (firma en [18_02](#18_02)):

```cpp
cv::Mat blob = cv::dnn::blobFromImage(frame, 1.0 / 255.0, cv::Size(384, 384),
                                      MEAN * 255.0, true, false);
for (int c = 0; c < 3; ++c) {          // la división por la desviación típica
  cv::Mat plane(384, 384, CV_32F, blob.ptr<float>(0, c));
  plane /= STD[c];
}
```

- `blobFromImage` calcula `scalefactor · (píxel − mean)`, lo que cubre el `1/255` y la resta de la media de ImageNet (multiplicada por 255 porque se resta antes de escalar), pero no tiene desviación típica por canal.
- Los modelos de `torchvision` se entrenaron con la normalización de ImageNet, así que esa división se hace a mano sobre los tres planos del tensor, que en la disposición NCHW son tres bloques de 384 × 384 valores seguidos. Olvidarla no da ningún error, y lo que cuesta depende de la foto: con `football_player.png` la máscara apenas cambia, y con `fruits.jpg` casi toda la imagen pasa a ser `diningtable`.

`net.forward()` devuelve un volumen de 1 × 21 × 384 × 384, una puntuación por clase y por píxel. `argmaxPerPixel` lo convierte en una imagen de etiquetas sin recorrer los píxeles uno a uno: parte del canal 0 como mejor puntuación y, para cada uno de los otros 20, marca con `cv::compare` dónde lo supera, copia ahí su puntuación y escribe su número de clase. Son 21 pasadas sobre la imagen.

El mapa de etiquetas se devuelve al tamaño de la imagen con `cv::resize` e interpolación `cv::INTER_NEAREST`, la única admisible con etiquetas: interpolar linealmente entre la clase 7 y la 15 inventaría la 11, que no tiene nada que ver con ninguna de las dos. Después, cada etiqueta se cambia por su color de la paleta de PASCAL VOC, que `vocPalette` genera como la define el conjunto de datos, intercalando los bits del número de clase, y `cv::addWeighted` mezcla la máscara (peso 0,55) con la foto.

### Para probar

1. Quita la división por la desviación típica y ejecútalo con `football_player.png` y con `../../data/fruits.jpg`. ¿En cuál de las dos notarías el fallo, y por qué el programa no da ningún error?
2. Ejecútalo sobre `pedestrians.avi`. ¿Cuánto tarda el primer fotograma frente a los siguientes?
3. Cambia `cv::INTER_NEAREST` por `cv::INTER_LINEAR` al reescalar las etiquetas. ¿Qué clases aparecen en los bordes de las personas?
4. Cuenta las componentes conexas de la máscara de `person` con `cv::connectedComponents`. ¿Cuántas salen en `football_player.png`, y bastaría eso para contar personas?

<a id="18_05"></a>
## 18_05 · Segmentación con un clic

Código: [`18_05_promptable_segmentation`](../../18_deep_learning/18_05_promptable_segmentation/main.py)

Segmenta lo que haya debajo de un clic con MobileSAM, una versión ligera de SAM. El modelo no tiene lista de clases: se le señala un punto y devuelve el objeto, sea lo que sea. Como un clic es ambiguo (en un futbolista puede señalar la camiseta, el uniforme o a la persona), responde con **tres máscaras**, de la parte al todo, cada una con una puntuación.

**Es el único ejemplo del repositorio escrito en Python**, y la causa es OpenCV. SAM tiene dos partes: un codificador, que mira la imagen, y un decodificador, que convierte el clic en máscaras. OpenCV 4.8.1 y 4.10 cargan el codificador exportado a ONNX, pero no el decodificador, porque no admiten la forma en que usa algunas operaciones, como `Expand` o `Slice`. OpenCV 4.6 no carga ninguno de los dos. Sin el decodificador no hay máscaras, así que el modelo se ejecuta con el paquete `ultralytics`, el mismo que exporta la red de [18_03](#18_03).

### Compilar y ejecutar

```bash
pip install --user --break-system-packages ultralytics   # una sola vez
cmake --build vision_examples/build --target 18_05_promptable_segmentation
cd vision_examples/bin
./18_05_promptable_segmentation                                  # los dos clics del libro
./18_05_promptable_segmentation --point 600,250                  # otro punto de la misma foto
./18_05_promptable_segmentation mi_foto.jpg --point 320,240      # otra imagen
```

No hay nada que compilar: ese paso descarga los pesos (`mobile_sam.pt`, 40 MB) en `data/models/mobile_sam/` y deja en `vision_examples/bin/` un enlace a `main.py`, para que se ejecute como los demás. También se puede lanzar desde la carpeta del ejemplo, con `bash download_model.sh` la primera vez y `python3 main.py`. Los pesos de MobileSAM tienen licencia Apache-2.0, y el paquete `ultralytics`, **AGPL-3.0**.

Se abre una ventana por cada clic inicial, *Click at (1116, 1205)* y *Click at (690, 700)*, con las tres máscaras en paralelo, y otra con la foto, *Click on an object (q to quit)*. Pulsa donde quieras de esa foto y el resultado sale en *Masks of the last click*. `q` o `Esc` terminan el programa.

### Qué mirar

```
Photo of 1246x1402, encoded once in 730 ms
Click at (1116, 1205), 61 ms:
  mask 1:  0.36 % of the image, score 0.80
  mask 2:  0.84 % of the image, score 0.99
  mask 3: 11.79 % of the image, score 0.80
Click at (690, 700), 54 ms:
  mask 1:  7.43 % of the image, score 0.94
  mask 2:  8.07 % of the image, score 0.99
  mask 3: 13.42 % of the image, score 0.99
```

- **La foto se codifica una vez y cada clic cuesta diez veces menos.** Casi todo el trabajo está en el codificador, que no depende del clic. Es lo que permite usar el modelo de forma interactiva.
- **La segunda máscara del balón es el balón**, con una puntuación de 0,99. La primera solo cubre un trozo, y la tercera añade al jugador, llena de huecos: dos respuestas peores, y su puntuación, 0,80, lo dice.
- **En la espalda, las tres son razonables**: la camiseta y parte del pantalón, el uniforme entero y la persona. La puntuación no puede decir cuál querías, porque eso no está en el clic.
- **La puntuación no es una probabilidad de clase.** El modelo no sabe que eso es un balón. Es su propia estimación de lo bien que la máscara se ajusta a un objeto, y no está acotada a 1: con otros clics puede pasar un poco de ahí.

### Cómo funciona

`ultralytics` devuelve una sola máscara por clic, y `predict` no tiene una opción para pedir más. Su predictor sí, pero no existe hasta la primera llamada. Por eso el ejemplo hace una que solo sirve para crearlo y después envuelve su método `inference`:

```python
sam = SAM(model_path)
sam.predict(image, points=[[0, 0]], labels=[1], conf=0.0, device="cpu", verbose=False)
inference = sam.predictor.inference

def three_masks(im, *positional, **named):
    return inference(im, *positional, **{**named, "multimask_output": True})

sam.predictor.inference = three_masks
```

- `points`: los clics, en píxeles de la imagen original.
- `labels`: 1 si el punto pertenece al objeto y 0 si no. Con varios puntos se puede afinar la selección.
- `conf`: descarta las máscaras con menos puntuación. Con 0 se conservan las tres.
- `multimask_output`: el parámetro que pide las tres máscaras.

`predictor.set_image(image)` ejecuta el codificador y guarda el resultado. A partir de ahí, `predictor(points=..., labels=...)` solo ejecuta el decodificador. Las máscaras salen en `result.masks.data`, una por canal y del tamaño de la imagen; las puntuaciones, en `result.boxes.conf`. El ejemplo las ordena por área.

El programa procesa sus argumentos antes de importar `ultralytics`, y así `--help` funciona aunque el paquete no esté instalado. Si falta el paquete o el modelo, dice cómo conseguirlo y termina.

### Para probar

1. Pulsa sobre el número de la camiseta, sobre una bota y sobre el césped. ¿En qué clics elegirías la máscara de mayor puntuación, y en cuáles no?
2. Pulsa sobre un jugador del fondo. ¿Qué devuelven las tres máscaras cuando el objeto es pequeño?
3. Cambia `points` y `labels` para pasar dos puntos a la vez, uno en la espalda con etiqueta 1 y otro en el pantalón con etiqueta 0 (`points=[[[x1, y1], [x2, y2]]]`, `labels=[[1, 0]]`). ¿Consigues quedarte solo con la camiseta?
4. Compara la tercera máscara de la espalda con la de `person` de [18_04](#18_04). ¿Cuál sigue mejor el contorno? ¿Qué sabe cada una de las dos redes que la otra no?

<a id="18_06"></a>
## 18_06 · Profundidad monocular con MiDaS

Código: [`18_06_monocular_depth`](../../18_deep_learning/18_06_monocular_depth/main.cpp)

Ejecuta MiDaS v2.1 *small*, una red entrenada para adivinar la profundidad a partir de una sola imagen, sobre la imagen izquierda del par Aloe de Middlebury, y compara su respuesta con la disparidad medida para ese par, la misma referencia con la que el capítulo 15 evalúa los algoritmos estéreo.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 18_06_monocular_depth   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_06_monocular_depth                          # Aloe a media resolución, como en el libro
./18_06_monocular_depth --scale=1                # a resolución completa
./18_06_monocular_depth ../../data/football_player.png --gt=         # cualquier imagen, sin referencia
```

La primera compilación descarga unos 66 MB: el modelo en ONNX que publican sus autores en `github.com/isl-org/MiDaS` (versión v2_1), con licencia MIT. Nada se exporta en local, así que el fichero es el mismo en todas las máquinas, y se carga con OpenCV 4.6 y posteriores. Si la compilación no tuvo red, ejecuta `bash download_model.sh` en la carpeta del ejemplo.

Opciones: `--gt`, la disparidad medida (8 bits, 0 donde no se conoce), vacía para no comparar; y `--scale`, el factor que se aplica a la imagen y a la disparidad (0,5 por defecto). Se abre una ventana, *Monocular depth (MiDaS)*, con la imagen y la salida de la red arriba y, si hay referencia, la disparidad medida, la salida ajustada y el error abajo. Cualquier tecla la cierra.

### Qué mirar

```
Image 641 x 555, inference 40 ms on the CPU
Network output between 168 and 885: larger is closer, and there are no units

Fitted against the reference: disparity = 0.0565 * output + 9.76
Error after the fit: mean 7.51 px, median 4.84 px, 57.3 % of the pixels above 3 px
(the fit used the reference itself, which a real system cannot do:
 the scale has to come from another sensor or a known object)

Press any key to quit.
```

Los 40 ms son de una CPU de sobremesa desocupada: con la máquina ocupada, el mismo programa ha dado entre 101 y 127 ms. El tiempo se mide en la segunda pasada, porque la primera incluye la preparación de la red.

- **La salida no tiene unidades.** Es una profundidad inversa relativa: mayor significa más cerca, y la disparidad verdadera es `s · salida + t` para unos `s` y `t` que la imagen no puede decir. Una foto de una maqueta y una de un edificio pueden ser iguales.
- **El ajuste hace trampa a propósito.** `s` y `t` se ajustan contra la propia referencia, cosa que un sistema real no puede hacer. Aun así, el error es varias veces el del emparejador estéreo del capítulo 15 (1,02 px a este tamaño). A cambio, la red responde en *todos* los píxeles, también en los que no tienen textura.
- **El error se mide en píxeles de disparidad, que crecen con la imagen.** Con `--scale=1` (1282 × 1110) el ajuste da un error medio de 15,95 px y una mediana de 11,15 px, y el 81,7 % de los píxeles pasa de 3 px.
- En el panel de error, mira dónde se concentra: hojas finas, discontinuidades de profundidad y el fondo detrás de la planta.

### Cómo funciona

El modelo se carga con `cv::dnn::readNetFromONNX` (firma en [18_03](#18_03)) dentro de un `try`, porque lanza una excepción si el fichero no está, y el ejemplo responde explicando cómo descargarlo.

- `makeBlob` hace a mano la normalización que espera MiDaS (RGB, [0, 1], media y desviación típica de ImageNet), porque `blobFromImage` no tiene desviación típica por canal: pasa a RGB, escala a [0, 1], reescala a 256 × 256 con interpolación bicúbica, resta la media y divide por la desviación típica, y solo entonces empaqueta en NCHW con `blobFromImage`. Es la misma preparación que [18_04](#18_04), en otro orden.
- `net.forward()` devuelve un mapa de 1 × 256 × 256, que se reescala al tamaño de la imagen.
- La disparidad medida se reduce con `cv::INTER_NEAREST`, para no inventar valores junto a los píxeles desconocidos (0), y se multiplica por la escala, porque la disparidad crece con el tamaño de la imagen.
- `fitScaleShift` resuelve las ecuaciones normales de 2 × 2 de la recta de mínimos cuadrados `referencia ≈ s · predicción + t`, solo sobre los píxeles con referencia.

### Para probar

1. Ejecútalo sobre `football_player.png` o sobre una foto tuya con `--gt=`. ¿Es correcto el orden de las profundidades (qué está delante de qué)? ¿Dónde falla?
2. Ajusta solo `s` (sin desplazamiento) y compara el error. ¿Por qué importa el desplazamiento?
3. En lugar de la referencia completa, ajusta `s` y `t` con solo 20 píxeles suyos elegidos al azar, como si vinieran de un sensor disperso (un LiDAR). ¿Cuánto cambia el error? Ten en cuenta que el ajuste minimiza el error cuadrático, y el programa mide el absoluto.
4. Mide también el primer `forward()`, el que el código descarta. ¿Cuánto más tarda que el segundo, y pagaría ese coste cada fotograma de un vídeo?

---

[Índice de guías](README.md) · [English version](../en/18_deep_learning.md)
