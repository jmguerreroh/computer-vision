<!-- source_digest: ca225b0d1f44 -->
# Notación

[English version](../en/notation.md) · [Índice de guías](README.md)

Esta página es el apéndice de notación del libro, que se publica aquí en lugar de en el volumen impreso. Las remisiones a capítulos, ecuaciones y secciones son al libro.

Este apéndice reúne los símbolos empleados a lo largo del libro. Salvo indicación expresa en el texto, se respeta en todos los capítulos el convenio siguiente: los escalares ($f$, $d$, $w$) y las matrices ($K$, $R$, $H$) se escriben en cursiva, y las matrices siempre en mayúscula. Un escalar va también en mayúscula cuando ese es su símbolo habitual, como $W$, $L$ o $N$.

La **negrita** se reserva para los vectores en los que la naturaleza vectorial es justamente lo que está en juego en la fórmula, es decir, cuando el mismo símbolo podría confundirse con un escalar o cuando conviven un vector y sus componentes: la traslación $\mathbf{t}$ frente a la rotación $R$ (cap. 14), la normal $\mathbf{n}$ de un plano (cap. 9), el vector de pesos $\mathbf{w}$ y las muestras $\mathbf{x}_i$ de una máquina de vectores soporte (cap. 17), o la velocidad de la escena $\mathbf{V}_M$ frente a la de su imagen $\mathbf{v}_m$ en la Ecuación 16.3, donde la mayúscula marca además que la primera es tridimensional y la segunda plana. Los **puntos**, en cambio, se escriben en cursiva como cualquier otro símbolo geométrico, y lo que los distingue es la caja: un punto de la escena es $M = (X, Y, Z)^{\mathsf{T}}$ y su proyección en el plano imagen, $(x_i, y_i)$ (cap. 14); la $P$ es, en ese capítulo, la matriz de proyección. No se emplean flechas ni ninguna otra marca de vector. La única excepción a esta regla es tipográfica y no matemática: en unas pocas tablas y matrices de ejemplo la negrita destaca una cifra concreta sobre las de su alrededor, donde no hay ningún vector en juego y el contexto es inequívoco. La **transpuesta** se escribe siempre con te redonda, $\mathsf{T}$, para que no se confunda con un exponente ni con la $T$ cursiva de la transformación tonal, la matriz de traslación o el umbral.

Cuando un mismo símbolo aparece con significados distintos en dominios separados, su sentido lo fija el contexto local, y los casos que más se prestan a confusión se reúnen en esta página. En particular, una coordenada geométrica se escribe $(x,y)$, mientras que un índice de matriz se escribe $(i,j)$, con $i$ para la fila y $j$ para la columna. Por tanto, $I(x,y)$ corresponde en OpenCV a `I.at<T>(y,x)`. Los desplazamientos $(i,j)$ dentro de una ventana siguen la misma regla, sin excepciones: $i$ es el vertical y acompaña a $y$, y $j$ el horizontal y acompaña a $x$. Así se escriben la convolución (Ecuación 4.4), la reducción por promedio del capítulo 7, la morfología en grises del capítulo 11 y el coste de correlación del estéreo en el capítulo 15, y por eso $h(i,j)$ es `kernel.at<float>(i+m, j+m)`. El par $(u,v)$ no es nunca una posición de píxel. Los cuatro sentidos que sí tiene, todos locales a su capítulo, se detallan a continuación.

## Imagen digital

<a id="digital_image"></a>

- **$W \times H$ (px)**: Dimensiones de la imagen: **ancho** $W$ (columnas) por **alto** $H$ (filas). Coincide con `cv::Size(width, height)`. Con subíndice o como conjunto, $W$ tiene otros usos locales: la ventana que recorre el detector de Harris, $(x,y) \in W$ (cap. 13), el vector de pesos $W_j$ de cada neurona de un mapa auto-organizado (cap. 17) y las matrices $W_Q$, $W_K$ y $W_V$ de la atención (cap. 18).

