# Shows a map saved by StrataSLAM in RViz2: the global cloud of the map, every
# floor placed where StrataSLAM placed it, published by the pcd_to_pointcloud
# node of pcl_ros (chapter 19, section on PCL in ROS 2).
#
#   ros2 launch slam_demo view_map.launch.py                       # the latest map
#   ros2 launch slam_demo view_map.launch.py map:=19_vision_ros2/slam_demo/maps/<folder>
#
# The latest map is looked for where slam_demo.launch.py saves them,
# 19_vision_ros2/slam_demo/maps, or in maps:= if it was given another folder.
#
# Closing RViz2 ends the launch.

import glob
import os

from ament_index_python.packages import get_package_prefix, get_package_share_directory
from launch import LaunchDescription
from launch.actions import (DeclareLaunchArgument, EmitEvent, LogInfo, OpaqueFunction,
                            RegisterEventHandler)
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def package_dir():
    """Return 19_vision_ros2/slam_demo in the source tree, or None (as in slam_demo.launch.py)."""
    prefix = get_package_prefix('slam_demo')
    for root in (os.path.dirname(prefix), os.path.dirname(os.path.dirname(prefix))):
        candidate = os.path.join(root, '19_vision_ros2', 'slam_demo')
        if os.path.isfile(os.path.join(candidate, 'package.xml')):
            return candidate
    return None


def _setup(context):
    arg = lambda name: LaunchConfiguration(name).perform(context)  # noqa: E731
    folder = os.path.abspath(os.path.expanduser(arg('map'))) if arg('map') else ''
    if not folder:
        here = package_dir()
        if arg('maps'):
            maps_dir = os.path.abspath(os.path.expanduser(arg('maps')))
        elif here:
            maps_dir = os.path.join(here, 'maps')
        else:
            raise RuntimeError('cannot find 19_vision_ros2/slam_demo: give map:=')
        maps = sorted(glob.glob(os.path.join(maps_dir, '*', 'global_cloud.pcd')),
                      key=os.path.getmtime)
        if not maps:
            raise RuntimeError(f'no map in {maps_dir}: run slam_demo.launch.py first, '
                               'or give one with map:=')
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
                              description='Map folder (default: the latest in maps:=)'),
        DeclareLaunchArgument('maps', default_value='',
                              description='Where to look for the latest map (default: '
                                          '19_vision_ros2/slam_demo/maps)'),
        OpaqueFunction(function=_setup),
    ])
