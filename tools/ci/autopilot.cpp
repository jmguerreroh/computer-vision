/**
 * @file autopilot.cpp
 * @brief Plays the user of the examples, so that they can run unattended
 * @author José Miguel Guerrero Hernández
 *
 * Every example ends waiting for a person: a key in cv::waitKey(0), a box in
 * cv::selectROI, the window of a PCL or viz visualizer closed by hand, ENTER in
 * 15_12. With nobody there a CI run would hang, and killing it on a timeout
 * would say nothing about whether the example worked.
 *
 * Loaded with LD_PRELOAD, this library replaces those calls with a user who
 * always does the same thing:
 *
 *   - cv::waitKey(0) answers ESC at once. A timed cv::waitKey lets the loop run
 *     AUTOPILOT_FRAMES iterations (30 by default) and then answers ESC, which
 *     every example takes as "quit". The real waitKey still runs, capped at
 *     1 ms, so the windows are really drawn.
 *   - cv::selectROI draws the image and returns its central quarter.
 *   - cv::viz::Viz3d::spin runs a few frames and returns, as if the window had
 *     been closed.
 *   - A PCL visualizer reports itself stopped after AUTOPILOT_SPINS calls (20 by
 *     default), and every few frames it receives a Return key press, which is
 *     what the "Press ENTER" waits of 15_12 listen to.
 *
 * Closing a viz window that way has one side effect a person closing it by hand
 * does not see. When the window is destroyed, VTK still sends it a ClientMessage
 * (XSendEvent), and the X server answers BadWindow because the window no longer
 * exists. Xlib's default handler turns that into exit code 1, but only if the
 * error is read before the process ends, so it depends on timing: it never
 * showed on a workstation and it did on a GitHub runner (15_06, after the
 * example had finished its work). The autopilot ignores exactly that error,
 * BadWindow on X_SendEvent, and says so on stderr; run_examples.py reports it.
 * Any other X error still reaches the default handler.
 *
 * AUTOPILOT_SCRIPT gives this user something to do before leaving: a list
 * separated by spaces of clicks ("120,80") and keys ("r"), one per waitKey.
 *
 * With AUTOPILOT_CAPTURE_DIR set, it also saves what the example shows: every
 * window as it is when the user is asked for a key or the example ends, in
 * NN.png files in order of appearance, with their titles in windows.tsv. The
 * clouds of a PCL visualizer are saved too, as drawn: cloud_NN.bin holds the
 * points (x y z, float32) followed by their colors (r g b, uint8), and
 * clouds.tsv their names and sizes. The
 * website (tools/site) shows them beside each guide.
 *
 * The real functions are reached through dlsym(RTLD_NEXT), by their mangled
 * name. A name that does not exist in the loaded libraries (a signature of
 * another OpenCV version, or viz where it is not installed) just leaves that
 * replacement unused.
 *
 * The file is compiled twice. Without AUTOPILOT_PCL it only touches OpenCV,
 * and can be preloaded into any example. With it, it also replaces the PCL
 * visualizer, and it has to be linked against PCL and VTK: the VTK headers
 * leave static objects whose symbols an example without VTK cannot resolve.
 * run_examples.py picks one or the other from the libraries each binary needs.
 */

#include <dlfcn.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>

#if __has_include(<opencv2/viz.hpp>)
#include <opencv2/viz.hpp>
#define AUTOPILOT_VIZ 1
#endif

#ifdef AUTOPILOT_PCL
#include <pcl/visualization/cloud_viewer.h>
#include <pcl/visualization/pcl_visualizer.h>
#include <vtkActor.h>
#include <vtkCommand.h>
#include <vtkDataSet.h>
#include <vtkMapper.h>
#include <vtkMatrix4x4.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkUnsignedCharArray.h>
#endif

namespace
{

constexpr int ESC = 27;

int envInt(const char * name, int fallback)
{
  const char * value = std::getenv(name);
  return value ? std::atoi(value) : fallback;
}

const int FRAMES = envInt("AUTOPILOT_FRAMES", 30);
const int SPINS = envInt("AUTOPILOT_SPINS", 20);

template<typename Fn>
Fn real(const char * mangled)
{
  void * symbol = dlsym(RTLD_NEXT, mangled);
  if (!symbol) {
    std::cerr << "[autopilot] missing symbol " << mangled << std::endl;
    std::abort();
  }
  return reinterpret_cast<Fn>(symbol);
}

// The windows of the example, in order of appearance.
class Capture
{
public:
  Capture()
  {
    const char * dir = std::getenv("AUTOPILOT_CAPTURE_DIR");
    dir_ = dir ? dir : "";
  }
  ~Capture() {flush();}

  bool on() const {return !dir_.empty();}

  const std::string & dir() const {return dir_;}

  // The file of a window, the same every time the window is shown again
  std::string file(const std::string & title)
  {
    std::lock_guard<std::mutex> lock(mutex_);
    return path(index(title));
  }

