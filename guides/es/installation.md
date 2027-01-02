<!-- source_digest: 5f867db8c3ac -->
# Instalación

[English version](../en/installation.md) · [Índice](README.md)

Cómo instalar las bibliotecas, compilar los ejemplos y ejecutarlos en Ubuntu, partiendo de un sistema recién instalado. Los comandos se escriben desde la raíz del repositorio, salvo que se diga otra cosa.

<a id="quick"></a>
## Instalación rápida

En Ubuntu 24.04 o 26.04, con los paquetes de la distribución:

```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config libopencv-dev libpcl-dev
git clone https://github.com/jmguerreroh/computer-vision.git && cd computer-vision
echo "export OPENCV_SAMPLES_DATA_PATH=$(pwd)/data/" >> ~/.bashrc && source ~/.bashrc
cmake -B vision_examples/build && cmake --build vision_examples/build -j4
cd vision_examples/bin && ./03_01_read_image
```

Si se abre una ventana con *La noche estrellada*, todo funciona: sigue con la [guía del capítulo 2](02_image_formation.md). El resto de la página explica cada paso y las partes opcionales.

<a id="requirements"></a>
## Requisitos

| | Ubuntu 24.04 | Ubuntu 26.04 | Hace falta para |
|---|---|---|---|
| Compilador de C++ | C++17 | C++17 | todo |
| OpenCV | 4.6.0 | 4.10.0 | todo |
| PCL | 1.14.0 | 1.15.1 | ocho ejemplos del capítulo 15 |
| ROS 2 | Jazzy | Lyrical | el capítulo 19 |

