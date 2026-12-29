# Capítulo 18 · Aprendizaje profundo

[English version](../en/18_deep_learning.md) · [Índice de guiones](README.md)

Guion de prácticas del capítulo 18 del libro. Cada apartado corresponde a un ejemplo del directorio [`18_deep_learning`](../../18_deep_learning/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

Los cuatro ejemplos ejecutan en la CPU, con el módulo `dnn` de OpenCV, una red ya entrenada que no viene en el repositorio. La compilación la descarga o la exporta la primera vez que construye cada ejemplo, así que **la primera compilación necesita conexión a internet**, y 18_02 y 18_03 necesitan además paquetes de Python (apartado *Deep learning models (chapter 18, optional)* de la [guía de instalación](installation.md#models)). Si falta algo, la compilación avisa y termina igual, y es el ejemplo el que dice, al ejecutarlo, qué modelo le falta. Los modelos quedan en `data/models/`. Si compilas con `make` en la carpeta del ejemplo, el modelo no se descarga solo: ejecuta antes `bash download_model.sh` en esa carpeta. Los tiempos de inferencia cambian de una máquina a otra, y también con la carga de la misma máquina, así que aquí se dan como órdenes de magnitud.

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [18_01](#18_01) | Detecta objetos en un vídeo con YOLOv4-tiny, en formato Darknet | *YOLO* |
| [18_02](#18_02) | Hace lo mismo con YOLO11n exportado a ONNX (necesita OpenCV 4.9 o posterior) | *Las versiones modernas: YOLO11* |
| [18_03](#18_03) | Asigna a cada píxel una de las 21 clases de PASCAL VOC con DeepLabV3 | *Segmentación semántica y de instancias* |
| [18_04](#18_04) | Estima la profundidad a partir de una sola imagen con MiDaS y la compara con la disparidad medida | *Profundidad a partir de una sola imagen* |

<a id="18_01"></a>
## 18_01 · Detección con YOLOv4-tiny

Código: [`18_01_yolov4_darknet`](../../18_deep_learning/18_01_yolov4_darknet/main.cpp)

Carga YOLOv4-tiny en su formato original de Darknet (un `.cfg` con la arquitectura y un `.weights` con los pesos) y lo ejecuta fotograma a fotograma sobre un vídeo. Cada fotograma pasa por el mismo flujo: preparar la entrada, ejecutar la red, quedarse con las predicciones que superan el umbral de confianza, suprimir las cajas repetidas y dibujar las que quedan.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 18_01_yolov4_darknet   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_01_yolov4_darknet                          # pedestrians.avi
./18_01_yolov4_darknet mi_video.mp4             # cualquier vídeo
./18_01_yolov4_darknet ../../data/fruits.jpg    # una imagen (ver más abajo)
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

- **La consola solo confirma que el modelo ha cargado.** Todo lo demás está en la ventana. El tiempo que se dibuja es el de la red, sin la preparación ni el postprocesado, y en la CPU de un ordenador de sobremesa es del orden de algunas decenas de milisegundos por fotograma.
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

1. Baja `CONF_THRESHOLD` a 0,25, el de [18_02](#18_02), y súbelo a 0,7. ¿Qué detecciones aparecen o desaparecen?
2. Cambia `NMS_THRESHOLD` a 0,1 y a 0,9. ¿En qué caso ves cajas duplicadas sobre la misma persona, y en cuál se pierde una de dos personas que se cruzan?
3. Cambia la entrada a 320 × 320 y a 608 × 608 (múltiplos de 32). ¿Cómo cambian el tiempo y las detecciones de las personas pequeñas del fondo?
4. Haz que el bucle espere una tecla cuando la entrada tiene un solo fotograma, como hace [18_03](#18_03) con `cap.get(cv::CAP_PROP_FRAME_COUNT)`. ¿Qué detecta entonces en `fruits.jpg`?

<a id="18_02"></a>
## 18_02 · Detección con YOLO11

Código: [`18_02_yolo_ultralytics`](../../18_deep_learning/18_02_yolo_ultralytics/main.cpp)

Hace lo mismo que [18_01](#18_01) con un modelo de otra generación: YOLO11n, de Ultralytics, exportado a ONNX y cargado con `cv::dnn::readNetFromONNX`. OpenCV se limita a ejecutar la red: el entrenamiento y la exportación se hacen fuera, con las herramientas del fabricante del modelo. Lo que cambia respecto a 18_01 es la forma de la salida.

### Compilar y ejecutar

```bash
pip install --user --break-system-packages ultralytics onnx onnxruntime onnxslim   # una sola vez
cmake --build vision_examples/build --target 18_02_yolo_ultralytics   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_02_yolo_ultralytics                          # pedestrians.avi
./18_02_yolo_ultralytics mi_video.mp4             # cualquier vídeo
```

El modelo no se descarga hecho: la primera compilación ejecuta `export_model.py`, que descarga de Ultralytics los pesos de YOLO11n (`yolo11n.pt`), los exporta a `data/models/yolo11/yolo11n.onnx`, escribe `coco.names` y borra el `.pt`. Necesita red y los cuatro paquetes de Python de la primera línea. Sin ellos, la compilación avisa y se salta la exportación. El paquete `ultralytics` y los pesos de YOLO11 se publican bajo **AGPL-3.0**, no bajo MIT como este repositorio: quien los incluya en un producto o servicio debe cumplirla o recurrir a la licencia comercial de Ultralytics.

**Necesita OpenCV 4.9 o posterior.** Las versiones anteriores no saben leer el nodo `Split` del bloque de atención de YOLO11, y `readNetFromONNX` falla.

Con un OpenCV que lo admita se abre la ventana *YOLO11 (Ultralytics)*, con las cajas y el tiempo de la red precedido de `YOLO11n:`. Las teclas y el comportamiento con imágenes sueltas son los de [18_01](#18_01).

### Qué mirar

Con OpenCV 4.6, el programa no llega a abrir la ventana:

```
[ERROR:0@0.046] global ./modules/dnn/src/onnx/onnx_importer.cpp (1018) handleNode DNN/ONNX: ERROR during processing node with 2 inputs and 3 outputs: [Split]:(onnx_node!/model.10/m/m.0/attn/Split) from domain='ai.onnx'
Error: cannot load ../../data/models/yolo11/yolo11n.onnx
The file is there, so this is almost certainly the OpenCV version: YOLO11 needs >= 4.9 and you have 4.6.0
```

Con OpenCV 4.9 o posterior, la consola muestra la misma cabecera que 18_01 con una línea más, `Model: yolo11n.onnx (nano)`, y el resto está en la ventana.

- **El error distingue las dos causas posibles.** `readNetFromONNX` no devuelve una red vacía, sino que lanza una excepción, y el ejemplo mira si el fichero existe: si existe, el problema es la versión de OpenCV, y si no, falta exportarlo.
- **Los umbrales son más permisivos que los de 18_01**: confianza 0,25 y supresión con IoU 0,45, frente a 0,5 y 0,4. Fíjate en las cajas de baja confianza que sobreviven y en si son objetos de verdad.
- **Compara el tiempo por fotograma con el de 18_01.** YOLO11n tiene menos parámetros que YOLOv4-tiny, pero eso solo no dice cuál de los dos es más rápido (el libro lo plantea como ejercicio).

### Cómo funciona

La carga va dentro de un `try`, porque `readNetFromONNX` lanza una excepción si no puede leer el modelo:

```cpp
cv::dnn::Net cv::dnn::readNetFromONNX(const cv::String & onnxFile);
```

- `onnxFile`: la ruta del `.onnx`, que lleva en un solo fichero la arquitectura y los pesos.
- Devuelve la red lista para `setInput` y `forward`.

La entrada se prepara con `cv::dnn::blobFromImage` igual que en [18_01](#18_01), con `1/255`, `swapRB` y sin media, pero a 640 × 640. La imagen se estira hasta ese tamaño sin conservar su proporción, de modo que el ancho y el alto necesitan factores de escala distintos (`x_scale`, `y_scale`) para devolver las cajas a la imagen original. Ultralytics, en Python, rellena la imagen con bandas para conservar la proporción (*letterbox*), y por eso sus confianzas pueden diferir un poco de las de este ejemplo.

La salida es un solo tensor de [1, 84, 8400]: 8400 predicciones, una por celda de las tres rejillas, y para cada una cuatro valores de caja y las 80 puntuaciones de clase, sin *objectness*. `postprocess` lo reorganiza como [84, 8400] con `reshape` y lo traspone a [8400, 84] para que cada fila sea una predicción. A partir de ahí todo es como en 18_01: la mejor clase de cada fila con `cv::minMaxLoc`, el umbral de confianza, el paso a píxeles (las cajas vienen ya en píxeles de la entrada de 640 × 640, no normalizadas) y `cv::dnn::NMSBoxes`.

### Para probar

1. Ejecuta 18_01 y 18_02 sobre el mismo vídeo. ¿Cuál tarda más por fotograma en tu máquina, y detecta los mismos objetos?
2. Sube `CONF_THRESHOLD` a 0,5, el de 18_01. ¿Qué cajas desaparecen?
3. Sustituye el estiramiento por un *letterbox*: reescala conservando la proporción, rellena hasta 640 × 640 y corrige las cajas. ¿Cambian las confianzas?
4. Exporta `yolo11s.pt` en lugar de `yolo11n.pt` (en `export_model.py`, y la ruta en `main.cpp`). ¿Cuánto más tarda, y qué detecta que antes no?

<a id="18_03"></a>
## 18_03 · Segmentación semántica

Código: [`18_03_semantic_segmentation`](../../18_deep_learning/18_03_semantic_segmentation/main.cpp)

Ejecuta DeepLabV3 con *backbone* MobileNetV3, exportado de `torchvision` a ONNX, sobre una imagen o un vídeo. La red no devuelve cajas, sino una puntuación por clase y por píxel, y la etiqueta de cada píxel es la clase de mayor puntuación. El resultado se colorea con la paleta de PASCAL VOC y se mezcla con la foto.

### Compilar y ejecutar

```bash
pip install --user --break-system-packages torch torchvision onnxscript   # una sola vez
cmake --build vision_examples/build --target 18_03_semantic_segmentation   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_03_semantic_segmentation                          # football_player.png
./18_03_semantic_segmentation ../../data/pedestrians.avi     # un vídeo, fotograma a fotograma
./18_03_semantic_segmentation mi_foto.jpg              # cualquier imagen
```

Como en [18_02](#18_02), el modelo se exporta en local: la primera compilación ejecuta `export_model.py`, que descarga de `torchvision` los pesos de DeepLabV3-MobileNetV3, los exporta a `data/models/deeplabv3/deeplabv3_mobilenetv3.onnx` con la entrada fija de 384 × 384 y escribe `voc.names`. Necesita red y los paquetes de la primera línea. La exportación se ha probado con torch 2.3.1 y 2.14. Desde torch 2.5, `torch.onnx.export` acepta el argumento `dynamo`, y desde la 2.9 el exportador dynamo es el predeterminado; siempre que el argumento existe, el guion pide el exportador clásico, porque el de dynamo produce un grafo que el importador ONNX de OpenCV no sabe leer.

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

`makeBlob` prepara la entrada con `cv::dnn::blobFromImage` (firma en [18_01](#18_01)):

```cpp
cv::Mat blob = cv::dnn::blobFromImage(frame, 1.0 / 255.0, cv::Size(384, 384),
                                      MEAN * 255.0, true, false);
for (int c = 0; c < 3; ++c) {          // la división por la desviación típica
  cv::Mat plane(384, 384, CV_32F, blob.ptr<float>(0, c));
  plane /= STD[c];
}
```

- `blobFromImage` calcula `scalefactor · (píxel − mean)`, lo que cubre el `1/255` y la resta de la media de ImageNet (multiplicada por 255 porque se resta antes de escalar), pero no tiene desviación típica por canal.
- Los modelos de `torchvision` se entrenaron con la normalización de ImageNet, así que esa división se hace a mano sobre los tres planos del tensor, que en la disposición NCHW son tres bloques de 384 × 384 valores seguidos. Olvidarla no da ningún error: devuelve máscaras sin sentido.

`net.forward()` devuelve un volumen de 1 × 21 × 384 × 384, una puntuación por clase y por píxel. `argmaxPerPixel` lo convierte en una imagen de etiquetas sin recorrer los píxeles uno a uno: parte del canal 0 como mejor puntuación y, para cada uno de los otros 20, marca con `cv::compare` dónde lo supera, copia ahí su puntuación y escribe su número de clase. Son 21 pasadas sobre la imagen.

El mapa de etiquetas se devuelve al tamaño de la imagen con `cv::resize` e interpolación `cv::INTER_NEAREST`, la única admisible con etiquetas: interpolar linealmente entre la clase 7 y la 15 inventaría la 11, que no tiene nada que ver con ninguna de las dos. Después, cada etiqueta se cambia por su color de la paleta de PASCAL VOC, que `vocPalette` genera como la define el conjunto de datos, intercalando los bits del número de clase, y `cv::addWeighted` mezcla la máscara (peso 0,55) con la foto.

### Para probar

1. Quita la división por la desviación típica. ¿Qué le pasa a la máscara, y por qué el programa no da ningún error?
2. Ejecútalo sobre `pedestrians.avi`. ¿Cuánto tarda el primer fotograma frente a los siguientes?
3. Cambia `cv::INTER_NEAREST` por `cv::INTER_LINEAR` al reescalar las etiquetas. ¿Qué clases aparecen en los bordes de las personas?
4. Cuenta las componentes conexas de la máscara de `person` con `cv::connectedComponents`. ¿Cuántas salen en `football_player.png`, y bastaría eso para contar personas?

<a id="18_04"></a>
## 18_04 · Profundidad monocular con MiDaS

Código: [`18_04_monocular_depth`](../../18_deep_learning/18_04_monocular_depth/main.cpp)

Ejecuta MiDaS v2.1 *small*, una red entrenada para adivinar la profundidad a partir de una sola imagen, sobre la imagen izquierda del par Aloe de Middlebury, y compara su respuesta con la disparidad medida para ese par, la misma referencia con la que el capítulo 15 evalúa los algoritmos estéreo.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 18_04_monocular_depth   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./18_04_monocular_depth                          # Aloe a media resolución, como en el libro
./18_04_monocular_depth --scale=1                # a resolución completa
./18_04_monocular_depth football_player.png --gt=         # cualquier imagen, sin referencia
```

La primera compilación descarga unos 66 MB: el modelo en ONNX que publican sus autores en `github.com/isl-org/MiDaS` (versión v2_1), con licencia MIT. Nada se exporta en local, así que el fichero es el mismo en todas las máquinas, y se carga con OpenCV 4.6 y posteriores. Si la compilación no tuvo red, ejecuta `bash download_model.sh` en la carpeta del ejemplo.

Opciones: `--gt`, la disparidad medida (8 bits, 0 donde no se conoce), vacía para no comparar, y `--scale`, el factor que se aplica a la imagen y a la disparidad (0,5 por defecto). Se abre una ventana, *Monocular depth (MiDaS)*, con la imagen y la salida de la red arriba y, si hay referencia, la disparidad medida, la salida ajustada y el error abajo. Cualquier tecla la cierra.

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

OpenCV 4.6 añade antes de cada fichero una línea `[ WARN ] ... findFile` que dice dónde lo ha encontrado. No es un error. Los 40 ms son de una CPU de sobremesa desocupada: con la máquina ocupada, el mismo programa ha dado entre 101 y 127 ms. El tiempo se mide en la segunda pasada, porque la primera incluye la preparación de la red.

- **La salida no tiene unidades.** Es una profundidad inversa relativa: mayor significa más cerca, y la disparidad verdadera es `s · salida + t` para unos `s` y `t` que la imagen no puede decir. Una foto de una maqueta y una de un edificio pueden ser iguales.
- **El ajuste hace trampa a propósito.** `s` y `t` se ajustan contra la propia referencia, cosa que un sistema real no puede hacer. Aun así, el error es varias veces el del emparejador estéreo del capítulo 15 (1,02 px a este tamaño). A cambio, la red responde en *todos* los píxeles, también en los que no tienen textura.
- **El error se mide en píxeles de disparidad, que crecen con la imagen.** Con `--scale=1` (1282 × 1110) el ajuste da un error medio de 15,95 px y una mediana de 11,15 px, y el 81,7 % de los píxeles pasa de 3 px.
- En el panel de error, mira dónde se concentra: hojas finas, discontinuidades de profundidad y el fondo detrás de la planta.

### Cómo funciona

El modelo se carga con `cv::dnn::readNetFromONNX` (firma en [18_02](#18_02)) dentro de un `try`, porque lanza una excepción si el fichero no está, y el ejemplo responde explicando cómo descargarlo.

- `makeBlob` hace a mano la normalización que espera MiDaS (RGB, [0, 1], media y desviación típica de ImageNet), porque `blobFromImage` no tiene desviación típica por canal: pasa a RGB, escala a [0, 1], reescala a 256 × 256 con interpolación bicúbica, resta la media y divide por la desviación típica, y solo entonces empaqueta en NCHW con `blobFromImage`. Es la misma preparación que [18_03](#18_03), en otro orden.
- `net.forward()` devuelve un mapa de 1 × 256 × 256, que se reescala al tamaño de la imagen.
- La disparidad medida se reduce con `cv::INTER_NEAREST`, para no inventar valores junto a los píxeles desconocidos (0), y se multiplica por la escala, porque la disparidad crece con el tamaño de la imagen.
- `fitScaleShift` resuelve las ecuaciones normales de 2 × 2 de la recta de mínimos cuadrados `referencia ≈ s · predicción + t`, solo sobre los píxeles con referencia.

### Para probar

1. Ejecútalo sobre `football_player.png` o sobre una foto tuya con `--gt=`. ¿Es correcto el orden de las profundidades (qué está delante de qué)? ¿Dónde falla?
2. Ajusta solo `s` (sin desplazamiento) y compara el error. ¿Por qué importa el desplazamiento?
3. En lugar de la referencia completa, ajusta `s` y `t` con solo 20 píxeles suyos elegidos al azar, como si vinieran de un sensor disperso (un LiDAR). ¿Cuánto empeora?
4. Mide también el primer `forward()`, el que el código descarta. ¿Cuánto más tarda que el segundo, y pagaría ese coste cada fotograma de un vídeo?

---

[Índice de guiones](README.md) · [English version](../en/18_deep_learning.md)
