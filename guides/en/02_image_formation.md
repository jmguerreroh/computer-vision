# Chapter 2 · Image formation

[Versión en español](../es/02_image_formation.md) · [Guide index](README.md)

Guide to the examples of chapter 2 of the book. The section covers the only example of the [`02_image_formation`](../../02_image_formation/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [02_01](#02_01) | Solves the thin lens and computes the depth of field with two criteria | *The thin lens model* |

<a id="02_01"></a>
## 02_01 · Thin lens and depth of field

Code: [`02_01_thin_lens_dof`](../../02_image_formation/02_01_thin_lens_dof/main.cpp)

It reads no image and opens no window: all it does is arithmetic on the parameters of a camera. From the focal length, the f-number, the focus distance and the size of the sensor, it computes the image distance, the magnification, the depth of field and the hyperfocal distance with the photographic criterion and with the pixel criterion, and the diameter of the circle of confusion at several distances from the plane in focus.

### Build and run

```bash
cmake --build vision_examples/build --target 02_01_thin_lens_dof   # or: make, in the example folder
cd vision_examples/bin
./02_01_thin_lens_dof                                               # 50 mm at f/2.8, focused at 2 m
./02_01_thin_lens_dof --focal=50 --fnumber=2.8 --distance=2000      # the same, explicit
./02_01_thin_lens_dof --sensor=36 --pixels=6000 --coc=0.03          # sensor and photographic criterion
./02_01_thin_lens_dof --help
```

Every length is in millimeters: `--focal`, `--distance` (to the plane in focus), `--sensor` (sensor width) and `--coc` (photographic circle of confusion). `--fnumber` is the f-number and `--pixels`, the sensor width in pixels. The defaults are those of the circle of confusion figure of the book. The result goes to the console and there is nothing to close. If `--distance` is not larger than the focal length, the program stops with an error, because at `u = f` the rays leave parallel and no image is formed.

### What to look at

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

- **The same lens has two depths of field.** With the photographic criterion (0.03 mm), the sharp interval runs from 1.877 to 2.140 m, 26 cm. With the pixel criterion (0.006 mm, 36 mm spread over 6000 pixels), from 1.974 to 2.027 m, 5 cm. "Acceptably sharp" is not a property of the lens, but a threshold that has to be chosen.
- **The relation between the two follows without computing anything.** The diameter of the circle of confusion is inversely proportional to the f-number, so, if the photographic criterion is five times more permissive, the diaphragm has to close five times, from f/2.8 to f/14, for the pixel criterion to give the same depth of field. And that costs 25 times less light, because light goes with the square of the aperture.
- **From the hyperfocal distance on, the far limit is infinity.** It is the shortest distance you can focus at and still have everything sharp up to infinity, and the near limit is then at half of it. It depends on the criterion as well: 29.8 m with the photographic one, sharp from 14.9 m, and 148.9 m with the pixel one, sharp from 74.4 m. It does not change with `--distance`: only the focal length, the f-number and the criterion matter.
- **The circle grows faster in front of the plane in focus than behind it.** At 1.90 m it measures 0.0241 mm and at 2.10 m, 0.0218 mm, and at 1 m it is twice as large as at 4 m. That is why the depth of field is not symmetric: it reaches 0.123 m in front of the 2 m and 0.140 m behind.
- **The sensor sits just behind the focal point.** Focused at 2 m, the image distance is 51.282 mm, little more than the focal length, and the magnification is −0.026: the image is small and inverted.

### How it works

Everything is in millimeters, and only the printing switches to meters. Four functions of the example hold the formulas of the chapter. The first one solves the thin lens equation, `1/f = 1/u + 1/v`, for the image distance, and the second one computes the magnification:

```cpp
double imageDistance(double focal, double object_distance);   // v = u f / (u - f)
double magnification(double focal, double object_distance);   // m = -v / u
```

- `focal`: the focal length `f`.
- `object_distance`: the distance `u` from the object to the lens. It only makes sense if it is larger than the focal length, which is why `main` checks it before calling them.
- `magnification` returns a negative value because the real image is inverted.

The diameter of the circle of confusion is the section of the cone of light that an out-of-focus point leaves at the sensor:

```cpp
double circleOfConfusion(double focal, double f_number,
                         double focus_distance, double other_distance);
```

- `focal` and `f_number`: set the aperture, of diameter `A = focal / f_number`.
- `focus_distance`: the distance `u` in focus. The sensor is at its image distance `v`.
- `other_distance`: the distance `u'` of the point whose disc is measured, which converges at its own image distance `v'`.
- It returns `c = A |v' - v| / v'`, which is the equation of the book's "To learn more" box written with the image distances.

The limits of the depth of field come from setting that diameter equal to the maximum allowed and solving for the distance:

```cpp
DepthOfField depthOfField(double focal, double f_number,
                          double focus_distance, double c_max);
```

- `focal`, `f_number`, `focus_distance`: as above.
- `c_max`: the maximum diameter of the circle of confusion, that is, the criterion. The example calls it twice: with `--coc` and with the pixel size, `sensor / pixels`.
- It returns a structure with `near_limit`, `far_limit`, `hyperfocal` and `reaches_infinity`. The hyperfocal distance, the one from which the far limit is infinite, is `H = f² / (N c_max) + f`, where `N` is the f-number. The limits are `u (H - f) / (H + u - 2f)` and `u (H - f) / (H - u)`. Focused at `H` or beyond, the program prints `far  infinity`. `printHyperfocal` prints `H` and, as the near limit when focused there, `H / 2`, which is what the first expression gives for `u = H`.

The arguments are read with `cv::CommandLineParser`, as in almost every other example. `parser.check()` stops the program if a value is malformed, instead of silently carrying on with the default. The ratio between the two criteria, `coc / pixel_size`, is printed at the end together with the f-number that makes the two depths of field equal (`f_number * ratio`) and the loss of light (`ratio * ratio`).

### Things to try

1. Run it with `--fnumber=14`. Does the pixel criterion row match the photographic row of the default run?
2. Focus at the hyperfocal distance of the photographic criterion (`--distance=29812`), then nearer (`10000`) and farther (`100000`), and look at the two limits of that row. To photograph a landscape with something near in the foreground, why is there nothing to gain by focusing beyond the hyperfocal distance?
3. Bring the plane in focus close to the focal length (`--distance=100`, `60`, `51`). What happens to the image distance and the magnification? Why does it reject `--distance=50`?
4. Simulate a small sensor, for instance `--focal=4.3 --sensor=6.17 --pixels=4000`. What value of `--coc` should you pass if the photographic criterion scales with the sensor width, and how far apart are the two criteria then?

---

[Guide index](README.md) · [Versión en español](../es/02_image_formation.md)
