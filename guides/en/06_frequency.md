# Chapter 6 · Frequency-domain transforms

[Versión en español](../es/06_frequency.md) · [Guide index](README.md)

Guide to the examples of chapter 6 of the book. Each section covers one example of the [`06_frequency`](../../06_frequency/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [06_01](#06_01) | Computes the DFT of an image, centers its spectrum, reconstructs it with the inverse, draws the basis wave of each frequency and filters with low-pass and high-pass masks | *Fourier transform*, *The DFT in practice* and *Filtering in the frequency domain* |
| [06_02](#06_02) | Computes the DCT, keeps only a 64 × 64 block of coefficients and measures with the PSNR what is lost | *Cosine transform* |
| [06_03](#06_03) | Implements the Haar transform and removes noise by shrinking the detail coefficients | *Wavelet transform* |
| [06_04](#06_04) | Filters an image with a bank of four Gabor filters and shows each kernel next to its response | *Gabor filters* |
| [06_05](#06_05) | Darkens a photograph with a synthetic spotlight and corrects it with the homomorphic filter | *Homomorphic filtering* |

<a id="06_01"></a>
## 06_01 · Fourier transform

Code: [`06_01_dft`](../../06_frequency/06_01_dft/main.cpp), [`frequencies.cpp`](../../06_frequency/06_01_dft/frequencies.cpp) and [`filtering.cpp`](../../06_frequency/06_01_dft/filtering.cpp)

Computes the DFT of a grayscale image, shows its magnitude spectrum before and after moving the DC component to the center, undoes that shift and reconstructs the image with the inverse transform. The folder holds two more programs: `frequencies.cpp`, which draws the basis wave `cos(2π(ux/W + vy/H))` of one frequency `(u, v)` or reconstructs an image by adding its basis waves one at a time, and `filtering.cpp`, which filters an image by multiplying its spectrum by a mask, with ideal and Butterworth low-pass and high-pass filters.

### Build and run

```bash
cmake --build vision_examples/build --target 06_01_dft 06_01_dft_frequencies 06_01_dft_filtering   # or: make, in the example folder
cd vision_examples/bin
./06_01_dft                                      # starry_night.png
./06_01_dft my_photo.jpg                         # any image, read in gray
./06_01_dft_frequencies --u=3 --v=1              # only the basis wave of (u, v) = (3, 1)
./06_01_dft_frequencies                          # progressive reconstruction at 64 × 64
./06_01_dft_frequencies --maxfreq=8              # only with the frequencies up to 8
./06_01_dft_filtering                            # shapes.png, D0 = 30 and order 2
./06_01_dft_filtering my_photo.jpg --d0=60 --n=1 # another image, radius and order
```

`06_01_dft` opens five windows: *Original Image*, *Spectrum Before DC Shift*, *Spectrum After DC Shift*, *Spectrum After Rearrangement* and *Reconstructed (IDFT)*. Any key closes them.

`06_01_dft_frequencies` has two modes. With `--u` and `--v` (always both) it draws only that basis wave, 256 × 256 unless `--size` is given, in a window that any key closes. Without them, it resizes the image to a square of side `--size` and opens one window with three panels: the image, the basis wave of the current frequency and the reconstruction with the frequencies added so far. The title shows `(u, v)`, how many frequencies have been added and the magnitude of the coefficient. The space bar pauses and resumes, and Q or Esc quit. When it reaches the last frequency it stops, and any key except the space bar closes it.

This second mode works at 64 × 64 by default, because every frame adds one frequency and computes an inverse DFT: with `--size=256` there are already 129 × 129 frames. `--maxfreq` limits `u` and `v`. Without it they reach half the size, which is the whole spectrum, because from there on the coefficients are the conjugates of those already added.

`06_01_dft_filtering` opens four windows: *Original Image*; *Masks H(u, v)*, with the center of the four masks; *Low-pass*, with the two low-pass filters, and *High-pass (+128)*, with the two high-pass ones. Any key closes them.

### What to look at

Output of `./06_01_dft`:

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

Output of `./06_01_dft_frequencies`:

```
Reference image loaded: 1405x1120
Basis wave size: 64x64
Computing DFT...
DFT size: 64x64
Max frequency: 32

Starting animation loop...
Press SPACE to pause/resume, Q or ESC to quit
```

Output of `./06_01_dft_filtering`:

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

- **Without centering, the low frequencies sit in the four corners.** Compare *Spectrum Before DC Shift* with *Spectrum After DC Shift*: after swapping the quadrants they gather in the center, which is how the spectrum is usually drawn.
- **Shifting twice leaves the spectrum as it was.** *Spectrum After Rearrangement* has the DC component back in the corners, which is where `cv::idft` expects it.
- **The spectrum on screen is only the magnitude**, compressed with a logarithm. The phase is not drawn, but it is still in the complex matrix, and it is what makes the reconstruction possible.
- **In the progressive reconstruction, the first frequencies weigh the most.** Watch the magnitude in the title as it runs: that of `(0, 0)` is the sum of all the pixels, and its wave is white because it is 1 everywhere.
- **The ideal filter leaves rings.** In *Low-pass*, the abrupt cut surrounds the shapes with waves and fills them with blotches, the ringing of the book, and the result goes from −53 to 290 when the image goes from 0 to 255. With the same radius, the Butterworth one stays between −17 and 264, and the rings cannot be seen.
- **The high-pass keeps the edges.** It is what the low-pass leaves out, 1 − H, and that is why the rings of the ideal one appear in both. Removing the coefficient (0, 0) loses the mean: the flat areas are 0, and the result has negative values. To see them, 128 is added, and the mid gray of the window is the zero.
- **The low-pass keeps the mean**, 240.3, because H is 1 at the center of the spectrum.

### How it works

The transform is a single call:

```cpp
void cv::dft(cv::InputArray src, cv::OutputArray dst,
             int flags = 0, int nonzeroRows = 0);
```

- `src`: floating-point image. With one channel it is read as a real signal, and with two, as real and imaginary parts.
- `dst`: the result. By default it comes in the packed CCS format, which keeps only half the coefficients because the other half are their conjugates. With `cv::DFT_COMPLEX_OUTPUT` you get the two full channels, which is the convenient form to compute the magnitude afterwards.
- `flags`: modifiers of the operation (those of the inverse are covered below).
- `nonzeroRows`: if greater than zero, only those rows are processed, an optimization for zero-padded images.

The image travels in **two channels**. The DFT maps complex numbers to complex numbers, while an image is a real signal: that is why `computeDFT` builds a `CV_32FC2` matrix whose first channel is the image and whose second channel is a matrix of zeros, the imaginary part of the input, and joins them with `cv::merge`. At the output, for each frequency `(u, v)`, the first channel holds `Re(u, v)` and the second `Im(u, v)`. That is why the spectrum cannot be shown as it is: `computeSpectrum` separates them with `cv::split`, combines them with `cv::magnitude`, which computes `sqrt(Re² + Im²)` element by element, takes `log(1 + magnitude)` and normalizes to [0, 1] so it can be seen.

Before transforming, `computeDFT` pads the image with zeros on the right and at the bottom up to the size returned by `cv::getOptimalDFTSize`, with `cv::copyMakeBorder`. The DFT is much faster for sizes that factor into powers of 2, 3 and 5: that is the condition the Cooley and Tukey algorithm exploits, splitting a transform of composite size into smaller transforms and bringing the cost down from O(N²) to O(N log N).

OpenCV has no equivalent of NumPy's `fftshift`. The example writes it (`fftShift`): it defines the four quadrants as regions of interest (`cv::Rect`) and swaps them diagonally. For the quadrants to be equal the sizes must be even, which is why `computeDFT` pads up to the first even optimal size (1440 × 1152 with `starry_night.png`). Since the swap is its own inverse, the same function centers the spectrum and puts it back in place.

To go back to the spatial domain, the inverse is used:

```cpp
void cv::idft(cv::InputArray src, cv::OutputArray dst,
              int flags = 0, int nonzeroRows = 0);
```

- It is the same as `cv::dft` with the `cv::DFT_INVERSE` flag, and the two forms are interchangeable.
- `cv::DFT_SCALE` applies the 1/(WH) factor of the inverse DFT. OpenCV does **not** apply it by default, so without it the image comes out multiplied by the number of pixels. `06_01_dft` can do without it because it normalizes the result to [0, 1] to show it, but if you want the real gray levels you must pass it.
- `cv::DFT_REAL_OUTPUT` returns only the real part. The input image was real, so the imaginary part of the reconstruction should be zero, but a tiny residue is left by floating-point rounding, and this flag discards it.
- Before inverting, the **quadrant swap must be undone**: the inverse expects the DC component in the corners. Reconstructing from the centered spectrum multiplies the image by a checkerboard pattern.

`filtering.cpp` follows the whole process of the book: DFT, centered spectrum, product by the mask `H`, shift undone and inverse. `distanceToCenter` computes the distance `D(u, v)` of each coefficient to the center, and the two low-pass masks come from it: the ideal one with `cv::threshold`, and the Butterworth one with `1 / (1 + (D/D₀)²ⁿ)`, where D₀ is the cutoff radius and n the order. The high-pass ones are `1 − H`. The product is done with:

```cpp
void cv::mulSpectrums(cv::InputArray a, cv::InputArray b, cv::OutputArray c,
                      int flags, bool conjB = false);
```

- `a`, `b`: two spectra of the same size, multiplied element by element with complex arithmetic. The mask is real, so a second channel of zeros is added to it: it changes the magnitude of each coefficient and leaves its phase as it was.
- `flags`: options, such as `cv::DFT_ROWS` to treat each row separately. Here, 0.
- `conjB`: with `true` it conjugates the second spectrum, which gives the correlation instead of the convolution.

Here the inverse does take `cv::DFT_SCALE`, and the result is not normalized to [0, 1]: it stays in gray levels, and shows how far each filter leaves the original range. When it is displayed, `convertTo` saturates what falls outside [0, 255].

`frequencies.cpp` uses the same pieces, but without padding the image, so that the wave it draws is exactly the one of the coefficient it adds. `basicWave` evaluates the basis wave `cos(2π(ux/W + vy/H))` pixel by pixel. In the reconstruction mode, each frame copies the coefficient `F(u, v)` into a spectrum that starts at zero, together with its conjugate at `(W − u, H − v)`, because a real image has a conjugate symmetric spectrum and without the pair the inverse would not be real. Since the scan only visits positive `u` and `v`, it adds at the same time the wave that leans the other way, `(u, H − v)`, with its own pair at `(W − u, v)`: without them almost half of the spectrum would be missing. It then inverts with `cv::DFT_SCALE | cv::DFT_REAL_OUTPUT`, with the scale this time, because the reconstruction is shown in gray levels without normalizing.

### Things to try

1. Pass `cv::DFT_SCALE` to `cv::idft` and remove the normalization to [0, 1]. Do the gray levels of the original image come out? To see it, convert the result to `CV_8U` or divide it by 255: `cv::imshow` expects floating-point images in [0, 1], and would show it all white.
2. Reconstruct from `shifted_complex`, the centered spectrum, instead of `rearranged`. What appears in the image?
3. Remove the even-size adjustment from `computeDFT`. `fftShift` will then crop the last row of the spectrum of `starry_night.png` (1125 rows). What does the reconstruction look like, and why?
4. With `./06_01_dft_frequencies`, pause with the space bar as soon as the reconstruction is recognizable. How many frequencies have been added, according to the title?
5. Run `./06_01_dft_filtering` with `--n=1` and with `--n=8`. With which one does the Butterworth filter look more like the ideal one? With which one does the low-pass stay within the range of the image?
6. Add the low-pass and the high-pass of the same type in `filtering.cpp`. Which image comes out, and why?
7. Swap the phases of two images of the same size, such as `building_facade.png` and `coins.png`: take the magnitude and the phase of each DFT with `cv::cartToPolar`, join the magnitude of one with the phase of the other with `cv::polarToCart` and invert. Which of the two images do you recognize in each result? If yours differ in size, crop them first.

<a id="06_02"></a>
## 06_02 · Cosine transform

Code: [`06_02_dct`](../../06_frequency/06_02_dct/main.cpp)

Computes the DCT of a grayscale image, shows its coefficients on a logarithmic scale and reconstructs it with the inverse DCT. It then repeats the compression experiment of the book: it zeroes every coefficient outside the 64 × 64 block of the top-left corner, reconstructs and measures with the PSNR how much quality has been lost.

### Build and run

```bash
cmake --build vision_examples/build --target 06_02_dct   # or: make, in the example folder
cd vision_examples/bin
./06_02_dct                  # starry_night.png
./06_02_dct my_photo.jpg     # any image, read in gray
```

Five windows open: *Original Image*, *DCT Coefficients (log scale)*, *IDCT Reconstruction*, *Compressed DCT Coefficients* and *Compressed Reconstruction*. Any key closes them.

### What to look at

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

- **The image has an odd number of columns**, hence the `Padded to even dimensions` line: `cv::dct` only accepts even sizes, and the example adds a column by replicating the border.
- **The large coefficients are in the top-left corner** without reordering anything, unlike the spectrum of [06_01](#06_01).
- **With 0.26 % of the coefficients, the PSNR is 21.03 dB.** Compare *Compressed Reconstruction* with *Original Image* to see what the low-frequency block keeps and what is lost with the rest.
- **The full reconstruction (*IDCT Reconstruction*) needs no scale factor**, unlike the inverse DFT.

### How it works

```cpp
void cv::dct(cv::InputArray src, cv::OutputArray dst, int flags = 0);
```

- `src`: floating-point image with a **single channel**, unlike `cv::dft`. Its sizes must be even, which is why the example adjusts them first with `cv::copyMakeBorder` and `cv::BORDER_REPLICATE`. The image is converted to `CV_32F` in [0, 1].
- `dst`: matrix of coefficients, the same size as the input. The low frequencies end up in the top-left corner.
- `flags`: `cv::DCT_ROWS` transforms each row separately, and `cv::DCT_INVERSE` computes the inverse transform.

The coefficients can be negative, so to show them the example takes their absolute value, computes `log(1 + |C|)` and normalizes to [0, 1].

The inverse has its own function:

```cpp
void cv::idct(cv::InputArray src, cv::OutputArray dst, int flags = 0);
```

- No scale flag is needed: OpenCV's DCT is normalized, so `idct(dct(f))` returns the original image in its own range.
- Nothing has to be reordered either.
- The example uses it **twice**: with every coefficient, which reconstructs the image, and with the cropped block. To crop it, it zeroes two regions of interest, the strip on the right (high horizontal frequencies) and the one at the bottom (high vertical frequencies).

Quality is measured with the PSNR, 10 log₁₀(R² / MSE) in decibels, which grows the more alike the two images are, between the original image and the reconstruction from the cropped block:

```cpp
double cv::PSNR(cv::InputArray src1, cv::InputArray src2, double R = 255.);
```

- `src1`, `src2`: the two images, of the same size and type.
- `R`: the **maximum value** a pixel can take. It defaults to 255, which is right for 8-bit images, but with floats in [0, 1], as here, you must pass `R = 1.0`. Forgetting it adds 20 log₁₀(255) ≈ 48 dB to the result and makes any reconstruction look perfect.

### Things to try

1. Remove the third argument of `cv::PSNR`. How much does the printed value change?
2. Instead of the square block, keep the coefficients with `u + v < K`, a triangle like the zigzag scan of JPEG. With a similar number of coefficients, does the PSNR go up or down?
3. Apply the DCT in 8 × 8 blocks, as JPEG does, and keep only the 2 × 2 corner of each block. What artifact appears?
4. Run it on `../../data/test_chart.png`. Which areas of the chart suffer most from the cropping?

<a id="06_03"></a>
## 06_03 · Wavelet transform

Code: [`06_03_wavelet_denoising`](../../06_frequency/06_03_wavelet_denoising/main.cpp)

OpenCV has no wavelet transform, so this example implements the Haar transform by hand, going through the 2 × 2 blocks of the image and placing each subband in its quadrant. It uses it to remove noise: it attenuates the small detail coefficients, which is where the noise spreads, and reconstructs with the inverse transform. To know whether it works, it starts from a clean image, adds a known noise to it and measures with the PSNR how close the result gets to the original, next to a Gaussian filter as a reference. It can also work on the camera video.

### Build and run

```bash
cmake --build vision_examples/build --target 06_03_wavelet_denoising   # or: make, in the example folder
cd vision_examples/bin
./06_03_wavelet_denoising                  # building_facade.png, with added noise
./06_03_wavelet_denoising my_photo.jpg     # any image, read in gray
./06_03_wavelet_denoising --camera         # camera 0, in real time and with no added noise
```

With an image, five windows open: *Original Image*, *Noisy Image*, *Wavelet Coefficients*, *Denoised Image* and *Gaussian 5x5*, and any key closes them. With the camera, the windows are *Original*, *Wavelet Coefficients* and *Denoised*. The space bar saves the current frame as `frame_000.jpg`, `frame_001.jpg` and so on, and Q or Esc quit. There is no option to read a video file.

### What to look at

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

- **The wavelet recovers about 4 dB and beats the Gaussian filter**, by a little in decibels and clearly to the eye: compare the edges of the windows in *Denoised Image* and in *Gaussian 5x5*. The Gaussian averages the edges just as it does the noise, while the threshold keeps the large coefficients, which are those of the edges.
- **The advantage depends on the image.** A facade is almost all smooth areas with sharp edges. In *starry_night.png*, full of fine texture, the details of the image are as small as the noise, and the Gaussian wins.
- ***Wavelet Coefficients* shows the three-level pyramid.** The approximation sits in the top left corner, at 1/8 of the size, and the details are drawn around mid gray, which is zero.
- **The image is padded until it is divisible by 2 to the number of levels**: with three levels, the 1086 rows become 1088.

### How it works

`haarWaveletTransform` takes each 2 × 2 block (`p00`, `p01`, `p10`, `p11`) and computes four coefficients, each in its own quadrant:

- approximation (LL, top left): `(p00 + p01 + p10 + p11) / 2`,
- horizontal detail (LH, top right): `(p00 + p01 − p10 − p11) / 2`, the difference between rows, which responds at the horizontal edges,
- vertical detail (HL, bottom left): `(p00 − p01 + p10 − p11) / 2`, the difference between columns, which responds at the vertical ones,
- diagonal detail (HH, bottom right): `(p00 − p01 − p10 + p11) / 2`.

The factor 1/2, the same forward and back, makes the transform orthonormal: it preserves the energy, the noise has the same standard deviation in the four subbands as in the image, and a single threshold works for all of them. In exchange, the approximation is twice the block average, not the average. With several levels, each iteration transforms the approximation quadrant again, at half the size, which produces the pyramid.

The inverse, `inverseHaarWavelet`, goes through the levels from the coarsest to the finest, and it is where the noise is removed:

```cpp
static void inverseHaarWavelet(cv::Mat & src, cv::Mat & dst, int nIterations,
                               ShrinkageType shrinkageType = SHRINK_NONE,
                               float threshold = 50.0f);
```

- `src`: the coefficients, in `CV_32FC1`. The function modifies them.
- `dst`: the reconstructed image, of the same size.
- `nIterations`: number of levels, the same as in the forward transform.
- `shrinkageType`: how the three detail coefficients of each block are shrunk before reconstructing it. The approximation is never touched.
- `threshold`: the threshold `T`. The example uses `SHRINK_GARROT` and `T = 30`, one and a half times the standard deviation of the noise (20).

The three methods zero the coefficients with `|d| ≤ T` and differ in what they do with the rest:

- **Hard** (`SHRINK_HARD`): keeps them unchanged. It is the simplest, but the jump at `T` introduces artifacts.
- **Soft** (`SHRINK_SOFT`): subtracts `T` from them, `sgn(d) · (|d| − T)`. It gives more natural results at the cost of slightly attenuating the edges.
- **Garrote** (`SHRINK_GARROT`): `d − T²/d`, a middle ground that shrinks the coefficients close to `T` a lot and barely touches the large ones.

The threshold sets the trade-off: too low and the noise stays, too high and the texture of the image goes with it.

### Things to try

1. Change `NUM_LEVELS` to 1 and to 5. How do the PSNR and *Wavelet Coefficients* change, and why does a single level remove less noise?
2. Compare `SHRINK_HARD`, `SHRINK_SOFT` and `SHRINK_GARROT` with the same threshold. Which one gives the best PSNR, and which one leaves more visible artifacts?
3. Try `THRESHOLD` with 15, 60 and 100. Where is the maximum of the PSNR, and what disappears from the facade beyond it?
4. With `SHRINK_NONE`, measure with `cv::norm` the difference between the padded image and the reconstructed one. Is it exactly zero?

<a id="06_04"></a>
## 06_04 · Gabor filter bank

Code: [`06_04_gabor_bank`](../../06_frequency/06_04_gabor_bank/main.cpp)

Builds four Gabor filters at 0°, 45°, 90° and 135°, applies them to a grayscale image and shows each kernel next to its response, as in the filter bank figure of the book. Although the filter selects frequencies, it is applied by spatial convolution with `cv::filter2D`.

### Build and run

```bash
cmake --build vision_examples/build --target 06_04_gabor_bank   # or: make, in the example folder
cd vision_examples/bin
./06_04_gabor_bank                  # building_facade.png
./06_04_gabor_bank my_photo.jpg     # any image, read in gray
```

Nine windows open: *Original*, the four kernels (*Kernel 0 deg* to *Kernel 135 deg*, enlarged to 128 × 128 without interpolation) and the four responses (*Response 0 deg* to *Response 135 deg*). Any key closes them.

### What to look at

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

- **`theta` is the normal to the stripes, not their direction.** The 0° filter responds to structures at 90°, that is, vertical ones. Compare each kernel with its response.
- **The angles grow clockwise**, because in an image the y axis points down. That is why the 45° filter, whose stripes run at 135°, draws them like `/`, and the 135° one, like `\`.
- **The facade lights up two filters above all**: the 0° one, on the vertical lines, and the 90° one, on the horizontal ones. The two slanted ones respond less than half as strongly as the 0° one.
- **The responses are signed.** They are shown as 0.5 + r / (2 · max), with the maximum of the four, so mid gray is a zero response and the brightness of the four windows can be compared.
- **With `psi = 0` the filter is even**, and its response oscillates with the stripes of the texture themselves. The example does not compute the energy (see the next section).

### How it works

Each kernel comes from:

```cpp
cv::Mat cv::getGaborKernel(cv::Size ksize, double sigma, double theta,
                           double lambd, double gamma,
                           double psi = CV_PI*0.5, int ktype = CV_64F);
```

- `ksize`: kernel size, odd (31 × 31). It must be large enough to hold the whole Gaussian envelope: about 6σ across the stripes and 6σ/γ along them. If it falls short, the filter is truncated and responds to frequencies it should not.
- `sigma`, `lambd`, `gamma`: width of the envelope (4), wavelength in pixels (10) and aspect ratio (0.5), the same parameters as the filter equation in the book. A `gamma` below 1 stretches the filter along the stripes and makes it more selective in orientation.
- `theta`: orientation **in radians**, not degrees. The loop sweeps it as `i · π / 4`.
- `psi`: phase. With 0 you get the even filter and with `CV_PI/2` the odd one. The default is the odd one, and the example passes 0. Combining both responses with `cv::magnitude` gives the energy of the filter, which, unlike the direct response, does not oscillate with the stripes.
- `ktype`: kernel type, `CV_32F` or `CV_64F`. It should match that of the image, converted here to `CV_32F` in [0, 1], to avoid conversions at every filtering.

With `psi = 0` the kernel does not add up to zero, and it would also respond to flat areas, more strongly the brighter they are. That is why the example subtracts its mean. It then divides it by the sum of its absolute values, `cv::norm(kernel, cv::NORM_L1)`, so that the response stays within [−1, 1].

The filtering is `cv::filter2D(src, response, CV_32F, kernel)`, the same convolution (correlation, in fact) that is taken apart in the [`04_02_convolution`](../../04_pixel_and_filtering/04_02_convolution/main.cpp) example.

### Things to try

1. Also compute the response with `psi = CV_PI/2` and combine the two with `cv::magnitude`. Does the map still oscillate with the stripes?
2. Reduce `KERNEL_SIZE` to 11 without touching `SIGMA`. What happens to the kernel?
3. Change `GAMMA` to 1. Do the neighboring orientations respond more?
4. Run it on `../../data/test_chart.png` with `LAMBDA` set to 20. Which areas of the chart light up?
5. Set `LAMBDA` to 5 and run it on `../../data/test_chart.png`, the book's test chart, and look at the oriented textures (row 2, column 4 of the chart): four gratings at 0°, 45°, 90° and 135°, each with its own frequency. Which gratings light up a filter, and why do the others light up none?

<a id="06_05"></a>
## 06_05 · Homomorphic filtering

Code: [`06_05_homomorphic_filter`](../../06_frequency/06_05_homomorphic_filter/main.cpp)

Goes through the whole homomorphic filtering chain: logarithm, DFT, product by the transfer function, inverse DFT and exponential. To make the effect measurable, it first darkens a well-exposed photograph by multiplying it by a synthetic spotlight, so the undegraded image is kept as a reference. It ends by measuring the local contrast of the shaded area and the brightness difference between the lit and the shaded areas.

### Build and run

```bash
cmake --build vision_examples/build --target 06_05_homomorphic_filter   # or: make, in the example folder
cd vision_examples/bin
./06_05_homomorphic_filter                  # building_facade.png
./06_05_homomorphic_filter my_photo.jpg     # any well-exposed image, read in gray
```

Four windows open: *Reflectance (undegraded)*, *Illumination*, *Observed = illumination x reflectance* and *After the homomorphic filter*. Any key closes them.

### What to look at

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

- **The local contrast of the shade is recovered, and then some.** It goes from 13.58 to 42.20, above the 38.29 of the undegraded image: with γ<sub>H</sub> = 1.4, the filter not only undoes the illumination but also enhances the detail.
- **The illumination becomes almost uniform.** The lit area was 2.32 times as bright as the shaded one, and after the filter only 1.10.
- These are practically the figures quoted in the book section, computed there with a different implementation.

### How it works

`homomorphicFilter` chains five steps:

1. It pads the image to the optimal DFT size with `cv::getOptimalDFTSize`, **replicating** the border instead of filling it with zeros: a frame of zeros would turn into a black frame after the logarithm. It then computes `log(1 + f)`.
2. It computes the DFT with `cv::DFT_COMPLEX_OUTPUT`.
3. It multiplies the real and the imaginary parts by `H`.
4. It inverts with `cv::DFT_SCALE | cv::DFT_REAL_OUTPUT` (see [06_01](#06_01)).
5. It undoes the logarithm with `exp(g) − 1` and goes back to 8 bits with `rescaleRobust`. The exponential is unbounded, so that rescaling discards 1 % of the pixels at each end before bringing the result to [0, 255]. Last, it crops the padding.

The core of the example is building the filter:

```cpp
cv::Mat buildTransferFunction(cv::Size size);
```

- It evaluates H(u, v) = (γ<sub>H</sub> − γ<sub>L</sub>) · [1 − exp(−c · D²(u, v) / D₀²)] + γ<sub>L</sub>. The gain of the low frequencies is γ<sub>L</sub> = 0.25, that of the high ones is γ<sub>H</sub> = 1.4, the cutoff radius is D₀ = 8, and c = 1 sets how steep the step between the two is. It takes the size of the already padded spectrum and returns a `CV_32F` matrix of that size.
- The distance `D` is measured to the **nearest corner**, not to the center of the matrix. `cv::dft` leaves the DC component at `(0, 0)` and the spectrum wrapped around, so building `H` in that layout avoids swapping quadrants.
- The filter is real, so it multiplies the real and imaginary parts alike: it changes the amplitude of each frequency and leaves its phase, that is, the position of the structures in the image, untouched.

The degradation (`applySyntheticIllumination`) multiplies the image by a Gaussian field that goes from 0.22, the ambient light, to 1 under the spot, at the top right. Since its maximum is 1, no pixel saturates. The local contrast (`localContrast`) is the standard deviation in 31 × 31 windows, averaged over the shaded area. The two measured areas are defined as fractions of the image size, so they stay in the same place with other photographs.

### Things to try

1. Set `GAMMA_L = 1`, so that the filter does not attenuate the low frequencies. Which of the two figures changes more?
2. Change `D0` to 2 and to 32. What happens to the brightness ratio and to the contrast?
3. Pad with zeros (`cv::BORDER_CONSTANT`) instead of replicating. What appears at the borders of the result?
4. Replace `rescaleRobust` with `cv::normalize` and `cv::NORM_MINMAX`. How does the look of the result change?

---

[Guide index](README.md) · [Versión en español](../es/06_frequency.md)
