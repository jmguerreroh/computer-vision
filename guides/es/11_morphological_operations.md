<!-- source_digest: ee5477299f46 -->
# Capítulo 11 · Operaciones morfológicas

[English version](../en/11_morphological_operations.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 11 del libro. Cada apartado corresponde a un ejemplo del directorio [`11_morphological_operations`](../../11_morphological_operations/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

Casi todos los ejemplos son interactivos: abren una ventana con barras deslizantes que controlan la operación y, en la mayoría, la forma del elemento estructurante (EE) o su tamaño. Moverlas es la forma más rápida de ver el efecto del tamaño del EE, que las figuras del libro solo pueden mostrar congelado. Las excepciones son [11_04](#11_04) y [11_08](#11_08), que hacen todo de una vez y escriben sus cifras en la consola.

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [11_01](#11_01) | Erosiona o dilata una imagen con un EE de forma y tamaño ajustables | *Dilatación y erosión* |
| [11_02](#11_02) | Calcula a mano el contorno interior, el exterior y el gradiente, y comprueba que cuadran | *Contornos morfológicos y gradiente* |
| [11_03](#11_03) | Busca esquinas en ángulo recto con el Hit-or-Miss y deja girar la imagen | *Transformada Hit-or-Miss* |
| [11_04](#11_04) | Implementa el adelgazamiento de Zhang-Suen y lo compara con el de OpenCV | *Algoritmo de Zhang-Suen* |
| [11_05](#11_05) | Rellena con un clic la región conexa que hay bajo el ratón | *Rellenado de huecos* |
| [11_06](#11_06) | Recorre las cinco operaciones compuestas de `cv::morphologyEx` | *Apertura y cierre*, *Contornos morfológicos y gradiente*, *Top-hat: separar el objeto de su iluminación* |
| [11_07](#11_07) | Quita con un black-hat la iluminación desigual de una página antes de umbralizarla | *Top-hat: separar el objeto de su iluminación* |
| [11_08](#11_08) | Separa monedas que se tocan con la transformada de distancia y el watershed | *Segmentación watershed* |

<a id="11_01"></a>
## 11_01 · Dilatación y erosión

Código: [`11_01_erode_dilate`](../../11_morphological_operations/11_01_erode_dilate/main.cpp)

Aplica una erosión o una dilatación a una silueta, con el operador, la forma del EE y su tamaño gobernados por tres barras deslizantes. Son las dos operaciones primitivas del capítulo: todas las demás se construyen encadenándolas.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_01_erode_dilate   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_01_erode_dilate                  # horse.png
./11_01_erode_dilate mi_foto.jpg      # cualquier imagen, que se lee en color
```

Se abre una sola ventana, *Erode and Dilate Demo*, con tres barras: *Operator* (0 erosión, 1 dilatación), *Element* (0 rectángulo, 1 cruz, 2 elipse) y *Kernel size* (n, de 0 a 21, para un EE de lado 2n + 1). Arranca con una erosión con el rectángulo de 3 × 3. Cada movimiento de una barra recalcula el resultado, y cualquier tecla cierra la ventana. Las imágenes de más de 800 píxeles de lado se reducen solo para mostrarlas: la operación se hace siempre a tamaño completo.

### Qué mirar

El programa no escribe nada en la consola: todo está en la ventana. El caballo de `horse.png` es claro sobre fondo oscuro.

- **La erosión encoge el caballo y la dilatación lo engorda**, n píxeles por lado con un EE de lado 2n + 1. Con la erosión, las partes más estrechas que el EE desaparecen del todo, y con la dilatación se rellenan los entrantes estrechos y se juntan las partes cercanas.
- **En tamaños pequeños, la forma del EE apenas se distingue.** La elipse se rasteriza sobre la rejilla: la de 3 × 3 es idéntica a la cruz, y la de 5 × 5 es un bloque de 5 × 3 con un píxel asomando arriba y otro abajo. Hay que subir *Kernel size* para que la elipse empiece a ser redonda y se note la diferencia con el rectángulo, que deja esquinas en ángulo recto.
- **Con una imagen en color, la operación se hace canal a canal.** Es la morfología en grises del capítulo repetida tres veces. El resultado se ve bien, pero puede inventar colores: el máximo del rojo y el del azul de un vecindario no tienen por qué venir del mismo píxel.

### Cómo funciona

El EE sale de `cv::getStructuringElement`:

```cpp
cv::Mat cv::getStructuringElement(int shape, cv::Size ksize,
                                  cv::Point anchor = cv::Point(-1, -1));
```

- `shape`: `cv::MORPH_RECT`, `cv::MORPH_CROSS` o `cv::MORPH_ELLIPSE`, los elementos de la sección *Elementos estructurantes*. El ejemplo la elige con la posición de la barra, que es el índice de la tabla `SHAPES`: así no depende del valor numérico de esas constantes.
- `ksize`: el ejemplo lo construye como 2n + 1 a partir de la barra. El lado impar no es una manía: garantiza que el EE tiene un centro exacto y que la operación no desplaza el objeto medio píxel.
- `anchor`: el origen del EE. Con `cv::Point(-1, -1)`, el valor por omisión, se toma el centro. El ejemplo pasa explícitamente `cv::Point(n, n)`, que es el mismo punto. Conviene releer el cuadro del libro sobre el anclaje antes de moverlo de sitio.

La erosión y la dilatación tienen la misma firma:

```cpp
void cv::erode(cv::InputArray src, cv::OutputArray dst,
               cv::InputArray kernel,
               cv::Point anchor = cv::Point(-1, -1), int iterations = 1,
               int borderType = cv::BORDER_CONSTANT,
               const cv::Scalar & borderValue =
                   cv::morphologyDefaultBorderValue());
```

- `kernel`: el EE, la matriz de unos y ceros que devuelve `cv::getStructuringElement`. Con `cv::Mat()` se usa un cuadrado de 3 × 3.
- `anchor`: como en `cv::getStructuringElement`.
- `iterations`: aplica la operación varias veces seguidas. Con el cuadrado de 3 × 3, n iteraciones equivalen a una sola con un cuadrado de lado 2n + 1, porque `A ⊖ B ⊖ B = A ⊖ (B ⊕ B)`, y además cuestan menos: dos erosiones con el de 3 × 3 examinan 18 píxeles por cada uno de la imagen; una con el de 5 × 5, 25.
- `borderType`, `borderValue`: qué se supone que hay fuera de la imagen. El valor por omisión, `cv::morphologyDefaultBorderValue()`, actúa como +∞ en la erosión y como −∞ en la dilatación, de manera que el borde no erosiona ni dilata por su cuenta. Con `cv::BORDER_CONSTANT` y valor 0, en cambio, cada erosión se comería un marco de la imagen.

El ejemplo llama a una u otra según la barra *Operator*:

```cpp
if (morph_operator == 0) {
  cv::erode(app.src, app.dst, element);
} else {
  cv::dilate(app.src, app.dst, element);
}
```

### Para probar

1. Con *Kernel size* en 1, alterna entre la cruz y la elipse. ¿Cambia algo? ¿A partir de qué tamaño empiezas a distinguirlas?
2. Sustituye la erosión por tres iteraciones con el cuadrado de 3 × 3 (`cv::erode(app.src, app.dst, element, cv::Point(-1, -1), 3)`) y compárala con una sola erosión con el de 7 × 7, contando con `cv::countNonZero` los píxeles en que difieren. ¿Pasa lo mismo con la cruz?
3. Ejecútalo sobre `../../data/fruits.jpg` con una dilatación grande. ¿Aparecen en los bordes de las frutas colores que no estaban en la imagen?
4. Pasa a la erosión `cv::BORDER_CONSTANT` con `cv::Scalar(0)` como borde. ¿Qué le pasa al marco de la imagen a medida que crece el EE?

<a id="11_02"></a>
## 11_02 · Contornos morfológicos

Código: [`11_02_morphological_contours`](../../11_morphological_operations/11_02_morphological_contours/main.cpp)

Extrae por diferencia el contorno interior (lo que quitaría la erosión) y el exterior (lo que añadiría la dilatación), y en la tercera posición de la barra los junta en el gradiente morfológico, calculado también a mano, sin `cv::MORPH_GRADIENT`. Así se ve que las dos mitades del gradiente son operaciones distintas, que cada una vive a un lado de la frontera y que juntas lo reconstruyen.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_02_morphological_contours   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_02_morphological_contours                  # horse.png
./11_02_morphological_contours mi_foto.jpg      # cualquier imagen, que se lee en color
```

Se abre una ventana, *Morphological Contours Demo*, con tres barras: *Operator* (0 contorno interior, 1 exterior, 2 gradiente), *Element* (0 rectángulo, 1 cruz, 2 elipse) y *Kernel size* (n, para un EE de lado 2n + 1). Arranca con el contorno interior y el rectángulo de 3 × 3. Cualquier tecla la cierra.

### Qué mirar

Mientras la barra *Operator* está en 0 o en 1, el programa no escribe nada. Al llevarla a 2 (gradiente), cada recálculo escribe una línea con dos comprobaciones:

```
gradient vs internal + external: 0 px differ; gradient vs MORPH_GRADIENT: 0 px differ
```

- **Las dos comprobaciones dan 0**, con cualquier forma y tamaño del EE. Sumar los dos contornos da el gradiente, porque (δ − s) + (s − ε) = δ − ε, y la versión a mano coincide con la de OpenCV.
- **El grosor del contorno lo fija el EE, no la imagen**: con el de 3 × 3 sale de un píxel, y con uno de lado 2n + 1, de n píxeles.
- **Los valores se suman, pero los recuentos de píxeles no.** `horse.png` es una silueta casi binaria, con los niveles intermedios casi todos en el borde, que está suavizado. Allí un píxel puede caer en los dos contornos a la vez, y por eso el programa compara valores y no cuenta píxeles.

Con una fotografía en grises, el mismo código sigue funcionando y devuelve el gradiente morfológico, que es un detector de bordes más (capítulo 8).

### Cómo funciona

Los tres contornos son restas de `cv::Mat`:

```cpp
cv::erode(app.src, eroded, element);
cv::dilate(app.src, dilated, element);

cv::Mat internal = app.src - eroded;   // lo que la erosión quitaría
cv::Mat external = dilated - app.src;  // lo que la dilatación añadiría
app.dst = dilated - eroded;            // los dos contornos juntos
```

El orden de la resta importa: la resta de dos `cv::Mat` de 8 bits **satura** en 0, nunca produce negativos, y escrita al revés cada una de las tres daría una imagen negra. Escribir `dst = a - b` no construye la diferencia y la asigna: construye una `cv::MatExpr`, que se evalúa al asignarla y escribe el resultado en el tipo de los operandos. Con `CV_8U`, cada elemento pasa por `cv::saturate_cast<uchar>`, que recorta a [0, 255] en lugar de desbordar. Por eso 30 − 200 no da −170 ni 86 (el byte dado la vuelta), sino 0. Es una decisión deliberada: en una imagen, un valor que se sale por abajo es negro y uno que se sale por arriba es blanco, mientras que el desbordamiento daría un salto de blanco a negro en medio de un degradado.

La resta saturada no se puede deshacer: una vez a 0, ya no se sabe cuánto se pasó. Cuando interesa la magnitud de la diferencia, sin signo, la función es `cv::absdiff` (la usa [11_04](#11_04)). Cuando interesa el signo, hay que salir de los 8 bits sin signo antes de restar, con `cv::subtract(a, b, dst, cv::noArray(), CV_16S)`.

Aquí ninguna resta satura, porque la dilatación nunca es menor que el original ni el original menor que la erosión, y la identidad de la suma es exacta. La comprobación usa una función auxiliar, `countPixels`, que cuenta los píxeles con algún canal distinto de cero (`cv::countNonZero` solo admite un canal, y la imagen se lee en color), aplicada a `app.dst != internal + external` y a `app.dst != reference`, donde `reference` sale de `cv::morphologyEx`, que recibe la imagen, la operación (aquí `cv::MORPH_GRADIENT`) y el EE, y que [11_06](#11_06) recorre entera.

### Para probar

1. Invierte el orden de una de las restas (`eroded - app.src`). ¿Qué sale? Repite la resta con `cv::absdiff` y con `cv::subtract` a `CV_16S`.
2. Cuenta con `cv::countNonZero` (pasando antes la imagen a gris) los píxeles del contorno interior, del exterior y del gradiente. ¿Suman los dos primeros el tercero? ¿Por qué no?
3. Binariza la imagen con `cv::threshold` antes de operar y repite la cuenta anterior. ¿Cambia la respuesta?
4. Ejecútalo sobre `../../data/building_facade.png` con el gradiente y compáralo con el módulo del gradiente de Sobel del capítulo 8. ¿En qué se parecen?

<a id="11_03"></a>
## 11_03 · Transformada Hit-or-Miss

Código: [`11_03_hit_or_miss`](../../11_morphological_operations/11_03_hit_or_miss/main.cpp)

Busca las cuatro esquinas en ángulo recto de la sección *Transformada Hit-or-Miss* sobre una imagen con un cuadrado, un círculo, un triángulo y un rombo, y deja girarla con una barra deslizante. La operación es una sola llamada, porque OpenCV empaqueta los dos elementos estructurantes en un único kernel con signo.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_03_hit_or_miss   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_03_hit_or_miss                  # shapes.png
./11_03_hit_or_miss mis_formas.png   # formas oscuras sobre fondo claro
```

La imagen se lee en gris y se binariza con un umbral fijo de 127, invertido, así que espera formas oscuras sobre fondo claro. Se abre una ventana, *Hit-or-Miss Demo*, con la imagen binaria, un círculo rojo sobre cada coincidencia y el recuento escrito arriba. Tiene dos barras: *Corner* (0 superior izquierda, 1 superior derecha, 2 inferior izquierda, 3 inferior derecha) y *Rotation* (de 0 a 45 grados). Cualquier tecla la cierra.

### Qué mirar

```
=== Hit-or-Miss: right-angle corners ===
  top-left: 1 match(es)
  top-right: 1 match(es)
  bottom-left: 1 match(es)
  bottom-right: 1 match(es)

Every match is on the square. The circle, the triangle and the
diamond have no axis-aligned right angle, so they score zero:
Hit-or-Miss detects one configuration, not a 'corner' in general.

Move the rotation trackbar to see the other side of that
rigidity: rotating the image turns every edge into a staircase,
steps of the CIRCLE start matching the corner pattern, and at
10 degrees the real corner of the square is no longer found. Past
that, matches on every shape come and go with the angle.
top-left corner, 0 deg: 1 match(es)
```

Cada movimiento de una barra añade una línea como la última. Con la esquina superior izquierda, a 3 y a 10 grados:

```
top-left corner, 3 deg: 3 match(es)
top-left corner, 10 deg: 3 match(es)
```

- **Sin girar, cada máscara encuentra exactamente una coincidencia, y las cuatro caen en el cuadrado.** El círculo, el triángulo y el rombo dan cero: no tienen ningún ángulo recto alineado con los ejes. La operación detecta una configuración concreta de píxeles, no «una esquina» en general.
- **Al girar, la rigidez se vuelve en contra.** Con solo 3 grados aparecen ya tres coincidencias, dos de ellas sobre el borde rasterizado del círculo, que al girar se convierte en una escalera con peldaños que encajan en el patrón. Con 10 grados, la máscara superior izquierda ya no encuentra la esquina del cuadrado, y las tres coincidencias son del círculo. El Hit-or-Miss no falla con un aviso: falla devolviendo coincidencias erróneas.

### Cómo funciona

Las cuatro máscaras se escriben con el inicializador con comas de `cv::Mat_`:

```cpp
// +1 debe ser objeto, -1 debe ser fondo, 0 indiferente
const cv::Mat esquina = (cv::Mat_<schar>(3, 3) << -1, -1, -1,
                                                  -1,  1,  1,
                                                  -1,  1,  1);

cv::morphologyEx(binary, found, cv::MORPH_HITMISS, esquina);
```

- El kernel debe ser de un tipo **con signo**, como `cv::Mat_<schar>`. Con uno de `uchar`, los −1 se convierten en 255, que OpenCV pasa por alto como si fueran «indiferente», y la operación degenera en una erosión con solo los +1.
- La imagen de entrada debe ser binaria y de tipo `CV_8UC1`: por eso el ejemplo la lee en gris y la umbraliza con `cv::THRESH_BINARY_INV`, ya que las formas son oscuras.
- La salida es otra imagen binaria, con un píxel encendido por cada coincidencia, y el recuento sale de `cv::countNonZero`. Un píxel suelto no se ve, así que el ejemplo dibuja un círculo rojo sobre cada uno.
- Las cuatro máscaras son la misma girada 90 grados. Con un juego completo de orientaciones, y borrando lo que detecta, el Hit-or-Miss se convierte en el adelgazamiento del libro.

El giro lo hace `cv::warpAffine` con `cv::INTER_NEAREST` (capítulo 7). Cualquier otra interpolación crearía píxeles grises en los bordes, y la imagen dejaría de ser binaria.

### Para probar

1. Declara la máscara como `cv::Mat_<uchar>` en lugar de `cv::Mat_<schar>`. ¿Cuántas coincidencias da ahora? ¿Con qué operación coincide el resultado?
2. Mueve la barra de giro de grado en grado entre 0 y 10 con cada una de las cuatro máscaras. ¿Qué esquinas del cuadrado dejan de encontrarse, y en qué ángulos?
3. Cambia el centro de la máscara por un 0 (indiferente). ¿Qué coincidencias nuevas aparecen?
4. Diseña una máscara que detecte los extremos de una línea de un píxel de grosor y pruébala sobre el esqueleto de [11_04](#11_04).

<a id="11_04"></a>
## 11_04 · Esqueleto por adelgazamiento

Código: [`11_04_skeletonization`](../../11_morphological_operations/11_04_skeletonization/main.cpp)

Implementa a mano el algoritmo de Zhang-Suen y lo compara con el de OpenCV: mide los tiempos de las dos versiones y cuenta en cuántos píxeles difieren. Calcula además el esqueleto de Guo-Hall, una variante con otras condiciones. Contar los píxeles distintos es la forma honesta de comprobar que una implementación propia es correcta y no solo verosímil.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_04_skeletonization   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_04_skeletonization                  # star.png
./11_04_skeletonization mi_silueta.png   # forma clara sobre fondo oscuro
```

Necesita el módulo `ximgproc` de `opencv_contrib` (en Ubuntu, el paquete `libopencv-contrib-dev`). La imagen se lee en gris y se binariza con un umbral fijo de 127, así que espera una forma clara sobre fondo oscuro. Se abre una ventana, *Thinning Comparison*, con una rejilla de 2 × 2: la binaria y el esqueleto manual arriba, y los de Guo-Hall y Zhang-Suen de OpenCV abajo, con el esqueleto en rojo. Si la versión manual y la de OpenCV difieren, se abre otra ventana con los píxeles distintos. Cualquier tecla las cierra.

### Qué mirar

```
=== Thinning Comparison ===
Manual Zhang-Suen: 93 iterations, 101 ms
OpenCV Zhang-Suen: 373 ms
Manual is 3.69307x faster than OpenCV
Difference (Manual vs OpenCV): 0 pixels
Difference (Zhang-Suen vs Guo-Hall): 2353 pixels
```

- **La implementación manual coincide píxel a píxel con la de OpenCV**: 0 píxeles de diferencia. Por eso no se abre la ventana de diferencias.
- **Guo-Hall no es Zhang-Suen.** Las dos dan un esqueleto de un píxel de grosor de la misma imagen, pero difieren en 2353 píxeles: otro juego de condiciones borra otros píxeles en cada pasada.
- **Los tiempos cambian de una ejecución a otra.** En cuatro ejecuciones la versión manual tardó entre 93 y 111 ms y la de OpenCV entre 356 y 411 ms (con OpenCV 4.6). Que la versión a mano gane aquí no es una regla, y con OpenCV 4.10, el de Ubuntu 26.04, gana la de OpenCV (44 ms frente a 98): la conclusión fiable es la de la diferencia, no la del tiempo.
- **93 iteraciones** son 93 pares de subpasadas, hasta que un par completo ya no borra nada.

### Cómo funciona

```cpp
void cv::ximgproc::thinning(cv::InputArray src, cv::OutputArray dst,
                            int thinningType = cv::ximgproc::THINNING_ZHANGSUEN);
```

- `src`: imagen **binaria** de un canal, con valores 0 y 255. No sirve una imagen en grises, ni una binaria con valores 0 y 1. Por eso el ejemplo la binariza antes con `cv::threshold(original, binary, 127, 255, cv::THRESH_BINARY)`.
- `dst`: el esqueleto, del mismo tamaño y tipo.
- `thinningType`: `cv::ximgproc::THINNING_ZHANGSUEN`, el del libro, o `cv::ximgproc::THINNING_GUOHALL`.

La implementación manual numera los vecinos de `P1` a `P8` en el sentido de las agujas del reloj, empezando por el de arriba, como el libro. `canRemove` comprueba las condiciones (entre 2 y 6 vecinos blancos, una sola transición 0 → 1 al recorrerlos y los dos productos de la subpasada) y `thinningStep` hace una subpasada. En ella hay un detalle que decide si el algoritmo funciona: **marca primero y borra después**. Recorre la imagen entera anotando los píxeles que cumplen las condiciones, y solo cuando ha terminado los borra todos de golpe. Si los borrara sobre la marcha, el vecindario que ve cada píxel dependería de cuáles se hubieran procesado antes, el resultado cambiaría con el orden del barrido y la conectividad podría romperse, que es justo lo que las condiciones pretenden evitar.

La comparación es `cv::absdiff` entre los dos esqueletos seguida de `cv::countNonZero` (la diferencia absoluta de [11_02](#11_02)), y los tiempos salen de `std::chrono::high_resolution_clock`.

### Para probar

1. Cambia `thinningStep` para que borre cada píxel en cuanto cumple las condiciones, sin esperar al final de la subpasada. ¿En cuántos píxeles difiere ahora de OpenCV? ¿Se rompe el esqueleto en algún sitio?
2. Ejecútalo sobre `../../data/horse.png`. ¿Cuántas iteraciones hacen falta? ¿Qué relación tienen con el grosor de la parte más ancha de la silueta?
3. Llama a `zhangSuenThinning(skeleton_manual, true)` para ver el esqueleto formándose iteración a iteración. ¿Desde dónde empieza a adelgazar?
4. Ejecuta el programa varias veces y anota los tiempos. ¿Cuánto varían? ¿Qué harías para medirlos de forma más fiable?

<a id="11_05"></a>
## 11_05 · Rellenado con `cv::floodFill`

Código: [`11_05_flood_fill`](../../11_morphological_operations/11_05_flood_fill/main.cpp)

Rellena de color la región conexa que hay bajo el ratón. Es la dilatación condicional del rellenado de huecos del libro, resuelta con una cola, y el teclado permite cambiar el modo de comparación y la conectividad para ver hasta dónde llega el relleno en cada caso. Es también el etiquetado de componentes conexas del capítulo 10 reducido a una sola región: `cv::floodFill` etiqueta la que contiene la semilla, y `cv::connectedComponents`, todas.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_05_flood_fill   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_05_flood_fill                  # fruits.jpg
./11_05_flood_fill mi_foto.jpg      # cualquier imagen, que se lee en color
```

Se abre una ventana, *Flood Fill Demo*, con dos barras, *Lower tolerance* y *Upper tolerance* (de 0 a 255, las dos a 20 al empezar). Un clic con el botón izquierdo rellena con un color al azar la región que contiene el punto. Las teclas son:

| Tecla | Efecto |
|-------|--------|
| `f` | Rango fijo: cada candidato se compara con la semilla (modo inicial) |
| `g` | Rango flotante: cada candidato se compara con su vecino ya aceptado |
| `s` | Simple: tolerancia 0, solo entra el color exacto de la semilla |
| `4`, `8` | Conectividad (4 al empezar) |
| `m` | Activa o desactiva la máscara, que se ve en la ventana *mask* |
| `c` | Alterna entre color y gris, y restaura la imagen |
| `r` | Restaura la imagen original y vacía la máscara |
| `Esc` | Sale |

### Qué mirar

Al arrancar, el programa escribe la ayuda, y cada clic añade una línea con el área rellenada. Estas son cuatro, en modo de rango fijo, conectividad 4 y tolerancias de 20:

```
=== Flood Fill Demo ===
Click on image to fill connected region with random color.

Keyboard controls:
  ESC  - Exit program
  c    - Toggle color/grayscale mode
  m    - Toggle mask visualization
  r    - Restore original image
  s    - Simple mode (exact color match)
  f    - Fixed range mode (compare to seed)
  g    - Gradient mode (compare to neighbors)
  4    - Use 4-connectivity
  8    - Use 8-connectivity

Filled 315 pixels at (256, 240)
Filled 1065 pixels at (100, 100)
Filled 19460 pixels at (400, 350)
Filled 7686 pixels at (50, 450)
```

- **El número es el valor que devuelve `cv::floodFill`**, el área de la región en píxeles. Es la forma de medir sin mirar cuánto ha cambiado el relleno al tocar la tolerancia o la conectividad.
- **Rango fijo frente a rango flotante.** Con rango fijo, todo lo que entra se parece a la semilla, y el relleno se detiene en cuanto la imagen se aleja de ella. Con rango flotante, cada píxel se compara con su vecino ya aceptado, de modo que el frente puede recorrer un degradado entero y acabar en un color que no se parece en nada al de partida: es más expresivo y, por lo mismo, se desborda con facilidad.
- **Con la máscara activada (`m`), los rellenos se bloquean entre sí.** Lo que rellena un clic queda vetado para los siguientes: un segundo relleno se detiene en la frontera del primero, y un clic sobre una zona ya rellenada no rellena nada. En la ventana *mask*, el último relleno sale en blanco y los anteriores en gris.

### Cómo funciona

```cpp
int cv::floodFill(cv::InputOutputArray image, cv::InputOutputArray mask,
                  cv::Point seedPoint, cv::Scalar newVal,
                  cv::Rect * rect = 0,
                  cv::Scalar loDiff = cv::Scalar(),
                  cv::Scalar upDiff = cv::Scalar(),
                  int flags = 4);
```

- `image`: se modifica **en el sitio**. El ejemplo conserva una copia aparte para poder restaurarla con `r`.
- `mask`: debe ser de tipo `CV_8U` y tener **dos píxeles más** en cada dimensión. Ese marco extra le sirve de pared al algoritmo, que así no tiene que comprobar los límites de la imagen en cada paso. Los píxeles no nulos de la máscara **bloquean** la expansión, así que la máscara es también la forma de limitar el relleno a una zona. Sin la tecla `m`, el ejemplo usa la otra versión de la función, la que no lleva máscara.
- `seedPoint`, `newVal`: la semilla (el punto del clic) y el color de relleno. En modo gris, el color al azar se convierte a luminancia con 0,299 R + 0,587 G + 0,114 B.
- `rect`: si se pasa, devuelve la caja envolvente de la región rellenada.
- `loDiff`, `upDiff`: cuánto puede diferir un píxel candidato para entrar en la región, por debajo y por encima. Salen de las dos barras, y en modo simple valen 0.
- `flags`: es un campo empaquetado. En los bits bajos va la conectividad (4 u 8). En los bits 8 a 15, el valor con el que se marca la máscara, de ahí el `mask_value << 8` del código. Y además `cv::FLOODFILL_FIXED_RANGE`, que compara cada candidato con la semilla en lugar de con el vecino ya aceptado, y `cv::FLOODFILL_MASK_ONLY`, que escribe solo en la máscara y deja intacta la imagen.
- Devuelve el **número de píxeles rellenados**, el área de la región.

```cpp
int flags = app.connectivity + (app.mask_value << 8) +
  (app.fill_mode == 1 ? cv::FLOODFILL_FIXED_RANGE : 0);
```

Con la máscara activada, antes de cada llamada el ejemplo rebaja a 128 lo que ya hay en ella (`cv::threshold(app.mask, app.mask, 1, 128, cv::THRESH_BINARY)`) y escribe el relleno nuevo a 255, de modo que en la ventana de la máscara se distingue lo recién rellenado de lo anterior. El 128 sigue sin ser cero y sigue bloqueando: para que un relleno pueda pasar por encima de otro hay que vaciar la máscara, con `r` o desactivándola y volviéndola a activar con `m`.

### Para probar

1. Haz clic en el mismo punto con `f` y con `g`, restaurando con `r` entre uno y otro. ¿Cuánto cambia el área? ¿En qué zonas se desborda el modo flotante?
2. Repite un clic con conectividad 4 y con 8. ¿Hay alguna región en la que la diferencia sea grande? ¿Por dónde se escapa el relleno?
3. Activa la máscara con `m`, rellena una región y haz clic al lado. ¿Dónde se detiene el segundo relleno?
4. Cambia el ejemplo para que use `cv::FLOODFILL_MASK_ONLY` y cuente regiones sin pintar la imagen. ¿Qué tendrías que hacer para etiquetar así todas las regiones de la imagen, como `cv::connectedComponents`?

<a id="11_06"></a>
## 11_06 · Operaciones compuestas

Código: [`11_06_morphology_ex`](../../11_morphological_operations/11_06_morphology_ex/main.cpp)

Recorre con una barra deslizante las cinco operaciones compuestas: apertura, cierre, gradiente morfológico, top-hat y black-hat. Son las secciones de apertura y cierre, de contornos y de top-hat del libro en una sola ventana, todas construidas con `cv::morphologyEx` sobre las dos primitivas de [11_01](#11_01).

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_06_morphology_ex   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_06_morphology_ex                  # horse.png
./11_06_morphology_ex mi_foto.jpg      # cualquier imagen, que se lee en color
```

Se abre una ventana, *Compound Morphological Operations Demo*, con tres barras: *Op* (0 apertura, 1 cierre, 2 gradiente, 3 top-hat, 4 black-hat), *Element* (0 rectángulo, 1 cruz, 2 elipse) y *Kernel size* (n, para un EE de lado 2n + 1). Arranca con una apertura con el rectángulo de 3 × 3. Cualquier tecla la cierra.

### Qué mirar

El programa no escribe nada en la consola. Sube *Kernel size* poco a poco con cada operación:

- **La apertura borra lo claro donde no cabe el EE, y el cierre rellena lo oscuro donde no cabe.** Las dos conservan el tamaño de lo que sobrevive, a diferencia de la erosión y la dilatación sueltas de [11_01](#11_01).
- **El gradiente es una banda a los dos lados de la frontera**, más ancha cuanto mayor es el EE. [11_02](#11_02) la separa en sus dos mitades.
- **El top-hat se queda justo con lo que borra la apertura, y el black-hat con lo que rellena el cierre.** Con un EE pequeño, sobre el caballo casi no queda nada, y a medida que crece aparecen las partes estrechas de la silueta (en el top-hat) y los huecos y entrantes estrechos (en el black-hat).

### Cómo funciona

Todo el ejemplo es una llamada:

```cpp
void cv::morphologyEx(cv::InputArray src, cv::OutputArray dst, int op,
                      cv::InputArray kernel,
                      cv::Point anchor = cv::Point(-1, -1),
                      int iterations = 1,
                      int borderType = cv::BORDER_CONSTANT,
                      const cv::Scalar & borderValue =
                          cv::morphologyDefaultBorderValue());
```

- `op`: la operación. Además de `cv::MORPH_ERODE` y `cv::MORPH_DILATE`, están `cv::MORPH_OPEN` (erosión y luego dilatación), `cv::MORPH_CLOSE` (al revés), `cv::MORPH_GRADIENT` (dilatación menos erosión), `cv::MORPH_TOPHAT` (original menos apertura), `cv::MORPH_BLACKHAT` (cierre menos original) y `cv::MORPH_HITMISS`, que usa [11_03](#11_03).
- `kernel`: en top-hat y black-hat es el que define qué cuenta como «detalle». Sobreviven las partes donde el EE **no** cabe, así que elegir su tamaño es elegir el tamaño de los objetos que se quieren extraer ([11_07](#11_07)).
- `iterations`: en las operaciones compuestas **no** repite la operación, sino cada una de sus mitades. Con 2, la apertura erosiona dos veces y después dilata dos veces, que no es lo mismo que abrir dos veces: abrir dos veces no cambiaría nada, porque la apertura es idempotente.
- `anchor`, `borderType`, `borderValue`: como en `cv::erode` ([11_01](#11_01)).

El ejemplo traduce la posición de la barra a la operación con una tabla de constantes con nombre, en lugar de confiar en los valores numéricos del `enum`, que son un detalle de implementación de OpenCV:

```cpp
static const int OPERATIONS[] = {
  cv::MORPH_OPEN, cv::MORPH_CLOSE, cv::MORPH_GRADIENT,
  cv::MORPH_TOPHAT, cv::MORPH_BLACKHAT
};
cv::morphologyEx(app.src, app.dst, OPERATIONS[morph_operator], element);
```

### Para probar

1. Aplica dos veces seguidas la misma apertura y compara el resultado con el de una sola (`cv::countNonZero` sobre su diferencia). ¿Cuántos píxeles cambian?
2. Pasa `iterations = 2` a `cv::morphologyEx` con el EE de 3 × 3. ¿Se parece más a la apertura con el de 3 × 3 o a la del de 5 × 5?
3. Ejecútalo sobre `../../data/page_uneven.png` con el black-hat y un EE grande. ¿Qué queda del texto? ¿Y de la sombra?
4. Aplica una apertura y después un cierre con el mismo EE, y compáralo con hacerlo en el orden inverso. ¿Dan lo mismo?

<a id="11_07"></a>
## 11_07 · Top-hat e iluminación desigual

Código: [`11_07_tophat_illumination`](../../11_morphological_operations/11_07_tophat_illumination/main.cpp)

Repite el experimento de la sección *Top-hat* del libro sobre la misma página iluminada desde una esquina: umbraliza con Otsu directamente y después de un black-hat, e imprime qué parte de la imagen marca cada vez. Unas barras deslizantes cambian el tamaño del EE y conmutan entre black-hat y top-hat.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_07_tophat_illumination   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_07_tophat_illumination                  # page_uneven.png
./11_07_tophat_illumination mi_pagina.png    # cualquier imagen, que se lee en gris
```

Se abre una ventana, *Top-hat Illumination Demo*, con una rejilla de 2 × 2: la original y Otsu sobre ella arriba, y el resultado del black-hat (o del top-hat) y Otsu sobre él abajo, cada panel con su rótulo. Tiene dos barras: *Op* (0 black-hat, para tinta oscura, 1 top-hat, para detalles claros) y *SE size* (n, de 0 a 30, para una elipse de lado 2n + 1, que empieza en 12, es decir, 25 × 25). Cualquier tecla la cierra.

### Qué mirar

```
=== Uneven illumination and global thresholding ===
Otsu on the original: threshold 114, marks 61.2% of the image
Anything far above the real amount of ink means Otsu has
binarized the SHADOW, not the writing.
black-hat, SE 25: Otsu at 47.0 marks 8.7% (direct Otsu marked 61.2%)
black-hat, SE 25: Otsu at 47.0 marks 8.7% (direct Otsu marked 61.2%)
```

Son las cifras de la figura del libro. La línea del black-hat sale dos veces al arrancar porque la primera la dispara la colocación inicial de la barra del tamaño, y la segunda, la llamada explícita que le sigue. Cada movimiento de una barra añade otra. Con *SE size* en 1 (un EE de 3 × 3):

```
black-hat, SE 3: Otsu at 11.0 marks 3.0% (direct Otsu marked 61.2%)
```

- **Otsu sobre la original marca el 61,2 % de la imagen.** Busca un único umbral global, el 114, y con una iluminación que va de la sombra a la luz se queda con la mitad en sombra, no con la tinta. Compararlo con lo que se espera es la forma de detectar el fallo sin mirar la imagen: un porcentaje muy por encima de la cantidad de tinta significa que Otsu ha binarizado la sombra.
- **Después del black-hat marca el 8,7 %**, con el umbral en 47: el texto, el recuadro y nada más. El black-hat deja el papel en negro y la tinta en blanco, con independencia de la iluminación.
- **Con un EE más pequeño que el grosor de los trazos, el método se desploma.** Con el de 3 × 3, el cierre ya no rellena la tinta, cada trazo se resta a sí mismo y solo sobrevive un 3,0 % de la imagen: se conservan los bordes de los trazos y se pierde su interior.

### Cómo funciona

```cpp
// El EE debe ser mayor que la tinta y menor que la escala
// a la que varía la iluminación
const cv::Mat element = cv::getStructuringElement(
  cv::MORPH_ELLIPSE, cv::Size(2 * morph_size + 1, 2 * morph_size + 1));
cv::morphologyEx(app.gray, corrected, cv::MORPH_BLACKHAT, element);

// La corregida ya no lleva la iluminación: Otsu vuelve a servir
cv::threshold(corrected, otsu_corrected, 0, 255,
              cv::THRESH_BINARY | cv::THRESH_OTSU);
```

- `cv::MORPH_ELLIPSE`: un EE sin dirección privilegiada, que no favorece los trazos horizontales ni los verticales. Aquí la forma importa menos de lo que parece: una cruz de 25 × 25 tiene solo 49 píxeles activos frente a los 477 de la elipse, y se comporta como un EE de menor tamaño efectivo, pero basta mientras siga siendo mayor que el grosor de los trazos. Lo que decide es el tamaño, no la forma.
- `cv::MORPH_BLACKHAT` y `cv::MORPH_TOPHAT`: los dos de [11_06](#11_06). La barra *Op* conmuta al top-hat, que hace lo mismo con los detalles claros sobre fondo oscuro.
- El **sentido del umbral cambia** entre las dos llamadas a `cv::threshold`, y es el error más fácil de cometer: sobre la original la tinta es oscura y hace falta `cv::THRESH_BINARY_INV`, mientras que el black-hat ya la devuelve clara y se umbraliza con `cv::THRESH_BINARY`. Como el top-hat también da detalles claros sobre negro, la segunda umbralización sirve para los dos.

El porcentaje marcado es `cv::countNonZero` de la binaria dividido por el número de píxeles. Los paneles se reducen antes de escribir los rótulos, para que la rejilla quepa en 800 píxeles y el texto se siga leyendo.

### Para probar

1. Sube *SE size* de uno en uno desde 0. ¿A partir de qué tamaño se estabiliza el porcentaje? ¿Qué grosor tienen, entonces, los trazos?
2. Cambia `cv::MORPH_ELLIPSE` por `cv::MORPH_RECT` y por `cv::MORPH_CROSS` con el EE de 25 × 25. ¿Cuánto cambia el porcentaje?
3. Pon *Op* en 1 (top-hat). ¿Qué marca Otsu ahora? ¿Qué hay de claro sobre fondo oscuro en esta página?
4. Ejecútalo sobre `../../data/coins.png`, que tiene una iluminación uniforme. ¿Mejora el black-hat el umbral directo, o lo empeora?

<a id="11_08"></a>
## 11_08 · Distancia y watershed

Código: [`11_08_distance_watershed`](../../11_morphological_operations/11_08_distance_watershed/main.cpp)

Ejecuta el *pipeline* completo de la sección *Segmentación watershed* sobre diez monedas que se tocan por parejas, que la binarización deja en cinco manchas: binariza con Otsu, limpia con una apertura, rellena los huecos, calcula la transformada de distancia, extrae un marcador por moneda de sus máximos y deja que el watershed reparta lo que queda. Encadena casi todo el capítulo y resuelve el problema que el etiquetado de componentes conexas del capítulo 10 no podía abordar.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 11_08_distance_watershed   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./11_08_distance_watershed                  # coins_overlap.png
./11_08_distance_watershed mi_foto.jpg      # objetos oscuros sobre fondo claro
```

No tiene barras. Se abren seis ventanas numeradas: la original (1), la binaria después de la apertura y el rellenado de huecos (2), la transformada de distancia normalizada (3), el primer plano seguro del que salen los marcadores (4), las regiones del watershed, cada una de un color (5), y las líneas del watershed en rojo sobre la original (6). Cualquier tecla las cierra.

### Qué mirar

```
=== Distance Transform + Watershed ===
Interior holes filled: 694
Objects detected (foreground islands): 10

Compare windows 2 and 5: touching coins that formed a single
blob in the binary image are now separated objects.

Press any key to exit...
```

- **Diez objetos a partir de cinco manchas.** En la ventana 2, las monedas que se tocan forman una sola región conexa. La transformada de distancia (ventana 3) pone un máximo en el centro de cada moneda, y al umbralizarla quedan diez islas (ventana 4), una por moneda: son los diez marcadores.
- **694 huecos rellenados.** El relieve de las monedas deja la binaria llena de agujeros. Cada agujero es fondo, así que sin rellenarlos la transformada de distancia encontraría varias crestas dentro de una misma moneda y el recuento saldría mal: 15 objetos en lugar de 10.
- **Las fronteras caen sobre los bordes de la imagen en color** (ventana 6), porque esa es la que inunda el watershed, no la binaria. En nueve monedas, ese borde es su contorno.
- **La moneda de 1 euro pierde su anillo** (ventanas 5 y 6). Está hecha de dos metales, y el borde entre ellos es más fuerte que el que separa el anillo dorado del fondo: el frente del marcador se detiene en el disco plateado, y el fondo se queda con el anillo. El recuento sigue siendo correcto, porque hay un marcador por moneda, pero el área de esa región no es la de la moneda.

### Cómo funciona

```cpp
void cv::distanceTransform(cv::InputArray src, cv::OutputArray dst,
                           int distanceType, int maskSize,
                           int dstType = CV_32F);
```

- `src`: imagen binaria. A cada píxel no nulo se le asigna su distancia al píxel nulo más cercano.
- `dst`: el mapa de distancias, en `CV_32F`, no en 8 bits. Para verlo hay que normalizarlo (el ejemplo usa `cv::normalize` a [0, 1]), y para saber entre qué valores está `cv::minMaxLoc`, que devuelve el mínimo y el máximo de una matriz y dónde están. Ese máximo es además el radio del mayor círculo que cabe dentro del objeto.
- `distanceType`: `cv::DIST_L1`, `cv::DIST_L2` o `cv::DIST_C`, las tres métricas del libro. El ejemplo usa `cv::DIST_L2`.
- `maskSize`: 3, 5 o `cv::DIST_MASK_PRECISE`. Con 3 y 5, la distancia euclídea se **aproxima** propagando pesos con una máscara pequeña en dos barridos, que es muy rápido. Con `cv::DIST_MASK_PRECISE` se calcula exacta, a costa de más tiempo. Para L1 y L∞ el resultado ya es exacto con cualquier máscara. El ejemplo usa 5.

```cpp
void cv::watershed(cv::InputArray image, cv::InputOutputArray markers);
```

- `image`: una imagen de 8 bits y **tres canales**. Con una de un canal la función da error. El ejemplo le pasa la original en color, porque el algoritmo usa las diferencias de color entre vecinos como relieve, y así la frontera cae sobre los bordes reales, para bien (entre dos monedas) y para mal (entre los dos metales de una). La binaria pasada a tres canales también funciona: dentro de las monedas es plana, así que nada detiene un frente antes del contorno, y entre dos monedas que se tocan la frontera queda donde se encuentran los frentes.
- `markers`: matriz `CV_32S` del tamaño de la imagen, que es a la vez entrada y salida. A la entrada, 0 significa «por decidir» y cada valor positivo es una semilla. A la salida, cada píxel lleva la etiqueta de su cuenca y las fronteras valen −1.

Los pasos, en el orden del código:

1. Otsu invertido (`cv::THRESH_BINARY_INV`, las monedas son oscuras) y una apertura con una elipse de 3 × 3 y dos iteraciones (`OPENING_ITERATIONS`).
2. Rellenado de huecos: `cv::findContours` con `cv::RETR_CCOMP` devuelve dos niveles, los contornos exteriores y los de los agujeros. Todo contorno con padre es un agujero, y pintarlo de blanco con `cv::drawContours` lo cierra. Es el rellenado de huecos del libro sin necesidad de semillas. Un cierre morfológico también serviría, pero necesitaría un EE tan grande como el mayor agujero y redondearía el contorno de las monedas.
3. Fondo seguro: la dilatación de la máscara con tres iteraciones (`DILATE_ITERATIONS`). Lo que queda **fuera** de ella es fondo con seguridad.
4. Primer plano seguro: el mapa de distancias umbralizado a `FG_THRESHOLD = 0.5` de su máximo.
5. Zona desconocida: la dilatación menos el primer plano seguro (`cv::subtract`).
6. Marcadores: `cv::connectedComponents` sobre el primer plano seguro.

En el paso 6 hay un desajuste de convenios que hay que salvar a mano y que es la fuente habitual de error: `cv::connectedComponents` etiqueta el fondo como 0, pero para `cv::watershed` el 0 significa «desconocido». Por eso el ejemplo suma 1 a todas las etiquetas, con lo que el fondo pasa a valer 1, y solo después pone a 0 la zona desconocida:

```cpp
const int num_objects = cv::connectedComponents(sure_foreground, markers) - 1;
markers += 1;                   // el fondo pasa de 0 a 1
markers.setTo(0, unknown);      // la banda por decidir vuelve a 0
cv::watershed(src, markers);
```

`FG_THRESHOLD` es la fracción del máximo del mapa de distancias por encima de la cual un píxel se da por interior seguro. Es el parámetro del método: si es demasiado baja, dos monedas comparten marcador, y si es demasiado alta, las pequeñas se quedan sin él.

### Para probar

1. Cambia `FG_THRESHOLD` a 0.3, 0.4, 0.7 y 0.8. ¿Cuántos objetos detecta con cada valor? ¿Entre qué valores salen las diez monedas?
2. Comenta el bucle que rellena los huecos. ¿Cuántos objetos detecta ahora? ¿Qué se ve en la ventana 3?
3. Pasa a `cv::watershed` la binaria convertida a tres canales (`cv::cvtColor(cleaned, x, cv::COLOR_GRAY2BGR)`) en lugar de la original. ¿Qué le pasa a la moneda de 1 euro? ¿Y dónde cae ahora la frontera entre dos monedas que se tocan?
4. Cambia `cv::DIST_L2` por `cv::DIST_L1` y por `cv::DIST_C`. ¿Cambia el número de objetos?

---

[Índice de guías](README.md) · [English version](../en/11_morphological_operations.md)
