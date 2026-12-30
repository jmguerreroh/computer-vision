# Notation

[Versión en español](../es/notation.md) · [Guide index](README.md)

This page is the book's notation appendix, which is published here instead of in the printed volume. References to chapters, equations, and sections are to the book.

This appendix gathers the symbols used throughout the book. Unless the text states otherwise, every chapter follows this convention: scalars ($f$, $d$, $w$) and matrices ($K$, $R$, $H$) are both written in italics, and matrices always in capitals. A scalar is also a capital when that is its usual symbol, such as $W$, $L$, or $N$.

**Bold** is reserved for vectors whose vector nature is precisely what matters in the formula, that is, when the same symbol could be mistaken for a scalar or when a vector and its components appear together: the translation $\mathbf{t}$ as opposed to the rotation $R$ (ch. 14), the normal $\mathbf{n}$ of a plane (ch. 9), the weight vector $\mathbf{w}$ and the samples $\mathbf{x}_i$ of a support vector machine (ch. 17), or the velocity of the scene $\mathbf{V}_M$ as opposed to that of its image $\mathbf{v}_m$ in Equation 16.3, where the capital letter also marks that the first is three-dimensional and the second planar. **Points**, on the other hand, are written in italics like any other geometric symbol, and what sets them apart is the case: a scene point is $M = (X, Y, Z)^{\mathsf{T}}$ and its projection on the image plane, $(x_i, y_i)$ (ch. 14); $P$ is, in that chapter, the projection matrix. No arrows or any other vector mark are used. The only exception to this rule is typographic, not mathematical: in a few example tables and matrices, bold highlights a particular figure over those around it, where no vector is involved and the context is unambiguous. The **transpose** is always written with an upright T, $\mathsf{T}$, so that it is not mistaken for an exponent or for the italic $T$ of the tonal transformation, the translation matrix, or the threshold.

When the same symbol appears with different meanings in separate domains, its sense is fixed by the local context, and the cases that lend themselves most to confusion are gathered on this page. In particular, a geometric coordinate is written $(x,y)$, whereas a matrix index is written $(i,j)$, with $i$ for the row and $j$ for the column. Therefore, $I(x,y)$ corresponds in OpenCV to `I.at<T>(y,x)`. Offsets $(i,j)$ within a window follow the same rule, without exceptions: $i$ is the vertical one and goes with $y$, and $j$ the horizontal one and goes with $x$. This is how the convolution (Equation 4.4), the average-based reduction of chapter 7, grayscale morphology in chapter 11, and the stereo correlation cost in chapter 15 are written, and that is why $h(i,j)$ is `kernel.at<float>(i+m, j+m)`. The pair $(u,v)$ is never a pixel position. The four senses it does have, all local to their chapter, are detailed below.

## Digital image

<a id="digital_image"></a>

- **$W \times H$ (px)**: Image dimensions: **width** $W$ (columns) by **height** $H$ (rows). Matches `cv::Size(width, height)`. With a subscript or as a set, $W$ has other local uses: the window swept by the Harris detector, $(x,y) \in W$ (ch. 13), the weight vector $W_j$ of each neuron in a self-organizing map (ch. 17), and the matrices $W_Q$, $W_K$, and $W_V$ of attention (ch. 18).

- **$f(x,y)$**: Value (intensity or color) of the pixel at position $(x,y)$. Used in the processing chapters, for continuity with the notation of linear systems.

- **$I(x,y)$**: The same value, written this way when what matters is the **measured intensity** rather than the image as a signal: the Harris response (ch. 13), the brightness constancy of optical flow (ch. 16), and the homogeneity predicate (ch. 10). It is the usual symbol in that literature, and that is why it is kept.

- **$I(x,y,t)$**: The same function with a third variable, time, for a video sequence (ch. 16).

- **$g(x,y)$**: The **output** image of an operation whose input is $f$. The transformation relating them is written $T$, so that $g = T[f]$ (ch. 4).

- **$h(i,j)$**: The **convolution mask**, of side $k$ and half-width $m = (k-1)/2$ (ch. 4). It is not to be confused with the histogram $h(r_k)$, which takes a gray level as its argument.

- **$x, y$ (px)**: Pixel coordinates. The origin is at the top-left corner, with $x$ pointing right (columns) and $y$ pointing down (rows).

- **$C$**: Number of channels (1 in grayscale, 3 in RGB/BGR).

- **$b$ (bit)**: Bit depth per channel ($2^b$ levels).

## Histogram

<a id="histogram"></a>

