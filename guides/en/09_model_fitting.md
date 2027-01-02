# Chapter 9 · Model fitting

[Versión en español](../es/09_model_fitting.md) · [Guide index](README.md)

Guide to the examples of chapter 9 of the book. Each section covers one example of the [`09_model_fitting`](../../09_model_fitting/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [installation guide](installation.md) explains.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [09_01](#09_01) | Detects lines with the standard and the probabilistic Hough transform, and compares what each one returns | *Hough for lines* |
| [09_02](#09_02) | Detects circles with `cv::HoughCircles` and the gradient-based method | *Hough for circles* |
| [09_03](#09_03) | Fits a line to the edges of a cornice by least squares and by RANSAC, with a bird in the way | *Least squares* and *RANSAC* |
| [09_04](#09_04) | Fits an active contour with the greedy algorithm, without and with corners | *Active contours* |

<a id="09_01"></a>
## 09_01 · Hough transform for lines

Code: [`09_01_hough_lines`](../../09_model_fitting/09_01_hough_lines/main.cpp)

Computes the Canny edge map of an image and looks for lines in it with the two variants of the Hough transform that OpenCV provides: the standard one, which returns infinite lines, and the probabilistic one, which returns segments. It draws each result in red over the edge map to compare what each one gives.

### Build and run

```bash
cmake --build vision_examples/build --target 09_01_hough_lines   # or: make, in the example folder
cd vision_examples/bin
./09_01_hough_lines                  # chess.png
./09_01_hough_lines my_photo.jpg     # any image, converted to gray
```

Five numbered windows open: the original (1), the gray image (2), the edge map (3), the lines of the standard transform (4) and the segments of the probabilistic one (5). The windows are reduced to 800 pixels on a side so that they fit on the screen, but the processing runs at full size. Any key closes them.

### What to look at

```
Standard Hough: 28 lines
Probabilistic Hough: 144 segments
```

- **The lines of window 4 are infinite, and the segments of window 5 are not.** The standard transform only gives the line, with no knowledge of where the edge that voted for it starts or ends. The probabilistic one returns the end points of each stretch of edge, which is why its strokes stay on the edges.
- **The lines of window 4 cross the whole image.** The drawing starts at the foot of the perpendicular from the origin and moves each way as far as the diagonal of the image, so both end points always fall outside it.
- **Not all the lines found belong to the board.** Of the 28, 18 are its nine vertical and nine horizontal lines, one each. The other ten are the bases of the pieces: they are lined up in a row, so their edge pixels vote for the same cell and together pass the threshold. All of them are exactly horizontal or vertical.
- **There are more segments than lines.** A long edge with gaps of more than `maxLineGap` pixels is split into several segments, and most of the others are short edges of the pieces, which the standard transform does not detect one by one.

### How it works

The image is converted to gray and its edge map is computed with `cv::Canny(gray, edges, 50, 200, 3)`. Both transforms work on that map:

```cpp
void cv::HoughLines(cv::InputArray image, cv::OutputArray lines,
                    double rho, double theta, int threshold,
                    double srn = 0, double stn = 0);

void cv::HoughLinesP(cv::InputArray image, cv::OutputArray lines,
                     double rho, double theta, int threshold,
                     double minLineLength = 0, double maxLineGap = 0);
```

The parameters shared by both functions are:

- `image`: single-channel binary edge map, not the original image.
- `rho`, `theta`: resolution of the accumulator on each axis, in pixels and in radians. The example uses 1 and `CV_PI/180`, that is, one cell per pixel and per degree. Finer cells give a more precise line, but they spread the votes over more cells, and then none of them reaches the threshold.
- `threshold`: minimum votes to accept a cell. It is the parameter to tune: it depends on the number of edge pixels, and therefore on the size of the image. The example uses 200 in the standard transform and 50 in the probabilistic one.

The rest belongs to each one:

- `srn`, `stn` (in `cv::HoughLines`): divisors of `rho` and `theta` for the multi-scale version. With 0, the value of the example, it is the classical transform.
- `minLineLength`, `maxLineGap` (in `cv::HoughLinesP`): the minimum length of a segment and the largest gap tolerated inside it before splitting it in two. The example uses 50 and 10 pixels.

The practical difference is in the output. `cv::HoughLines` returns `(ρ, θ)` pairs in a `std::vector<cv::Vec2f>`, that is, **infinite** lines that have to be converted to two points to be drawn. The example takes the foot of the perpendicular, `(ρ cos θ, ρ sin θ)`, and moves along the direction of the line, `(-sin θ, cos θ)`. `cv::HoughLinesP` returns the end points `(x1, y1, x2, y2)` of **segments** directly, in a `std::vector<cv::Vec4i>`, which is usually what is wanted, and it is also faster because it does not vote with every edge pixel.

### Things to try

1. Change `reach`, how far the lines are drawn, to 1000 pixels. Which lines of `chess.png` (1254 × 1254) no longer cross the image, and why?
2. Lower the threshold of `cv::HoughLines` to 150 and raise it to 300. How many lines come out, and which ones disappear first?
3. Change `maxLineGap` to 0 and to 50. What happens to the segments that cross several squares of the board?
4. Run it on `../../data/test_chart.png`. How many lines does each variant find with the same thresholds?

<a id="09_02"></a>
## 09_02 · Hough transform for circles

Code: [`09_02_hough_circles`](../../09_model_fitting/09_02_hough_circles/main.cpp)

Looks for circles in an image of candies with `cv::HoughCircles` and the gradient-based method, which first votes for the centers and then estimates the radius of each one. It draws each circle and its center over the original image.

### Build and run

```bash
cmake --build vision_examples/build --target 09_02_hough_circles   # or: make, in the example folder
cd vision_examples/bin
./09_02_hough_circles                  # smarties.png
./09_02_hough_circles my_photo.jpg     # any image, converted to gray
```

Four numbered windows open: the original (1), the gray image (2), the same after a median filter (3) and the detected circles (4), with the outline in magenta and the center marked with a dot. The windows are reduced to 800 pixels on a side. Any key closes them.

### What to look at

```
Circles found: 16
Radii from 65.7 to 68.9 px
```

That is as many as in the detection of the book's *Hough for circles* section.

- **The radii are given as a fraction of the image height.** `smarties.png` has 1164 rows, so the minimum distance between centers is 72 pixels and the radius is searched between 29 and 97. A fixed range in pixels only works for one resolution: the comment in the code warns that with 1 to 30 pixels nothing is found in this image.
- **The radii found all fall within a few pixels**, far from the ends of the range: the range bounds the search, but it does not set the result.
- **The input is the gray image, not an edge map.** The example only smooths it with a 5 × 5 median: the function does the Canny itself.

### How it works

The image is converted to gray and smoothed with `cv::medianBlur(gray, blurred, 5)`, which removes noise without blurring the edges as much as a Gaussian filter. Then a single call:

```cpp
void cv::HoughCircles(cv::InputArray image, cv::OutputArray circles,
                      int method, double dp, double minDist,
                      double param1 = 100, double param2 = 100,
                      int minRadius = 0, int maxRadius = 0);
```

- `image`: here it is the grayscale image, not an edge map: the function applies Canny internally and needs the gradient to vote.
- `method`: `cv::HOUGH_GRADIENT`, the one of the example, which reduces the three-dimensional accumulator to two dimensions using the direction of the gradient, and its variant `cv::HOUGH_GRADIENT_ALT`, which is more accurate.
- `dp`: inverse ratio of the accumulator resolution. With 1, the value of the example, it has the size of the image, and with 2, half of it.
- `minDist`: minimum distance between centers, here `rows/16`. If it is small, several circles appear on the same object, and if it is large, adjacent objects are lost.
- `param1`, `param2`: high threshold of the internal Canny (100, and the low one is half of it) and minimum votes to accept a center (30). With `cv::HOUGH_GRADIENT_ALT`, `param2` is no longer a number of votes and measures how perfect the circle must be, between 0 and 1.
- `minRadius`, `maxRadius`: range of radii searched, here `rows/40` and `rows/12`. Bounding it is the most effective way of removing false positives.

Each circle comes out as a `cv::Vec3f` with the center and the radius, `(x, y, r)`.

### Things to try

1. Remove the median filter and pass the gray image directly. Do false circles appear?
2. Lower `param2` to 5 and raise it to 150. How many circles come out in each case? Try also 15 and 60: what does it tell you about how clear these circles are?
3. Set `minDist` to 5 pixels and then to 300. In which case do several circles appear on the same candy, and in which are candies lost?
4. Switch to `cv::HOUGH_GRADIENT_ALT` with `dp = 1.5` and `param2 = 0.9`. Do the circles or their radii change?

<a id="09_03"></a>
## 09_03 · Least squares versus RANSAC

Code: [`09_03_least_squares_ransac`](../../09_model_fitting/09_03_least_squares_ransac/main.cpp)

Fits a line to the edge pixels of a cornice of the facade, with and without those of a bird flying above it, by least squares and by RANSAC. It reproduces the figures of the chapter. The fit uses no OpenCV function: the two key functions are written in the example with the formulas of the book.

### Build and run

```bash
cmake --build vision_examples/build --target 09_03_least_squares_ransac   # or: make, in the example folder
cd vision_examples/bin
./09_03_least_squares_ransac                     # building_facade.png, T = 4, e = 0.5, p = 0.99
./09_03_least_squares_ransac --threshold=2       # another consensus threshold, in pixels
./09_03_least_squares_ransac --outliers=0.7 --confidence=0.999
```

The options `--threshold`, `--outliers` and `--confidence` set the threshold `T`, the expected fraction of outliers `e` and the probability `p`. The position of the cornice and of the bird is fixed in the code for `building_facade.png`, so the example does not work on other images. Three windows open: the crop of the edge map around the cornice (1) and that same crop in gray, enlarged three times, with the points of the cornice in green, those of the bird in red and the fitted line in magenta, by least squares (2) and by RANSAC (3). Any key closes them.

### What to look at

```
Edge pixels: 260 of the cornice and 105 of the bird
Least squares, cornice only:  angle -0.04 deg, error 0.51 px
Least squares, with the bird: angle 17.88 deg, error 63.12 px
RANSAC (17 iterations, threshold 4.00 px): angle -0.04 deg, error 0.51 px
  consensus of 260 points, 0 of them from the bird
```

The seed of the random generator is fixed, so the output is the same on every run.

- **The bird drags least squares.** Its 105 pixels are less than a third of the total, but they are far from the cornice, and each point weighs by the square of its distance: the line tilts 17.88° and the error goes from 0.51 to 63.12 pixels.
- **The RANSAC consensus is exactly the cornice**: its 260 points and none of the bird. That is why the final fit, a least-squares fit on the consensus, gives the same line as the cornice alone, with -0.04° and 0.51 pixels. Nobody has told it which pixels belong to the bird.
- **17 iterations are enough**, the ones given by the book's expression for the number of iterations N, with `e = 0.5` and `p = 0.99`.

### How it works

The points come from a Canny (thresholds 60 and 140) after a 5 × 5 Gaussian blur with σ = 1.4. Those of the cornice are, in each column from 240 to 500, the first edge pixel of a band of ten rows around row 530. Those of the bird are all the edge pixels of a fixed rectangle above it. The two lists are joined into one, with nothing that tells where each point comes from.

```cpp
Line fitLeastSquares(const std::vector<cv::Point2f> & points);
double distanceToLine(const cv::Point2f & p, const cv::Point2f & q,
                      const cv::Point2f & r);
```

- `fitLeastSquares`: accumulates the five sums (the number of points, Σx, Σy, Σx² and Σxy) and applies the closed formula for `m` and `b`. It also returns the root mean square of the vertical residuals, `y - (m x + b)`, which are the ones it minimizes.
- `distanceToLine`: perpendicular distance from point `r` to the line through `p` and `q`, the one that decides whether a point joins the consensus. It is the cross product of `q - p` and `r - p` (the area of the parallelogram) divided by the length of `q - p` (its base).

RANSAC repeats four steps:

1. **Sample**: two different points at random, the minimal sample of a line. The generator is `cv::RNG rng(12345)`, with a fixed seed.
2. **Estimate**: the line through them.
3. **Count**: the points closer than `T` pixels to that line.
4. **Keep the best**: the largest consensus so far.

The number of iterations comes from the options: the integer part of `log(1 - p) / log(1 - (1 - e)²)` plus one. With the defaults, 4 pixels, 0.5 and 0.99, it is 17. The final model is not the line through the two sampled points: it is the least-squares fit of the whole consensus.

### Things to try

1. Run it with `--threshold=1`, with `--threshold=40` and with `--threshold=100`. In which cases is the consensus still exactly the cornice, and when does the bird get in?
2. Change the seed `12345` to others. Does the result change with 17 iterations? And with far fewer, for instance with `--confidence=0.1`, which leaves only one?
3. Run it with `--outliers=0.8`. How many iterations does it ask for now? Compare it with the second exercise of the chapter.
4. Replace the vertical residual by the perpendicular distance, for instance with `cv::fitLine` and `cv::DIST_L2`. Does the line of the cornice change? And the one the bird drags?

<a id="09_04"></a>
## 09_04 · Active contours

Code: [`09_04_active_contours`](../../09_model_fitting/09_04_active_contours/main.cpp)

Fits an active contour with the greedy algorithm of Williams and Shah to the rhombus of `shapes.png`, starting from a circle around it. It does it twice: with the same β at every point, which rounds the corners, and setting β to zero at the corners it detects, once the curve already lies on the outline.

### Build and run

```bash
cmake --build vision_examples/build --target 09_04_active_contours   # or: make, in the example folder
cd vision_examples/bin
./09_04_active_contours                              # shapes.png, circle of center (550, 550) and radius 100
./09_04_active_contours --beta=2 --gamma=2           # other weights
./09_04_active_contours --cx=200 --cy=200 --radius=80
```

The options `--cx`, `--cy` and `--radius` set the starting circle, and `--alpha`, `--beta` and `--gamma` the weights of continuity, curvature and image (by default 1, 1 and 1.2). The example is not interactive and does not animate the evolution: it computes both curves, prints how many iterations each one needed and shows three windows with the final result. The first one is the magnitude of the smoothed gradient (1). The other two are the image with the starting circle in gray and the final curve in magenta, without corners (2) and with corners (3). In the third one, a green circle marks each point with β = 0. Any key closes them.

### What to look at

```
Without corners: converged in 33 iterations
With corners: 8 more iterations, 11 points with zero curvature weight
```

- **Without corners, the curve rounds the vertices of the rhombus** (window 2). A corner is a point of high curvature, exactly what the curvature term penalizes.
- **With corners, the curve bends more, but it does not reach the vertices** (window 3). It carries on from where the first one stopped and, in 8 more iterations, tightens the turn of the marked points, but it still cuts each vertex on the inside. The σ = 10 smoothing that lets the curve notice the edge from far away also rounds its corners: near a vertex, the maximum of the edge strength lies a few pixels inside the rhombus, and that is where the curve stays.
- **11 points get β = 0, not four.** The rhombus has four vertices, but around each of them the turn of the rounded curve has two or three local maxima, a few points apart, and each of them passes the corner test.
- **Window 1 shows what attracts the curve**: the outline of the rhombus, turned by the σ = 10 smoothing into a wide and diffuse band. With a small σ the band would be narrow, and a curve starting far from it would not notice the edge.

### How it works

The edge strength is the magnitude of the Sobel gradient after a Gaussian blur of σ = 10 (a 61 × 61 kernel, about three σ on each side), normalized to [0, 1]. The starting curve is 80 points on the circle.

```cpp
int greedyIteration(std::vector<cv::Point2f> & curve,
                    const cv::Mat & edge_strength, double alpha,
                    const std::vector<double> & beta, double gamma);
```

- `curve`: the points of the curve, which the function moves one after another. Each point examines its 5 × 5 neighborhood and moves to the cell of lowest energy. The previous point has already moved in this iteration and the next one has not yet.
- `edge_strength`: magnitude of the gradient after the Gaussian blur of σ = 10, normalized to [0, 1]. The σ sets from how far away the curve notices the edge.
- `alpha`, `beta`, `gamma`: the three weights. The curvature one is given per point, so that it can be set to zero at the corners.
- It returns how many points have moved. The curve stops when they are fewer than 2 % (`T1`), or after 400 iterations.

The three terms of each cell are:

- **Continuity**: `(d̄ - |c - p(i-1)|)²`, the difference between the distance to the previous point and the mean spacing of the curve. It does not push the curve anywhere: it only spreads the points evenly.
- **Curvature**: `|p(i-1) - 2c + p(i+1)|²`, the second difference, small when the cell is halfway between its two neighbors.
- **Image**: minus the edge strength, so that strong edges have low energy.

Each term is brought to [0, 1] within the neighborhood before its weight is applied, because they are measured in different units. The image term is not stretched if its range is below 0.02: far from the edges the gradient only varies with the noise, and stretched to [0, 1] it would weigh as much as a real edge.

The curve also stops if it comes back to its position of two iterations earlier. The greedy algorithm can end in a cycle in which a few points jump between two neighboring cells, and then the number of points that move never drops below `T1 N`.

The corners are looked for only once, when the first curve has stopped. A point is a corner if its turn (the difference between the unit vectors of the incoming and the outgoing stretch, about 1.41 at a right angle) is a local maximum, exceeds `T2 = 0.25` and lies on an edge of strength above `T3 = 0.35`. Those points get β = 0 and the curve evolves again.

### Things to try

1. Run it with `--beta=0` and with `--beta=1.5`. What happens to the vertices in window 2?
2. Run it with `--gamma=0.1`. Does the curve reach the rhombus?
3. Change `SIGMA` to 2 (and `KERNEL` to 13). Does the curve with corners reach the vertices now? If the curve does not move, it is too far to notice the edge: try `--radius=70`. From which starting radius does it stop noticing the rhombus?
4. Call `findCorners` at every iteration, inside `evolve`, instead of only once. Does the curve still stop?

---

[Guide index](README.md) · [Versión en español](../es/09_model_fitting.md)
