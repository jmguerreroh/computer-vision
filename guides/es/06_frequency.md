<!-- source_digest: 0ac4c9920fad -->
# Capítulo 6 · Transformaciones en el dominio de la frecuencia

[English version](../en/06_frequency.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 6 del libro. Cada apartado corresponde a un ejemplo del directorio [`06_frequency`](../../06_frequency/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [06_01](#06_01) | Calcula la DFT de una imagen, centra su espectro, la reconstruye con la inversa, dibuja la onda base de cada frecuencia y filtra con pasos bajos y altos | *Transformada de Fourier*, *La DFT en la práctica* y *Filtrado en el dominio de la frecuencia* |
| [06_02](#06_02) | Calcula la DCT, conserva solo un bloque de 64 × 64 coeficientes y mide con el PSNR lo que se pierde | *Transformada del coseno* |
| [06_03](#06_03) | Programa la transformada de Haar y elimina ruido encogiendo los coeficientes de detalle | *Transformada de wavelets* |
| [06_04](#06_04) | Filtra una imagen con un banco de cuatro filtros de Gabor y muestra cada kernel junto a su respuesta | *Filtros de Gabor* |
| [06_05](#06_05) | Oscurece una fotografía con un foco de luz sintético y lo corrige con el filtro homomórfico | *Filtrado homomórfico* |

<a id="06_01"></a>
## 06_01 · Transformada de Fourier

Código: [`06_01_dft`](../../06_frequency/06_01_dft/main.cpp), [`frequencies.cpp`](../../06_frequency/06_01_dft/frequencies.cpp) y [`filtering.cpp`](../../06_frequency/06_01_dft/filtering.cpp)

Calcula la DFT de una imagen en gris, muestra su espectro de magnitud antes y después de llevar la componente continua al centro, deshace ese desplazamiento y reconstruye la imagen con la transformada inversa. La carpeta trae otros dos programas: `frequencies.cpp`, que dibuja la onda base `cos(2π(ux/W + vy/H))` de una frecuencia `(u, v)` o reconstruye una imagen sumando sus ondas base una a una, y `filtering.cpp`, que filtra una imagen multiplicando su espectro por una máscara, con pasos bajos y altos, ideales y de Butterworth.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 06_01_dft 06_01_dft_frequencies 06_01_dft_filtering   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./06_01_dft                                      # starry_night.png
./06_01_dft mi_foto.jpg                          # cualquier imagen, se lee en gris
./06_01_dft_frequencies --u=3 --v=1              # solo la onda base de (u, v) = (3, 1)
./06_01_dft_frequencies                          # reconstrucción progresiva a 64 × 64
./06_01_dft_frequencies --maxfreq=8              # solo con las frecuencias hasta 8
./06_01_dft_filtering                            # shapes.png, D0 = 30 y orden 2
./06_01_dft_filtering mi_foto.jpg --d0=60 --n=1  # otra imagen, otro radio y otro orden
```

`06_01_dft` abre cinco ventanas: *Original Image*, *Spectrum Before DC Shift*, *Spectrum After DC Shift*, *Spectrum After Rearrangement* y *Reconstructed (IDFT)*. Cualquier tecla las cierra.

`06_01_dft_frequencies` tiene dos modos. Con `--u` y `--v` (siempre los dos) dibuja solo esa onda base, de 256 × 256 si no se indica `--size`, en una ventana que se cierra con cualquier tecla. Sin ellos, redimensiona la imagen a un cuadrado de lado `--size` y abre una ventana con tres paneles: la imagen, la onda base de la frecuencia actual y la reconstrucción con las frecuencias sumadas hasta ese momento. El título muestra `(u, v)`, cuántas frecuencias lleva y la magnitud del coeficiente. La barra espaciadora pausa y reanuda, y Q o Esc salen. Al llegar a la última frecuencia se detiene, y cualquier tecla menos la barra espaciadora la cierra.

Este segundo modo trabaja por defecto a 64 × 64, porque cada fotograma añade una frecuencia y calcula una DFT inversa: con `--size=256` ya son 129 × 129 fotogramas. `--maxfreq` limita `u` y `v`. Sin él se llega a la mitad del tamaño, que es el espectro entero, porque a partir de ahí los coeficientes son los conjugados de los ya sumados.

`06_01_dft_filtering` abre cuatro ventanas: *Original Image*; *Masks H(u, v)*, con el centro de las cuatro máscaras; *Low-pass*, con los dos pasos bajos; y *High-pass (+128)*, con los dos pasos altos. Cualquier tecla las cierra.

### Qué mirar

Salida de `./06_01_dft`:

```
Image loaded: 1405x1120 pixels
DFT computed successfully

Windows displayed:
  - Original grayscale image
  - Magnitude spectrum before centering
  - Magnitude spectrum (centered)
  - Magnitude spectrum after rearrangement
  - Reconstructed image from IDFT

Press any key to exit...
```

Salida de `./06_01_dft_frequencies`:

```
Reference image loaded: 1405x1120
Basis wave size: 64x64
Computing DFT...
DFT size: 64x64
Max frequency: 32

Starting animation loop...
Press SPACE to pause/resume, Q or ESC to quit
```

Salida de `./06_01_dft_filtering`:

```
Image: 750x750   Spectrum: 750x750
Cutoff radius D0 = 30, Butterworth of order 2

                             min     max    mean
  Original                   0.0   255.0   240.3
  Ideal low-pass           -53.2   290.0   240.3
  Butterworth low-pass     -17.1   263.8   240.3
  Ideal high-pass         -199.6   142.6     0.0
  Butterworth high-pass   -201.7   133.2     0.0

Press any key to exit...
```

- **Sin centrar, las bajas frecuencias están en las cuatro esquinas.** Compara *Spectrum Before DC Shift* con *Spectrum After DC Shift*: tras el intercambio de cuadrantes se reúnen en el centro, que es como se suele dibujar el espectro.
- **Desplazar dos veces deja el espectro como estaba.** *Spectrum After Rearrangement* vuelve a tener la componente continua en las esquinas, que es donde la espera `cv::idft`.
- **El espectro que se ve es solo la magnitud**, comprimida con un logaritmo. La fase no se dibuja, pero sigue en la matriz compleja y es la que permite reconstruir la imagen.
- **En la reconstrucción progresiva, las primeras frecuencias son las que más pesan.** Mira la magnitud del título mientras avanza: la de `(0, 0)` es la suma de todos los píxeles, y su onda es blanca porque vale 1 en todas partes.
- **El filtro ideal deja anillos.** En *Low-pass*, el corte abrupto rodea las figuras de ondas y las llena de manchas, el *ringing* del libro, y el resultado va de −53 a 290 cuando la imagen va de 0 a 255. Con el mismo radio, el de Butterworth se queda entre −17 y 264, y los anillos no se aprecian.
- **El paso alto se queda con los bordes.** Es lo que le falta al paso bajo, 1 − H, y por eso los anillos del ideal aparecen en los dos. Al anular el coeficiente (0, 0) se pierde la media: las zonas lisas valen 0, y el resultado tiene valores negativos. Para verlos se suma 128, y el gris medio de la ventana es el cero.
- **El paso bajo conserva la media**, 240,3, porque H vale 1 en el centro del espectro.

### Cómo funciona

La transformada es una sola llamada:

```cpp
void cv::dft(cv::InputArray src, cv::OutputArray dst,
             int flags = 0, int nonzeroRows = 0);
```

- `src`: imagen en punto flotante. Con un canal se interpreta como señal real y con dos, como parte real e imaginaria.
- `dst`: resultado. Por defecto se devuelve en el formato compacto CCS, que guarda solo la mitad de los coeficientes porque la otra mitad es su conjugada. Con `cv::DFT_COMPLEX_OUTPUT` se obtienen los dos canales completos, que es lo cómodo para calcular después la magnitud.
- `flags`: modificadores de la operación (los de la inversa se ven más abajo).
- `nonzeroRows`: si es mayor que cero, solo se procesan esas filas, una optimización para imágenes rellenadas con ceros.

La imagen viaja en **dos canales**. La DFT lleva números complejos a números complejos, mientras que una imagen es una señal real: por eso `computeDFT` construye una matriz `CV_32FC2` cuyo primer canal es la imagen y cuyo segundo canal es una matriz de ceros, la parte imaginaria de la entrada, y une ambos con `cv::merge`. A la salida, para cada frecuencia `(u, v)`, el primer canal guarda `Re(u, v)` y el segundo `Im(u, v)`. Por eso el espectro no puede mostrarse tal cual: `computeSpectrum` los separa con `cv::split`, los combina con `cv::magnitude`, que calcula `sqrt(Re² + Im²)` elemento a elemento, toma `log(1 + magnitud)` y normaliza a [0, 1] para poder verlo.

Antes de transformar, `computeDFT` amplía la imagen con ceros por la derecha y por abajo hasta el tamaño que devuelve `cv::getOptimalDFTSize`, con `cv::copyMakeBorder`. La DFT se calcula mucho más rápido con tamaños que factorizan en potencias de 2, 3 y 5: es la condición que aprovecha el algoritmo de Cooley y Tukey, que descompone la transformada de tamaño compuesto en transformadas menores y baja el coste de O(N²) a O(N log N).

OpenCV no tiene una función equivalente a `fftshift` de NumPy. El ejemplo la programa (`fftShift`): define los cuatro cuadrantes como regiones de interés (`cv::Rect`) y los intercambia en diagonal. Para que los cuadrantes sean iguales, las dimensiones tienen que ser pares, y por eso `computeDFT` rellena hasta el primer tamaño óptimo par (1440 × 1152 con `starry_night.png`). Como el intercambio es su propia inversa, la misma función sirve para centrar el espectro y para devolverlo a su sitio.

Para volver al dominio espacial se usa la inversa:

```cpp
void cv::idft(cv::InputArray src, cv::OutputArray dst,
              int flags = 0, int nonzeroRows = 0);
```

- Equivale a `cv::dft` con el flag `cv::DFT_INVERSE`, y las dos formas son intercambiables.
- `cv::DFT_SCALE` aplica el factor 1/(WH) de la DFT inversa. OpenCV **no** lo aplica por omisión, así que sin él la imagen sale multiplicada por el número de píxeles. `06_01_dft` puede prescindir de él porque normaliza el resultado a [0, 1] para verlo, pero si se quieren los niveles de gris reales hay que pasarlo.
- `cv::DFT_REAL_OUTPUT` devuelve solo la parte real. La imagen de partida era real, así que la parte imaginaria de la reconstrucción debería ser nula, pero queda un residuo diminuto por el redondeo en coma flotante, y este flag lo descarta.
- Antes de invertir hay que **deshacer el intercambio de cuadrantes**: la inversa espera la componente continua en las esquinas. Reconstruir a partir del espectro centrado multiplica la imagen por un patrón de tablero.

`filtering.cpp` sigue el proceso completo del libro: DFT, espectro centrado, producto por la máscara `H`, desplazamiento deshecho e inversa. `distanceToCenter` calcula la distancia `D(u, v)` de cada coeficiente al centro, y de ella salen las dos máscaras paso bajo: la ideal con `cv::threshold`, y la de Butterworth con `1 / (1 + (D/D₀)²ⁿ)`, donde D₀ es el radio de corte y n el orden. Las de paso alto son `1 − H`. El producto se hace con:

```cpp
void cv::mulSpectrums(cv::InputArray a, cv::InputArray b, cv::OutputArray c,
                      int flags, bool conjB = false);
```

- `a`, `b`: dos espectros del mismo tamaño, que se multiplican elemento a elemento con aritmética compleja. La máscara es real, así que se le añade un segundo canal de ceros: cambia la magnitud de cada coeficiente y deja su fase como estaba.
- `flags`: opciones, como `cv::DFT_ROWS` para tratar cada fila por separado. Aquí, 0.
- `conjB`: con `true` conjuga el segundo espectro, que da la correlación en lugar de la convolución.

Aquí la inversa sí lleva `cv::DFT_SCALE`, y el resultado no se normaliza a [0, 1]: así queda en niveles de gris y se ve cuánto se sale cada filtro del rango de partida. Al mostrarlo, `convertTo` satura lo que queda fuera de [0, 255].

`frequencies.cpp` usa las mismas piezas, pero sin rellenar la imagen, para que la onda que dibuja sea exactamente la del coeficiente que suma. `basicWave` evalúa la onda base `cos(2π(ux/W + vy/H))` píxel a píxel. En el modo de reconstrucción, cada fotograma copia el coeficiente `F(u, v)` en un espectro que empieza a cero, junto con su conjugado en `(W − u, H − v)`, porque una imagen real tiene un espectro con simetría conjugada y sin el par la inversa no sería real. Como el recorrido solo pasa por `u` y `v` positivas, añade a la vez la onda inclinada hacia el otro lado, `(u, H − v)`, con su propio par en `(W − u, v)`: sin ellas faltaría casi la mitad del espectro. Después invierte con `cv::DFT_SCALE | cv::DFT_REAL_OUTPUT`, esta vez con la escala, porque la reconstrucción se muestra en niveles de gris sin normalizar.

### Para probar

1. Pasa `cv::DFT_SCALE` a `cv::idft` y quita la normalización a [0, 1]. ¿Salen los niveles de gris de la imagen original? Para verla, convierte el resultado a `CV_8U` o divídelo entre 255: `cv::imshow` espera las imágenes de coma flotante en [0, 1] y la enseñaría toda blanca.
2. Reconstruye a partir de `shifted_complex`, el espectro centrado, en lugar de `rearranged`. ¿Qué aparece en la imagen?
3. Quita de `computeDFT` el ajuste a tamaño par. `fftShift` recortará entonces la última fila del espectro de `starry_night.png` (1125 filas). ¿Cómo queda la reconstrucción, y por qué?
4. Con `./06_01_dft_frequencies`, pausa con la barra espaciadora en cuanto la reconstrucción se reconozca. ¿Cuántas frecuencias lleva sumadas según el título?
5. Ejecuta `./06_01_dft_filtering` con `--n=1` y con `--n=8`. ¿Con cuál se parece más el filtro de Butterworth al ideal? ¿Con cuál no se sale el paso bajo del rango de la imagen?
6. Suma en `filtering.cpp` el paso bajo y el paso alto del mismo tipo. ¿Qué imagen sale, y por qué?
7. Intercambia las fases de dos imágenes del mismo tamaño, como `building_facade.png` y `coins.png`: saca la magnitud y la fase de cada DFT con `cv::cartToPolar`, junta la magnitud de una con la fase de la otra con `cv::polarToCart` e invierte. ¿Cuál de las dos imágenes se reconoce en cada resultado? Si las tuyas no miden lo mismo, recórtalas antes.

<a id="06_02"></a>
## 06_02 · Transformada del coseno

Código: [`06_02_dct`](../../06_frequency/06_02_dct/main.cpp)

Calcula la DCT de una imagen en gris, muestra sus coeficientes en escala logarítmica y la reconstruye con la DCT inversa. Después repite el experimento de compresión del libro: anula todos los coeficientes fuera del bloque de 64 × 64 de la esquina superior izquierda, reconstruye y mide con el PSNR cuánta calidad se ha perdido.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 06_02_dct   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./06_02_dct                 # starry_night.png
./06_02_dct mi_foto.jpg     # cualquier imagen, se lee en gris
```

Se abren cinco ventanas: *Original Image*, *DCT Coefficients (log scale)*, *IDCT Reconstruction*, *Compressed DCT Coefficients* y *Compressed Reconstruction*. Cualquier tecla las cierra.

### Qué mirar

```
Image loaded: 1405x1120 pixels
Padded to even dimensions: 1406x1120
DCT computed successfully
IDCT computed - image reconstructed

Compression Statistics:
  Keeping 64x64 of 1405x1120 coefficients
  Data retained: 0.260295%
  Compression ratio: 384.18:1
  Reconstruction PSNR: 21.0324 dB
...
```

- **La imagen tiene un número impar de columnas**, de ahí la línea `Padded to even dimensions`: `cv::dct` solo acepta dimensiones pares, y el ejemplo añade una columna replicando el borde.
- **Los coeficientes grandes están en la esquina superior izquierda** sin reordenar nada, a diferencia del espectro de [06_01](#06_01).
- **Con el 0,26 % de los coeficientes, el PSNR es de 21,03 dB.** Compara *Compressed Reconstruction* con *Original Image* para ver qué conserva el bloque de baja frecuencia y qué se pierde con el resto.
- **La reconstrucción completa (*IDCT Reconstruction*) no necesita ningún factor de escala**, al contrario que la DFT inversa.

### Cómo funciona

```cpp
void cv::dct(cv::InputArray src, cv::OutputArray dst, int flags = 0);
```

- `src`: imagen en punto flotante de **un solo canal**, a diferencia de `cv::dft`. Sus dimensiones deben ser pares, y por eso el ejemplo las ajusta antes con `cv::copyMakeBorder` y `cv::BORDER_REPLICATE`. La imagen se pasa a `CV_32F` en [0, 1].
- `dst`: matriz de coeficientes, del mismo tamaño que la entrada. Las bajas frecuencias quedan en la esquina superior izquierda.
- `flags`: `cv::DCT_ROWS` transforma cada fila por separado, y `cv::DCT_INVERSE` calcula la transformada inversa.

Los coeficientes pueden ser negativos, así que para verlos el ejemplo toma su valor absoluto, calcula `log(1 + |C|)` y normaliza a [0, 1].

La inversa tiene su propia función:

```cpp
void cv::idct(cv::InputArray src, cv::OutputArray dst, int flags = 0);
```

- No hace falta ningún flag de escala: la DCT de OpenCV está normalizada, de modo que `idct(dct(f))` devuelve la imagen original en su rango.
- Tampoco hay que reordenar nada.
- El ejemplo la usa **dos veces**: con todos los coeficientes, lo que reconstruye la imagen, y con el bloque recortado. Para recortarlo pone a cero dos regiones de interés, la franja de la derecha (altas frecuencias horizontales) y la de abajo (altas frecuencias verticales).

La calidad se mide con el PSNR, 10 log₁₀(R² / MSE) en decibelios, creciente cuanto más se parecen las dos imágenes, entre la imagen original y la reconstrucción con el bloque recortado:

```cpp
double cv::PSNR(cv::InputArray src1, cv::InputArray src2, double R = 255.);
```

- `src1`, `src2`: las dos imágenes, del mismo tamaño y tipo.
- `R`: el **valor máximo** que puede tomar un píxel. Por omisión vale 255, lo correcto para imágenes de 8 bits, pero con flotantes en [0, 1], como aquí, hay que pasar `R = 1.0`. Olvidarlo suma 20 log₁₀(255) ≈ 48 dB al resultado y hace que cualquier reconstrucción parezca perfecta.

### Para probar

1. Quita el tercer argumento de `cv::PSNR`. ¿Cuánto cambia el valor impreso?
2. En lugar del bloque cuadrado, conserva los coeficientes con `u + v < K`, un triángulo como el del recorrido en zigzag de JPEG. Con un número parecido de coeficientes, ¿sube o baja el PSNR?
3. Aplica la DCT por bloques de 8 × 8, como JPEG, y conserva en cada bloque solo la esquina de 2 × 2. ¿Qué artefacto aparece?
4. Ejecútalo sobre `../../data/test_chart.png`. ¿Qué zonas de la carta sufren más con el recorte?

<a id="06_03"></a>
## 06_03 · Transformada de wavelets

Código: [`06_03_wavelet_denoising`](../../06_frequency/06_03_wavelet_denoising/main.cpp)

OpenCV no incluye transformada wavelet, así que este ejemplo programa la de Haar a mano, recorriendo los bloques de 2 × 2 de la imagen y colocando cada subbanda en su cuadrante. La usa para eliminar ruido: atenúa los coeficientes de detalle pequeños, que es donde se reparte el ruido, y reconstruye con la transformada inversa. Para saber si funciona, parte de una imagen limpia, le añade un ruido conocido y mide con el PSNR cuánto se acerca el resultado al original, junto a un filtro gaussiano como referencia. También puede trabajar sobre el vídeo de la cámara.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 06_03_wavelet_denoising   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./06_03_wavelet_denoising                  # building_facade.png, con ruido añadido
./06_03_wavelet_denoising mi_foto.jpg      # cualquier imagen, se lee en gris
./06_03_wavelet_denoising --camera         # cámara 0, en tiempo real y sin ruido añadido
```

Con una imagen se abren cinco ventanas: *Original Image*, *Noisy Image*, *Wavelet Coefficients*, *Denoised Image* y *Gaussian 5x5*, y cualquier tecla las cierra. Con la cámara, las ventanas son *Original*, *Wavelet Coefficients* y *Denoised*. La barra espaciadora guarda el fotograma actual como `frame_000.jpg`, `frame_001.jpg`, etc., y Q o Esc salen. No hay opción para leer un archivo de vídeo.

### Qué mirar

```
=== Haar Wavelet Image Denoising ===
Image: ../../data/building_facade.png
Decomposition levels: 3
Shrinkage type: Garrot
Threshold: 30
Original size: 1448x1086 pixels
Padded from 1448x1086 to 1448x1088 (divisible by 8)

PSNR against the clean image (higher is better):
  noisy (sigma 20): 22.1815 dB
  wavelet:          26.1201 dB
  Gaussian 5x5:     25.5089 dB
```

- **La wavelet recupera unos 4 dB y gana al filtro gaussiano**, por poco en decibelios y con claridad a la vista: compara los bordes de las ventanas en *Denoised Image* y en *Gaussian 5x5*. La gaussiana promedia los bordes igual que el ruido, mientras que el umbral conserva los coeficientes grandes, que son los de los bordes.
- **La ventaja depende de la imagen.** En una fachada, casi todo son zonas lisas con bordes nítidos. En *starry_night.png*, llena de textura fina, los detalles de la imagen son tan pequeños como el ruido y gana la gaussiana.
- ***Wavelet Coefficients* muestra la pirámide de tres niveles.** La aproximación queda en la esquina superior izquierda, a 1/8 del tamaño, y los detalles se dibujan alrededor del gris medio, que es el cero.
- **La imagen se rellena hasta ser divisible entre 2 elevado al número de niveles**: con tres niveles, las 1086 filas pasan a 1088.

### Cómo funciona

`haarWaveletTransform` toma cada bloque de 2 × 2 (`p00`, `p01`, `p10`, `p11`) y calcula cuatro coeficientes, cada uno en su cuadrante:

- aproximación (LL, PB/PB en el libro, arriba a la izquierda): `(p00 + p01 + p10 + p11) / 2`,
- detalle horizontal (LH, PB/PA en el libro, arriba a la derecha): `(p00 + p01 − p10 − p11) / 2`, la diferencia entre filas, que responde en los bordes horizontales,
- detalle vertical (HL, PA/PB en el libro, abajo a la izquierda): `(p00 − p01 + p10 − p11) / 2`, la diferencia entre columnas, que responde en los verticales,
- detalle diagonal (HH, PA/PA en el libro, abajo a la derecha): `(p00 − p01 − p10 + p11) / 2`.

El factor 1/2, el mismo a la ida y a la vuelta, hace ortonormal la transformada: conserva la energía, el ruido tiene la misma desviación típica en las cuatro subbandas que en la imagen y un único umbral sirve para todas. A cambio, la aproximación vale el doble de la media del bloque, no la media. Con varios niveles, cada iteración vuelve a transformar el cuadrante de aproximación, a mitad de tamaño, lo que produce la pirámide.

La inversa, `inverseHaarWavelet`, recorre los niveles del más grueso al más fino y es donde se elimina el ruido:

```cpp
static void inverseHaarWavelet(cv::Mat & src, cv::Mat & dst, int nIterations,
                               ShrinkageType shrinkageType = SHRINK_NONE,
                               float threshold = 50.0f);
```

- `src`: los coeficientes, en `CV_32FC1`. La función los modifica.
- `dst`: la imagen reconstruida, del mismo tamaño.
- `nIterations`: número de niveles, el mismo que en la transformada directa.
- `shrinkageType`: cómo se encogen los tres coeficientes de detalle de cada bloque antes de reconstruirlo. La aproximación nunca se toca.
- `threshold`: el umbral `T`. El ejemplo usa `SHRINK_GARROT` y `T = 30`, una vez y media la desviación típica del ruido (20).

Los tres métodos anulan los coeficientes con `|d| ≤ T` y difieren en qué hacen con los demás:

- **Duro** (`SHRINK_HARD`): los conserva intactos. Es el más simple, pero el salto en `T` introduce artefactos.
- **Suave** (`SHRINK_SOFT`): les resta `T`, `sgn(d) · (|d| − T)`. Da resultados más naturales a costa de atenuar un poco los bordes.
- **Garrote** (`SHRINK_GARROT`): `d − T²/d`, una solución intermedia que reduce mucho los coeficientes cercanos a `T` y apenas toca los grandes.

El umbral marca el compromiso: demasiado bajo no elimina el ruido y demasiado alto se lleva por delante la textura de la imagen.

### Para probar

1. Cambia `NUM_LEVELS` a 1 y a 5. ¿Cómo cambian el PSNR y *Wavelet Coefficients*, y por qué un solo nivel elimina menos ruido?
2. Compara `SHRINK_HARD`, `SHRINK_SOFT` y `SHRINK_GARROT` con el mismo umbral. ¿Cuál da el mejor PSNR y cuál deja más artefactos a la vista?
3. Prueba `THRESHOLD` con 15, 60 y 100. ¿Dónde está el máximo del PSNR, y qué desaparece de la fachada al pasarse?
4. Con `SHRINK_NONE`, mide con `cv::norm` la diferencia entre la imagen rellenada y la reconstruida. ¿Es exactamente cero?

<a id="06_04"></a>
## 06_04 · Banco de filtros de Gabor

Código: [`06_04_gabor_bank`](../../06_frequency/06_04_gabor_bank/main.cpp)

Construye cuatro filtros de Gabor a 0°, 45°, 90° y 135°, los aplica a una imagen en gris y muestra cada kernel junto a su respuesta, como en la figura del banco de filtros del libro. Aunque el filtro selecciona frecuencias, se aplica por convolución espacial con `cv::filter2D`.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 06_04_gabor_bank   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./06_04_gabor_bank                 # building_facade.png
./06_04_gabor_bank mi_foto.jpg     # cualquier imagen, se lee en gris
```

Se abren nueve ventanas: *Original*, los cuatro kernels (*Kernel 0 deg* a *Kernel 135 deg*, ampliados a 128 × 128 sin interpolar) y las cuatro respuestas (*Response 0 deg* a *Response 135 deg*). Cualquier tecla las cierra.

### Qué mirar

```
=== Gabor Filter Bank ===
Kernel: 31x31  sigma=4  lambda=10  gamma=0.5
Orientations: 4 (0, 45, 90, 135 degrees, clockwise)
  theta = 0 deg -> responds to structures oriented at 90 deg
  theta = 45 deg -> responds to structures oriented at 135 deg
  theta = 90 deg -> responds to structures oriented at 0 deg
  theta = 135 deg -> responds to structures oriented at 45 deg
...
```

- **`theta` es la normal a las franjas, no su dirección.** El filtro de 0° responde a las estructuras a 90°, es decir, verticales. Compara cada kernel con su respuesta.
- **Los ángulos crecen en sentido horario**, porque en una imagen el eje y apunta hacia abajo. Por eso el filtro de 45°, cuyas franjas van a 135°, las dibuja como `/`, y el de 135°, como `\`.
- **La fachada enciende sobre todo dos filtros**: el de 0°, en las líneas verticales, y el de 90°, en las horizontales. Los dos oblicuos responden con menos de la mitad de fuerza que el de 0°.
- **Las respuestas tienen signo.** Se muestran como 0,5 + r / (2 · máx), con el máximo de las cuatro, de modo que el gris medio es respuesta nula y los brillos de las cuatro ventanas se pueden comparar entre sí.
- **Con `psi = 0` el filtro es par**, y su respuesta oscila con las propias franjas de la textura. El ejemplo no calcula la energía (ver el apartado siguiente).

### Cómo funciona

Cada kernel sale de:

```cpp
cv::Mat cv::getGaborKernel(cv::Size ksize, double sigma, double theta,
                           double lambd, double gamma,
                           double psi = CV_PI*0.5, int ktype = CV_64F);
```

- `ksize`: tamaño del kernel, impar (31 × 31). Debe ser lo bastante grande para contener la envolvente gaussiana completa: unos 6σ a través de las franjas y 6σ/γ a lo largo. Si se queda corto, el filtro aparece truncado y responde a frecuencias que no le corresponden.
- `sigma`, `lambd`, `gamma`: anchura de la envolvente (4), longitud de onda en píxeles (10) y relación de aspecto (0,5), los mismos parámetros de la ecuación del filtro en el libro. Un `gamma` menor que 1 alarga el filtro en el sentido de las franjas y lo hace más selectivo en orientación.
- `theta`: orientación **en radianes**, no en grados. El bucle la recorre como `i · π / 4`.
- `psi`: fase. Con 0 se obtiene el filtro par y con `CV_PI/2` el impar. El valor por omisión es el impar, y el ejemplo pasa 0. Combinando las dos respuestas con `cv::magnitude` se obtiene la energía del filtro, que a diferencia de la respuesta directa no oscila con las franjas.
- `ktype`: tipo del kernel, `CV_32F` o `CV_64F`. Conviene que coincida con el de la imagen, que aquí se pasa a `CV_32F` en [0, 1], para no forzar conversiones en cada filtrado.

Con `psi = 0` el kernel no suma cero, y respondería también a las zonas lisas, con más fuerza cuanto más claras. Por eso el ejemplo le resta su media. Después lo divide por la suma de sus valores absolutos, `cv::norm(kernel, cv::NORM_L1)`, para que la respuesta no salga de [−1, 1].

El filtrado es `cv::filter2D(src, response, CV_32F, kernel)`, la misma convolución (en realidad, correlación) que se desmonta en el ejemplo [`04_02_convolution`](../../04_pixel_and_filtering/04_02_convolution/main.cpp).

### Para probar

1. Calcula también la respuesta con `psi = CV_PI/2` y combina las dos con `cv::magnitude`. ¿Sigue oscilando el mapa con las franjas?
2. Reduce `KERNEL_SIZE` a 11 sin tocar `SIGMA`. ¿Qué le pasa al kernel?
3. Cambia `GAMMA` a 1. ¿Responden más las orientaciones vecinas?
4. Ejecútalo sobre `../../data/test_chart.png` con `LAMBDA` a 20. ¿Qué zonas de la carta se encienden?
5. Pon `LAMBDA` a 5 y ejecútalo sobre `../../data/test_chart.png`, la carta de prueba del libro, y mira las texturas orientadas (fila 2, columna 4 de la carta): cuatro rejillas a 0°, 45°, 90° y 135°, cada una con su frecuencia. ¿Qué rejillas encienden un filtro, y por qué las demás no encienden ninguno?

<a id="06_05"></a>
## 06_05 · Filtrado homomórfico

Código: [`06_05_homomorphic_filter`](../../06_frequency/06_05_homomorphic_filter/main.cpp)

Recorre la cadena completa del filtrado homomórfico: logaritmo, DFT, producto por la función de transferencia, DFT inversa y exponencial. Para poder medir el efecto, primero oscurece una fotografía bien expuesta multiplicándola por un foco de luz sintético, de modo que la imagen sin degradar queda como referencia. Termina midiendo el contraste local de la zona en sombra y la diferencia de brillo entre la zona iluminada y la sombreada.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 06_05_homomorphic_filter   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./06_05_homomorphic_filter                 # building_facade.png
./06_05_homomorphic_filter mi_foto.jpg     # cualquier imagen bien expuesta, se lee en gris
```

Se abren cuatro ventanas: *Reflectance (undegraded)*, *Illumination*, *Observed = illumination x reflectance* y *After the homomorphic filter*. Cualquier tecla las cierra.

### Qué mirar

```
=== Homomorphic Filtering Demo ===
gammaL = 0.25, gammaH = 1.4, D0 = 8

Local contrast in the shaded area (31x31 window):
  observed:   13.5775
  filtered:   42.1983
  undegraded: 38.2928   <- the reference, what the filter is trying to recover

Brightness of the lit area divided by the shaded one:
  observed: 2.3198   filtered: 1.09969

Press any key to exit...
```

- **El contraste local de la sombra se recupera, y de más.** Pasa de 13,58 a 42,20, por encima de los 38,29 de la imagen sin degradar: con γ<sub>H</sub> = 1,4, el filtro no solo deshace la iluminación, sino que también realza el detalle.
- **La iluminación queda casi uniforme.** La zona iluminada era 2,32 veces más brillante que la sombreada, y tras el filtro solo 1,10.
- Son prácticamente las cifras que cita la sección del libro, calculadas allí con otra implementación.

### Cómo funciona

`homomorphicFilter` encadena cinco pasos:

1. Amplía la imagen al tamaño óptimo para la DFT con `cv::getOptimalDFTSize`, **replicando** el borde en lugar de rellenarlo con ceros: un marco de ceros se convertiría en un marco negro al tomar logaritmos. Después calcula `log(1 + f)`.
2. Calcula la DFT con `cv::DFT_COMPLEX_OUTPUT`.
3. Multiplica la parte real y la imaginaria por `H`.
4. Invierte con `cv::DFT_SCALE | cv::DFT_REAL_OUTPUT` (ver [06_01](#06_01)).
5. Deshace el logaritmo con `exp(g) − 1` y vuelve a 8 bits con `rescaleRobust`. La exponencial no está acotada, así que ese reescalado descarta el 1 % de píxeles de cada extremo antes de llevar el resultado a [0, 255]. Por último recorta el relleno.

El núcleo del ejemplo es la construcción del filtro:

```cpp
cv::Mat buildTransferFunction(cv::Size size);
```

- Evalúa H(u, v) = (γ<sub>H</sub> − γ<sub>L</sub>) · [1 − exp(−c · D²(u, v) / D₀²)] + γ<sub>L</sub>. La ganancia de las frecuencias bajas es γ<sub>L</sub> = 0,25, la de las altas es γ<sub>H</sub> = 1,4, el radio de corte es D₀ = 8 y c = 1 fija lo brusco que es el paso de una a otra. Recibe el tamaño del espectro ya ampliado y devuelve una matriz `CV_32F` de ese tamaño.
- La distancia `D` se mide a la **esquina más próxima**, no al centro de la matriz. `cv::dft` deja la componente continua en `(0, 0)` y el espectro enrollado, así que construir `H` en esa disposición evita intercambiar cuadrantes.
- El filtro es real, de modo que multiplica por igual la parte real y la imaginaria: cambia la amplitud de cada frecuencia y deja intacta su fase, es decir, la posición de las estructuras en la imagen.

La degradación (`applySyntheticIllumination`) multiplica la imagen por un campo gaussiano que va de 0,22, la luz ambiente, a 1 bajo el foco, arriba a la derecha. Como su máximo es 1, ningún píxel satura. El contraste local (`localContrast`) es la desviación típica en ventanas de 31 × 31, promediada en la zona en sombra. Las dos zonas medidas se definen como fracciones del tamaño de la imagen, así que siguen en el mismo sitio con otras fotografías.

### Para probar

1. Pon `GAMMA_L = 1`, de modo que el filtro no atenúe las bajas frecuencias. ¿Cuál de las dos cifras cambia más?
2. Cambia `D0` a 2 y a 32. ¿Qué le pasa al cociente de brillo y al contraste?
3. Rellena con ceros (`cv::BORDER_CONSTANT`) en lugar de replicar. ¿Qué aparece en los bordes del resultado?
4. Sustituye `rescaleRobust` por `cv::normalize` con `cv::NORM_MINMAX`. ¿Cómo cambia el aspecto del resultado?

---

[Índice de guías](README.md) · [English version](../en/06_frequency.md)