- **La referencia es Ubuntu 24.04**: el libro y las guías dan los resultados obtenidos ahí. Todos los ejemplos compilan también en 26.04.
- **PCL es opcional.** Si no se encuentra PCL 1.10 o posterior, la compilación avisa y omite sus ocho ejemplos; los demás compilan sin ella.
- **`18_03` necesita OpenCV 4.9 o posterior**, así que con los paquetes de la distribución solo funciona en 26.04. Con una versión anterior lo dice y termina; `18_02` trata lo mismo con un modelo que carga en cualquiera.
- **Algunos ejemplos usan `opencv_contrib`** (`ximgproc`, `aruco`, `surface_matching`, `viz`, `tracking`): `11_04`, `14_02`, `15_02`, `15_06` y `16_06`. El paquete de Ubuntu lo incluye; si compilas OpenCV por tu cuenta, hay que [añadirlo](#from-source).

<a id="other-systems"></a>
### En Windows o macOS

Los ejemplos se compilan y se prueban solo en Ubuntu. En otro sistema, lo más sencillo es ejecutar Ubuntu dentro de él y seguir esta página desde ahí:

- **Windows**: [WSL 2](https://learn.microsoft.com/windows/wsl/install) con Ubuntu 24.04, que se instala desde PowerShell con `wsl --install -d Ubuntu-24.04`. En Windows 11, y en un Windows 10 actualizado, las ventanas de los ejemplos deberían abrirse en el escritorio sin instalar nada más. La cámara web, en cambio, no se ve desde WSL 2 por defecto: a los ejemplos que la usan, pásales un fichero de vídeo cuando lo admitan.
- **macOS**: una máquina virtual con Ubuntu 24.04 de escritorio. En un Mac con procesador de Apple tiene que ser la versión de Ubuntu para ARM de 64 bits.

Si ahí falla una ventana de PCL, mira [Problemas frecuentes](#problems).

<a id="packages"></a>
## Instalar las bibliotecas

```bash
sudo apt update
sudo apt install build-essential cmake git pkg-config   # herramientas de compilación
sudo apt install libopencv-dev                          # OpenCV, con contrib
sudo apt install libpcl-dev                             # PCL
```

Con todo lo que arrastran, ocupan 3,4 GB en Ubuntu 24.04 y 4,8 GB en 26.04.

Para ver qué versiones se han instalado:

```bash
pkg-config --modversion opencv4
dpkg -s libpcl-dev | grep Version
```

<a id="data"></a>
## Descargar el código e indicar dónde están los datos

```bash
git clone https://github.com/jmguerreroh/computer-vision.git
cd computer-vision
echo "export OPENCV_SAMPLES_DATA_PATH=$(pwd)/data/" >> ~/.bashrc
source ~/.bashrc
```

Los ejemplos encuentran sus imágenes por defecto sin la variable. Sirve para escribir menos al elegir otra: con ella, `./08_02_canny_edges coins.png` encuentra la imagen en `data/` solo por su nombre. Si mueves el repositorio, cámbiala en `~/.bashrc`.

<a id="build"></a>
## Compilar

**Todos los ejemplos a la vez**, que es lo recomendable:

```bash
cmake -B vision_examples/build
cmake --build vision_examples/build -j4   # cuatro ficheros a la vez
```

Con `-j4` tarda alrededor de un minuto en un ordenador reciente, en lugar de tres, aparte de lo que tarden en descargarse la primera vez los modelos del capítulo 18. Sube el número si te sobran núcleos y memoria, y bájalo si el equipo se queda sin memoria: los ejemplos de PCL son los que más necesitan.

Los ejecutables quedan en `vision_examples/bin/`, cada uno con el nombre de su carpeta. Para compilar solo uno, añade `--target`:

```bash
cmake --build vision_examples/build --target 08_02_canny_edges
```

**Un solo ejemplo, en su propia carpeta.** Los de OpenCV tienen un `Makefile`:

```bash
cd 08_edge_detection/08_02_canny_edges
make
./08_02_canny_edges
```

y los de PCL, un `CMakeLists.txt`:

```bash
cd 15_3d_and_point_clouds/15_10_pcl_icp
cmake -B build && cmake --build build
./build/15_10_pcl_icp
```

`18_05` está escrito en Python y no se compila: se ejecuta con `python3 main.py` en su carpeta.

<a id="run"></a>
## Ejecutar

```bash
cd vision_examples/bin
./08_02_canny_edges                 # con su imagen por defecto
./08_02_canny_edges mi_foto.jpg     # con la tuya
./08_02_canny_edges --help          # qué acepta y sus valores por defecto
```

- **Lánzalos desde `vision_examples/bin/` o desde la carpeta del ejemplo.** Las entradas por defecto están escritas como `../../data/...`, una ruta que no existe desde la raíz del repositorio.
- **Casi todos funcionan sin argumentos.** `15_09` es un menú y necesita una opción, por ejemplo `-s`. `03_05` abre la cámara; si no tienes, dale un fichero, como `../../data/pedestrians.avi`.
- **Las imágenes son las del libro.** Se procesan a resolución completa y solo se reducen para enseñarlas. La excepción es `16_03`, que reduce los fotogramas a la mitad antes de calcular el flujo (`--scale=1.0` lo evita).
- **Algunos ejemplos escriben ficheros** en la carpeta actual: `03_05` guarda siempre `output.avi`; `15_03`, un `cloud.ply` de unos 40 MB; y `15_04`, un `two_view_cloud.ply` pequeño. `15_12` escribe un `result_*.pcd` por pareja de nubes. En `14_01`, `14_03`, `15_03`, `15_04` y `17_02` el destino se elige con `--out`, y en `15_02`, con `--dst_path`.

<a id="models"></a>
## Opcional: modelos del capítulo 18 y datos de `15_05`

La compilación intenta conseguir por sí sola los modelos del capítulo 18. Si no puede, avisa y sigue, y el ejemplo dice qué le falta al ejecutarlo.

| Ejemplo | Qué necesita | Cómo se consigue |
|---|---|---|
| `18_02` | YOLOv4-tiny, 24 MB | se descarga; hace falta `wget` o `curl` |
| `18_06` | MiDaS v2.1 small, 66 MB | se descarga; hace falta `wget` o `curl` |
| `18_03` | YOLO11 en ONNX | se exporta con Python |
| `18_04` | DeepLabV3 en ONNX | se exporta con Python |
| `18_05` | MobileSAM, 40 MB, y el paquete `ultralytics` | se descarga; hace falta `wget` o `curl`, y el paquete se instala con `pip` |
| `15_05` | secuencia de TUM RGB-D, 350 MB | `bash download_data.sh` en su carpeta |

`18_01` no está en la tabla porque su red viene en el repositorio, en `data/digits_cnn.onnx`. PyTorch solo hace falta para volver a entrenarla con `train.py`.

Para los que usan Python:

```bash
sudo apt install python3-pip
pip install --user --break-system-packages torch torchvision --index-url https://download.pytorch.org/whl/cpu
pip install --user --break-system-packages ultralytics onnx onnxruntime onnxslim onnxscript
```

PyTorch lo usan `18_03`, `18_04`, `18_05` y el entrenamiento de `18_01`. La primera línea instala la versión para la CPU, que basta para todo lo de aquí: entre las dos ocupan 1,5 GB. Sin `--index-url`, `pip` instala la de las tarjetas de NVIDIA, que ocupa varios GB más. Respeta el orden: `ultralytics` traería esa por su cuenta si PyTorch no estuviera ya.

Después, vuelve a compilar o ejecuta `bash download_model.sh` en la carpeta del ejemplo. El paquete `ultralytics` y sus pesos de YOLO11 tienen licencia AGPL-3.0, no MIT: tenlo en cuenta antes de incluirlos en un producto. Los pesos de MobileSAM son Apache-2.0, pero `18_05` los ejecuta con ese mismo paquete.

<a id="ros2"></a>
## ROS 2: el capítulo 19

Los paquetes de `19_vision_ros2` se compilan aparte, con `colcon`, y necesitan [ROS 2 Jazzy](https://docs.ros.org/en/jazzy/Installation.html) (Ubuntu 24.04) o [Lyrical](https://docs.ros.org/en/lyrical/Installation.html) (Ubuntu 26.04). El espacio de trabajo es la propia raíz del repositorio:

```bash
source /opt/ros/jazzy/setup.bash       # o /opt/ros/lyrical/setup.bash
sudo rosdep init && rosdep update      # una sola vez por equipo, si nunca se ha hecho
rosdep install --from-paths 19_vision_ros2 --ignore-src -r -y
colcon build --base-paths 19_vision_ros2 --symlink-install
source install/setup.bash
```

- **`colcon build` se lanza desde la raíz.** Desde otra carpeta no encuentra ningún paquete y termina sin error, con `Summary: 0 packages finished`.
- **`rosdep` avisa de que no conoce `strataslam_ros`.** Es lo esperado: solo `slam_demo` necesita StrataSLAM, y se prepara aparte con `19_vision_ros2/slam_demo/get_strataslam.sh`.

La [guía del capítulo 19](19_vision_ros2.md) sigue desde aquí, paquete a paquete.

<a id="from-source"></a>
## Compilar OpenCV o PCL desde el código fuente

Solo hace falta para usar una versión distinta de la de Ubuntu, o para CUDA.

### OpenCV

Primero, las dependencias:

```bash
sudo apt install build-essential cmake git pkg-config libgtk-3-dev \
    libavcodec-dev libavformat-dev libswscale-dev libv4l-dev \
    libxvidcore-dev libx264-dev libjpeg-dev libpng-dev libtiff-dev \
    gfortran openexr libopenblas-dev python3-dev python3-numpy \
    libtbb-dev libdc1394-dev
```

Después, OpenCV y `opencv_contrib`, los dos en la misma versión 4.x. No uses la rama por defecto, que puede ser ya OpenCV 5:

```bash
mkdir ~/opencv_build && cd ~/opencv_build
git clone --depth 1 -b 4.10.0 https://github.com/opencv/opencv.git
git clone --depth 1 -b 4.10.0 https://github.com/opencv/opencv_contrib.git
cd opencv && mkdir build && cd build
cmake -D CMAKE_BUILD_TYPE=RELEASE \
    -D CMAKE_INSTALL_PREFIX=/usr/local \
    -D OPENCV_GENERATE_PKGCONFIG=ON \
    -D OPENCV_EXTRA_MODULES_PATH=~/opencv_build/opencv_contrib/modules \
    ..
make -j$(nproc)
sudo make install
sudo ldconfig
```

Para CUDA, añade estas opciones a `cmake`, con la [capacidad de cómputo de tu GPU](https://developer.nvidia.com/cuda-gpus) en `CUDA_ARCH_BIN`:

```bash
    -D WITH_CUDA=ON -D OPENCV_DNN_CUDA=ON -D WITH_CUDNN=ON -D WITH_CUBLAS=1 \
    -D ENABLE_FAST_MATH=1 -D CUDA_FAST_MATH=1 -D CUDA_ARCH_BIN=8.6 \
```

### PCL

```bash
mkdir ~/pcl_build && cd ~/pcl_build
git clone --recursive https://github.com/PointCloudLibrary/pcl.git
cd pcl && mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
sudo make install
sudo ldconfig
```

La [guía oficial de PCL](https://pcl.readthedocs.io/projects/tutorials/en/latest/compiling_pcl_posix.html) tiene los detalles.

<a id="problems"></a>
## Problemas frecuentes

**`fatal error: opencv2/opencv.hpp: No such file or directory`.** Falta `libopencv-dev`. Si has compilado OpenCV por tu cuenta, dile a `pkg-config` dónde está:

```bash
export PKG_CONFIG_PATH=/usr/local/lib/pkgconfig:$PKG_CONFIG_PATH
```

**`error while loading shared libraries: libopencv_core.so`.** El sistema no conoce las bibliotecas recién instaladas. Ejecuta `sudo ldconfig` o, si no están en `/usr/local`, añade su carpeta a `LD_LIBRARY_PATH`.

**`Could not find PCL`.** Falta `libpcl-dev`. Si has compilado PCL por tu cuenta, dale a CMake su carpeta:

```bash
cmake -B vision_examples/build -DPCL_DIR=/usr/local/share/pcl-<versión>
```

**El ejemplo no encuentra su imagen.** Se ha lanzado desde otra carpeta: mira [Ejecutar](#run). Si le has dado solo el nombre de una imagen de `data/`, sin su ruta, `OPENCV_SAMPLES_DATA_PATH` no está definida: mira [dónde están los datos](#data).

**La cámara no se abre.** Comprueba que `ls /dev/video*` la muestra y que tu usuario está en el grupo `video` (`sudo usermod -aG video $USER`, y después cierra la sesión y vuelve a entrar).

**La ventana de PCL no se abre o se cierra sola.** Suele ser el controlador gráfico, sobre todo en máquinas virtuales y sesiones remotas. Prueba a dibujar sin él:

```bash
export LIBGL_ALWAYS_SOFTWARE=1
```

**No se detecta CUDA al compilar OpenCV.** `nvcc` tiene que estar en el `PATH`:

```bash
export PATH=/usr/local/cuda/bin:$PATH
export LD_LIBRARY_PATH=/usr/local/cuda/lib64:$LD_LIBRARY_PATH
```
