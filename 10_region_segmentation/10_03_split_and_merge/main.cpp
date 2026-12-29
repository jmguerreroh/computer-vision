/**
 * @file main.cpp
 * @brief Split and merge segmentation with a quadtree
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - SPLIT (top-down): a block whose pixels are not all close to its mean is cut
 *   into four quadrants, down to a minimum size. The blocks left are the leaves
 *   of a quadtree
 * - MERGE (bottom-up): neighboring regions are joined, whatever branch of the
 *   tree they hang from, until no pair meets the criterion
 * - Two merging criteria: the predicate of the split applied to the union, and
 *   the difference between the means of the two regions
 *
 * OpenCV has no function for this method, so it is written here.
 *
 * @note The result of the merge depends on the order of the pairs. This example
 *       fixes it (see mergeRegions), so it always gives the same regions.
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <string>
#include <utility>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace
{
// The images this example works on are about 1400 px on the long side, and
// several windows at that size do not fit on a normal screen. The processing
// always runs at full resolution: only the copy sent to the screen is reduced,
// with INTER_AREA, which is the interpolation meant for shrinking
constexpr int MAX_DISPLAY_SIDE = 800;

// Returns the copy that goes to the screen, already reduced. Whatever is drawn
// on the result keeps its size in screen pixels, so labels are written here and
// not on the full-resolution frame: drawn before the reduction they shrink with
// it and stop being readable
cv::Mat fitToScreen(const cv::Mat & image)
{
  const int side = std::max(image.cols, image.rows);
  if (side <= MAX_DISPLAY_SIDE || image.empty()) {
    return image.clone();
  }
  const double factor = static_cast<double>(MAX_DISPLAY_SIDE) / side;
  cv::Mat reduced;
  cv::resize(image, reduced, cv::Size(), factor, factor, cv::INTER_AREA);
  return reduced;
}

void showFit(const std::string & window, const cv::Mat & image)
{
  cv::imshow(window, fitToScreen(image));
}
}  // namespace

namespace Config
{
constexpr int MAX_SIDE = 1024;    // Side of the crop: a power of two, to halve it
}

/** @brief What the criteria need to know about a region, without its pixels */
struct Region
{
  double count = 0, sum = 0, lowest = 255, highest = 0;

  double mean() const {return sum / count;}

  /** @brief Largest distance from a pixel of the region to its mean */
  double deviation() const {return std::max(mean() - lowest, highest - mean());}
};

/** @brief The region made of two others */
Region join(const Region & a, const Region & b)
{
  Region r;
  r.count = a.count + b.count;
  r.sum = a.sum + b.sum;
  r.lowest = std::min(a.lowest, b.lowest);
  r.highest = std::max(a.highest, b.highest);
  return r;
}

Region measure(const cv::Mat & block)
{
  Region r;
  r.count = static_cast<double>(block.total());
  r.sum = cv::sum(block)[0];
  cv::minMaxLoc(block, &r.lowest, &r.highest);
  return r;
}

/**
 * @brief Splits a square image into homogeneous blocks
 * @param image Grayscale image, with a power of two as its side
 * @param threshold A block is homogeneous if every pixel is closer than this to its mean
 * @param min_side Blocks of this side are not split further
 * @param regions Output: the statistics of each leaf
 * @return The leaves of the quadtree, in the order they come out of the stack
 */
std::vector<cv::Rect> split(
  const cv::Mat & image, double threshold, int min_side, std::vector<Region> & regions)
{
  std::vector<cv::Rect> leaves;
  // A stack instead of recursion: the last quadrant pushed is the next one seen
  std::vector<cv::Rect> pending{cv::Rect(0, 0, image.cols, image.rows)};
  while (!pending.empty()) {
    const cv::Rect block = pending.back();
    pending.pop_back();
    const Region region = measure(image(block));
    if (block.width <= min_side || region.deviation() < threshold) {
      leaves.push_back(block);
      regions.push_back(region);
      continue;
    }
    const int half = block.width / 2;
    pending.emplace_back(block.x, block.y, half, half);                // top left
    pending.emplace_back(block.x + half, block.y, half, half);         // top right
    pending.emplace_back(block.x, block.y + half, half, half);         // bottom left
    pending.emplace_back(block.x + half, block.y + half, half, half);  // bottom right
  }
  return leaves;
}

