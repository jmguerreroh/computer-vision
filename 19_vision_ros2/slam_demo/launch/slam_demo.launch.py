# Maps a recording of the StrataSLAM simulator with a choice of motion prior,
# with or without loop closure and with an optional camera blackout, so that
# the effect of each sensor shows in the ATE (chapter 19, section "Mapping
# with StrataSLAM"; robot_localization runs the EKF fusion of chapter 16).
#
#   ros2 bag play --clock
#     +-- /raw/wheel/odometry, /raw/imu --> sensor_prep --> /wheel/odometry, /imu/data
#     +-- /raw/camera/..., /raw/strataslam/features --> sensor_prep --> (blackout) ------------+
#   /wheel/odometry, /imu/data --> robot_localization --> /odometry/filtered  (odometry:=ekf)  |
#   camera + /wheel/odometry or /odometry/filtered --> StrataSLAM --> map <--------------------+
#                                                                     (saved when the bag ends)
#
#   ros2 launch slam_demo slam_demo.launch.py odometry:=ekf blackout_duration:=10
#
# By default the recording is read from 19_vision_ros2/slam_demo/data and each
# map is saved under 19_vision_ros2/slam_demo/maps, both in the source tree of
# this repository (get_strataslam.sh fills data/). data:= and maps:= point
# elsewhere. StrataSLAM takes the map folder from its profile, not from a launch
# argument, so the profile it receives is a copy of the one in profiles/ with
# output.map_dir set to maps/.
#
# StrataSLAM starts through its own launch file (strataslam_ros), with
# use_sim_time:=true. Every node runs on the clock of the recording, so rate:=4
# plays it four times faster and gives the same map. With rviz:=true, RViz2
# shows the map while it is built; the map is saved when the recording ends,
# and everything stops when RViz2 is closed.

import atexit
import contextlib
import os
import tempfile

from ament_index_python.packages import get_package_prefix, get_package_share_directory
from launch import LaunchDescription
from launch.actions import (DeclareLaunchArgument, EmitEvent, ExecuteProcess,
                            IncludeLaunchDescription, LogInfo, OpaqueFunction,
                            RegisterEventHandler, TimerAction)
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import LifecycleNode, Node
import yaml

# Topics of the recording that go through sensor_prep (it publishes them
# without the /raw prefix)
RELAYED = ['/wheel/odometry', '/imu', '/camera/color/image_raw',
           '/camera/aligned_depth_to_color/image_raw', '/camera/color/camera_info',
           '/strataslam/features']

PROFILES = {'none': 'camera.yaml', 'wheels': 'camera_wheels.yaml', 'ekf': 'camera_ekf.yaml'}


def package_dir():
    """
    Return 19_vision_ros2/slam_demo in the source tree, or None.

    colcon leaves install/ at the root of the workspace, which is the root of
    this repository, so the source is found from where the package is
    installed, wherever the launch is started from.
    """
    prefix = get_package_prefix('slam_demo')
    for root in (os.path.dirname(prefix), os.path.dirname(os.path.dirname(prefix))):
        candidate = os.path.join(root, '19_vision_ros2', 'slam_demo')
        if os.path.isfile(os.path.join(candidate, 'package.xml')):
            return candidate
    return None


def folder(value, default, name):
    """Return the folder of a launch argument, or its default inside the package."""
    if value:
        return os.path.abspath(os.path.expanduser(value))
    if default is None:
        raise RuntimeError(f'cannot find 19_vision_ros2/slam_demo: give {name}:=')
    return default


def remove(path):
    """Delete a file, if it is still there."""
    with contextlib.suppress(FileNotFoundError):
        os.remove(path)


