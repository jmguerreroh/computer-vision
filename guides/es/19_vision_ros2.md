# Capítulo 19 · Visión en ROS 2

[English version](../en/19_vision_ros2.md) · [Índice de guiones](README.md)

Guion de prácticas del capítulo 19 del libro. Cada apartado corresponde a un paquete del directorio [`19_vision_ros2`](../../19_vision_ros2/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. A diferencia del resto de capítulos, aquí no hay programas sueltos, sino paquetes de ROS 2: se construyen con `colcon`, no con CMake, y se arrancan con `ros2 run` o `ros2 launch`, como explica el [README principal](../../README.md#ros-2-examples-chapter-19). Los comandos se escriben desde la raíz del repositorio.

| Paquete | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [opencv_demo](#opencv_demo) | Pasa cada imagen de ROS a `cv::Mat` con `cv_bridge`, la convierte a gris y la vuelve a publicar | *Ejemplo completo: un nodo de procesamiento de imagen* |
| [transport_demo](#transport_demo) | El mismo nodo con `image_transport`: un publicador y un tópico por cada formato | *Publicador y suscriptor* (image_transport) |
| [sync_demo](#sync_demo) | Empareja dos cámaras con `message_filters` y las procesa en un solo *callback* | *Ejemplo completo: sincronizar un par estéreo* |
| [pcl_demo](#pcl_demo) | Pasa una `PointCloud2` a `pcl::PointCloud` y de vuelta, con el hueco para un algoritmo de PCL | *De PointCloud2 a pcl::PointCloud* |
| [launch_demo](#launch_demo) | Encadena los nodos de `depth_image_proc` que producen la nube que consume `pcl_demo` | *Combinar nodos con un fichero de lanzamiento* |
| [slam_demo](#slam_demo) | Mapea un robot simulado con StrataSLAM y compara qué ayuda a la cámara: nada, las ruedas o un EKF | *Localización, mapeado y fusión de sensores* |

**Antes de empezar.** Los paquetes se construyen todos a la vez, o uno a uno con `--packages-select`, y en cada terminal que vaya a ejecutar un nodo hay que cargar antes el espacio de trabajo:

```bash
rosdep install --from-paths 19_vision_ros2 --ignore-src -r -y
colcon build --base-paths 19_vision_ros2 --symlink-install
source install/setup.bash
```

`--base-paths` impide que `colcon` se meta en el resto del repositorio. Todos los nodos funcionan igual contra una cámara real que contra una grabación (`ros2 bag play`). Sin ninguna de las dos, `image_publisher` (`ros-${ROS_DISTRO}-image-publisher`) publica una imagen fija de `data/` en el tópico que se le pida, que es como se obtuvieron las salidas de este guion (ROS 2 Jazzy).

<a name="opencv_demo"></a>
## opencv_demo · El puente con OpenCV

Código: [`opencv_demo`](../../19_vision_ros2/opencv_demo/src/opencv_processing.cpp)

Es el paquete que el libro construye paso a paso. Se suscribe a `/color/image`, convierte cada imagen a `cv::Mat` con `cv_bridge`, la pasa a escala de grises con OpenCV, a resolución completa, y publica el resultado en `/image_processed` con la cabecera de la imagen original. Todo lo que hay entre las dos conversiones es OpenCV corriente, el mismo código de los capítulos anteriores.

### Compilar y ejecutar

```bash
colcon build --base-paths 19_vision_ros2 --packages-select opencv_demo --symlink-install
source install/setup.bash
ros2 run opencv_demo opencv_processing
```

Sin cámara, en otro terminal:

```bash
ros2 run image_publisher image_publisher_node data/fruits.jpg \
    --ros-args -r image_raw:=/color/image -p publish_rate:=10.0
```

El nodo no abre ninguna ventana. El resultado se ve con `ros2 run rqt_image_view rqt_image_view /image_processed`, y el nodo se para con Ctrl+C.

### Qué mirar

```
$ ros2 run opencv_demo opencv_processing
[INFO] [...] [image_processing]: Image processing node initialized

$ ros2 topic echo --once /color/image --field encoding
bgr8
$ ros2 topic echo --once /image_processed --field encoding
mono8
$ ros2 topic echo --once /image_processed --field header
stamp:
  sec: ...
  nanosec: ...
frame_id: camera
$ ros2 topic hz /image_processed
average rate: 10.000
	min: 0.100s max: 0.100s std dev: 0.00020s window: 43
```

- **El nodo se llama `image_processing`.** El ejecutable es `opencv_processing`, pero el nombre del nodo lo fija el constructor (`Node("image_processing")`), y es el que aparece en `ros2 node list` y en cada línea del registro.
- **La cabecera pasa intacta.** El `frame_id` es el de la imagen de entrada (`camera`, el de `image_publisher`) y la marca de tiempo, también: el resultado se puede relacionar con cualquier otro mensaje de esa cámara. Y sale al mismo ritmo que entra, 10 Hz.
- **Una imagen que no es de color hace saltar la excepción.** Al publicar en `/color/image` una imagen de profundidad de 2 × 2 (`encoding: 16UC1`, con `ros2 topic pub`), el *callback* la captura y el nodo sigue vivo:

  ```
  [ERROR] [...] [image_processing]: cv_bridge exception: [16UC1] is not a color format. but [bgr8] is. The conversion does not make sense
  ```

  Con `encoding: 32FC1` dice lo mismo. Con una imagen `rgb8`, en cambio, no pasa nada: `cv_bridge` reordena los canales y el resultado sale en `mono8`.
- **Una QoS incompatible no da ningún error, pero sí un aviso.** El nodo publica en *best effort*. Un suscriptor *reliable* (`ros2 topic echo --qos-reliability reliable /image_processed`) no recibe nada, y los dos extremos lo avisan:

  ```
  [WARN] [...] [image_processing]: New subscription discovered on topic '/image_processed', requesting incompatible QoS. No messages will be sent to it. Last incompatible policy: RELIABILITY_QOS_POLICY
  [WARN] [...] [_ros2cli_...]: New publisher discovered on topic '/image_processed', offering incompatible QoS. No messages will be received from it. Last incompatible policy: RELIABILITY
  ```

### Cómo funciona

El suscriptor y el publicador usan `rclcpp::SensorDataQoS()`, que es *best effort*, como la mayoría de los controladores de cámara. La entrada a OpenCV es una sola llamada:

```cpp
cv_bridge::CvImagePtr cv_bridge::toCvCopy(
    const sensor_msgs::msg::Image::ConstSharedPtr & source,
    const std::string & encoding = std::string());
```

- `source`: el mensaje recibido.
- `encoding`: la codificación que se quiere en el `cv::Mat`. Si no coincide con la del mensaje, `cv_bridge` convierte cuando la conversión tiene sentido (`rgb8` a `bgr8`) y lanza `cv_bridge::Exception` cuando no lo tiene (`16UC1` a `bgr8`). Vacía, la deja como viene.
- Devuelve un puntero a `CvImage`, con la cabecera, la codificación y la imagen (`->image`). `toCvCopy` copia los píxeles, así que la imagen se puede modificar sin tocar el mensaje.

La salida recorre el camino inverso:

```cpp
cv_bridge::CvImage(const std_msgs::msg::Header & header,
                   const std::string & encoding,
                   const cv::Mat & image = cv::Mat());
sensor_msgs::msg::Image::SharedPtr cv_bridge::CvImage::toImageMsg() const;
```

- `header`: la cabecera del mensaje original, que conserva la marca de tiempo y el sistema de referencia.
- `encoding`: la del `cv::Mat` que se entrega, aquí `MONO8`, porque `cv::cvtColor` con `COLOR_BGR2GRAY` deja un solo canal.

### Para probar

1. Pide `MONO8` a `toCvCopy` y quita `cv::cvtColor`. ¿Sigue funcionando con una cámara `bgr8`? ¿Y con una imagen `16UC1`?
2. Pon el suscriptor en `rclcpp::QoS(10).reliable()` y aliméntalo con `image_publisher` y después con un publicador *best effort* (`ros2 topic pub --qos-reliability best_effort ...`). ¿En cuál de los dos casos se ejecuta el *callback*, y qué nodo da el aviso?
3. Publica el resultado con una cabecera nueva (`this->now()`) en lugar de la original. ¿Qué cambia en `ros2 topic echo --field header`, y qué le pasaría a un nodo que tuviera que emparejar esa imagen con la de profundidad?
4. Cambia `toCvCopy` por `toCvShare`. ¿Por qué aquí funciona igual, y qué pasaría si el código modificara `frame` en sitio?

<a name="transport_demo"></a>
## transport_demo · El mismo nodo, con transporte

Código: [`transport_demo`](../../19_vision_ros2/transport_demo/src/transport_processing.cpp)

Repite [opencv_demo](#opencv_demo) cambiando el suscriptor y el publicador por los de `image_transport`. El publicador anuncia `/image_processed` y, junto a él, un subtópico por cada formato que tengan instalado los complementos (*plugins*) de transporte. El suscriptor elige uno de ellos por su nombre, aquí `raw`.

### Compilar y ejecutar

```bash
colcon build --base-paths 19_vision_ros2 --packages-select transport_demo --symlink-install
source install/setup.bash
ros2 run transport_demo transport_processing
```

Con `image_publisher` en otro terminal, como en [opencv_demo](#opencv_demo), se compara lo que pesa cada formato:

```bash
ros2 topic list | grep image_processed
ros2 topic bw /image_processed              # sin comprimir
ros2 topic bw /image_processed/compressed   # JPEG
```

Tampoco abre ventanas: `ros2 run rqt_image_view rqt_image_view --force-discover` deja elegir el subtópico. Ctrl+C lo para.

### Qué mirar

```
[INFO] [...] [transport_processing]: Transport node initialized
[INFO] [...] [transport_processing]: Image received: unwrapping using 'raw' transport.
[INFO] [...] [FFMPEGPublisher]: using libav encoder: libx264
[WARN] [...] [transport_processing]: gop_size not set, defaulting to 10. This may severely affect lag and performance!

$ ros2 topic list | grep image_processed
/image_processed
/image_processed/compressed
/image_processed/compressedDepth
/image_processed/ffmpeg
/image_processed/theora
/image_processed/zstd

$ ros2 topic bw /image_processed
2.22 MB/s from 18 messages
	Message size mean: 0.25 MB min: 0.25 MB max: 0.25 MB
$ ros2 topic bw /image_processed/compressed
631.70 KB/s from 43 messages
	Message size mean: 72.85 KB min: 72.85 KB max: 72.85 KB
$ ros2 topic bw /image_processed/zstd
1.37 MB/s from 37 messages
	Message size mean: 0.18 MB min: 0.18 MB max: 0.18 MB
```

- **Un publicador, seis tópicos.** El nodo solo llama una vez a `advertise`. Cada complemento instalado añade el suyo, de modo que la lista depende de la máquina (`ros2 run image_transport list_transports` dice cuáles hay).
- **El tamaño depende de la escena.** La imagen de salida es la de `fruits.jpg` en gris, 512 × 480 bytes (0,25 MB). JPEG la deja en unos 73 KB, y `zstd`, que no pierde información, solo en 0,18 MB. Una escena con más textura o más ruido daría otras proporciones, y medirlas sobre las propias imágenes es la única forma de decidir. El ritmo (MB/s) varía de una medida a otra, el tamaño del mensaje no.
- **«Image received» no quiere decir que haya llegado una imagen.** La línea se escribe al crear la suscripción, antes de recibir nada, y solo informa del transporte elegido.
- **El aviso de `gop_size` es del complemento `ffmpeg`**, que se crea con el publicador aunque nadie se suscriba a ese subtópico. No es un error del nodo.

### Cómo funciona

`image_transport` necesita un `shared_ptr` al nodo, que todavía no existe dentro del constructor. Por eso el suscriptor y el publicador se crean en `initialize()`, que `main` llama después de construir el nodo. La suscripción (firma de Jazzy):

```cpp
image_transport::Subscriber image_transport::create_subscription(
    rclcpp::Node * node,
    const std::string & base_topic,
    const image_transport::Subscriber::Callback & callback,
    const std::string & transport,
    rmw_qos_profile_t custom_qos = rmw_qos_profile_default,
    rclcpp::SubscriptionOptions options = rclcpp::SubscriptionOptions());
```

- `base_topic`: el tópico base, `/color/image`. El tópico real depende del transporte: con `compressed` sería `/color/image/compressed`.
- `transport`: el formato que se quiere recibir (`raw`, `compressed`...). Si su complemento no está instalado, lanza `TransportLoadException`, que el nodo captura.
- `custom_qos`: aquí `rmw_qos_profile_sensor_data`, *best effort*.

En Lyrical, la API recibe la interfaz del nodo (`*this`) y la QoS como `rclcpp::QoS`. El código elige una u otra según exista la cabecera `image_transport/node_interfaces.hpp`, y compila en las dos sin avisos. El publicador:

```cpp
image_transport::Publisher image_transport::ImageTransport::advertise(
    const std::string & base_topic, uint32_t queue_size, bool latch = false);
```

- `base_topic`: `image_processed`, sin barra, que en el espacio de nombres raíz queda en `/image_processed`. Cada complemento añade debajo su subtópico.
- `queue_size`: 1, la cola del publicador.

El *callback* usa `cv_bridge::toCvShare` en lugar de `toCvCopy`: comparte los píxeles del mensaje sin copiarlos, lo que basta porque `cv::cvtColor` escribe en otra matriz.

### Para probar

1. Pide al suscriptor el transporte `compressed` en lugar de `raw`. ¿A qué tópico se suscribe ahora, y qué tiene que publicar la cámara para que llegue algo?
2. Mide `ros2 topic bw` con una cámara real o con una imagen con mucho ruido. ¿Se mantiene la proporción entre `raw` y `compressed`?
3. Busca con `ros2 param list /transport_processing` los parámetros del complemento `compressed` y baja la calidad JPEG. ¿Cuánto baja el tamaño, y a partir de qué calidad se nota en `rqt_image_view`?
4. Mira el subtópico `compressedDepth`. ¿Qué debería pasar al publicar en él una imagen `mono8`, y para qué tipo de imagen está pensado?

<a name="sync_demo"></a>
## sync_demo · Dos cámaras a la vez

Código: [`sync_demo`](../../19_vision_ros2/sync_demo/src/sync_processing.cpp)

Se suscribe a `/left/image` y a `/right/image` con `message_filters` y una política `ApproximateTime`, que entrega las dos imágenes ya emparejadas por su marca de tiempo en un solo *callback*. El *callback* las muestra en dos ventanas. Es la versión ejecutable del diagrama de sincronización del libro.

### Compilar y ejecutar

```bash
colcon build --base-paths 19_vision_ros2 --packages-select sync_demo --symlink-install
source install/setup.bash
ros2 run sync_demo sync_processing
```

Sin cámaras estéreo, dos `image_publisher` (cada uno en su terminal, con un nombre de nodo distinto) hacen de izquierda y derecha:

```bash
ros2 run image_publisher image_publisher_node data/aloeL.jpg \
    --ros-args -r __node:=left_pub -r image_raw:=/left/image -p publish_rate:=10.0
ros2 run image_publisher image_publisher_node data/aloeR.jpg \
    --ros-args -r __node:=right_pub -r image_raw:=/right/image -p publish_rate:=10.0
```

Las ventanas *Left Image* y *Right Image* se abren con la primera pareja. No responden al teclado (`cv::waitKey(1)` solo refresca): Ctrl+C en el terminal para el nodo y las cierra.

### Qué mirar

```
[INFO] [...] [sync_processing]: Synchronizer node initialized

$ ros2 node info /sync_processing
/sync_processing
  Subscribers:
    /left/image: sensor_msgs/msg/Image
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /right/image: sensor_msgs/msg/Image
...
```

- **La consola no dice nada por pareja.** La prueba de que el sincronizador empareja son las dos ventanas: no se abren hasta que se forma la primera pareja. Si no aparecen, no ha llegado ninguna.
- **Los dos publicadores no comparten reloj.** Cada `image_publisher` sella sus imágenes con su propio temporizador, así que las marcas de tiempo nunca coinciden exactamente. Aun así, las ventanas se abren: `ApproximateTime` empareja las más cercanas.
- **Dos suscripciones, un *callback*.** `ros2 node info` muestra las dos suscripciones de `message_filters` como suscripciones normales del nodo.

### Cómo funciona

Cada cámara tiene su `message_filters::Subscriber`, con la QoS de sensores. A partir de Kilted (rclcpp 29) la recibe como `rclcpp::QoS`, y hasta Jazzy como `rmw_qos_profile_t`. El código elige la forma con `RCLCPP_VERSION_GTE`. Los dos suscriptores entran en un sincronizador:

```cpp
using SyncPolicy = message_filters::sync_policies::ApproximateTime<
    sensor_msgs::msg::Image, sensor_msgs::msg::Image>;

message_filters::Synchronizer<SyncPolicy>(const SyncPolicy & policy, F0 & f0, F1 & f1);
```

- `policy`: la política, construida con el tamaño de su cola, `SyncPolicy(10)`: cuántos mensajes de cada tópico guarda mientras busca pareja.
- `f0`, `f1`: los dos suscriptores, en el orden en que llegarán al *callback*.

`registerCallback` le da el *callback*, que recibe las dos imágenes a la vez (`left`, `right`). Dentro, `cv_bridge::toCvShare` las pasa a `cv::Mat` sin copiarlas y `cv::imshow` las muestra.

### Para probar

1. Baja la cola a `SyncPolicy(1)` y cuenta las parejas con un contador en el *callback*. ¿Cuántas se pierden frente a la cola de 10?
2. Cambia la política a `ExactTime` con los dos `image_publisher`. ¿Se ejecuta el *callback*? ¿Qué haría falta en un par estéreo real para que lo hiciera?
3. Publica la izquierda a 10 Hz y la derecha a 3 Hz. ¿A qué ritmo se ejecuta el *callback*, y qué imágenes de la izquierda se descartan?
4. Limita la separación máxima de una pareja con `setMaxIntervalDuration` de la política. ¿Qué valor deja de emparejar las imágenes del punto anterior?

<a name="pcl_demo"></a>
## pcl_demo · De la nube al procesado

Código: [`pcl_demo`](../../19_vision_ros2/pcl_demo/src/pcl_processing.cpp)

Recibe una nube `sensor_msgs/msg/PointCloud2` por `/stereo/points`, la convierte a `pcl::PointCloud<pcl::PointXYZRGB>` con `pcl_conversions`, la vuelve a convertir y la publica en `/pcl_processed` con la cabecera original. Tal cual, no modifica la nube: el hueco entre las dos conversiones es donde encaja cualquier algoritmo de PCL del capítulo 15 (filtrado, segmentación, ICP...).

### Compilar y ejecutar

```bash
colcon build --base-paths 19_vision_ros2 --packages-select launch_demo pcl_demo --symlink-install
source install/setup.bash
ros2 launch launch_demo depth_processing.launch.py    # terminal 1: produce /stereo/points
ros2 run pcl_demo pcl_processing                       # terminal 2
```

La nube de entrada la produce [launch_demo](#launch_demo) a partir de una cámara RGB-D o de una grabación. El nodo no abre ventanas: la nube se ve en RViz2 (tópico `/pcl_processed`, con el *Fixed Frame* puesto al `frame_id` de la nube). Ctrl+C lo para.

### Qué mirar

En esta prueba, un pequeño *script* publicaba a 5 Hz, como lo haría un controlador, el primer par color y profundidad de `data/tum_rgbd/rgbd_dataset_freiburg1_desk`, con la profundidad pasada a milímetros (TUM la guarda con 5000 unidades por metro) y su `CameraInfo`.

```
[INFO] [...] [pcl_processing]: PCL processing node initialized

$ ros2 topic echo --once /pcl_processed --no-arr
A message was lost!!!
	total count change:1
	total count: 1---
...
header:
  stamp:
    sec: ...
    nanosec: ...
  frame_id: camera
height: 480
width: 640
fields: '<sequence type: sensor_msgs/msg/PointField, length: 4>'
is_bigendian: false
point_step: 32
row_step: 20480
data: '<sequence type: uint8, length: 9830400>'
is_dense: false
```

- **La nube es organizada.** Tiene la forma de la imagen, 480 filas por 640 columnas, con un punto por píxel, también los que no tienen profundidad. Esos valen NaN, y por eso `is_dense` es falso.
- **Cuatro campos, 32 bytes por punto.** Los campos son `x`, `y`, `z` y `rgb` (en los desplazamientos 0, 4, 8 y 16), cuatro `float` que ocuparían 16 bytes, pero `pcl::PointXYZRGB` está alineado a 16 y deja huecos. Cada nube pesa así unos 9,8 MB. La de entrada, `/stereo/points`, tiene la misma disposición.
- **Los mensajes grandes se pierden.** `ros2 topic echo` avisó de tres mensajes perdidos antes de recibir uno, y `ros2 topic hz /stereo/points` midió una media de 2,6 Hz para nubes publicadas a 5 Hz. En Lyrical es peor: el [README principal](../../README.md#ros-2-examples-chapter-19) explica cómo activar el modo de datos grandes de Fast DDS.

### Cómo funciona

El nodo se suscribe y publica con `rclcpp::SensorDataQoS()`. Las dos conversiones son plantillas de `pcl_conversions`:

```cpp
template<typename T>
void pcl::fromROSMsg(const sensor_msgs::msg::PointCloud2 & cloud, pcl::PointCloud<T> & pcl_cloud);

template<typename T>
void pcl::toROSMsg(const pcl::PointCloud<T> & pcl_cloud, sensor_msgs::msg::PointCloud2 & cloud);
```

- `cloud`: el mensaje de ROS. `fromROSMsg` busca en sus `fields` los campos que tiene el tipo de punto `T` y los copia, y `toROSMsg` escribe los `fields` a partir de `T`.
- `pcl_cloud`: la nube de PCL, aquí de `pcl::PointXYZRGB`.

Después de `toROSMsg`, el nodo copia la cabecera original en la salida (`output.header = msg->header`). La cabecera de PCL guarda la marca de tiempo en microsegundos, y copiar la original la conserva exacta.

### Para probar

1. Coloca un `pcl::VoxelGrid` entre las dos conversiones (capítulo 15), con hojas de 1 cm y de 5 cm. ¿Cuántos puntos quedan en cada caso, y cuánto pesa ahora cada mensaje (`ros2 topic bw`)?
2. Después de ese filtro, ¿sigue siendo organizada la nube? Mira `height` y `width` en la salida.
3. Cambia el tipo de punto a `pcl::PointXYZ`. ¿Qué hace `fromROSMsg` con el campo `rgb`, y cuánto ocupa ahora cada punto?
4. Quita la línea que copia la cabecera. ¿Qué cambia en `ros2 topic echo --once /pcl_processed --field header`?

<a name="launch_demo"></a>
## launch_demo · Un lanzador para la cadena de profundidad

Código: [`launch_demo`](../../19_vision_ros2/launch_demo/launch/depth_processing.launch.py)

No tiene código propio: es un fichero de lanzamiento que arranca dos nodos de `depth_image_proc` con sus remapeos ya escritos. `convert_metric` pasa la profundidad de milímetros (`16UC1`) a metros (`32FC1`), y `point_cloud_xyzrgb` retroproyecta cada píxel con la matriz *K* de la cámara y le pone el color del píxel homólogo. El resultado es la nube de `/stereo/points` que consume [pcl_demo](#pcl_demo).

### Compilar y ejecutar

```bash
colcon build --base-paths 19_vision_ros2 --packages-select launch_demo --symlink-install
source install/setup.bash
ros2 launch launch_demo depth_processing.launch.py
ros2 launch launch_demo depth_processing.launch.py --show-args    # sus argumentos
```

Espera la profundidad en bruto en `/stereo/depth` con su `CameraInfo` en `/stereo/camera_info`, y el color, rectificado y registrado sobre la profundidad, en `/color/image` con `/color/camera_info`. Si la cámara usa otros nombres, se cambian con los argumentos `depth_topic`, `depth_info_topic`, `rgb_topic`, `rgb_info_topic` y `points_topic` (por ejemplo, `depth_topic:=/camera/depth/image_raw`). Ctrl+C para los dos nodos.

### Qué mirar

Con los mismos datos que en [pcl_demo](#pcl_demo):

```
[INFO] [launch]: All log files can be found below /home/.../.ros/log/...
[INFO] [launch]: Default logging verbosity is set to INFO
[INFO] [convert_metric_node-1]: process started with pid [...]
[INFO] [point_cloud_xyzrgb_node-2]: process started with pid [...]
[convert_metric_node-1] [INFO] [...] [FFMPEGPublisher]: using libav encoder: libx264
[convert_metric_node-1] [WARN] [...] [convert_metric]: gop_size not set, defaulting to 10. This may severely affect lag and performance!
```

Y la primera vez, con el color publicado en *best effort*:

```
[point_cloud_xyzrgb_node-2] [WARN] [...] [point_cloud_xyzrgb]: New publisher discovered on topic '/color/image', offering incompatible QoS. No messages will be sent to it. Last incompatible policy: RELIABILITY_QOS_POLICY
[point_cloud_xyzrgb_node-2] [WARN] [...] [point_cloud_xyzrgb]: New publisher discovered on topic '/color/camera_info', offering incompatible QoS. No messages will be sent to it. Last incompatible policy: RELIABILITY_QOS_POLICY
```

- **Un fichero, dos procesos.** Cada nodo arranca en su propio proceso, con su `pid`, y `output='screen'` antepone a cada línea el nombre del proceso.
- **El aviso de `gop_size` vuelve a aparecer.** `convert_metric` publica con `image_transport`, como [transport_demo](#transport_demo), y el complemento `ffmpeg` se crea con él.
- **`point_cloud_xyzrgb` se suscribe al color en *reliable*.** Con el color en *best effort* no salió ninguna nube, solo estos avisos. Con el color en *reliable*, la nube de 640 × 480 llegó a `pcl_demo`. Es la combinación que falla en la figura de QoS del libro, ahora entre nodos que no son nuestros.

### Cómo funciona

Cada nodo es una acción `Node` de `launch_ros`:

```python
launch_ros.actions.Node(package='depth_image_proc',
                        executable='convert_metric_node',
                        name='convert_metric',
                        remappings=[('image_raw', depth_topic), ...],
                        output='screen')
```

- `package`, `executable`: lo mismo que se escribiría en `ros2 run`.
- `name`: el nombre del nodo, que sustituye al que trae el ejecutable.
- `remappings`: pares (nombre interno, nombre real), lo que en `ros2 run` sería `-r image_raw:=/stereo/depth`. La conexión entre los dos nodos es el tópico intermedio `/stereo/converted_depth`: salida (`image`) de `convert_metric` y entrada (`depth_registered/image_rect`) de `point_cloud_xyzrgb`.
- `output='screen'`: el registro del nodo va al terminal y no solo al fichero de `~/.ros/log`.

Los nombres reales de los tópicos son argumentos (`DeclareLaunchArgument`), que se leen con `LaunchConfiguration` y se pueden cambiar al lanzar sin tocar el fichero. El orden importa: el resto de nodos de `depth_image_proc` trabajan con profundidad en metros (`32FC1`), y por eso `convert_metric` va primero.

### Para probar

1. Lanza los dos nodos a mano con `ros2 run ... --ros-args -r ...`, como en el libro. ¿Qué remapeo es más fácil olvidar, y qué síntoma da?
2. Añade un tercer nodo, `point_cloud_xyz_node`, que publique la nube sin color en `/stereo/points_xyz`. ¿Qué remapeos necesita, y cuánto pesa su nube frente a la de color?
3. Si la cámara ya diera la profundidad en metros (`32FC1`), ¿qué nodo sobraría y qué habría que cambiar en el fichero?
4. Mete los dos nodos en un `ComposableNodeContainer`. ¿Qué ventaja tendría para una nube de casi 10 MB por mensaje?

<a name="slam_demo"></a>
## slam_demo · robot_localization y StrataSLAM sobre un robot simulado

Código: [`slam_demo`](../../19_vision_ros2/slam_demo/src/sensor_prep.cpp)

Un robot terrestre da una vuelta cerrada a una planta de un edificio simulado con una cámara RGB-D, odometría de ruedas y una IMU. El paquete mapea esa grabación con StrataSLAM y deja elegir qué ayuda a la cámara:

| `odometry:=` | Predicción de movimiento de StrataSLAM |
|---|---|
| `none` | nada: la cámara sola |
| `wheels` | la odometría de ruedas |
| `ekf` | ruedas y giróscopo fusionados por `robot_localization` (`config/ekf.yaml`) |

También puede dejar ciega la cámara durante un rato (`blackout_duration:=`) y desactivar el cierre de bucle (`loop_closure:=false`). Cada ejecución guarda un mapa, y `strataslam eval` compara su trayectoria con la real (ATE).

### Compilar y ejecutar

Requisitos:

- `robot_localization`: `sudo apt install ros-${ROS_DISTRO}-robot-localization`
- StrataSLAM (Apache-2.0), que no está en las distribuciones de ROS 2: se construye desde `github.com/EasyNavigation/StrataSLAM` y su espacio de trabajo se carga antes que este. `rosdep` no puede instalarlo. El paquete lo arranca con el lanzador del propio StrataSLAM y `use_sim_time:=true`, un argumento añadido después de la v0.2.0: hay que usar una versión posterior o la rama `main`.

```bash
cd <raíz del repositorio>
colcon build --base-paths 19_vision_ros2 --packages-select slam_demo --symlink-install
source install/setup.bash

# Una vez: la grabación (escenario S14, 97 s), su trayectoria real y un vocabulario
P=$(ros2 pkg prefix slam_demo)/share/slam_demo/profiles/record.yaml
ros2 run strataslam_ros strataslam_sim_export_bag S14 ~/slam_demo_data --profile $P

# Una ejecución (rate:=4 la reproduce cuatro veces más rápido, con el mismo resultado)
ros2 launch slam_demo slam_demo.launch.py data:=$HOME/slam_demo_data odometry:=wheels rate:=4
strataslam eval $(ls -dt ~/strataslam_maps/*/ | head -1) --gt ~/slam_demo_data
```

El lanzador termina solo cuando acaba la grabación. StrataSLAM guarda entonces el mapa e imprime su carpeta. `ros2 launch slam_demo slam_demo.launch.py --show-args` lista todos los argumentos, con sus valores por defecto (`odometry:=wheels`, `blackout_start:=30.0`, `wheel_sigma_v:=0.02`, `wheel_sigma_w:=0.02`, `gyro_sigma:=0.005`...).

**Verlo.** Mientras se construye el mapa, se añade `rviz:=true`:

```bash
ros2 launch slam_demo slam_demo.launch.py data:=$HOME/slam_demo_data \
    odometry:=none blackout_duration:=10 rate:=2 rviz:=true
```

RViz2 se abre con `config/slam_demo.rviz`: la nube de la planta actual coloreada por altura, la trayectoria de esa planta en azul, el robot como una flecha naranja y, en magenta, lo que ve la cámara en cada momento (deja de cambiar durante el apagón). Con `rviz:=true` el lanzador no se para al acabar la grabación: guarda el mapa (`~/save_map`) y deja RViz2 abierto para mirarlo. Al cerrar RViz2 se para todo.

Un mapa guardado, con todas sus plantas:

```bash
ros2 launch slam_demo view_map.launch.py                     # el último mapa
ros2 launch slam_demo view_map.launch.py map:=~/strataslam_maps/<carpeta>
```

`pcd_to_pointcloud` (de `pcl_ros`) publica el `global_cloud.pcd` del mapa en `/cloud_pcd`, y RViz2 lo muestra con `config/saved_map.rviz`. Tras un apagón de diez segundos sin odometría, el segundo trozo del mapa queda sobre el primero, girado y desplazado: las paredes salen dos veces.

Sin pantalla (una máquina remota), RViz2 no puede abrirse, pero los números de `strataslam eval` son los mismos.

### Qué mirar

Al arrancar, `sensor_prep` escribe las sigmas que va a declarar y, si se ha pedido, cuándo será el apagón:

```
[INFO] [...] [sensor_prep]: wheels: sigma_v 0.020 m/s, sigma_w 0.020 rad/s; gyro 0.0050 rad/s
[INFO] [...] [sensor_prep]: camera blackout from 30.0 s to 40.0 s
```

Medido con los comandos anteriores (`rate:=4`):

| Ejecución | ATE RMSE | Sesiones |
|---|---|---|
| cualquier `odometry:=`, sin apagón | 0,018 m | 1 |
| cualquier `odometry:=`, sin apagón, `loop_closure:=false` | 0,038 m | 1 |
| `odometry:=none blackout_duration:=3` | 0,47 m | 2, unidas por cierres de bucle |
| `odometry:=none blackout_duration:=10` | 4,7 m | 2, nunca unidas |
| `odometry:=wheels blackout_duration:=10` | 0,019 m | 1 |
| `odometry:=ekf blackout_duration:=10` | 0,020 m | 1 |

- **Mientras la cámara ve, la predicción da igual.** Las ruedas solo predicen dónde estará el siguiente fotograma, y la cámara lo corrige enseguida. La diferencia con y sin cierre de bucle es la de la figura *vo_bucle* del capítulo 15.
- **Durante un apagón, es lo único que importa.** Con la cámara sola, el registro dice `tracking lost: new session` cuando vuelven las imágenes, y el mapa sigue en un segundo trozo que empieza de cero. Tras tres segundos, los cierres de bucle del final de la vuelta encuentran de nuevo el primer trozo y atan los dos (0,47 m: lo que se anduvo a ciegas se pierde). Tras diez, no se acepta ninguno, los dos trozos siguen separados y el ATE salta a metros. Con las ruedas, o con el filtro, la pose atraviesa los diez segundos y el mapa queda entero. Es el tramo a ciegas de la figura *flow_fusion* del capítulo 16, sobre un sistema completo.
- **Un solo nivel.** Los perfiles usan `multifloor.mode: planar`: sin IMU ni barómetro, StrataSLAM no puede distinguir una cámara perdida de un viaje en ascensor, y en su modo por defecto archivaría el segundo trozo como una planta nueva, 3 m más arriba.
- La reproducción es en vivo, así que dos ejecuciones idénticas no son idénticas: de vez en cuando una acepta un cierre de bucle o dos menos (0,023 m en lugar de 0,018 m). Compara diferencias mayores que esa.

### Cómo funciona

- `sensor_prep` se coloca entre la grabación y los demás nodos (el lanzador reproduce la grabación con sus tópicos bajo `/raw`):
  - El simulador da las ruedas solo como pose. Un controlador real de la base da también la velocidad, que es lo que fusiona `robot_localization`, así que el nodo deriva la pose para obtener `v` y `ω`.
  - El simulador declara todas las covarianzas como cero, lo que un filtro de Kalman lee como «este sensor no se equivoca nunca». El nodo rellena la covarianza de las ruedas y del giróscopo a partir de los parámetros `wheel_sigma_v`, `wheel_sigma_w` y `gyro_sigma`: es la `R` de cada sensor.
  - Los tópicos de la cámara pasan por suscripciones genéricas, sin deserializarlos, y se descartan durante el apagón.
- `config/ekf.yaml` es el listado del libro con dos sensores. No hay `odom1`: la cámara va a StrataSLAM, que recibe la salida del filtro. Volver a meter su odometría visual en el filtro contaría la cámara dos veces.
- `config/slam_demo.rviz` y `config/saved_map.rviz` son las dos vistas de RViz2, y `launch/view_map.launch.py` muestra un mapa guardado.
- `profiles/` guarda un perfil de StrataSLAM por cada valor de `odometry:=`, más `record.yaml`, que solo se usa para exportar la grabación.
- StrataSLAM arranca con su propio lanzador (`strataslam.launch.py`), así que `viewer:=true` abre además su vista en vivo en Rerun.
- Todos los nodos van con el reloj de la grabación (`use_sim_time`), y por eso `rate:=` no cambia el resultado.

### Para probar

1. Prueba otras duraciones del apagón (`blackout_duration:=1`, `3`, `5`, `7`) con `odometry:=none`. ¿A partir de qué duración se abre una sesión nueva (busca `tracking_loss_timeout` en la documentación de los perfiles de StrataSLAM), y a partir de cuál ya no se unen los dos trozos?
2. Cambia `multifloor.mode` a `floors` en `profiles/camera.yaml` y repite el apagón de diez segundos. Abre el mapa con `view_map.launch.py`: ¿dónde está el segundo trozo, y por qué?
3. Con `odometry:=ekf` y el apagón, declara el giróscopo perfecto (`gyro_sigma:=0.0001`) o inútil (`gyro_sigma:=1.0`), y haz lo mismo con `wheel_sigma_w`. ¿Cambia el ATE más que el ruido entre ejecuciones? ¿Por qué podrían ser diez segundos demasiado poco para que se note?
4. Graba `/odometry/filtered` durante una ejecución con apagón (`ros2 bag record`) y dibújala frente a `trajectory.tum`, con sigmas honestas y con sigmas equivocadas.
5. Mueve el apagón a otro momento (`blackout_start:=`), en un tramo recto y en un giro. ¿Importa si el robot está girando cuando la cámara se queda ciega?

---

[Índice de guiones](README.md) · [English version](../en/19_vision_ros2.md)