/**
 * @brief Pairs of leaves that touch, each one once and in lexicographic order
 * @param labels CV_32S image with the index of the leaf of each pixel
 */
std::vector<std::pair<int, int>> neighbors(const cv::Mat & labels)
{
  std::vector<std::pair<int, int>> pairs;
  for (int y = 0; y < labels.rows; ++y) {
    for (int x = 0; x < labels.cols; ++x) {
      const int here = labels.at<int>(y, x);
      const int right = x + 1 < labels.cols ? labels.at<int>(y, x + 1) : here;
      const int below = y + 1 < labels.rows ? labels.at<int>(y + 1, x) : here;
      if (right != here) {pairs.push_back(std::minmax({here, right}));}
      if (below != here) {pairs.push_back(std::minmax({here, below}));}
    }
  }
  std::sort(pairs.begin(), pairs.end());
  pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
  return pairs;
}

using Criterion = std::function<bool (const Region &, const Region &)>;

/**
 * @brief Joins neighboring regions until no pair meets the criterion
 * @param pairs Pairs of neighboring leaves
 * @param regions Statistics of the leaves. Output: those of the region kept in each root
 * @param accept Criterion that decides whether two regions are joined
 * @param passes Output: times the list of pairs was gone through
 * @return For each leaf, the label of its region: the smallest of its leaves
 */
std::vector<int> mergeRegions(
  const std::vector<std::pair<int, int>> & pairs, std::vector<Region> & regions,
  const Criterion & accept, int & passes)
{
  // Union-find, as in the two-pass labeling of 10_02: each label points to
  // another one of its region, up to the root
  std::vector<int> parent(regions.size());
  std::iota(parent.begin(), parent.end(), 0);
  const auto root = [&parent](int label) {
      while (parent[label] != label) {
        parent[label] = parent[parent[label]];
        label = parent[label];
      }
      return label;
    };

  passes = 0;
  bool changed = true;
  while (changed) {
    changed = false;
    ++passes;
    for (const auto & pair : pairs) {
      const int a = root(pair.first), b = root(pair.second);
      if (a == b || !accept(regions[a], regions[b])) {continue;}
      const int kept = std::min(a, b);
      regions[kept] = join(regions[a], regions[b]);
      parent[std::max(a, b)] = kept;
      changed = true;
    }
  }
  for (size_t i = 0; i < parent.size(); ++i) {parent[i] = root(static_cast<int>(i));}
  return parent;
}

/** @brief Black lines on white where two different regions touch */
cv::Mat drawBorders(const cv::Mat & leaf_of, const std::vector<int> & region_of)
{
  cv::Mat borders(leaf_of.size(), CV_8U, cv::Scalar(255));
  for (int y = 0; y < leaf_of.rows; ++y) {
    for (int x = 0; x < leaf_of.cols; ++x) {
      const int here = region_of[leaf_of.at<int>(y, x)];
      if ((x + 1 < leaf_of.cols && region_of[leaf_of.at<int>(y, x + 1)] != here) ||
        (y + 1 < leaf_of.rows && region_of[leaf_of.at<int>(y + 1, x)] != here))
      {
        borders.at<uchar>(y, x) = 0;
      }
    }
  }
  return borders;
}