  void show(const std::string & title, const cv::Mat & image)
  {
    std::lock_guard<std::mutex> lock(mutex_);
    const size_t i = index(title);
    // As highgui draws it: floats from 0 to 1, 16 bits divided by 256
    const double scale = image.depth() >= CV_32F ? 255.0 :
      image.depth() == CV_16U ? 1.0 / 256 : 1.0;
    image.convertTo(pending_[i], CV_8U, scale);
  }

  void flush()
  {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto & [i, image] : pending_) {
      cv::imwrite(path(i), image);
    }
    pending_.clear();
  }

private:
  size_t index(const std::string & title)
  {
    for (size_t i = 0; i < titles_.size(); ++i) {
      if (titles_[i] == title) {
        return i;
      }
    }
    titles_.push_back(title);
    std::ofstream(dir_ + "/windows.tsv", std::ios::app)
      << std::setw(2) << std::setfill('0') << titles_.size() << "\t" << title << "\n";
    return titles_.size() - 1;
  }

  std::string path(size_t i) const
  {
    std::ostringstream name;
    name << dir_ << "/" << std::setw(2) << std::setfill('0') << i + 1 << ".png";
    return name.str();
  }

  std::string dir_;
  std::vector<std::string> titles_;
  std::map<size_t, cv::Mat> pending_;
  std::mutex mutex_;
};

Capture & capture()
{
  static Capture instance;
  return instance;
}

#ifdef AUTOPILOT_PCL
// Counts calls per object, so that two visualizers in one process each get
// their own budget.
int tick(const void * object)
{
  static std::mutex mutex;
  static std::map<const void *, int> calls;
  std::lock_guard<std::mutex> lock(mutex);
  return ++calls[object];
}
#endif

}  // namespace

// --- OpenCV highgui ------------------------------------------------------------

namespace cv
{

static MouseCallback mouse_callback = nullptr;
static void * mouse_userdata = nullptr;

void setMouseCallback(const String & window, MouseCallback callback, void * userdata)
{
  static auto real_set = real<void (*)(const String &, MouseCallback, void *)>(
    "_ZN2cv16setMouseCallbackERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE"
    "PFviiiiPvES8_");
  real_set(window, callback, userdata);
  mouse_callback = callback;
  mouse_userdata = userdata;
}

int waitKey(int delay)
{
  static auto real_wait = real<int (*)(int)>("_ZN2cv7waitKeyEi");
  static int timed = 0;
  real_wait(1);
  static std::istringstream script(
    std::getenv("AUTOPILOT_SCRIPT") ? std::getenv("AUTOPILOT_SCRIPT") : "");
  std::string step;
  if (script >> step) {
    const size_t comma = step.find(',');
    if (comma == std::string::npos) {
      return step[0];
    }
    if (mouse_callback) {
      const int x = std::stoi(step), y = std::stoi(step.substr(comma + 1));
      mouse_callback(EVENT_LBUTTONDOWN, x, y, EVENT_FLAG_LBUTTON, mouse_userdata);
      mouse_callback(EVENT_LBUTTONUP, x, y, 0, mouse_userdata);
    }
    return -1;
  }
  if (delay <= 0 || ++timed > FRAMES) {
    if (capture().on()) {
      capture().flush();
    }
    return ESC;
  }
  return -1;
}

void imshow(const String & window, InputArray image)
{
  static auto real_show = real<void (*)(const String &, InputArray)>(
    "_ZN2cv6imshowERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEERKNS_11_InputArrayE");
  real_show(window, image);
  if (capture().on()) {
    capture().show(window, image.getMat());
  }
}

static Rect centralQuarter(const String & window, InputArray img)
{
  imshow(window, img);
  const Size size = img.size();
  std::cerr << "[autopilot] selectROI answers the central quarter" << std::endl;
  return Rect(size.width / 4, size.height / 4, size.width / 2, size.height / 2);
}

// OpenCV 4.6 (Ubuntu 24.04) has no printNotice; 4.10 (Ubuntu 26.04) added it.
// Both signatures are defined, and the one the library exports takes over.
Rect selectROI(const String & window, InputArray img, bool, bool)
{
  return centralQuarter(window, img);
}

Rect selectROI(const String & window, InputArray img, bool, bool, bool)
{
  return centralQuarter(window, img);
}

Rect selectROI(InputArray img, bool, bool)
{
  return centralQuarter("ROI selector", img);
}

Rect selectROI(InputArray img, bool, bool, bool)
{
  return centralQuarter("ROI selector", img);
}

#ifdef AUTOPILOT_VIZ
void viz::Viz3d::spin()
{
  for (int i = 0; i < SPINS; ++i) {
    spinOnce(10, true);
  }
  if (capture().on()) {
    saveScreenshot(capture().file(getWindowName()));
  }
}
#endif

}  // namespace cv

// --- PCL visualization ---------------------------------------------------------

#ifdef AUTOPILOT_PCL

