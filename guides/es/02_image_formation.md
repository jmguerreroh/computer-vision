<!-- source_digest: a696074710f9 -->
# Capítulo 2 · Formación de la imagen

[English version](../en/02_image_formation.md) · [Índice de guías](README.md)

Guía de los ejemplos del capítulo 2 del libro. El apartado corresponde al único ejemplo del directorio [`02_image_formation`](../../02_image_formation/): qué hace, cómo ejecutarlo, qué salida esperar, cómo funciona y qué probar después. Los comandos se escriben desde la raíz del repositorio, con los ejemplos ya configurados como explica la [guía de instalación](installation.md).

| Ejemplo | Qué hace | Sección del libro |
|---------|----------|-------------------|
| [02_01](#02_01) | Resuelve la lente delgada y calcula la profundidad de campo con dos criterios | *El modelo de lente delgada* |

<a id="02_01"></a>
## 02_01 · Lente delgada y profundidad de campo

Código: [`02_01_thin_lens_dof`](../../02_image_formation/02_01_thin_lens_dof/main.cpp)

No lee ninguna imagen ni abre ninguna ventana: todo lo que hace es aritmética sobre los parámetros de una cámara. A partir de la focal, el número f, la distancia de enfoque y el tamaño del sensor, calcula la distancia imagen, la magnificación, la profundidad de campo y la distancia hiperfocal con el criterio fotográfico y con el del píxel, y el diámetro del círculo de confusión a varias distancias del plano enfocado.

### Compilar y ejecutar

```bash
cmake --build vision_examples/build --target 02_01_thin_lens_dof   # o: make, en la carpeta del ejemplo
cd vision_examples/bin
./02_01_thin_lens_dof                                               # 50 mm a f/2.8, enfocada a 2 m
./02_01_thin_lens_dof --focal=50 --fnumber=2.8 --distance=2000      # lo mismo, explícito
./02_01_thin_lens_dof --sensor=36 --pixels=6000 --coc=0.03          # sensor y criterio fotográfico
./02_01_thin_lens_dof --help
```

Todas las longitudes van en milímetros: `--focal`, `--distance` (al plano enfocado), `--sensor` (ancho del sensor) y `--coc` (círculo de confusión fotográfico). `--fnumber` es el número f y `--pixels`, el ancho del sensor en píxeles. Los valores por defecto son los de la figura del círculo de confusión del libro. El resultado sale por consola y no hay nada que cerrar. Si `--distance` no supera la focal, el programa se detiene con un error, porque en `u = f` los rayos salen paralelos y no se forma imagen.

### Qué mirar

```
Camera
  focal length            50.000 mm
  f-number                f/2.800
  aperture diameter       17.857 mm
  focused at              2.000 m
  sensor                  36.000 mm / 6000.000 px
  pixel size              0.0060 mm

Thin lens, 1/f = 1/u + 1/v
  image distance v        51.282 mm
  magnification m         -0.026  (negative: the real image is inverted)

Depth of field, by criterion
  photographic (35 mm)      c <= 0.0300   mm   near 1.877   m   far  2.140   m   width 0.263   m
  one pixel                 c <= 0.0060   mm   near 1.974   m   far  2.027   m   width 0.052   m

  The photographic criterion is 5.0 times more permissive than the pixel.
  Since c is inversely proportional to the f-number, closing down to f/14.0 gives the pixel criterion the same depth of field
  the photographic one gave at f/2.8, at the cost of 25.0 times less light.

Hyperfocal distance, by criterion
  photographic (35 mm)      H = 29.812   m   sharp from 14.906   m to infinity
  one pixel                 H = 148.860  m   sharp from 74.430   m to infinity

Circle of confusion away from the plane in focus
  at 1.00   m   c = 0.4579   mm
  at 1.60   m   c = 0.1145   mm
  at 1.90   m   c = 0.0241   mm
  at 2.00   m   c = 0.0000   mm
  at 2.10   m   c = 0.0218   mm
  at 2.40   m   c = 0.0763   mm
  at 4.00   m   c = 0.2289   mm
```

- **La misma lente tiene dos profundidades de campo.** Con el criterio fotográfico (0,03 mm), el intervalo nítido va de 1,877 a 2,140 m, 26 cm. Con el del píxel (0,006 mm, 36 mm repartidos en 6000 píxeles), de 1,974 a 2,027 m, 5 cm. «Aceptablemente nítido» no es una propiedad de la lente, sino un umbral que hay que elegir.
- **La relación entre los dos se deduce sin calcular nada.** El diámetro del círculo de confusión es inversamente proporcional al número f, así que, si el criterio fotográfico es cinco veces más permisivo, hay que cerrar el diafragma cinco veces, de f/2,8 a f/14, para que el del píxel dé la misma profundidad de campo. Y eso cuesta 25 veces menos luz, porque la luz va con el cuadrado de la apertura.
- **Desde la distancia hiperfocal, el límite lejano es el infinito.** Es la menor distancia a la que se puede enfocar y seguir teniendo todo nítido hasta el infinito, y el límite cercano queda entonces a la mitad. También depende del criterio: 29,8 m con el fotográfico, nítido desde 14,9 m, y 148,9 m con el del píxel, nítido desde 74,4 m. No cambia con `--distance`: solo importan la focal, el número f y el criterio.
- **El círculo crece más deprisa por delante del plano enfocado que por detrás.** A 1,90 m mide 0,0241 mm y a 2,10 m, 0,0218 mm, y a 1 m es el doble que a 4 m. Por eso la profundidad de campo no es simétrica: llega 0,123 m por delante de los 2 m y 0,140 m por detrás.
- **El sensor queda justo detrás del foco.** Enfocada a 2 m, la distancia imagen es 51,282 mm, poco más que la focal, y la magnificación, −0,026: la imagen es pequeña e invertida.

### Cómo funciona

Todo está en milímetros, y solo la impresión pasa a metros. Cuatro funciones propias recogen las fórmulas del capítulo. La primera despeja la distancia imagen de la ecuación de la lente delgada, `1/f = 1/u + 1/v`, y la segunda calcula la magnificación:

```cpp
double imageDistance(double focal, double object_distance);   // v = u f / (u - f)
double magnification(double focal, double object_distance);   // m = -v / u
```

- `focal`: la distancia focal `f`.
- `object_distance`: la distancia `u` del objeto a la lente. Solo tiene sentido si es mayor que la focal, y por eso `main` lo comprueba antes de llamarlas.
- `magnification` devuelve un valor negativo porque la imagen real está invertida.

El diámetro del círculo de confusión es la sección del cono de luz que deja un punto fuera de foco a la altura del sensor:

```cpp
double circleOfConfusion(double focal, double f_number,
                         double focus_distance, double other_distance);
```

- `focal` y `f_number`: fijan la apertura, de diámetro `A = focal / f_number`.
- `focus_distance`: la distancia `u` enfocada. El sensor está en su distancia imagen `v`.
- `other_distance`: la distancia `u'` del punto cuyo disco se mide, que converge en su propia distancia imagen `v'`.
- Devuelve `c = A |v' - v| / v'`, que es la ecuación del cuadro «Para saber más» del libro escrita con las distancias imagen.

Los límites de la profundidad de campo salen de igualar ese diámetro al máximo admitido y despejar la distancia:

```cpp
DepthOfField depthOfField(double focal, double f_number,
                          double focus_distance, double c_max);
```

- `focal`, `f_number`, `focus_distance`: como arriba.
- `c_max`: el diámetro máximo del círculo de confusión, es decir, el criterio. El ejemplo la llama dos veces: con `--coc` y con el tamaño de píxel, `sensor / pixels`.
- Devuelve una estructura con `near_limit`, `far_limit`, `hyperfocal` y `reaches_infinity`. La distancia hiperfocal, a partir de la cual el límite lejano es infinito, es `H = f² / (N c_max) + f`, donde `N` es el número f. Los límites son `u (H - f) / (H + u - 2f)` y `u (H - f) / (H - u)`. Si se enfoca a `H` o más lejos, el programa imprime `far  infinity`. `printHyperfocal` imprime `H` y, como límite cercano al enfocar ahí, `H / 2`, que es lo que da la primera expresión con `u = H`.

Los argumentos se leen con `cv::CommandLineParser`, como en casi todos los demás ejemplos. `parser.check()` detiene el programa si un valor está mal escrito, en lugar de seguir en silencio con el valor por defecto. La razón entre los dos criterios, `coc / pixel_size`, se imprime al final junto con el número f que iguala las dos profundidades de campo (`f_number * ratio`) y la pérdida de luz (`ratio * ratio`).

### Para probar

1. Ejecútalo con `--fnumber=14`. ¿Coincide la fila del criterio del píxel con la fila fotográfica de la ejecución por defecto?
2. Enfoca a la distancia hiperfocal del criterio fotográfico (`--distance=29812`), luego más cerca (`10000`) y más lejos (`100000`), y mira los dos límites de esa fila. Para fotografiar un paisaje con algo cercano en primer plano, ¿por qué no se gana nada enfocando más allá de la hiperfocal?
3. Acerca el plano enfocado a la focal (`--distance=100`, `60`, `51`). ¿Qué les pasa a la distancia imagen y a la magnificación? ¿Por qué rechaza `--distance=50`?
4. Simula un sensor pequeño, por ejemplo `--focal=4.3 --sensor=6.17 --pixels=4000`. ¿Qué valor de `--coc` habría que pasar si el criterio fotográfico se escala con el ancho del sensor, y cuánto se separan entonces los dos criterios?

---

[Índice de guías](README.md) · [English version](../en/02_image_formation.md)