/** @brief Merges with one criterion, prints the result and returns its borders */
cv::Mat mergeAndReport(
  const std::string & name, const cv::Mat & leaf_of,
  const std::vector<std::pair<int, int>> & pairs, std::vector<Region> regions,
  const Criterion & accept)
{
  int passes = 0;
  const std::vector<int> region_of = mergeRegions(pairs, regions, accept, passes);
  int count = 0;
  double largest = 0;
  for (size_t i = 0; i < region_of.size(); ++i) {
    if (region_of[i] != static_cast<int>(i)) {continue;}   // not a root
    ++count;
    largest = std::max(largest, regions[i].count);
  }
  std::cout << "  " << std::left << std::setw(28) << name << std::right << count
            << " regions in " << passes << " passes, the largest one with "
            << static_cast<int>(largest) << " pixels ("
            << 100.0 * largest / leaf_of.total() << " %)" << std::endl;
  return drawBorders(leaf_of, region_of);
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/coins.png | Input file}"
    "{split  | 20 | A block is homogeneous if every pixel is closer than this to its mean}"
    "{merge  | 8  | Two regions are joined if their means differ less than this}"
    "{min    | 4  | Side of the smallest block, a power of two}");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string filename = parser.get<std::string>("@input");
  const double split_threshold = parser.get<double>("split");
  const double merge_threshold = parser.get<double>("merge");
  const int min_side = parser.get<int>("min");

  // Without this, a malformed value (--frames=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  if (min_side < 1 || (min_side & (min_side - 1)) != 0) {
    std::cerr << "Error: --min must be a power of two (1, 2, 4...)" << std::endl;
    return EXIT_FAILURE;
  }

  const cv::Mat gray = cv::imread(cv::samples::findFile(filename, false), cv::IMREAD_GRAYSCALE);
  if (gray.empty()) {
    std::cerr << "Error: Could not open image!" << std::endl;
    std::cerr << "Usage: " << argv[0] << " [image_path]" << std::endl;
    return EXIT_FAILURE;
  }

  // The quadtree halves the side at each level, so it needs a power of two:
  // the largest central square, up to 1024x1024
  int side = Config::MAX_SIDE;
  while (side > std::min(gray.cols, gray.rows)) {side /= 2;}
  const cv::Rect crop_rect((gray.cols - side) / 2, (gray.rows - side) / 2, side, side);
  const cv::Mat crop = gray(crop_rect).clone();

  std::cout << "=== Split and merge ===\n"
            << "Crop of " << side << "x" << side << " pixels at (" << crop_rect.x << ", "
            << crop_rect.y << ")" << std::endl;

  // ========================================
  // Split
  // ========================================
  std::vector<Region> regions;
  const std::vector<cv::Rect> leaves = split(crop, split_threshold, min_side, regions);

  std::map<int, int> sizes;
  cv::Mat leaf_of(crop.size(), CV_32S);
  cv::Mat tree;
  cv::cvtColor(crop, tree, cv::COLOR_GRAY2BGR);
  for (size_t i = 0; i < leaves.size(); ++i) {
    ++sizes[leaves[i].width];
    leaf_of(leaves[i]).setTo(static_cast<int>(i));
    cv::rectangle(tree, leaves[i], cv::Scalar(40, 40, 200));
  }

  std::cout << std::fixed << std::setprecision(1)
            << "\nSplit (threshold " << split_threshold << "): " << leaves.size()
            << " leaves" << std::endl;
  for (const auto & size : sizes) {
    const double area = static_cast<double>(size.second) * size.first * size.first;
    std::cout << "  " << std::setw(4) << size.first << " x " << std::left << std::setw(4)
              << size.first << std::right << std::setw(7) << size.second << " blocks, "
              << std::setw(4) << 100.0 * area / crop.total() << " % of the crop" << std::endl;
  }

  // ========================================
  // Merge, with two criteria
  // ========================================
  const auto pairs = neighbors(leaf_of);
  std::cout << "\nMerge: " << pairs.size() << " pairs of neighboring leaves" << std::endl;

  // The predicate of the split, applied to the union. Every merge widens the
  // range of the region, so a large one soon admits nobody else
  const cv::Mat same_predicate = mergeAndReport("same predicate:", leaf_of, pairs, regions,
      [split_threshold](const Region & a, const Region & b) {
        return join(a, b).deviation() < split_threshold;
      });
  // The difference of means. It compares each region with the one next to it, so
  // it chains: every step is small, but the whole may not be
  const cv::Mat close_means = mergeAndReport("difference of means:", leaf_of, pairs, regions,
      [merge_threshold](const Region & a, const Region & b) {
        return std::abs(a.mean() - b.mean()) < merge_threshold;
      });
  std::cout << "\nPress any key to exit..." << std::endl;

  showFit("1. Crop", crop);
  showFit("2. Split: leaves of the quadtree", tree);
  showFit("3. Merge with the same predicate", same_predicate);
  showFit("4. Merge by difference of means", close_means);
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