namespace
{

// Every cloud of the visualizer, in the colors it is drawn with
void exportClouds(pcl::visualization::PCLVisualizer & viewer)
{
  const std::string & dir = capture().dir();
  std::ofstream list(dir + "/clouds.tsv");
  int n = 0;
  for (const auto & [id, cloud] : *viewer.getCloudActorMap()) {
    vtkActor * actor = cloud.actor;
    vtkMapper * mapper = actor ? actor->GetMapper() : nullptr;
    vtkDataSet * data = mapper ? mapper->GetInput() : nullptr;
    if (!data || data->GetNumberOfPoints() == 0) {
      continue;
    }
    const vtkIdType size = data->GetNumberOfPoints();
    vtkUnsignedCharArray * colors =
      mapper->GetScalarVisibility() ? mapper->MapScalars(1.0) : nullptr;
    const double * flat = actor->GetProperty()->GetColor();
    vtkMatrix4x4 * pose = actor->GetMatrix();
    std::vector<float> xyz;
    std::vector<unsigned char> rgb;
    for (vtkIdType i = 0; i < size; ++i) {
      double p[4] = {0, 0, 0, 1};
      data->GetPoint(i, p);
      pose->MultiplyPoint(p, p);
      for (int k = 0; k < 3; ++k) {
        xyz.push_back(static_cast<float>(p[k]));
        rgb.push_back(static_cast<unsigned char>(
            colors ? colors->GetComponent(i, k) : 255 * flat[k]));
      }
    }
    std::ostringstream name;
    name << "cloud_" << std::setw(2) << std::setfill('0') << ++n << ".bin";
    std::ofstream file(dir + "/" + name.str(), std::ios::binary);
    file.write(reinterpret_cast<const char *>(xyz.data()), xyz.size() * sizeof(float));
    file.write(reinterpret_cast<const char *>(rgb.data()), rgb.size());
    list << name.str() << "\t" << size << "\t" << id << "\n";
  }
}

}  // namespace

namespace pcl
{
namespace visualization
{

void PCLVisualizer::spinOnce(int time, bool force_redraw)
{
  static auto real_spin = real<void (*)(PCLVisualizer *, int, bool)>(
    "_ZN3pcl13visualization13PCLVisualizer8spinOnceEib");
  real_spin(this, std::min(time, 10), force_redraw);

  // A Return every fifth frame, as the key press of someone reading the
  // "Press ENTER" prompt. Keys no example listens to are harmless.
  const int spins = tick(this);
  if (capture().on() && spins % 10 == 0) {
    const char * title = getRenderWindow()->GetWindowName();
    saveScreenshot(capture().file(title ? title : "PCL"));
    exportClouds(*this);
  }
  if (spins % 5 == 0) {
    vtkRenderWindowInteractor * interactor = getRenderWindow()->GetInteractor();
    if (interactor) {
      interactor->SetKeyEventInformation(0, 0, '\r', 1, "Return");
      interactor->InvokeEvent(vtkCommand::KeyPressEvent, nullptr);
      interactor->InvokeEvent(vtkCommand::KeyReleaseEvent, nullptr);
    }
  }
}

void PCLVisualizer::spin()
{
  for (int i = 0; i < SPINS; ++i) {
    spinOnce(10, true);
  }
}

bool PCLVisualizer::wasStopped() const
{
  static auto real_stopped = real<bool (*)(const PCLVisualizer *)>(
    "_ZNK3pcl13visualization13PCLVisualizer10wasStoppedEv");
  return real_stopped(this) || tick(reinterpret_cast<const char *>(this) + 1) > SPINS;
}

bool CloudViewer::wasStopped(int millis)
{
  static auto real_stopped = real<bool (*)(CloudViewer *, int)>(
    "_ZN3pcl13visualization11CloudViewer10wasStoppedEi");
  return real_stopped(this, millis) || tick(this) > SPINS;
}

}  // namespace visualization
}  // namespace pcl

#endif  // AUTOPILOT_PCL

// --- X errors --------------------------------------------------------------------

// Last in the file on purpose: Xlib defines macros (Success, None, Status...)
// that break the Eigen headers PCL pulls in, so nothing may be included after it.
#include <X11/Xlib.h>
#include <X11/Xproto.h>

namespace
{

// The previous X error handler, Xlib's default, which prints and exits.
XErrorHandler default_x_handler = nullptr;

int tolerantXHandler(Display * display, XErrorEvent * error)
{
  if (error->error_code == BadWindow && error->request_code == X_SendEvent) {
    std::cerr << "[autopilot] ignored X error: BadWindow on X_SendEvent to a window "
      "already destroyed (resource 0x" << std::hex << error->resourceid << std::dec
      << ")" << std::endl;
    return 0;
  }
  return default_x_handler(display, error);
}

// Installed when the library is loaded, before the example opens any window.
// VTK swaps in its own handler while it creates a GL context and then puts the
// previous one back, which is this one.
__attribute__((constructor)) void installXHandler()
{
  default_x_handler = XSetErrorHandler(tolerantXHandler);
}

}  // namespace
