# Chapter 17 · Classical machine learning

[Versión en español](../es/17_classical_ml.md) · [Guide index](README.md)

Lab guide for chapter 17 of the book. Each section covers one example of the [`17_classical_ml`](../../17_classical_ml/) folder: what it does, how to run it, what output to expect, how it works and what to try next. The commands are written from the root of the repository, with the examples already configured as the [main README](../../README.md#building) explains. All but the last one use the OpenCV `ml` module.

| Example | What it does | Book section |
|---------|--------------|--------------|
| [17_01](#17_01) | Paints the k-NN decision regions with K = 3 and K = 15 over points you place with the mouse | *The k nearest neighbors* |
| [17_02](#17_02) | Trains a soft-margin linear SVM on two classes that mix in a band | *Support vector machines* |
| [17_03](#17_03) | Classifies the handwritten digits of `digits.png` with k-NN and SVM and computes the confusion matrix | *Evaluation metrics* |
| [17_04](#17_04) | Generates random point clouds and clusters them with k-means++ | *k-means* |
| [17_05](#17_05) | Compares the boundaries of ten classifiers of the `ml` module on the same points | *Supervised learning* |
| [17_06](#17_06) | Implements by hand a 12 × 12 self-organizing map over the digits | *Self-organizing maps* |

<a name="17_01"></a>
## 17_01 · Classification with k-NN

Code: [`17_01_knn_classification`](../../17_classical_ml/17_01_knn_classification/main.cpp)

You place points of two classes on a black canvas with the mouse, and the program trains two k-NN classifiers on them, one with K = 3 and one with K = 15, and paints the decision regions of each. The features of each point are its (x, y) coordinates in pixels.

### Build and run

```bash
cmake --build vision_examples/build --target 17_01_knn_classification   # or: make, in the example folder
cd vision_examples/bin
./17_01_knn_classification          # reads no file
```

One window opens, *points*, with a 640 × 480 black canvas. The controls are:

| Input | Effect |
|-------|--------|
| `0`, `1` | Chooses the class of the next points: 0 (green, the initial one) or 1 (red) |
| Left click | Adds a point of the active class (on button release) |
| `r` | Trains both k-NN and opens *kNN 3* and *kNN 15* with their decision regions |
| `i` | Clears all the points |
| `Esc` | Exits |

The regions are painted on a grid of one pixel in every five in x and y, so they look like a pattern of colored dots over the black background, with the training points on top. You can add more points and press `r` again as many times as you like.

### What to look at

At start-up the program only prints the help:

```
Use:
  key 'Esc' - exit the program;
  key '0' .. '1' - switch to class #n
  left mouse button - to add new point;
  key 'r' - to run the ML model;
  key 'i' - to init (clear) the data.
```

If you press `r` with no point of class 1, it prints `Each class should have at least 1 point` and does not train.

- **K = 3 keeps isolated points and K = 15 erases them.** Place a red point in the middle of a group of green ones: in *kNN 3* a small red island can win, and in *kNN 15* its vote is lost among those of the fourteen green neighbors. It is the overfitting of the book figure on the effect of k, seen live.
- **With fewer than 15 points, *kNN 15* paints the whole canvas in one color.** If there are fewer points than neighbors, OpenCV queries them all, and every pixel gets the majority class of the set.
- **The boundary follows the Euclidean distance in pixels.** Both coordinates have the same scale, so neither dominates the other (see the fourth item of *Things to try*).

### How it works

The points are stored in a `std::vector<cv::Point>` and converted to the matrix the `ml` module expects, with one sample per row and in `CV_32F`:

```cpp
cv::Mat samples;
cv::Mat(app.trained_points).reshape(1, N).convertTo(samples, CV_32F);   // N x 2
cv::Ptr<cv::ml::TrainData> train_data = cv::ml::TrainData::create(
    samples, cv::ml::ROW_SAMPLE, cv::Mat(app.trained_points_markers));
```

`cv::Mat(vector<cv::Point>)` gives an N × 1 matrix of two integer channels (`CV_32SC2`), `reshape(1, N)` turns it into N × 2 with one channel and `convertTo` makes it `float`. The classifier is created, configured and trained:

```cpp
cv::Ptr<cv::ml::KNearest> knn = cv::ml::KNearest::create();
knn->setDefaultK(K);          // 3 or 15
knn->setIsClassifier(true);   // majority vote, not regression
knn->train(train_data);
```

`train()` computes nothing beyond storing the samples: in k-NN the whole cost is in classifying. By default the search is brute force (`cv::ml::KNearest::BRUTE_FORCE`), which compares every query with all the stored samples. The example classifies each pixel of the grid with `knn->predict(test_sample)`, which calls `findNearest` with the K set by `setDefaultK()`:

```cpp
float cv::ml::KNearest::findNearest(cv::InputArray samples, int k,
                                    cv::OutputArray results,
                                    cv::OutputArray neighborResponses = cv::noArray(),
                                    cv::OutputArray dist = cv::noArray()) const;
```

- `samples`: the samples to classify, one per row and in `CV_32F`. All the features must be on comparable scales: k-NN measures distances, so a feature with a range a thousand times larger than another one dominates the result completely.
- `k`: the number of neighbors. It can be set here or with `setDefaultK()`.
- `results`: the predicted class of each sample.
- `neighborResponses` and `dist`: the classes and distances of the k neighbors found. They are what lets you implement the distance weighting of the book, which OpenCV does not apply on its own.

### Things to try

1. Place a point of one class in the middle of the other and press `r`. In which of the two windows does it survive?
2. Set `TEST_STEP` to 1 to classify every pixel. How long does the map take to appear now?
3. Replace `predict()` with `findNearest()` with `neighborResponses` and `dist`, and make each neighbor vote with weight 1/d². Does the boundary of *kNN 15* change?
4. Multiply the y coordinate by 100 before training and classifying. What shape do the regions take?

<a name="17_02"></a>
## 17_02 · Classification with SVM

Code: [`17_02_svm_classification`](../../17_classical_ml/17_02_svm_classification/main.cpp)

Generates two classes of 100 points each: 90 % of each class falls in its own vertical band, on the left or the right of the canvas, and the remaining 10 % in a central band where the two mix. It trains a soft-margin linear SVM on them, paints the decision region pixel by pixel and marks the support vectors.

### Build and run

```bash
cmake --build vision_examples/build --target 17_02_svm_classification   # or: make, in the example folder
cd vision_examples/bin
./17_02_svm_classification                     # writes svm_result.png in the current folder
./17_02_svm_classification -o=/tmp/svm.png     # somewhere else
```

The program takes a few seconds to show anything (about seven in our runs, almost all of them training). Then it saves the image and opens one window, *SVM for Non-Linear Training Data*, 512 × 512, which any key closes.

### What to look at

```

--------------------------------------------------------------------------
This program shows Support Vector Machines for Non-Linearly Separable Data.
--------------------------------------------------------------------------

Starting training process
Finished training process
```

- **The output is the same on every run.** The points come from `cv::RNG rng(100)`, with a fixed seed, and two runs give the same image bit for bit.
- **The boundary is a straight line.** The dark green background is the region of class 1 and the dark blue one that of class 2. With the linear kernel no other shape is possible, however much the central band mixes the classes.
- **In the central band there are points on the wrong side.** They are the ones the soft margin tolerates: with C = 0.1, getting a few wrong costs less than narrowing the margin to get them all right.
- **The gray rings are the support vectors.** They are the only samples that define the line: the others could be removed without changing it.

### How it works

The data is generated with `rng.fill` in three x bands: [0, 0.4·W) for the first 90 points of class 1, (0.6·W, W] for the last 90 of class 2 and [0.4·W, 0.6·W] for the remaining 10 of each class. The SVM is configured before training:

```cpp
cv::Ptr<cv::ml::SVM> svm = cv::ml::SVM::create();
svm->setType(cv::ml::SVM::C_SVC);
svm->setC(0.1);
svm->setKernel(cv::ml::SVM::LINEAR);
svm->setTermCriteria(cv::TermCriteria(cv::TermCriteria::MAX_ITER, static_cast<int>(1e7), 1e-6));
svm->train(train_data, cv::ml::ROW_SAMPLE, labels);
```

- `setType(C_SVC)`: classification with a **soft margin**, the variant usable in practice, because it lets some samples violate the margin instead of demanding perfect separability.
- `setC()`: the price of those violations. A large C forces the training set to be classified correctly and gives narrow margins, with a risk of overfitting, whereas a small C tolerates errors in exchange for a wider margin. The example uses C = 0.1 precisely because of the central band, where the two classes mix and demanding that everything be classified correctly makes no sense.
- `setKernel()`: `LINEAR` when the classes are separated by a hyperplane, which is the case in the example except in that band, so its boundary is a straight line. `RBF` is the choice when the boundary has to bend, as in the book figure with the concentric rings.
- `setGamma()`, only with `RBF`: the width of the kernel. It is the delicate parameter: with high values each sample only influences its immediate surroundings and the boundary breaks up around the training data. Here the coordinates are in pixels, so the useful values are small.
- `setTermCriteria()`: the example stops the optimizer only by number of iterations (`MAX_ITER`), with a high cap, 10⁷. The 1e-6 plays no part, since the criterion does not include `EPS`. With low caps the optimizer stops before converging and the boundary ends up badly placed.
- `trainAuto()`, which the example does not use, searches C and gamma by cross-validation and is the recommended option when you have no prior criterion.

Training is the call shared by every model of the `ml` module:

```cpp
bool cv::ml::StatModel::train(cv::InputArray samples, int layout, cv::InputArray responses);
```

- `samples`: the samples, here a 200 × 2 matrix in `CV_32F`.
- `layout`: `cv::ml::ROW_SAMPLE` if each row is a sample.
- `responses`: the labels, one per sample, in `CV_32S` (1 and 2 here).

Then each pixel (x, y) is classified with `svm->predict()` and painted green or blue. The support vectors come from `svm->getUncompressedSupportVectors()`, which returns the original samples. With the linear kernel, `getSupportVectors()` would return something else: OpenCV compresses all the support vectors into the single weight vector **w**.

### Things to try

1. Change C to 1, 10 and 100. How many gray rings are left in each case, and how does the line move?
2. Change the kernel to `RBF` and try `setGamma()` with 1e-4, 1e-3 and 1e-2. At which value does the boundary start to break up?
3. Lower the iteration cap to 100. How long does it take now, and where does the line end up?
4. Set `FRAC_LINEAR_SEP` to 1 so that there is no central band. How many support vectors are left?

<a name="17_03"></a>
## 17_03 · Digit classification

Code: [`17_03_digits_classification`](../../17_classical_ml/17_03_digits_classification/main.cpp)

Builds a real dataset from the `data/digits.png` mosaic, 5000 handwritten digits of 20 × 20 pixels, 500 of each class. It splits it into 2500 training and 2500 test samples, trains the k-NN of [17_01](#17_01) and the linear SVM of [17_02](#17_02) and computes the accuracy, the confusion matrix and the precision and recall of each digit.

### Build and run

```bash
cmake --build vision_examples/build --target 17_03_digits_classification   # or: make, in the example folder
cd vision_examples/bin
./17_03_digits_classification                 # ../../data/digits.png
./17_03_digits_classification mosaic.png      # another mosaic with the same layout
```

It takes less than a second. One window opens, *digits.png (5000 samples)*, with the mosaic, and any key closes it.

### What to look at

```
=== Digit Classification with Metrics ===
Train samples: 2500   Test samples: 2500   Features per sample: 400

[KNN] training (K = 5)...
[KNN] accuracy on TEST set: 91.76%

Confusion matrix (rows = truth, cols = predicted):

         0    1    2    3    4    5    6    7    8    9  | recall
-----------------------------------------------------------------
  0 |  242    0    0    1    0    4    3    0    0    0  | 96.8%
  1 |    0  248    1    0    0    0    0    0    0    1  | 99.2%
  2 |    6   14  216    3    1    1    1    3    4    1  | 86.4%
  3 |    2    3    4  230    0    3    1    4    2    1  | 92.0%
  4 |    0    8    0    0  217    1    3    0    0   21  | 86.8%
  5 |    1    1    1   10    3  222    5    1    1    5  | 88.8%
  6 |    2    1    0    0    0    1  246    0    0    0  | 98.4%
  7 |    0    4    1    0    4    0    0  232    0    9  | 92.8%
  8 |    1    2    2   11    5    6    4    0  210    9  | 84.0%
  9 |    3    2    1    1    7    0    1    4    0  231  | 92.4%
prec:   94   88   96   90   92   93   93   95   97   83  (%)

[SVM] training (linear kernel)...
[SVM] accuracy on TEST set: 90.40%

Confusion matrix (rows = truth, cols = predicted):

         0    1    2    3    4    5    6    7    8    9  | recall
-----------------------------------------------------------------
  0 |  247    0    1    0    1    0    1    0    0    0  | 98.8%
  1 |    0  245    1    0    0    0    0    3    0    1  | 98.0%
  2 |    6    2  224    2    4    1    4    2    4    1  | 89.6%
  3 |    3    2    6  208    0   15    3    5    3    5  | 83.2%
  4 |    1    1    3    0  227    0    2    1    1   14  | 90.8%
  5 |    2    3    2   19    2  215    2    0    3    2  | 86.0%
  6 |    3    0    6    1    2    3  235    0    0    0  | 94.0%
  7 |    1    1    2    2    6    1    0  230    0    7  | 92.0%
  8 |    1    4    4   12    2    9    4    0  211    3  | 84.4%
  9 |    1    1    3    2    4    3    0   18    0  218  | 87.2%
prec:   93   95   89   85   92   87   94   89   95   87  (%)
...
```

The output is the same on every run: nothing is random, neither the split nor the classifiers.

- **With the 400 raw pixels, and no descriptor at all, k-NN reaches 91.76 % and the linear SVM 90.4 %.** They are the **baseline** against which any more sophisticated method has to be compared: before building a deep network for a problem, it is worth knowing how far k-NN on the pixels gets.
- **The most frequent k-NN confusion is taking fours for nines** (21 of the 250 fours), the same pair that the self-organizing map of [17_06](#17_06) places in neighboring areas. That two methods so different make the same mistake shows that the difficulty lies in the data, not in the algorithm.
- **Precision and recall tell different things.** The 9 has the worst k-NN precision (83 %) without a bad recall (92.4 %): the nines are well recognized, but many fours, sevens and eights also end up in the 9 column.
- **The SVM gets other pairs wrong.** Its largest errors are fives taken for threes (19) and nines for sevens (18), and fours taken for nines drop to 14.

### How it works

The mosaic has 100 × 50 cells, and every five rows of cells are one digit. Each cell is cut out as an ROI and flattened into a row of 400 `float` values in [0, 1]:

```cpp
mosaic(cell_rect).clone().reshape(1, 1).convertTo(feature_row, CV_32F, 1.0 / 255.0);
```

The split is **by columns**: the 50 columns on the left go to training and the 50 on the right to test (`TRAIN_RATIO = 0.5`), so both sets have 250 samples of each digit. Evaluating on the training samples themselves would give a misleadingly high figure, because the model has already seen those images.

The k-NN uses K = 5. The SVM is a linear `C_SVC` with C = 1, stopping after 1000 iterations or a change smaller than 1e-6 (`MAX_ITER + EPS`). With ten classes, OpenCV trains one SVM for each pair of classes and decides by voting. Both classify the whole test set at once:

```cpp
float cv::ml::StatModel::predict(cv::InputArray samples, cv::OutputArray results = cv::noArray(),
                                 int flags = 0) const;
```

- `samples`: the samples, one per row. Here the 2500 × 400 test matrix.
- `results`: the predicted class of each sample, one per row, in `CV_32F`.
- `flags`: model options, for instance `cv::ml::StatModel::RAW_OUTPUT` to get the value of the decision function instead of the class.
- It returns the prediction for the first sample, which is not used here.

`evaluate` fills the confusion matrix with the row of the true class and the column of the predicted one, and `printConfusionMatrix` computes the recall of each row (diagonal over row sum) and the precision of each column (diagonal over column sum).

### Things to try

1. Change `TRAIN_RATIO` to 0.2 and 0.8. How much does each classifier lose or gain?
2. Evaluate the k-NN with K = 1 on the training set itself. What accuracy does it give, and why does it say nothing about how it generalizes?
3. Switch the SVM to an `RBF` kernel and train it with `trainAuto()`. How long does it take, and how much does it gain?
4. Compute the κ index of each confusion matrix with the equation of the book. Does it rank the two classifiers the same way as accuracy?

<a name="17_04"></a>
## 17_04 · Clustering with k-means

Code: [`17_04_kmeans_clustering`](../../17_classical_ml/17_04_kmeans_clustering/main.cpp)

Generates between 2 and 5 Gaussian point clouds at random positions, with between 1 and 1000 points in total, and clusters them with `cv::kmeans`, asking for as many clusters as clouds it generated. It draws each point in the color of its cluster and a circle around each centroid.

### Build and run

```bash
cmake --build vision_examples/build --target 17_04_kmeans_clustering   # or: make, in the example folder
cd vision_examples/bin
./17_04_kmeans_clustering          # reads no file
```

One window opens, *clusters*, 500 × 500. Any key generates a new set and clusters it, and `Esc` or `q` exit.

### What to look at

Each set prints a line with its compactness. These are the first three:

```
K-Means Clustering Demo
  Press any key : generate new random clustering
  Press ESC / q : exit

Compactness: 801575
Compactness: 171295
Compactness: 359643
...
```

- **The sequence repeats on every run.** The data comes from `cv::RNG rng(12345)`, with a fixed seed, and the k-means++ seeding uses the global OpenCV generator, which also always starts in the same state.
- **K is the real number of clouds.** When two clouds fall close together, k-means can merge them into one cluster and split another in two: it is the local minimum of the elbow figure of the book. The three attempts (`attempts = 3`) make it less likely.
- **Compactness does not compare one screen with another.** It is a sum over all the points, and each screen has a different number of points and of clusters. It serves to compare different K on the same data.

### How it works

The points are stored in an N × 1 matrix of type `CV_32FC2`, one (x, y) point per row. Each cloud is filled with `rng.fill(..., cv::RNG::NORMAL, center, deviation)`, with a standard deviation of 5 % of the canvas (25 pixels), and then `cv::randShuffle` shuffles the rows so that the order does not give away which cloud each point belongs to.

```cpp
double cv::kmeans(cv::InputArray data, int K, cv::InputOutputArray bestLabels,
                  cv::TermCriteria criteria, int attempts, int flags,
                  cv::OutputArray centers = cv::noArray());
```

- `data`: the samples in `CV_32F`, one per row (here, with two channels).
- `K`: the number of clusters, which has to be decided beforehand with the elbow criterion or with knowledge of the problem. Here it is given the number of clouds.
- `bestLabels`: the cluster assigned to each sample, from 0 to K − 1.
- `criteria`: when to stop, by number of iterations or by minimum displacement of the centroids. Here, 10 iterations or less than 1 pixel (`EPS + COUNT`).
- `attempts`: how many times the clustering is repeated with different initializations, keeping the best. It is the direct defense against local minima. Here, 3.
- `flags`: the initialization of the centroids, random with `cv::KMEANS_RANDOM_CENTERS` or spread out with `cv::KMEANS_PP_CENTERS`, which is k-means++ and the preferable option unless you want to reproduce the classic behavior. The example uses k-means++.
- `centers`: the final centroids. Here, a `std::vector<cv::Point2f>`.
- It returns the **compactness**, the sum of squared distances from each sample to its centroid, which is exactly the inertia J of the book.

### Things to try

1. Ask `cv::kmeans` for one cluster more than the clouds generated. Which cloud does it split in two?
2. Set `attempts` to 1 and `flags` to `cv::KMEANS_RANDOM_CENTERS`, and go through several screens. Does any of them put two clouds in the same cluster?
3. Print the compactness divided by the number of points. Are the values of different screens more alike?
4. Raise the standard deviation of the clouds to 15 % of the canvas. When do the clusters stop matching the clouds?

<a name="17_05"></a>
## 17_05 · Classifier comparison

Code: [`17_05_classifier_comparison`](../../17_classical_ml/17_05_classifier_comparison/main.cpp)

On the same set of points drawn with the mouse, it trains ten classifiers of the `ml` module and shows the decision boundary of each one: normal Bayes, k-NN with K = 3 and K = 15, SVM with C = 1 and C = 10, decision tree, boosting, random forest, multilayer perceptron and expectation maximization (EM). It is the quickest way to build an intuition of which boundary each family of methods produces. Trees, boosting, random forests and EM are not developed in the book: they are there for comparison.

### Build and run

```bash
cmake --build vision_examples/build --target 17_05_classifier_comparison   # or: make, in the example folder
cd vision_examples/bin
./17_05_classifier_comparison          # reads no file
```

The controls are those of [17_01](#17_01): `0` and `1` choose the class (green or red), the left click adds a point, `i` clears everything and `Esc` exits. Pressing `r` opens ten windows, one per classifier: *NormalBayesClassifier*, *kNN3*, *kNN15*, *classificationSVM1*, *classificationSVM10*, *DT*, *BT*, *RF*, *ANN* and *EM*. As in [17_01](#17_01), the regions are painted on a grid of one pixel in every five.

### What to look at

At start-up the program only prints the help:

```
Use:
  key '0' .. '1' - switch to class #n
  left mouse button - to add new point;
  key 'r' - to run the ML model;
  key 'i' - to init (clear) the data.

  ESC - to quit the demo.
```

- **Trees draw staircases.** Each node of a decision tree splits the plane with a cut parallel to an axis, so the boundaries of *DT*, *BT* and *RF* are made of horizontal and vertical segments.
- **Normal Bayes draws a conic.** It models each class with a single Gaussian, and the boundary between two Gaussians is an ellipse, a parabola or a hyperbola. If a class forms two separate groups, it cannot represent it well.
- **The white dots of the SVMs are the support vectors.** Compare how many there are with C = 1 and with C = 10.

### How it works

All the classifiers of the `ml` module derive from `cv::ml::StatModel` and share its interface: they are trained with a `cv::ml::TrainData` and classify with `predict()`. That is why a single function, `predictAndPaint`, paints the boundary of any of them.

```cpp
static cv::Ptr<cv::ml::TrainData> cv::ml::TrainData::create(
    cv::InputArray samples, int layout, cv::InputArray responses,
    cv::InputArray varIdx = cv::noArray(), cv::InputArray sampleIdx = cv::noArray(),
    cv::InputArray sampleWeights = cv::noArray(), cv::InputArray varType = cv::noArray());

virtual bool cv::ml::StatModel::train(const cv::Ptr<cv::ml::TrainData> & trainData,
                                      int flags = 0);
```

- `samples`, `layout`, `responses`: the samples (N × 2 in `CV_32F`), their layout (`cv::ml::ROW_SAMPLE`) and the labels, as in [17_02](#17_02).
- `varIdx`, `sampleIdx`, `sampleWeights`, `varType`: optional, to use only some features or samples, weight them or declare categorical variables. The example does not use them.

The configuration of each classifier:

- **Normal Bayes**: no parameters, trained with `cv::ml::StatModel::train<cv::ml::NormalBayesClassifier>(data)`.
- **k-NN**: as in [17_01](#17_01), with K = 3 and K = 15.
- **SVM**: `C_SVC` with a polynomial kernel (`POLY`) of degree 0.5, `gamma = 1` and `coef0 = 1`, that is, K(x, y) = (x·y + 1)^0.5, with C = 1 and C = 10.
- **Decision tree** (`cv::ml::DTrees`): maximum depth 8, at least 2 samples to split a node and no cross-validation pruning (`setCVFolds(0)`).
- **Boosting** (`cv::ml::Boost`): discrete AdaBoost with 100 trees of depth 2, each one a weak classifier, and `setWeightTrimRate(0.95)`, which drops the lowest-weight samples in each round.
- **Random forest** (`cv::ml::RTrees`): 5 trees of depth 4, each trained on a bootstrap sample and with a single random feature at each split (`setActiveVarCount(1)`).
- **Multilayer perceptron** (`cv::ml::ANN_MLP`): layers 2-5-2, symmetric sigmoid, backpropagation with rate 0.001 and 300 iterations. It needs the labels one-hot encoded: an N × 2 matrix with a 1 in the column of the class.
- **EM** (`cv::ml::EM`): it is unsupervised, so a mixture of 3 diagonal-covariance Gaussians is trained per class, each with the points of its class only, and each pixel goes to the class whose mixture gives it the highest likelihood (`predict2()` returns the log-likelihood in its first element).

The `USE_NBC`, `USE_KNN`, etc. macros at the top of the file enable or disable each classifier.

### Things to try

1. Draw one class in a ring around the other. Which classifiers manage to separate them?
2. Change the maximum depth of the decision tree to 2 and to 20. How does the staircase change?
3. Raise the number of trees of the random forest from 5 to 100. Does its boundary become smoother?
4. Change the SVM kernel to `RBF`. Which value of gamma do you need, knowing that the coordinates are in pixels?

<a name="17_06"></a>
## 17_06 · Self-organizing map

Code: [`17_06_som_digits`](../../17_classical_ml/17_06_som_digits/main.cpp)

OpenCV has no self-organizing maps, so this example implements the Kohonen algorithm of the book by hand: it takes a few dozen lines. It trains a grid of 12 × 12 neurons on the same 2500 training digits of [17_03](#17_03), with the same split, so that its figures can be put next to those of the k-NN and the SVM. Then it labels each neuron, uses the map as a classifier and draws it.

### Build and run

```bash
cmake --build vision_examples/build --target 17_06_som_digits   # or: make, in the example folder
cd vision_examples/bin
./17_06_som_digits                 # ../../data/digits.png
./17_06_som_digits mosaic.png      # another mosaic with the same layout
```

Training takes some seconds (the program prints how many). Then one window opens, *SOM: prototype of every neuron (its label in orange)*, 720 × 720, and any key closes it.

### What to look at

```
=== Self-organizing map over the digits ===
Train: 2500 samples of 400 features   Map: 12x12 = 144 neurons
Trained in 17.7 s (50 epochs)

Map of labels (- is a neuron nobody voted for):
  6 6 6 2 2 2 0 0 0 0 0 0 
  6 6 6 2 2 2 3 0 0 0 0 0 
  6 6 2 2 2 2 3 5 5 0 0 5 
  6 6 2 2 2 3 3 3 5 5 5 3 
  4 4 8 2 2 2 3 3 8 8 8 3 
  9 4 4 4 2 2 8 8 8 8 8 3 
  9 4 4 4 4 8 8 8 8 8 8 3 
  9 9 9 4 4 4 8 5 5 5 8 3 
  4 9 9 9 9 4 5 5 5 5 4 1 
  4 7 9 9 9 9 5 5 2 3 8 1 
  7 7 7 7 7 9 7 1 2 7 1 1 
  7 7 7 7 7 7 1 1 1 1 1 1 

Mean quantization error: 3.212
Accuracy on the TEST set (label of the winning neuron): 80.60 %
Neighboring neurons with different digits: 103 of 264
The digits that touch the most on the map: 4 and 9 (12 frontiers)
...
```

The seed is fixed (`SEED = 7`), and two runs give the same output except for the training time (17.7 s and 15.2 s in ours).

- **Each digit takes an area of the map.** The sixes top left, the zeros top right, the sevens bottom left and the ones bottom right. The SOM has not seen a single label: they are only used at the end, to label each neuron with the majority digit of the samples that choose it.
- **Similar digits end up together.** Of the 264 pairs of adjacent neurons, 103 carry different digits, and the most frequent border is that between the 4 and the 9, the same pair the k-NN of [17_03](#17_03) confuses most.
- **As a classifier it reaches 80.60 %, against the 91.76 % of k-NN.** The comparison is unfair on purpose: k-NN keeps the 2500 samples and the SOM has compressed them into 144 prototypes. That compression, and the order it imposes on them, is what is being bought.
- **In the window, the map is an atlas of prototypes.** Each weight vector has 400 components, exactly a 20 × 20 image, so the weight grid can be looked at as it is, with each label in orange in its bottom left corner.

### How it works

The dataset is built as in [17_03](#17_03). The weights are initialized by copying randomly chosen real samples instead of noise: it costs nothing and avoids dead neurons, those so far from everything that they never win and therefore never learn. In each of the 50 epochs the samples are shuffled, because the mosaic is sorted by digit and always presenting them in the same order would bias the map towards the last one. Each sample goes through two steps.

**Competition**: the winning neuron (BMU) is the one closest to the sample in feature space, a nearest-neighbor search:

```cpp
int bestMatchingUnit(const cv::Mat & weights, const cv::Mat & sample, double & distance);
```

- `weights`: one reference vector per row, 144 × 400 in `CV_32F`.
- `sample`: the sample, a row of 400 values.
- `distance`: output, the Euclidean distance to the winner, which is accumulated for the quantization error.
- It returns the index of the winner, from 0 to 143.

**Cooperation**: the winner and its neighborhood move towards the sample:

```cpp
const double h = std::exp(-grid_distance2 / (2.0 * sigma * sigma));
weights.row(j) += static_cast<float>(alpha * h) * (sample - weights.row(j));
```

- The distance that enters the Gaussian is the one on the **grid**, not in feature space. That is the whole difference with k-means: dragging the neighbors of the winner along is what makes adjacent neurons end up alike. Neurons beyond 3σ are skipped, because their `h` is negligible.
- The rate `alpha` falls from 0.5 to 0.01 and the radius `sigma` from 6 (half the grid) to 0.6 cells, both exponentially with the progress of training. Starting by covering half the grid is what unfolds the map globally, and ending below one cell is what refines each neuron on its own. If the radius did not decrease, the map would never be refined, and if it started small, it would come out disordered.

At the end, each neuron is labeled with the majority digit of the training samples that choose it (`-` if none does), each test sample gets the label of its winner, and the pairs of adjacent neurons (to the right and below) with different labels are counted.

### Things to try

1. Keep the radius fixed at 6 for the whole training. Do areas per digit still form? What happens to the quantization error?
2. Start with a radius of 1 instead of 6. How many borders between digits appear now?
3. Change the map to 6 × 6 and to 20 × 20. How do the quantization error, the accuracy and the number of unlabeled neurons change?
4. Initialize the weights with uniform noise in [0, 1]. Do neurons with `-` appear?

---

[Guide index](README.md) · [Versión en español](../es/17_classical_ml.md)
