# Checks and continuous integration

## The repository

`tools/check_repo.py` verifies the things that drift when a chapter is renamed or an example moves: that every example on disk is built by the top-level `CMakeLists.txt`, that each one in C++ produces a binary named after its folder whichever way it is compiled, that no header cites an executable or an example that does not exist, that the default input paths point at files that are really there, that every source includes the headers of the standard library that it uses, and that every example answers `-h` and `--help`.

```bash
python3 tools/check_repo.py
```

It exits non-zero on the first inconsistency, so it can be used in CI. It only reads the sources and needs no build: data that an example downloads itself (the TUM sequence of 15_05, the models of chapter 18) may be missing.

It also lists the translated guides that are behind their original, which is not an error. `tools/check_translations.py` lists only that, and [`CONTRIBUTING.md`](../../CONTRIBUTING.md) explains how to bring them up to date. Its tests need nothing installed:

```bash
python3 -m unittest discover -s tools/tests
```

## Continuous integration

Each badge at the top of the [main README](../../README.md) is one workflow, named after what it checks, so a red one says what broke:

| Workflow | When | What it checks |
|---|---|---|
| `examples.yml` | every push | the OpenCV and PCL examples build with no warning and answer `--help`, on Ubuntu 24.04 (OpenCV 4.6, PCL 1.14) and 26.04 (OpenCV 4.10, PCL 1.15) |
| `ros-jazzy.yml`, `ros-lyrical.yml` | every push | `rosdep`, `colcon build` with no warning and `colcon test` of the chapter 19 packages |
| `repo.yml` | every push | `tools/check_repo.py` and the tests of `tools/check_translations.py`, in seconds and without a build |
| `site.yml` | when the guides, the examples, their data or the site change | runs the examples on Ubuntu 24.04, builds the website with what they show, checks that every interactive demo gives what its C++ example gives and that no page asks anything to another server, and only then publishes it |
| `weekly.yml` | Mondays, and by hand | everything: each example built on its own and run unattended, the ROS 2 nodes fed and checked, and `slam_demo` end to end with StrataSLAM built by `get_strataslam.sh`. It catches an update of Ubuntu, OpenCV, PCL, ROS 2 or StrataSLAM that breaks something while this repository did not change |

The steps live in `tools/ci/` and run in Docker images built from it (`reusable-examples.yml` and `reusable-ros2.yml` hold the shared jobs). The same checks run locally, in the same images:

```bash
tools/ci/run_local.sh              # 24.04, 26.04, jazzy and lyrical
tools/ci/run_local.sh 26.04        # only one of them
CPUS=4 tools/ci/run_local.sh 24.04 # with four processors, to go on working meanwhile
```
