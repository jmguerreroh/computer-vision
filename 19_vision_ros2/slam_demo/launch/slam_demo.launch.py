# Maps a recording of the StrataSLAM simulator with a choice of motion prior,
# with or without loop closure and with an optional camera blackout, so that
# the effect of each sensor shows in the ATE (chapter 19, section "Mapping
# with StrataSLAM"; robot_localization runs the EKF fusion of chapter 16).
#
#   ros2 bag play --clock --+-- /raw/wheel/odometry, /raw/imu --> sensor_prep --> /wheel/odometry, /imu/data
#                           +-- /raw/camera/..., /raw/strataslam/features --> sensor_prep --> (blackout) --+
#   /wheel/odometry, /imu/data --> robot_localization --> /odometry/filtered          (odometry:=ekf)    |
#   camera + /wheel/odometry or /odometry/filtered --> StrataSLAM --> map, saved when the bag ends <-----+
#
#   ros2 launch slam_demo slam_demo.launch.py data:=$HOME/slam_demo_data odometry:=ekf
#
# StrataSLAM starts through its own launch file (strataslam_ros), with
# use_sim_time:=true. Every node runs on the clock of the recording, so rate:=4
# plays it four times faster and gives the same map. With rviz:=true, RViz2
# shows the map while it is built; the map is saved when the recording ends,
# and everything stops when RViz2 is closed.

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import (DeclareLaunchArgument, EmitEvent, ExecuteProcess,
                            IncludeLaunchDescription, OpaqueFunction, RegisterEventHandler,
                            TimerAction)
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

# Topics of the recording that go through sensor_prep (it publishes them
# without the /raw prefix)
RELAYED = ['/wheel/odometry', '/imu', '/camera/color/image_raw',
           '/camera/aligned_depth_to_color/image_raw', '/camera/color/camera_info',
           '/strataslam/features']

PROFILES = {'none': 'camera.yaml', 'wheels': 'camera_wheels.yaml', 'ekf': 'camera_ekf.yaml'}


def _setup(context):
    share = get_package_share_directory('slam_demo')
    arg = lambda name: LaunchConfiguration(name).perform(context)  # noqa: E731
    data = os.path.expanduser(arg('data'))
    odometry = arg('odometry')
    if odometry not in PROFILES:
        raise RuntimeError(f'odometry:={odometry}: use none, wheels or ekf')
    if not os.path.isdir(os.path.join(data, 'bag')):
        raise RuntimeError(f'no recording in {data}/bag: export it first (README.md)')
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

    # StrataSLAM through its own launch file, on the recording's clock
    slam = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(
            get_package_share_directory('strataslam_ros'), 'launch', 'strataslam.launch.py')),
        launch_arguments={
            'profile': os.path.join(share, 'profiles', PROFILES[odometry]),
            'vocabulary': os.path.join(data, 'vocab.bin') if loop_closure else '',
            'features_topic': '/strataslam/features',
            'viewer': arg('viewer'),
            'use_sim_time': 'true',
        }.items())

    actions = [prep, slam]
    if odometry == 'ekf':
        actions.append(Node(
            package='robot_localization', executable='ekf_node', name='ekf_filter_node',
            output='screen',
            parameters=[os.path.join(share, 'config', 'ekf.yaml'), sim_time]))

    play = ExecuteProcess(
        cmd=['ros2', 'bag', 'play', os.path.join(data, 'bag'), '--clock',
             '--rate', arg('rate'), '--remap'] + [f'{t}:=/raw{t}' for t in RELAYED],
        output='screen')
    # Start the recording once the nodes are subscribed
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
        DeclareLaunchArgument('data', description='Folder written by strataslam_sim_export_bag'),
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
                              description='true: StrataSLAM\'s own live view, in Rerun'),
        OpaqueFunction(function=_setup),
    ])