- **$f(x,y)$**: Valor (intensidad o color) del píxel en la posición $(x,y)$. Se emplea en los capítulos de procesamiento, por continuidad con la notación de sistemas lineales.

- **$I(x,y)$**: El mismo valor, escrito así cuando lo que importa es la **intensidad medida** y no la imagen como señal: la respuesta de Harris (cap. 13), la constancia del brillo del flujo óptico (cap. 16) y el predicado de homogeneidad (cap. 10). Es el símbolo habitual en esa bibliografía, y por eso se mantiene.

- **$I(x,y,t)$**: La misma función con una tercera variable, el tiempo, para una secuencia de vídeo (cap. 16).

- **$g(x,y)$**: La imagen de **salida** de una operación cuya entrada es $f$. La transformación que las relaciona se escribe $T$, de modo que $g = T[f]$ (cap. 4).

- **$h(i,j)$**: La **máscara de convolución**, de lado $k$ y semiancho $m = (k-1)/2$ (cap. 4). No se confunde con el histograma $h(r_k)$, que lleva un nivel de gris como argumento.

- **$x, y$ (px)**: Coordenadas de píxel. El origen está en la esquina superior izquierda, con $x$ hacia la derecha (columnas) e $y$ hacia abajo (filas).

- **$C$**: Número de canales (1 en escala de grises, 3 en RGB/BGR).

- **$b$ (bit)**: Profundidad de bits por canal ($2^b$ niveles).

## Histograma

<a id="histogram"></a>

- **$r_k$**: El $k$-ésimo **nivel de intensidad**, con $k = 0, 1, \ldots, L-1$. Es el símbolo del nivel en todo el libro, tanto en el histograma (cap. 5) como en los descriptores de textura (cap. 12).

- **$L$**: Número de niveles posibles, $L = 2^b$, que vale $256$ en una imagen de 8 bits por canal.

- **$n_k$ (px)**: Número de píxeles cuyo valor es exactamente $r_k$.

- **$h(r_k)$ (px)**: El **histograma**, $h(r_k) = n_k$.

- **$p(r_k)$**: Histograma **normalizado** o densidad, $p(r_k) = n_k/N$, con $\sum_k p(r_k) = 1$.

- **$\text{CDF}(r_k)$**: **Distribución acumulada** empírica, la suma de $p$ hasta el nivel $k$, que crece de $0$ a $1$. Se escribe siempre así, nunca con una letra suelta, para no confundirla con la densidad.

- **$s_k$**: Nivel de **salida** tras aplicar la transformación tonal, $s_k = T(r_k)$.