def _setup(context):
    share = get_package_share_directory('slam_demo')
    arg = lambda name: LaunchConfiguration(name).perform(context)  # noqa: E731
    here = package_dir()
    data = folder(arg('data'), here and os.path.join(here, 'data'), 'data')
    maps = folder(arg('maps'), here and os.path.join(here, 'maps'), 'maps')
    odometry = arg('odometry')
    if odometry not in PROFILES:
        raise RuntimeError(f'odometry:={odometry}: use none, wheels or ekf')
    if not os.path.isdir(os.path.join(data, 'bag')):
        raise RuntimeError(f'no recording in {data}/bag: run '
                           '19_vision_ros2/slam_demo/get_strataslam.sh first')
    loop_closure = arg('loop_closure').lower() in ('true', '1', 'yes')
    sim_time = {'use_sim_time': True}

    prep = Node(
        package='slam_demo', executable='sensor_prep', output='screen',
        parameters=[sim_time, {
            'wheel_sigma_v': float(arg('wheel_sigma_v')),
            'wheel_sigma_w': float(arg('wheel_sigma_w')),
            'gyro_sigma': float(arg('gyro_sigma')),
            'blackout_start': float(arg('blackout_start')),
            'blackout_duration': float(arg('blackout_duration')),
        }])

    # The profile of this odometry, with the map folder set to maps/. Written to
    # a temporary file: profiles/ keeps the version a student edits, and
    # StrataSLAM copies the one it used into each map folder anyway. It is deleted
    # when ros2 launch ends, once every node has stopped and the map is saved.
    with open(os.path.join(share, 'profiles', PROFILES[odometry])) as f:
        profile = yaml.safe_load(f)
    profile.setdefault('output', {})['map_dir'] = os.path.join(maps, '{date}_{time}')
    os.makedirs(maps, exist_ok=True)
    fd, profile_path = tempfile.mkstemp(prefix=f'slam_demo_{odometry}_', suffix='.yaml')
    atexit.register(remove, profile_path)
    with os.fdopen(fd, 'w') as f:
        yaml.safe_dump(profile, f, sort_keys=False)

    # StrataSLAM through its own launch file, on the recording's clock
    slam = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(
            get_package_share_directory('strataslam_ros'), 'launch', 'strataslam.launch.py')),
        launch_arguments={
            'profile': profile_path,
            'vocabulary': os.path.join(data, 'vocab.bin') if loop_closure else '',
            'features_topic': '/strataslam/features',
            'viewer': arg('viewer'),
            # Its launch file has an rviz:= too, which would take the value of ours
            # and open a second RViz2, with its own view
            'rviz': 'false',
            'use_sim_time': 'true',
        }.items())

    actions = [LogInfo(msg=f'recording: {data}'), LogInfo(msg=f'maps: {maps}'), prep, slam]
    if odometry == 'ekf':
        ekf = {'package': 'robot_localization', 'executable': 'ekf_node',
               'name': 'ekf_filter_node', 'output': 'screen',
               'parameters': [os.path.join(share, 'config', 'ekf.yaml'), sim_time]}
        # After Jazzy it is a lifecycle node: it publishes nothing until it is
        # configured and activated, which is what autostart does
        if os.environ.get('ROS_DISTRO') == 'jazzy':
            actions.append(Node(**ekf))
        else:
            actions.append(LifecycleNode(**ekf, namespace='', autostart=True))

    play = ExecuteProcess(
        cmd=['ros2', 'bag', 'play', os.path.join(data, 'bag'), '--clock',
             '--rate', arg('rate'), '--delay', '4',
             '--remap'] + [f'{t}:=/raw{t}' for t in RELAYED],
        output='screen')
    # Start the recording once the nodes are subscribed. The player also waits
    # 4 s (--delay) before the first message: the other nodes may need up to 3 s
    # to discover it, and what it publishes before that is lost, 12 s of the
    # recording at rate:=4
    actions.append(TimerAction(period=3.0, actions=[play]))
    stop = EmitEvent(event=Shutdown(reason='done'))
    if arg('rviz').lower() in ('true', '1', 'yes'):
        rviz = Node(package='rviz2', executable='rviz2', output='log',
                    arguments=['-d', os.path.join(share, 'config', 'slam_demo.rviz')],
                    parameters=[sim_time])
        # When the recording ends, save the map and leave RViz2 open; closing
        # it stops the rest
        save = ExecuteProcess(cmd=['ros2', 'service', 'call', '/strataslam_node/save_map',
                                   'std_srvs/srv/Trigger'], output='screen')
        actions += [rviz,
                    RegisterEventHandler(OnProcessExit(
                        target_action=play, on_exit=[TimerAction(period=2.0, actions=[save])])),
                    RegisterEventHandler(OnProcessExit(target_action=rviz, on_exit=[stop]))]
    else:
        # Stop everything (which saves the map) shortly after the recording ends
        actions.append(RegisterEventHandler(OnProcessExit(
            target_action=play, on_exit=[TimerAction(period=2.0, actions=[stop])])))
    return actions


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument('data', default_value='',
                              description='Recording folder (default: '
                                          '19_vision_ros2/slam_demo/data)'),
        DeclareLaunchArgument('maps', default_value='',
                              description='Where each map is saved (default: '
                                          '19_vision_ros2/slam_demo/maps)'),
        DeclareLaunchArgument('odometry', default_value='wheels',
                              description='Motion prior of StrataSLAM: none, wheels or ekf'),
        DeclareLaunchArgument('loop_closure', default_value='true',
                              description='false: no visual vocabulary, so no loop closure'),
        DeclareLaunchArgument('blackout_start', default_value='30.0',
                              description='Camera blackout start, s from the first image'),
        DeclareLaunchArgument('blackout_duration', default_value='0.0',
                              description='Camera blackout length, s (0: none)'),
        DeclareLaunchArgument('wheel_sigma_v', default_value='0.02',
                              description='Declared error of the wheel speed, m/s'),
        DeclareLaunchArgument('wheel_sigma_w', default_value='0.02',
                              description='Declared error of the wheel turn rate, rad/s'),
        DeclareLaunchArgument('gyro_sigma', default_value='0.005',
                              description='Declared error of the gyroscope, rad/s'),
        DeclareLaunchArgument('rate', default_value='1.0',
                              description='Playback rate of the recording'),
        DeclareLaunchArgument('rviz', default_value='false',
                              description='true: show the map in RViz2 while it is built'),
        DeclareLaunchArgument('viewer', default_value='false',
                              description="true: StrataSLAM's own live view, in Rerun"),
        OpaqueFunction(function=_setup),
    ])
