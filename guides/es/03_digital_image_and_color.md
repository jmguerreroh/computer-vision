<!-- source_digest: dbe6efa4fead -->
# Capítulo 3 · La imagen digital y el color

[English version](../en/03_digital_image_and_color.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 3 del libro. Cada apartado corresponde a un ejemplo del directorio [`03_digital_image_and_color`](../../03_digital_image_and_color/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [03_01](#03_01) | Lee una imagen, escribe su tamaño y su tipo y la muestra en una ventana | *`cv::Mat`: la estructura de datos de imagen* |
| [03_02](#03_02) | Convierte una imagen a gris, HSV, L\*a\*b\* y YCrCb y muestra los canales de HSV | *Espacios de color* |
| [03_03](#03_03) | Demuestra que `=` comparte los píxeles, que `clone()` los copia y que una ROI es una vista | *Gestión de memoria y regiones de interés* |
| [03_04](#03_04) | Lee píxeles con `at<>`, con `cv::split` y con punteros de fila, y cronometra un recorrido completo | *Acceso a píxeles* |
| [03_05](#03_05) | Lee un vídeo o la cámara fotograma a fotograma, lo pasa a HSV y lo guarda | *Ejemplos* |

<a id="03_01"></a>
## 03_01 · Lectura y visualización

Código: [`03_01_read_image`](../../03_digital_image_and_color/03_01_read_image/main.cpp)

Lee una imagen del disco, comprueba que se ha leído bien, escribe en la consola su tamaño, su número de canales y su tipo, y la muestra en una ventana hasta que se pulsa una tecla. Es el esqueleto que repiten casi todos los ejemplos del libro.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 03_01_read_image   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./03_01_read_image                  # starry_night.png
./03_01_read_image mi_foto.jpg      # cualquier imagen
./03_01_read_image --help           # los argumentos que admite
```

Se abre una sola ventana, *Original Image - BGR*, con la imagen reducida a 800 píxeles en el lado mayor. Cualquier tecla la cierra y termina el programa.

### Qué mirar

```
Image loaded successfully:
  - Dimensions: 1405 x 1120 pixels
  - Channels: 3 (BGR)
  - Data type: CV_8UC3

Press any key to close the window...
```

- **El ancho va antes que el alto.** `1405 x 1120` son `cols x rows`, el orden (x, y) de la imagen. El acceso a un píxel, en cambio, pide primero la fila, como se ve en [03_04](#03_04).
- **`CV_8UC3` se lee como dice el libro**: 8 bits por canal, enteros sin signo (`U`) y tres canales, en orden B, G, R. Lo escribe `cv::typeToString`, que traduce a texto la constante numérica de `image.type()`.
- **Un fichero que no existe no hace fallar a `cv::imread`.** Con `./03_01_read_image no_existe.png` la lectura devuelve una imagen vacía, OpenCV avisa en la consola y es el propio programa el que detecta el error y sale:

  ```
  [ WARN:0@0.000] global ./modules/core/src/utils/samples.cpp (61) findFile cv::samples::findFile('no_existe.png') => ''
  [ WARN:0@0.002] global ./modules/imgcodecs/src/loadsave.cpp (239) findDecoder imread_(''): can't open/read file: check file path/integrity
  Error: Could not load image from: no_existe.png
  Please verify the file exists and the path is correct.
  ```

### Cómo funciona

La lectura es una sola llamada:

```cpp
cv::Mat cv::imread(const cv::String & filename, int flags = cv::IMREAD_COLOR);
```

- `filename`: ruta al fichero. Si no existe o el formato no es válido, `cv::imread` no lanza ninguna excepción: devuelve un `cv::Mat` vacío. Por eso hay que comprobar `image.empty()` antes de usar la imagen. El ejemplo pasa la ruta por `cv::samples::findFile`, que la busca a partir del directorio de trabajo y, si no la encuentra, devuelve una cadena vacía (la primera línea del aviso anterior).
- `flags`: el modo de lectura. `cv::IMREAD_COLOR` (el valor por defecto) devuelve siempre tres canales BGR, aunque el fichero esté en gris. `cv::IMREAD_GRAYSCALE` devuelve un solo canal, y `cv::IMREAD_UNCHANGED` conserva lo que haya en el fichero, incluido el canal alfa.

Para mostrarla hacen falta dos llamadas, que en OpenCV van siempre juntas:

```cpp
void cv::imshow(const cv::String & winname, cv::InputArray mat);
int cv::waitKey(int delay = 0);
```

- `winname`: nombre de la ventana, que hace además de identificador. Dos llamadas con el mismo nombre dibujan en la misma ventana, y con nombres distintos se abren dos.
- `mat`: la imagen. Se interpreta según su tipo, y ahí hay una trampa: si es de coma flotante, OpenCV multiplica los valores por 255 dando por hecho que están en [0, 1], de modo que una imagen `CV_32F` con valores de 0 a 255 se ve completamente blanca. Por eso los resultados en coma flotante se normalizan antes de mostrarlos.
- `delay`: los milisegundos que se espera a que se pulse una tecla. Con 0, la espera es indefinida.
- `cv::waitKey` devuelve el código de la tecla pulsada, o −1 si se agota el plazo sin pulsar ninguna. De ahí sale la forma habitual de cerrar un bucle de vídeo, `if (cv::waitKey(30) == 27) break;`, donde 27 es la tecla Esc ([03_05](#03_05)).

`cv::imshow` solo deja la imagen preparada: es `cv::waitKey` la que atiende los eventos de la interfaz gráfica y hace que la ventana se pinte. Un programa que llame a `cv::imshow` y termine sin pasar por `cv::waitKey` no muestra ninguna ventana, y no da ningún error que lo delate.

La ventana no recibe la imagen original, sino la copia reducida de `fitToScreen`, porque una imagen de 1405 píxeles de ancho no cabe con holgura en una pantalla normal. Las cifras de la consola son las de la imagen a tamaño completo.

### Para probar

1. Cambia `cv::IMREAD_COLOR` por `cv::IMREAD_GRAYSCALE`. ¿Qué escribe ahora en `Channels` y en `Data type`? ¿Sigue siendo cierto el rótulo `(BGR)` que el programa escribe al lado?
2. Lee una PNG con transparencia con `cv::IMREAD_UNCHANGED`. ¿Cuántos canales tiene, y qué tipo escribe `cv::typeToString`?
3. Quita el `cv::waitKey(0)` del final. ¿Llega a verse la ventana?
4. Convierte la imagen a `CV_32F` con `image.convertTo(f, CV_32F)` y muestra `f`. ¿Qué se ve? ¿Y si pasas un factor de escala `1.0 / 255`?

<a id="03_02"></a>
## 03_02 · Conversión de espacios de color

Código: [`03_02_color_spaces`](../../03_digital_image_and_color/03_02_color_spaces/main.cpp)

Convierte una imagen en color a gris, HSV, L\*a\*b\* y YCrCb, es decir, recorre en código los espacios de color del capítulo. Muestra cada conversión tal cual, después los tres canales de HSV por separado y, por último, la imagen reconstruida al convertir HSV de vuelta a BGR.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 03_02_color_spaces   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./03_02_color_spaces                 # color_wheel_rgb.png
./03_02_color_spaces mi_foto.jpg     # cualquier imagen en color
```

Se abren nueve ventanas: *Original (BGR)*, *Grayscale*, *HSV*, *LAB*, *YCrCb*, *HSV - Hue*, *HSV - Saturation*, *HSV - Value* y *BGR (converted back from HSV)*. Este ejemplo no reduce las imágenes para la pantalla: `color_wheel_rgb.png` mide 972 × 972, pero una fotografía grande abre nueve ventanas a tamaño completo. Cualquier tecla las cierra todas.

### Qué mirar

```
Image loaded: 972x972 pixels
Original color space: BGR (3 channels)

Displaying:
  - Original BGR image
  - Grayscale conversion
  - HSV color space (+ individual H, S, V channels)
  - LAB color space
  - YCrCb color space
  - BGR reconstructed from HSV

Press any key to exit...
```

La consola solo enumera las ventanas: lo que hay que mirar está en ellas. `color_wheel_rgb.png` es la rueda de color de las figuras del capítulo: doce sectores, uno por matiz, y cinco anillos que pierden saturación hacia el centro, sobre fondo blanco. Los valores que siguen se han comprobado aparte, leyendo la imagen y convirtiéndola igual que el programa.

- **La ventana *HSV* no enseña colores HSV.** `cv::imshow` interpreta siempre tres canales como B, G, R, así que pinta H como azul, S como verde y V como rojo. El fondo blanco, por ejemplo, vale H = 0, S = 0 y V = 255, y por eso sale de color rojo puro. Lo mismo vale para *LAB* y *YCrCb*.
- **El matiz es un ángulo, no un brillo.** En *HSV - Hue* el rojo vale 0, el amarillo 30, el verde 60, el cian 90, el azul 120 y el magenta 150: OpenCV guarda el ángulo dividido por 2 para que quepa en 8 bits, y ningún píxel pasa de 179. Los doce sectores van de 15 en 15, y el salto está junto al rojo, entre 165 y 0: son colores vecinos con matices muy alejados. Los cinco anillos de un sector tienen el mismo matiz. El fondo blanco sale negro, como el rojo, porque sin saturación el matiz no está definido y OpenCV le pone 0.
- **Los anillos son saturación.** En *HSV - Saturation* valen, de fuera adentro, 255, 204, 153, 102 y 51, y el fondo, 0. *HSV - Value* sale blanca entera: V es el mayor de los tres canales, y en toda la rueda, también en el fondo, alguno vale 255.
- **En gris, el verde es mucho más claro que el azul.** Con los pesos de BT.601 el rojo puro del anillo exterior da 76, el verde 150 y el azul 29: el gris no es la media de los tres canales, sino una suma ponderada que imita la sensibilidad del ojo.
- **La vuelta desde HSV no es exacta.** *BGR (converted back from HSV)* parece idéntica a la original, pero con `color_wheel_rgb.png` un 50 % de los píxeles cambia, aunque solo en un nivel. Al guardar el matiz con pasos de 2 grados y redondear cada canal a 8 bits se pierde información.

### Cómo funciona

Todo el trabajo lo hace una sola función:

```cpp
void cv::cvtColor(cv::InputArray src, cv::OutputArray dst,
                  int code, int dstCn = 0);
```

- `src`, `dst`: la imagen de entrada y la de salida. Pueden ser el mismo `cv::Mat`, pero el número de canales de la salida lo fija el código, no la entrada.
- `code`: la conversión. El ejemplo usa `cv::COLOR_BGR2GRAY` (ponderación BT.601), `cv::COLOR_BGR2HSV` (H en [0, 180) para que quepa en 8 bits), `cv::COLOR_BGR2Lab` (también reescalado, como se explica abajo), `cv::COLOR_BGR2YCrCb` y, para volver, `cv::COLOR_HSV2BGR`. Otro código frecuente es `cv::COLOR_BGR2RGB`, que se limita a intercambiar los canales B y R.
- `dstCn`: número de canales de salida. Con 0, el valor por defecto, se deduce del código.

En 8 bits, L\*a\*b\* no sale con los valores de su definición, en la que L\* va de 0 a 100 y a\* y b\* pueden ser negativos: OpenCV guarda L\* multiplicado por 255/100, y a\* y b\* con 128 sumado. El blanco es, por tanto, (255, 128, 128), y un píxel no tiene color cuando sus dos últimos canales valen 128, no 0.

Como `cv::imshow` no sabe en qué espacio está la imagen que recibe, para inspeccionar un espacio hay que separar sus canales con `cv::split` y mostrarlos uno a uno, cada uno como una imagen en gris, o convertirlo de vuelta a BGR:

```cpp
std::vector<cv::Mat> hsv_channels;
cv::split(hsv, hsv_channels);                        // [0] = H, [1] = S, [2] = V
cv::cvtColor(hsv, bgr_from_hsv, cv::COLOR_HSV2BGR);
```

### Para probar

1. Separa y muestra los canales de L\*a\*b\* y de YCrCb, igual que se hace con HSV. ¿Qué canal de cada uno se parece a la ventana *Grayscale*?
2. Ejecútalo con `./03_02_color_spaces ../../data/rgb_circles.png`, tres círculos rojo, verde y azul puros que se solapan. ¿Qué matiz tienen las zonas donde se solapan dos, y por qué la del centro, donde coinciden los tres, sale en *HSV - Hue* igual que el círculo rojo?
3. Cambia `cv::COLOR_BGR2HSV` por `cv::COLOR_BGR2HSV_FULL` (y la vuelta por `cv::COLOR_HSV2BGR_FULL`). ¿Qué cambia en la ventana del matiz?
4. Convierte con `cv::COLOR_RGB2HSV` en lugar de `cv::COLOR_BGR2HSV`, como si la imagen estuviera en RGB. ¿Qué matiz recibe ahora el sector rojo?
5. Ejecútalo sobre `../../data/test_chart.png`, la carta de prueba del libro, y mira canal a canal la rueda HSV (fila 1, columna 3 de la carta) y la carta de color (fila 2, columna 3). ¿En qué canal se separan los cuatro tonos de piel de la tercera fila de la carta de color, y en cuál se confunden con los grises de la última?

<a id="03_03"></a>
## 03_03 · Copia superficial y ROI

Código: [`03_03_mat_copy_roi`](../../03_digital_image_and_color/03_03_mat_copy_roi/main.cpp)

Demuestra de forma visual las reglas de memoria de `cv::Mat`. Dibuja un círculo rojo sobre una copia hecha con `=` y otro verde sobre una hecha con `clone()`, y comprueba cuál de los dos llega a la imagen original. Después pasa a gris una región de interés central y muestra que el cambio aparece en la imagen padre.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 03_03_mat_copy_roi   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./03_03_mat_copy_roi                 # starry_night.png
./03_03_mat_copy_roi mi_foto.jpg     # cualquier imagen en color
```

Se abren cinco ventanas numeradas, en el orden en que el programa las rellena. Cualquier tecla las cierra.

### Qué mirar

```
Part 1: 'shared = original' copies the header, not the pixels.
        Drawing on 'shared' ALSO modified 'original' (see window).

Part 2: clone()/copyTo() duplicate the pixels.
        The green circle exists only in the clone.

Part 3: an ROI is a window into the parent's pixels.
        Desaturating the ROI modified the center of the original.

Memory layout:
  original.isContinuous(): true
  roi.isContinuous():      false
```

- **El círculo rojo está en la original** (ventana 1), aunque se dibujó sobre `shared`. Las dos variables apuntan a los mismos píxeles.
- **El clon tiene los dos círculos** (ventana 2) y la original solo el rojo (ventana 3). `clone()` copia la imagen tal como está en ese momento, con el círculo rojo ya dibujado, y lo que se pinta después sobre el clon ya no vuelve a la original.
- **El centro de la original sale en gris** (ventana 4), aunque la conversión se hizo sobre `roi`. El recorte de la ventana 5 también está en gris: se clonó después de la conversión.
- **La imagen es continua y la ROI no.** Cada fila de la ROI ocupa la mitad central de una fila de la imagen padre, así que entre el final de una fila de la ROI y el principio de la siguiente hay píxeles que no son suyos.

### Cómo funciona

`shared = original` copia solo el encabezado (tamaño, tipo, puntero a los píxeles y contador de referencias). `clone()` reserva memoria nueva y copia todos los píxeles, y `copyTo()` hace lo mismo, pero reutiliza la memoria del destino si ya tiene el tamaño y el tipo adecuados.

La región de interés se obtiene indexando la imagen con un rectángulo:

```cpp
cv::Mat cv::Mat::operator()(const cv::Rect & roi) const;
```

- `roi`: el rectángulo `cv::Rect(x, y, ancho, alto)`, esquina superior izquierda y tamaño. El ejemplo toma el centro de la imagen: `cv::Rect(cols / 4, rows / 4, cols / 2, rows / 2)`.
- Devuelve una vista que comparte los píxeles de la imagen padre: procesarla modifica la imagen en el sitio. `original(roi_rect).clone()` da una copia independiente.

Para escribir en la ROI, el ejemplo la convierte a gris y la vuelve a convertir a BGR sobre ella misma:

```cpp
cv::cvtColor(roi, gray_roi, cv::COLOR_BGR2GRAY);
cv::cvtColor(gray_roi, roi, cv::COLOR_GRAY2BGR);  // escribe dentro de la ROI
```

La segunda llamada funciona porque `roi` ya tiene el tamaño y el tipo que pide la salida (tres canales de 8 bits), así que OpenCV escribe en su memoria, que es la de la imagen padre. Si la salida necesitara otro tamaño u otro tipo, OpenCV reservaría memoria nueva para `roi` y el enlace con la imagen padre se perdería sin aviso.

### Para probar

1. Convierte la ROI a gris sobre sí misma, `cv::cvtColor(roi, roi, cv::COLOR_BGR2GRAY)`, en lugar de los dos pasos del ejemplo. ¿Cambia ahora el centro de la original? ¿Por qué?
2. Dibuja un círculo sobre `independent2`, la copia hecha con `copyTo()`. ¿Llega a la original?
3. Escribe `original.step`, `roi.step` y `roi.cols * roi.elemSize()`. ¿Cuál de las dos primeras coincide con la tercera, y qué tiene que ver con `isContinuous()`?
4. Toma una ROI de filas completas, `cv::Rect(0, rows / 4, cols, rows / 2)`. ¿Es continua?

<a id="03_04"></a>
## 03_04 · Acceso a píxeles

Código: [`03_04_pixel_access`](../../03_digital_image_and_color/03_04_pixel_access/main.cpp)

Lee los primeros píxeles de una imagen de dos formas, con `at<cv::Vec3b>` y separando antes los canales con `cv::split`, muestra cada canal como una imagen en gris y vuelve a juntarlos con `cv::merge`. Por último suma todos los píxeles de la imagen con `at<>` y con punteros de fila (`ptr<>`) y cronometra los dos recorridos.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 03_04_pixel_access   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./03_04_pixel_access                 # starry_night.png
./03_04_pixel_access mi_foto.jpg     # cualquier imagen en color
```

Se abren cinco ventanas: la imagen (*Pixel Demo*), sus tres canales (*Blue Channel*, *Green Channel*, *Red Channel*) y la imagen recompuesta (*Reconstructed Image*). Cualquier tecla las cierra.

### Qué mirar

```
Image loaded: 1405x1120 pixels
Channels: 3 (BGR format)

--- Method 1: Direct access with Vec3b ---
First 5 pixels (B G R):
  Pixel[0,0]: 68 42 29
  Pixel[1,0]: 91 52 35
  Pixel[2,0]: 64 46 35
  Pixel[3,0]: 53 24 19
  Pixel[4,0]: 58 28 20

--- Method 2: Split channels ---
Image split into 3 channels
First 5 pixels (B G R) from split channels:
  Pixel[0,0]: 68 42 29
  ...

--- Method 3: at<> vs ptr<> timing (full image sum) ---
  at<Vec3b>: 1.33577 ms
  ptr<Vec3b>: 1.28905 ms
  Same result? yes
  Rule of thumb: with -O2 both cost almost the same, so choose the
                 clearer one; without optimization, ptr<> is faster.
```

- **El rótulo escribe (x, y), pero la llamada es `at(y, x)`.** Los cinco primeros píxeles son los de la primera fila, de la columna 0 a la 4.
- **El primer número es el azul.** `68 42 29` es un azul oscuro, el del cielo de la esquina superior izquierda del cuadro. Los dos métodos dan los mismos valores, porque `channels[0]` es el canal B.
- **Con esta compilación, `at<>` y `ptr<>` tardan casi lo mismo.** En cuatro ejecuciones más los dos tiempos quedaron entre 0,69 y 0,81 ms, con diferencias de pocas centésimas y no siempre a favor de `ptr<>`. Los ejemplos se compilan con `-O2`: el compilador puede sacar del bucle interior el cálculo de la fila, y las comprobaciones de `at<>` solo existen en las compilaciones de depuración. Los tiempos cambian de una ejecución a otra, y la suma coincide siempre (`Same result? yes`).

### Cómo funciona

```cpp
_Tp & cv::Mat::at<_Tp>(int row, int col);
_Tp * cv::Mat::ptr<_Tp>(int row);
```

- `row`, `col`: las coordenadas del píxel, en el orden (y, x) de una matriz. `ptr<>` recibe solo la fila y devuelve un puntero a su primer píxel.
- `_Tp`: el tipo del elemento, que debe coincidir con el de la imagen: `uchar` en gris, `cv::Vec3b` en BGR de 8 bits. OpenCV no convierte: con el tipo equivocado lee bytes que no corresponden al píxel.

`at<>` calcula la dirección del píxel en cada llamada, a partir de la fila, la columna y el paso entre filas. `ptr<>` la calcula una vez por fila, y el bucle interior avanza sobre memoria contigua. El ejemplo recorre la imagen entera de las dos formas, suma los tres canales de cada píxel en un entero de 64 bits y mide cada recorrido con `std::chrono::high_resolution_clock`.

`cv::split` separa una imagen de varios canales en un vector de imágenes de un canal (`channels[0]` = B, `[1]` = G, `[2]` = R), y `cv::merge` hace lo contrario. En las ventanas de los canales, cuanto más claro está un píxel, más cantidad tiene de ese color.

### Para probar

1. Compila el ejemplo sin optimizar, `make CXXFLAGS="-std=c++17 -O0"` en su carpeta, y vuelve a ejecutarlo. ¿Cambia la diferencia entre `at<>` y `ptr<>`?
2. Añade un tercer cronómetro alrededor de `cv::sum(image)`. ¿Cuánto tarda frente a los dos bucles, y da la misma suma?
3. Pon a cero `channels[2]` antes de `cv::merge`. ¿De qué color queda el cielo, y de qué color las estrellas?
4. Cambia `at<cv::Vec3b>` por `at<uchar>` en el primer método, sin tocar nada más. ¿Qué valores escribe ahora para los cinco píxeles?

<a id="03_05"></a>
## 03_05 · Captura y procesado de vídeo

Código: [`03_05_video_capture`](../../03_digital_image_and_color/03_05_video_capture/main.cpp)

Abre un fichero de vídeo o la cámara y procesa los fotogramas en un bucle: leer, convertir a HSV, mostrar y guardar. Es el esqueleto de casi cualquier aplicación en tiempo real.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 03_05_video_capture   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./03_05_video_capture ../../data/pedestrians.avi      # un fichero de vídeo
./03_05_video_capture                           # la primera cámara (índice 0)
```

A diferencia de los ejemplos anteriores, la ruta no pasa por `cv::samples::findFile`: se abre tal cual, relativa al directorio desde el que se lanza el programa. Sin argumento abre la cámara, y si no hay ninguna escribe `Error: Could not open video source` y termina.

Se abren dos ventanas, *Original* y *HSV*. La tecla `q` (o Esc) termina, y `s` guarda el fotograma actual, sin procesar, como `frame_N.jpg`. El programa escribe además los fotogramas HSV en `output.avi`. Los ficheros se crean en el directorio desde el que se lanza, y `output.avi` se sobrescribe en cada ejecución (con `pedestrians.avi` completo ocupa unos 75 MB).

### Qué mirar

```
Opening video file: ../../data/pedestrians.avi
Video properties:
  Resolution: 768x576
  FPS: 10

Press 'q' to quit, 's' to save current frame
End of video stream
Total frames processed: 795
```

- **El ritmo lo marca `cv::waitKey`.** A 10 fotogramas por segundo, el bucle espera 100 ms en cada vuelta, además de lo que tarde en procesar el fotograma, así que los 795 fotogramas duran unos 80 s.
- **El final del vídeo es un fotograma vacío.** La lectura no falla al llegar al final: devuelve un `cv::Mat` vacío, y el programa escribe `End of video stream`. Con la cámara, ese final no llega nunca, y hay que salir con `q`, que escribe `User requested exit`.
- **`output.avi` está en falso color.** El códec da por hecho que los tres canales son B, G y R, así que el vídeo guardado se ve igual que la ventana *HSV*, y no como el original (lo mismo que en [03_02](#03_02)).

### Cómo funciona

La clase clave es `cv::VideoCapture`, que abre igual una cámara que un fichero:

```cpp
cv::VideoCapture cap;
cap.open(0);              // cámara por índice (0 = la primera)
cap.open("video.mp4");    // ... o un fichero de vídeo
cap >> frame;             // siguiente fotograma, como cap.read(frame)
```

- El argumento de `open` es el índice de la cámara o la ruta del fichero. `cap.isOpened()` dice si se ha podido abrir.
- `cap.get(cv::CAP_PROP_FRAME_WIDTH)`, `cv::CAP_PROP_FRAME_HEIGHT` y `cv::CAP_PROP_FPS` dan el tamaño y la frecuencia. Algunas cámaras declaran 0 fotogramas por segundo, y el ejemplo pone entonces 30 para no dividir por cero.
- Cada `cap >> frame` deja el siguiente fotograma en `frame`. Un `frame` vacío marca el final del flujo.

El vídeo de salida se abre una vez, antes del bucle:

```cpp
cv::VideoWriter::VideoWriter(const cv::String & filename, int fourcc, double fps,
                             cv::Size frameSize, bool isColor = true);
```

- `filename`: el fichero de salida, aquí `output.avi`.
- `fourcc`: el códec, como cuatro caracteres. Aquí, `cv::VideoWriter::fourcc('M', 'J', 'P', 'G')`, Motion JPEG, en el que cada fotograma es un JPEG independiente.
- `fps`, `frameSize`: la frecuencia y el tamaño del vídeo, los mismos que los de la entrada.
- `isColor`: si los fotogramas tienen tres canales (por defecto) o uno.

En cada vuelta, `cv::waitKey(std::max(1, 1000 / static_cast<int>(fps)))` espera lo que dura un fotograma y devuelve la tecla pulsada, si la hay. La división es entera, y por encima de 1000 fotogramas por segundo da 0: sin el mínimo de 1 ms, `cv::waitKey(0)` se quedaría esperando una tecla en cada fotograma.

### Para probar

1. Guarda `frame` en lugar de `hsv` en `output.avi`. ¿Se ve ahora el vídeo original?
2. Ejecútalo con `../../data/pedestrians.avi`. ¿Qué frecuencia declara, y cuántos milisegundos espera `cv::waitKey` en cada vuelta?
3. Cambia la espera por `cv::waitKey(1)`. ¿A qué velocidad se reproduce ahora el vídeo, y de qué depende?
4. Guarda el vídeo en gris: convierte cada fotograma con `cv::COLOR_BGR2GRAY` y abre el `cv::VideoWriter` con `isColor = false`. ¿Qué ocurre si dejas `isColor` a `true`?

---

[Índice de guías](README.md) · [English version](../en/03_digital_image_and_color.md)