- **$N$ (px)**: Número total de píxeles de la imagen o de la región. Ver la advertencia sobre $N$ en el apartado [«Óptica y geometría de la cámara»](#optics_and_camera_geometry).

## Frecuencia y filtrado

<a id="frequency_and_filtering"></a>

- **$F(u,v)$**: Transformada de Fourier de la imagen, con $u$ y $v$ los índices de frecuencia asociados a $x$ (columnas) e $y$ (filas). La frecuencia física se expresa en ciclos por píxel y no debe confundirse con el índice entero de la DFT.

- **$\sigma$ (px)**: Desviación típica (anchura) de un kernel gaussiano.

- **$\gamma$**: Varios usos, siempre locales: exponente de la **corrección gamma** ($s = c \cdot r^{\gamma}$, cap. 4), **relación de aspecto** del filtro de Gabor (cap. 6, parámetro `gamma` de OpenCV), **ganancias** $\gamma_L$ y $\gamma_H$ del filtro homomórfico (cap. 6), **peso** del término de imagen en un contorno activo (cap. 9) y parámetro del **kernel RBF** de una máquina de vectores soporte (cap. 17).

## Óptica y geometría de la cámara

<a id="optics_and_camera_geometry"></a>

- **$f$ (mm)**: Distancia focal (lente delgada y modelo estenopeico).

- **$f_x, f_y$ (px)**: Distancias focales expresadas en píxeles, $f_x = f/d_x$, $f_y = f/d_y$, con $d_x, d_y$ el tamaño de píxel.

- **$(c_x, c_y)$ (px)**: Punto principal (proyección del centro óptico sobre el sensor).

- **$(x_i, y_i)$ (mm)**: Proyección sobre el plano de imagen, en las mismas unidades que $f$ y con el origen en el eje óptico (cap. 14). Aquí el subíndice marca el sistema de referencia, no un índice. Fuera de ese capítulo, $(x_i, y_i)$ es el punto $i$-ésimo de un conjunto: los ajustes y la Transformada de Hough (cap. 9), el perímetro y los momentos de una región (cap. 12), el vecindario del filtro bilateral (cap. 4) y las muestras de un clasificador (cap. 17). Los separa el capítulo, y en el 14 los conjuntos indexados llevan el subíndice sobre el punto, $m_{ij}$ y $M_j$, nunca sobre sus coordenadas.

- **$(x_n, y_n)$**: Coordenadas normalizadas, $x_n = X_c/Z_c$, $y_n = Y_c/Z_c$. Son las que emplean el modelo de distorsión (cap. 14) y el campo de movimiento (cap. 16).

- **$s$ (px)**: Coeficiente de inclinación (*skew*) de la matriz intrínseca $K$, habitualmente nulo.

- **$K$**: Matriz intrínseca de la cámara. Fuera de estos capítulos, $K$ designa también el **factor de escala** entero de una ampliación o una reducción (cap. 7), la **curvatura gaussiana** (cap. 13), la **ganancia de Kalman** $K_k$ (cap. 16), que lleva siempre el subíndice temporal, la **función kernel** $K(\mathbf{x}_i, \mathbf{x})$ de una máquina de vectores soporte (cap. 17), las **claves** de la atención (cap. 18) y, casi siempre en minúscula, el **número de vecinos o de grupos** de $k$-NN y $k$-means (cap. 17). Todos estos usos son estándar en su campo. Los dos del capítulo 17 conviven, y los separa la forma: la función kernel lleva siempre argumentos, y el número de vecinos o de grupos es un escalar suelto.

- **$R, \mathbf{t}$**: Rotación (matriz $3\times3$) y traslación (vector), los parámetros extrínsecos. OpenCV los llama `R` y `T`.

- **$u, v$ (mm)**: En la lente delgada, distancias al objeto y a la imagen ($1/f = 1/u + 1/v$, cap. 2). Nunca designan la posición de un píxel, que es siempre $(x, y)$.

- **$d$ (px)**: Disparidad entre las dos vistas de un par estéreo ($Z = f\,b/d$, cap. 15). La profundidad se escribe siempre $Z$ (o $Z_c$, en el sistema de la cámara).

- **$b$ (m)**: Línea base del par estéreo (cap. 15). No debe confundirse con la profundidad de bits $b$ del apartado «Imagen digital» ni con la **ordenada en el origen** de la recta $y = m\,x + b$ (cap. 9), donde el par $(m, b)$ es además el espacio de parámetros de la Transformada de Hough, ni con el **sesgo** de una máquina de vectores soporte o de un perceptrón (cap. 17). Cada uso está en un capítulo distinto.

- **$H$**: Función de transferencia $H(u,v)$ (cap. 6) y **homografía** (caps. 7 y 14); en el capítulo 15 es la matriz de covarianza cruzada de Kabsch, y en el 16, la **matriz de medida** del filtro de Kalman, que escoge qué componentes del estado ve cada sensor. El **alto** de la imagen se escribe también $H$, y en el capítulo 6 convive con la función de transferencia dentro de las mismas fórmulas: los distingue el argumento, porque $H(u,v)$ lo lleva siempre y el alto nunca, y las unidades, porque el alto se cuenta en píxeles. La matriz de **cizallado** se escribe $\mathrm{Sh}$ y la **hessiana** $\mathcal{H}$, para no añadir dos acepciones más. En las propiedades topológicas (cap. 12), $H$ es el **número de agujeros** de una región, que junto a $CC$ da el número de Euler $E = CC - H$. Y en el espacio de color HSV $H$ es el **matiz**, siempre junto a $S$ y $V$ (caps. 3 y 10).

- **$N$**: Número $f$ del diafragma (relación focal). Fuera de la óptica es casi siempre un **recuento**: el orden de la wavelet de Daubechies (cap. 6), el número total de píxeles en el histograma (cap. 5) y el número de puntos o de muestras en los ajustes (caps. 9 y 17). La excepción son $N_4$ y $N_8$, los **vecindarios** de un píxel (cap. 4), que llevan siempre el subíndice. El contexto lo fija, porque el número $f$ solo aparece junto a $f$ y al diafragma.

## Convenios que conviene recordar

<a id="conventions"></a>

Las dimensiones de una imagen se escriben siempre como $W \times H$ (ancho por alto), igual que en OpenCV. La distancia focal es $f$ (y $f_x$, $f_y$ en píxeles). El coeficiente de inclinación (*skew*) de la matriz intrínseca es $s$. Los usos de $\gamma$ están en el apartado [«Frecuencia y filtrado»](#frequency_and_filtering). Varias letras más cambian de sentido entre capítulos. $M$ es la matriz de inercia de una región (cap. 12), la matriz de segundo momento de Harris (cap. 13) y el punto 3D de la escena (caps. 2, 14, 15 y 16). Los tres usos viven en capítulos distintos, de modo que el contexto basta. Aun así, la de inercia lleva subíndices de coordenada ($M_{xx}$, $M_{yy}$, $M_{xy}$) y se calcula sobre una región ya segmentada, mientras que la de Harris no los lleva y se calcula sobre una ventana que se desplaza. Además: $R$, el canal rojo (caps. 3 y 10), las regiones $R_i$ de una segmentación (cap. 10), la respuesta de Harris (cap. 13) y el ruido de la medida del filtro de Kalman (cap. 16) frente a la matriz de rotación (cap. 14); $T$, con tres acepciones principales: la **transformación tonal** que lleva un nivel a otro, $s_k = T(r_k)$ (cap. 5), la **matriz de traslación** (cap. 7) y el **umbral**, sobre todo el de binarización (cap. 10), pero también el de los coeficientes wavelet, los bordes o los *inliers* (caps. 6, 8 y 9). Las dos primeras no se tocan, pero la primera y la tercera operan las dos sobre intensidades: la transformación lleva argumento y devuelve un nivel, mientras que el umbral es un escalar suelto contra el que se compara. Con dos subíndices, $T_{a,b}$ es la transformación rígida entre dos poses (cap. 15); $S$, la saturación (cap. 3) frente a la matriz de escalado (cap. 7); $E$, el **número de Euler** de una región (cap. 12) y la energía o el error que se minimiza (caps. 9, 14 y 16) frente a la matriz esencial (cap. 15); y $Q$, el predicado de homogeneidad (cap. 10), el operador de posición de la matriz de co-ocurrencia (cap. 12), el ruido de proceso del filtro de Kalman (cap. 16) y las consultas de la atención (cap. 18) frente a la matriz de reproyección estéreo (caps. 14 y 15). El área de una región se escribe $\mathcal{A}$ y no $A$ (cap. 12), para no chocar con el conjunto objeto de la morfología, que es $A$ en el capítulo 11, ni con la matriz de co-ocurrencia del propio capítulo 12: la caligráfica es un escalar, la cursiva es un conjunto o una matriz. La posición de un píxel se escribe siempre $(x, y)$, y $(i, j)$ cuando lo que importa es el índice de la matriz, es decir la fila y la columna. El símbolo $f$ es la distancia focal en los capítulos de óptica y geometría, y la imagen $f(x,y)$ en los de procesamiento. El contexto y el argumento $(x,y)$ los separan siempre. El par $(u, v)$ nunca es una posición: son las frecuencias de la transformada de Fourier (cap. 6), el desplazamiento de la ventana de Harris (cap. 13), el vector de flujo óptico (cap. 16) o las distancias de la lente delgada (cap. 2).

## Las letras que faltaban

<a id="other_letters"></a>

El apartado anterior recoge las letras cuyo doble sentido salta a la vista. Quedan otras, y el criterio para incluirlas aquí es el mismo que allí: se declaran cuando dos de sus sentidos podrían encontrarse en la cabeza del lector, es decir, cuando viven en el mismo capítulo, en capítulos contiguos o en el mismo dominio. Los usos puramente locales y convencionales, como $C$ para el centroide de un parche (cap. 13) o para un conjunto cualquiera en las propiedades asociativas de la morfología (cap. 11), no se listan.

$C$ es la más cargada del libro. Además del número de canales del apartado «Imagen digital», designa el **cian** y el **croma** $C = V - m$ (cap. 3), la **matriz de dispersión** del ajuste ortogonal (cap. 9), el **coeficiente** independiente de la cuadrática del umbral bayesiano y las dos **clases** $C_0$ y $C_1$ (cap. 10), el **centro óptico** de la cámara visto desde el mundo, $C = -R^{\mathsf{T}}\mathbf{t}$ (cap. 14), y la **penalización** de la máquina de vectores soporte junto al **grupo** $C_i$ de $k$-means (cap. 17). Los pares que conviven son tres, y los separa siempre la forma: en el capítulo 10 el coeficiente va suelto dentro de una ecuación de segundo grado y las clases llevan subíndice; en el 14 el centro óptico es tridimensional y vive en el mundo, mientras que el punto principal $(c_x, c_y)$ es plano, va en minúscula y vive en el sensor; y en el 17 la penalización es un escalar suelto y el grupo lleva subíndice y aparece bajo un sumatorio.

$A$, además del conjunto objeto de la morfología y de la matriz de co-ocurrencia ya citados, es la **imagen de referencia** cuyo histograma se quiere imitar (cap. 5), la **constante** del núcleo de interpolación cúbica (cap. 7), el **conjunto de direcciones presentes** en un código de cadena (cap. 8), la **matriz** de un contorno activo (cap. 9), el **coeficiente** principal de la cuadrática del umbral bayesiano (cap. 10) y, en el capítulo 16, tanto la **matriz del sistema** de Lucas-Kanade como la **matriz de transición** del filtro de Kalman. Solo estas dos últimas comparten capítulo, y cada una se queda en su sección.

$B$ es el **canal azul** (caps. 3, 5 y 10), la **imagen de origen** cuyo histograma se cambia para que imite al de la referencia $A$ (cap. 5) y el **elemento estructurante** de la morfología, pareja natural del conjunto $A$ (cap. 11). En el capítulo 10 coincide con el segundo **coeficiente** de la cuadrática y con el subíndice de $\sigma_B^2$, la varianza *entre clases* de Otsu: el canal aparece siempre dentro de una combinación de $R$, $G$ y $B$, el coeficiente dentro de la ecuación, y el subíndice nunca va solo.

$D$ es la **distancia al origen del espectro** $D(u,v)$ y la frecuencia de corte $D_0$ (cap. 6), un **segundo elemento estructurante** comparado con $B$ (cap. 11), el subíndice de la vista **derecha** de un par estéreo (cap. 15) y la **distancia al centro más próximo** en la siembra de $k$-means++ (cap. 17). Los de los capítulos 6 y 17 son distancias, de modo que la letra es coherente, y el subíndice de la vista derecha nunca aparece solo.

$V$ es el **conjunto de valores** que puede tomar un píxel, $V = \{0,\ldots,255\}$ (cap. 1), el **Valor** de HSV (caps. 3 y 10), el segundo factor ortogonal de la **descomposición en valores singulares** (cap. 15) y los **valores** de la atención (cap. 18), además de la velocidad $\mathbf{V}_M$ ya citada, que va en negrita. Los dos primeros son los que conviene no confundir, porque los dos hablan del valor de un píxel: el conjunto solo aparece al definir la imagen como una función, y el Valor de HSV va siempre con $H$ y $S$.

$X$ e $Y$ son las coordenadas del mundo en todos los capítulos de geometría, pero $X$ es también la **matriz de diseño** del ajuste por mínimos cuadrados (cap. 9) y el **conjunto** sobre el que operan las transformaciones morfológicas (cap. 11), mientras que $Y$ es el **amarillo** de CMYK y la **luminancia** de YCbCr, las dos en el capítulo 3. Estas dos últimas se distinguen por la compañía: el amarillo aparece junto a $C$ y $M$, y la luminancia junto a $C_b$ y $C_r$.

En minúscula hay un caso que conviene señalar por la misma razón: $p$ es un **punto** del plano en casi todo el capítulo 9 ($p_i = (x_i, y_i)$ en la Transformada de Hough, $p_i$ en la energía de un contorno deformable) y es también la **probabilidad** de que RANSAC acierte al menos una vez, $p = 0{,}99$ en la práctica. Los separa el subíndice, que el punto lleva siempre y la probabilidad nunca. Fuera de ese capítulo, $p(r_k)$ con argumento es el histograma normalizado del apartado «Histograma».

$O$ e $I$ son, en el capítulo 2, el punto del objeto y su punto imagen, que es la notación clásica del trazado de rayos. Además, $O$ es, en ese mismo capítulo, el **centro** de la lente, y en el 14 el centro de proyección $O_c$. Fuera de la óptica, $O(\cdot)$ escrito con paréntesis y una expresión de crecimiento dentro es el **coste asintótico** de un algoritmo (caps. 6 y 15), y nunca un punto. El sentido de $I$ como punto imagen no sale del capítulo 2. En el resto del libro $I$ es casi siempre la intensidad $I(x,y)$ del apartado «Imagen digital». Las excepciones son la componente de intensidad de HSI (cap. 3), la matriz identidad (caps. 9 y 14) y el subíndice de la vista izquierda de un par estéreo (cap. 15).

Conviene añadir que la caja «de CMY a CMYK» del capítulo 3 pone en una sola fórmula, $K = \min(C, M, Y)$, cuatro letras que en el resto del libro significan otra cosa: en ella son los cuatro colores de tinta.

## Las palabras con más de un sentido

<a id="words_with_several_meanings"></a>

Además de los símbolos hay *palabras* que designan cosas distintas en capítulos distintos. Todas son el término estándar en su respectivo campo, de modo que sustituir una por otra alejaría al lector de la bibliografía y de la documentación de OpenCV. Se mantienen, y el sentido lo fija siempre el capítulo.

**Kernel**. Tiene cuatro sentidos. En los capítulos de procesamiento (caps. 4, 6 y 11) es la **matriz de coeficientes de una convolución**, el argumento `kernel` de `cv::filter2D`. Es el mismo sentido que tiene en el capítulo 18, donde la diferencia no está en qué es el kernel sino en que sus coeficientes se aprenden en vez de escribirse. En el capítulo 17 es otra cosa por completo: la función de una máquina de vectores soporte que **da el producto escalar de dos muestras en un espacio de mayor dimensión** sin llegar a proyectarlas en él, que es el *truco del kernel*. No tiene relación alguna con la anterior. Y en el capítulo 7 es el **núcleo de interpolación**, la función continua $w(t)$ que dice cuánto pesa una muestra según su distancia al punto que se reconstruye. En el ajuste de haces del capítulo 15, por último, un **núcleo robusto**, como el de Huber, es la función $\rho$ que sustituye al cuadrado del error y crece más despacio que él, para que los errores grandes pesen menos. Los tres primeros se distinguen por la forma en que se escriben y se dibujan: el de la convolución es una tabla de números y se imprime como una matriz; el de interpolación lleva siempre argumento y se dibuja como una curva; el de la máquina de vectores soporte lleva dos, $K(\mathbf{x}_i, \mathbf{x})$, porque compara dos muestras. La prosa del capítulo 7 prefiere «núcleo» al anglicismo, pero la figura y la bibliografía lo llaman kernel.

**Máscara**. Tiene tres sentidos, que se distinguen por lo que contienen sus casillas. La **máscara de convolución** (caps. 4 y 8) guarda pesos y es sinónimo de kernel en el primer sentido. La **máscara en frecuencia** (cap. 6) multiplica el espectro para dejar pasar unas frecuencias y anular otras. Y la **máscara binaria** (caps. 10, 11 y 18, donde es lo que predice la tercera rama de Mask R-CNN) vale $0$ o $255$ y dice qué píxeles pertenecen al objeto, que es también el sentido del argumento opcional `mask` de muchas funciones de OpenCV.

**Supresión de no máximos**. Tiene dos sentidos, y lo que los separa es sobre qué se aplica. En la detección de bordes (cap. 8) es la etapa de Canny que **adelgaza la cresta del gradiente**: compara cada píxel con los dos vecinos que caen en la dirección del gradiente, discretizada a cuatro sectores, y lo conserva solo si su magnitud es mayor que la de ambos. En la detección de objetos (cap. 18) es el postprocesado que **deja una caja por objeto**: ordena las detecciones por puntuación y descarta las que se solapan demasiado con la mejor, medido con la intersección sobre la unión. La idea de fondo es la misma, conservar el máximo local y descartar lo demás, pero el objeto (píxel frente a caja), la vecindad (la rejilla frente al solape) y el criterio (la magnitud frente al IoU) son distintos.

**Agrupamiento**. Tiene tres sentidos, y los separa sobre qué operan y quién decide cuántos grupos salen. En el capítulo 10 es la **fase de fusión** de la división y fusión de regiones: opera sobre regiones que el árbol ya ha construido, compara las colindantes cualquiera que sea su tamaño y su rama, y el número de regiones finales lo fija el predicado de homogeneidad. En el capítulo 15 es el **agrupamiento euclidiano** de una nube de puntos: opera sobre puntos de $\mathbb{R}^3$, dos van al mismo grupo si los une una cadena de saltos menores que un radio dado, y el número de grupos sale del radio, no se elige. El propio capítulo lo identifica con las componentes conexas de la Sección 10.2, con la vecindad definida por una distancia en lugar de por la rejilla de píxeles. Y en el capítulo 17 es el **aprendizaje no supervisado**: opera sobre muestras de un espacio de características y el número de grupos, $k$, se da de antemano. Los tres son el término estándar en su campo, y el inglés tampoco los distingue: los tres son *clustering*.

**Rejilla**. Tiene dos sentidos, y es la única palabra de este apartado que el inglés separa, porque allí son dos distintas. En casi todo el libro es la **malla de muestreo**: la rejilla de píxeles sobre la que se mide una forma (caps. 12 y 13), la rejilla de círculos que sirve de patrón de calibración (cap. 14), la malla de neuronas de un mapa autoorganizado (cap. 17) o la de celdas de un detector (cap. 18), que en inglés es *grid*. En el capítulo 6 es un **patrón sinusoidal**, la imagen de franjas cuya transformada es un par de picos, que en inglés es *grating*. Los separa lo que se predica de cada una: la malla tiene celdas y se cuenta en píxeles, mientras que el patrón tiene frecuencia y orientación. **Cuadrícula** es sinónimo del primer sentido y solo de ese, de modo que toda la ambigüedad la carga «rejilla».