- **$r_k$**: The $k$-th **intensity level**, with $k = 0, 1, \ldots, L-1$. It is the symbol for the level throughout the book, both in the histogram (ch. 5) and in the texture descriptors (ch. 12).

- **$L$**: Number of possible levels, $L = 2^b$, which is $256$ in an image with 8 bits per channel.

- **$n_k$ (px)**: Number of pixels whose value is exactly $r_k$.

- **$h(r_k)$ (px)**: The **histogram**, $h(r_k) = n_k$.

- **$p(r_k)$**: **Normalized** histogram or density, $p(r_k) = n_k/N$, with $\sum_k p(r_k) = 1$.

- **$\text{CDF}(r_k)$**: Empirical **cumulative distribution**, the sum of $p$ up to level $k$, which grows from $0$ to $1$. It is always written this way, never with a single letter, so that it is not confused with the density.

- **$s_k$**: **Output** level after applying the tonal transformation, $s_k = T(r_k)$.

- **$N$ (px)**: Total number of pixels in the image or in the region. See the caveat about $N$ in the ["Optics and camera geometry"](#optics_and_camera_geometry) section.

## Frequency and filtering

<a id="frequency_and_filtering"></a>

- **$F(u,v)$**: Fourier transform of the image, with $u$ and $v$ the frequency indices associated with $x$ (columns) and $y$ (rows). The physical frequency is expressed in cycles per pixel and must not be confused with the integer index of the DFT.

- **$\sigma$ (px)**: Standard deviation (width) of a Gaussian kernel.

- **$\gamma$**: Several uses, always local: exponent of the **gamma correction** ($s = c \cdot r^{\gamma}$, ch. 4), **aspect ratio** of the Gabor filter (ch. 6, OpenCV's `gamma` parameter), **gains** $\gamma_L$ and $\gamma_H$ of the homomorphic filter (ch. 6), **weight** of the image term in an active contour (ch. 9), and parameter of the **RBF kernel** of a support vector machine (ch. 17).

## Optics and camera geometry

<a id="optics_and_camera_geometry"></a>

- **$f$ (mm)**: Focal length (thin lens and pinhole model).

- **$f_x, f_y$ (px)**: Focal lengths expressed in pixels, $f_x = f/d_x$, $f_y = f/d_y$, with $d_x, d_y$ the pixel size.

- **$(c_x, c_y)$ (px)**: Principal point (projection of the optical center onto the sensor).

- **$(x_i, y_i)$ (mm)**: Projection onto the image plane, in the same units as $f$ and with the origin on the optical axis (ch. 14). Here the subscript marks the reference frame, not an index. Outside that chapter, $(x_i, y_i)$ is the $i$-th point of a set: fitting and the Hough transform (ch. 9), the perimeter and moments of a region (ch. 12), the neighborhood of the bilateral filter (ch. 4), and the samples of a classifier (ch. 17). The chapter keeps them apart, and in chapter 14 indexed sets carry the subscript on the point, $m_{ij}$ and $M_j$, never on its coordinates.

- **$(x_n, y_n)$**: Normalized coordinates, $x_n = X_c/Z_c$, $y_n = Y_c/Z_c$. They are the ones used by the distortion model (ch. 14) and the motion field (ch. 16).

- **$s$ (px)**: **Skew** coefficient of the intrinsic matrix $K$, usually zero.

- **$K$**: Intrinsic camera matrix. Outside these chapters, $K$ also denotes the integer **scale factor** of an enlargement or a reduction (ch. 7), the **Gaussian curvature** (ch. 13), the **Kalman gain** $K_k$ (ch. 16), which always carries the time subscript, the **kernel function** $K(\mathbf{x}_i, \mathbf{x})$ of a support vector machine (ch. 17), the **keys** of attention (ch. 18) and, usually in lowercase, the **number of neighbors or of clusters** in $k$-NN and $k$-means (ch. 17). All these uses are standard in their field. The two in chapter 17 coexist, and the form keeps them apart: the kernel function always takes arguments, and the number of neighbors or of clusters is a bare scalar.

- **$R, \mathbf{t}$**: Rotation ($3\times3$ matrix) and translation (vector), the extrinsic parameters. OpenCV calls them `R` and `T`.

- **$u, v$ (mm)**: In the thin lens, distances to the object and to the image ($1/f = 1/u + 1/v$, ch. 2). They never denote the position of a pixel, which is always $(x, y)$.

- **$d$ (px)**: Disparity between the two views of a stereo pair ($Z = f\,b/d$, ch. 15). Depth is always written $Z$ (or $Z_c$, in the camera frame).

- **$b$ (m)**: Baseline of the stereo pair (ch. 15). Not to be confused with the bit depth $b$ in the "Digital image" section or with the **y-intercept** of the line $y = m\,x + b$ (ch. 9), where the pair $(m, b)$ is also the parameter space of the Hough transform, or with the **bias** of a support vector machine or a perceptron (ch. 17). Each use is in a different chapter.

- **$H$**: Transfer function $H(u,v)$ (ch. 6) and **homography** (chs. 7 and 14); in chapter 15 it is the Kabsch cross-covariance matrix, and in chapter 16, the **measurement matrix** of the Kalman filter, which selects which components of the state each sensor sees. The image **height** is also written $H$, and in chapter 6 it coexists with the transfer function within the same formulas: the argument tells them apart, because $H(u,v)$ always carries it and the height never does, and so do the units, because the height is counted in pixels. The **shear** matrix is written $\mathrm{Sh}$ and the **Hessian** $\mathcal{H}$, so as not to add two more meanings. In the topological properties (ch. 12), $H$ is the **number of holes** of a region, which together with $CC$ gives the Euler number $E = CC - H$. And in the HSV color space $H$ is the **hue**, always next to $S$ and $V$ (chs. 3 and 10).

- **$N$**: $f$-number of the aperture (focal ratio). Outside optics it is almost always a **count**: the order of the Daubechies wavelet (ch. 6), the total number of pixels in the histogram (ch. 5), and the number of points or samples in fitting (chs. 9 and 17). The exception is $N_4$ and $N_8$, the **neighborhoods** of a pixel (ch. 4), which always carry the subscript. The context settles it, because the $f$-number only appears next to $f$ and the aperture.

## Conventions worth remembering

<a id="conventions"></a>

Image dimensions are always written as $W \times H$ (width by height), as in OpenCV. The focal length is $f$ (and $f_x$, $f_y$ in pixels). The skew of the intrinsic matrix is $s$. The uses of $\gamma$ are listed in the ["Frequency and filtering"](#frequency_and_filtering) section. Several more letters change meaning between chapters. $M$ is the inertia matrix of a region (ch. 12), the Harris second-moment matrix (ch. 13), and the 3D scene point (chs. 2, 14, 15, and 16). The three uses live in different chapters, so the context is enough. Even so, the inertia matrix carries coordinate subscripts ($M_{xx}$, $M_{yy}$, $M_{xy}$) and is computed over an already segmented region, whereas the Harris matrix carries none and is computed over a sliding window. Also: $R$, the red channel (chs. 3 and 10), the regions $R_i$ of a segmentation (ch. 10), the Harris response (ch. 13), and the measurement noise of the Kalman filter (ch. 16) as opposed to the rotation matrix (ch. 14); $T$, with three main meanings: the **tonal transformation** that maps one level to another, $s_k = T(r_k)$ (ch. 5), the **translation matrix** (ch. 7), and the **threshold**, above all the binarization one (ch. 10), but also the one for wavelet coefficients, edges, or inliers (chs. 6, 8, and 9). The first two do not touch, but the first and third both operate on intensities: the transformation takes an argument and returns a level, whereas the threshold is a bare scalar against which values are compared. With two subscripts, $T_{a,b}$ is the rigid transformation between two poses (ch. 15); $S$, the saturation (ch. 3) as opposed to the scaling matrix (ch. 7); $E$, the **Euler number** of a region (ch. 12) and the energy or error that is minimized (chs. 9, 14, and 16) as opposed to the essential matrix (ch. 15); and $Q$, the homogeneity predicate (ch. 10), the position operator of the co-occurrence matrix (ch. 12), the process noise of the Kalman filter (ch. 16), and the queries of attention (ch. 18) as opposed to the stereo reprojection matrix (chs. 14 and 15). The area of a region is written $\mathcal{A}$ and not $A$ (ch. 12), so as not to clash with the object set of morphology, which is $A$ in chapter 11, or with the co-occurrence matrix of chapter 12 itself: the calligraphic one is a scalar, the italic one is a set or a matrix. The position of a pixel is always written $(x, y)$, and $(i, j)$ when what matters is the matrix index, that is, the row and the column. The symbol $f$ is the focal length in the optics and geometry chapters, and the image $f(x,y)$ in the processing ones. The context and the argument $(x,y)$ always keep them apart. The pair $(u, v)$ is never a position: it is the frequencies of the Fourier transform (ch. 6), the displacement of the Harris window (ch. 13), the optical flow vector (ch. 16), or the distances of the thin lens (ch. 2).

## The remaining letters

<a id="other_letters"></a>

The previous section collects the letters whose double meaning is obvious. Others remain, and the criterion for including them here is the same as there: they are declared when two of their meanings could meet in the reader's mind, that is, when they live in the same chapter, in adjacent chapters, or in the same domain. Purely local and conventional uses, such as $C$ for the centroid of a patch (ch. 13) or for an arbitrary set in the associative properties of morphology (ch. 11), are not listed.

$C$ is the most heavily loaded letter in the book. Besides the number of channels in the "Digital image" section, it denotes **cyan** and **chroma** $C = V - m$ (ch. 3), the **scatter matrix** of orthogonal fitting (ch. 9), the constant **coefficient** of the Bayesian threshold quadratic and the two **classes** $C_0$ and $C_1$ (ch. 10), the camera's **optical center** seen from the world, $C = -R^{\mathsf{T}}\mathbf{t}$ (ch. 14), and the **penalty** of the support vector machine alongside the **cluster** $C_i$ of $k$-means (ch. 17). Three pairs coexist, and the form always keeps them apart: in chapter 10 the coefficient stands alone inside a second-degree equation and the classes carry a subscript; in chapter 14 the optical center is three-dimensional and lives in the world, whereas the principal point $(c_x, c_y)$ is planar, lowercase, and lives on the sensor; and in chapter 17 the penalty is a bare scalar and the cluster carries a subscript and appears under a summation.

$A$, besides the object set of morphology and the co-occurrence matrix already mentioned, is the **reference image** whose histogram is to be matched (ch. 5), the **constant** of the cubic interpolation kernel (ch. 7), the **set of directions present** in a chain code (ch. 8), the **matrix** of an active contour (ch. 9), the leading **coefficient** of the Bayesian threshold quadratic (ch. 10), and, in chapter 16, both the **system matrix** of Lucas-Kanade and the **transition matrix** of the Kalman filter. Only these last two share a chapter, and each one stays in its own section.

$B$ is the **blue channel** (chs. 3, 5, and 10), the **source image** whose histogram is changed to match that of the reference $A$ (ch. 5), and the **structuring element** of morphology, the natural partner of the set $A$ (ch. 11). In chapter 10 it coincides with the second **coefficient** of the quadratic and with the subscript of $\sigma_B^2$, Otsu's *between-class* variance: the channel always appears within a combination of $R$, $G$, and $B$, the coefficient within the equation, and the subscript never stands alone.

$D$ is the **distance to the origin of the spectrum** $D(u,v)$ and the cutoff frequency $D_0$ (ch. 6), a **second structuring element** compared with $B$ (ch. 11), the subscript of the **right** view of a stereo pair, from the Spanish *derecha* (ch. 15), and the **distance to the nearest center** in $k$-means++ seeding (ch. 17). Those of chapters 6 and 17 are distances, so the letter is consistent, and the subscript of the right view never appears alone.

$V$ is the **set of values** a pixel can take, $V = \{0,\ldots,255\}$ (ch. 1), the **Value** of HSV (chs. 3 and 10), the second orthogonal factor of the **singular value decomposition** (ch. 15), and the **values** of attention (ch. 18), in addition to the velocity $\mathbf{V}_M$ already mentioned, which is in bold. The first two are the ones worth not confusing, because both speak of the value of a pixel: the set only appears when an image is defined as a function, and the HSV Value always goes with $H$ and $S$.

$X$ and $Y$ are the world coordinates in all the geometry chapters, but $X$ is also the **design matrix** of least-squares fitting (ch. 9) and the **set** on which the morphological transformations operate (ch. 11), whereas $Y$ is the **yellow** of CMYK and the **luminance** of YCbCr, both in chapter 3. These last two are told apart by their company: yellow appears next to $C$ and $M$, and luminance next to $C_b$ and $C_r$.

In lowercase there is one case worth pointing out for the same reason: $p$ is a **point** of the plane through most of chapter 9 ($p_i = (x_i, y_i)$ in the Hough transform, $p_i$ in the energy of a deformable contour) and it is also the **probability** that RANSAC succeeds at least once, $p = 0.99$ in practice. The subscript keeps them apart, since the point always carries it and the probability never does. Outside that chapter, $p(r_k)$ with an argument is the normalized histogram of the "Histogram" section.

$O$ and $I$ are, in chapter 2, the object point and its image point, which is the classical notation of ray tracing. In addition, $O$ is, in that same chapter, the **center** of the lens, and in chapter 14 the center of projection $O_c$. Outside optics, $O(\cdot)$ written with parentheses and a growth expression inside is the **asymptotic cost** of an algorithm (chs. 6 and 15), and never a point. The sense of $I$ as an image point does not leave chapter 2. In the rest of the book $I$ is almost always the intensity $I(x,y)$ of the "Digital image" section. The exceptions are the intensity component of HSI (ch. 3), the identity matrix (chs. 9 and 14), and the subscript of the left view of a stereo pair, from the Spanish *izquierda* (ch. 15).

It is worth adding that the "From CMY to CMYK" box in chapter 3 puts four letters that mean something else in the rest of the book into a single formula, $K = \min(C, M, Y)$: in it they are the four ink colors.

## Words with more than one meaning

<a id="words_with_several_meanings"></a>

Besides the symbols, there are *words* that denote different things in different chapters. All of them are the standard term in their respective field, so replacing one with another would distance the reader from the literature and from the OpenCV documentation. They are kept, and the chapter always fixes the meaning.

**Kernel**. It has four meanings. In the processing chapters (chs. 4, 6, and 11) it is the **coefficient matrix of a convolution**, the `kernel` argument of `cv::filter2D`. It is the same meaning it has in chapter 18, where the difference lies not in what the kernel is but in that its coefficients are learned instead of written. In chapter 17 it is something else entirely: the function of a support vector machine that **gives the dot product of two samples in a higher-dimensional space** without ever mapping them into it, which is the *kernel trick*. It has no relation whatsoever to the previous one. And in chapter 7 it is the **interpolation kernel**, the continuous function $w(t)$ that says how much a sample weighs according to its distance from the point being reconstructed. Finally, in the bundle adjustment of chapter 15, a **robust kernel**, such as Huber's, is the function $\rho$ that replaces the square of the error and grows more slowly than it, so that large errors weigh less. The first three are told apart by the way they are written and drawn: the convolution kernel is a table of numbers and is printed as a matrix; the interpolation kernel always takes an argument and is drawn as a curve; the support vector machine kernel takes two, $K(\mathbf{x}_i, \mathbf{x})$, because it compares two samples. The book's Spanish edition uses a native word instead of "kernel" in the prose of chapter 7, but its figure and the literature, like English, call it a kernel.

**Mask**. It has three meanings, told apart by what their cells contain. The **convolution mask** (chs. 4 and 8) holds weights and is a synonym of kernel in the first sense. The **frequency mask** (ch. 6) multiplies the spectrum to let some frequencies through and cancel others. And the **binary mask** (chs. 10, 11, and 18, where it is what the third branch of Mask R-CNN predicts) takes the value $0$ or $255$ and says which pixels belong to the object, which is also the sense of the optional `mask` argument of many OpenCV functions.

**Non-maximum suppression**. It has two meanings, and what separates them is what it is applied to. In edge detection (ch. 8) it is the Canny stage that **thins the gradient ridge**: it compares each pixel with the two neighbors that lie along the gradient direction, discretized into four sectors, and keeps it only if its magnitude is greater than that of both. In object detection (ch. 18) it is the post-processing step that **leaves one box per object**: it sorts the detections by score and discards those that overlap too much with the best one, measured with the intersection over union. The underlying idea is the same, keep the local maximum and discard the rest, but the object (pixel versus box), the neighborhood (the grid versus the overlap), and the criterion (the magnitude versus the IoU) are different.

**Clustering**. It has three meanings, separated by what they operate on and by who decides how many groups come out. In chapter 10 it is the **merge phase** of region split and merge: it operates on regions the tree has already built, compares adjacent ones regardless of their size and branch, and the number of final regions is fixed by the homogeneity predicate. In chapter 15 it is the **Euclidean clustering** of a point cloud: it operates on points of $\mathbb{R}^3$, two points go into the same group if they are joined by a chain of jumps shorter than a given radius, and the number of groups follows from the radius rather than being chosen. The chapter itself identifies it with the connected components of Section 10.2, with the neighborhood defined by a distance instead of by the pixel grid. And in chapter 17 it is **unsupervised learning**: it operates on samples in a feature space, and the number of groups, $k$, is given beforehand. All three are the standard term in their field, and English does not tell them apart: all three are *clustering*.

**Grid and grating**. These are two meanings that English keeps as two different words, but that the book's Spanish edition covers with a single one, so the ambiguity only arises there. Through most of the book it is the **sampling grid**: the pixel grid on which a shape is measured (chs. 12 and 13), the grid of circles used as a calibration pattern (ch. 14), the lattice of neurons in a self-organizing map (ch. 17), or the grid of cells of a detector (ch. 18), in English a *grid*. In chapter 6 it is a **sinusoidal pattern**, the striped image whose transform is a pair of peaks, in English a *grating*. They are told apart by what is said of each: the grid has cells and is counted in pixels, whereas the pattern has a frequency and an orientation.
