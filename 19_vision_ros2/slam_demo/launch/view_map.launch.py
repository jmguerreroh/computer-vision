# Shows a map saved by StrataSLAM in RViz2: the global cloud of the map, every
# floor placed where StrataSLAM placed it, published by the pcd_to_pointcloud
# node of pcl_ros (chapter 19, section on PCL in ROS 2).
#
#   ros2 launch slam_demo view_map.launch.py                       # the latest map
#   ros2 launch slam_demo view_map.launch.py map:=~/strataslam_maps/<folder>
#
# Closing RViz2 ends the launch.

import glob
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import (DeclareLaunchArgument, EmitEvent, LogInfo, OpaqueFunction,
                            RegisterEventHandler)
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def _setup(context):
    folder = os.path.expanduser(LaunchConfiguration('map').perform(context))
    if not folder:
        maps = sorted(glob.glob(os.path.expanduser('~/strataslam_maps/*/global_cloud.pcd')),
                      key=os.path.getmtime)
        if not maps:
            raise RuntimeError('no map in ~/strataslam_maps: give one with map:=')
        folder = os.path.dirname(maps[-1])
    cloud = os.path.join(folder, 'global_cloud.pcd')
    if not os.path.isfile(cloud):
        raise RuntimeError(f'{cloud} does not exist')
    floors = len(glob.glob(os.path.join(folder, 'floor_*')))

    publisher = Node(package='pcl_ros', executable='pcd_to_pointcloud', output='log',
                     parameters=[{'file_name': cloud, 'tf_frame': 'map'}])
    rviz = Node(package='rviz2', executable='rviz2', output='log',
                arguments=['-d', os.path.join(get_package_share_directory('slam_demo'),
                                              'config', 'saved_map.rviz')])
    return [LogInfo(msg=f'map {folder}: {floors} floor(s)'), publisher, rviz,
            RegisterEventHandler(OnProcessExit(
                target_action=rviz, on_exit=[EmitEvent(event=Shutdown(reason='RViz2 closed'))]))]


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument('map', default_value='',
                              description='Map folder (default: the latest in ~/strataslam_maps)'),
        OpaqueFunction(function=_setup),
    ])
