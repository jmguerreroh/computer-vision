#!/usr/bin/env python3
"""
Extracts what the website shows of the ROS 2 chapter into tools/site/ros2/.

The packages of chapter 19 need a ROS 2 workspace and two recordings of
hundreds of megabytes, too much for building a website. These few files,
versioned, stand for them: the color and depth pair that the guide feeds to
launch_demo and pcl_demo, from TUM RGB-D's freiburg1_desk (CC BY 4.0), the
cloud depth_image_proc computes from it, and a map built by slam_demo with its
trajectory. It needs the data of 15_05 and a run of slam_demo:

  python3 tools/site/make_ros2_data.py [map folder, by default the latest]

The first view of slam_demo is a real building, mapped by StrataSLAM from the
recording of a robot that visits its three floors by elevator (recording E4 of
2026-12-03). It is added to the map above with:

  python3 tools/site/make_ros2_data.py --building MAP_FOLDER
"""

import csv
import glob
import json
import os
import re
import sys

import cv2
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
DEMO = os.path.join(os.path.dirname(os.path.dirname(HERE)), '19_vision_ros2', 'slam_demo')
OUT = os.path.join(HERE, 'ros2')
TUM = os.path.join(os.path.dirname(os.path.dirname(HERE)), 'data', 'tum_rgbd',
                   'rgbd_dataset_freiburg1_desk')
K = (517.3, 516.5, 318.6, 255.3)   # fx, fy, cx, cy of freiburg1, as in 15_05


def save_cloud(name, xyz, rgb):
    """x y z as float32 for every point, then r g b as uint8: what demos.js reads."""
    with open(os.path.join(OUT, name), 'wb') as f:
        f.write(xyz.astype('<f4').tobytes() + rgb.astype(np.uint8).tobytes())
    return {'file': 'ros2/' + name, 'count': len(xyz)}


def frame():
    """The color and depth pair the guide feeds to launch_demo and pcl_demo."""
    pairs = []
    for name in ('rgb.txt', 'depth.txt'):
        rows = [l.split() for l in open(os.path.join(TUM, name)) if not l.startswith('#')]
        pairs.append([(float(t), path) for t, path in rows])
    stamp, path = pairs[0][0]
    depth = min(pairs[1], key=lambda d: abs(d[0] - stamp))[1]
    color = cv2.imread(os.path.join(TUM, path))
    z = cv2.imread(os.path.join(TUM, depth), cv2.IMREAD_UNCHANGED) / 5000.0
    return color, z


# Low and high color of each floor of the building
FLOORS = [((60, 90, 170), (190, 220, 255)), ((30, 130, 90), (190, 250, 210)),
          ((180, 90, 30), (255, 230, 180))]


def pcd(path):
    """The x y z of a binary PCD whose fields are 4 bytes each, x y z first."""
    header, _, body = open(path, 'rb').read().partition(b'DATA binary\n')
    fields = re.search(rb'\nFIELDS ([^\n]+)', header).group(1).split()
    assert fields[:3] == [b'x', b'y', b'z']
    count = int(re.search(rb'\nPOINTS (\d+)', header).group(1))
    return np.frombuffer(body, '<f4', len(fields) * count).reshape(count, -1)[:, :3]


def building(folder):
    """A real building, one cloud and one trajectory per floor, before the simulated map."""
    text = open(os.path.join(folder, 'fused', 'floor_transforms.yaml')).read()
    poses = re.findall(r'floor: (\d+)\s+theta: (\S+)\s+t: \[([^\]]+)\]', text)
    clouds, lines, rng = [], [], np.random.default_rng(0)
    for (floor, theta, shift), (dark, light) in zip(poses, FLOORS, strict=True):
        c, s = np.cos(float(theta)), np.sin(float(theta))
        turn = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
        shift = np.array([float(v) for v in shift.split(',')])
        source = os.path.join(folder, f'floor_{int(floor):03d}')
        points = pcd(os.path.join(source, 'floor_cloud.pcd'))
        with open(os.path.join(source, 'keyframes.csv')) as f:
            path = np.array([[float(r[a]) for a in 'xyz'] for r in csv.DictReader(f)])
        # From the ground to under the ceiling, around where the robot was
        ground = np.median(path[:, 2])
        points = points[(points[:, 2] > ground - 0.4) & (points[:, 2] < ground + 2.2)]
        near = np.zeros(len(points), bool)
        for x, y, _ in path[::10]:
            near |= np.hypot(points[:, 0] - x, points[:, 1] - y) < 22
        points = points[near]
        points = points[rng.choice(len(points), min(len(points), 45000), replace=False)]
        t = np.clip((points[:, 2] - ground + 0.2) / 2.2, 0, 1)[:, None]
        rgb = (1 - t) * np.array(dark) + t * np.array(light)
        name, name_es = f'Floor {int(floor)}', f'Planta {int(floor)}'
        clouds.append(dict(save_cloud(f'building_{int(floor)}.bin', points @ turn.T + shift, rgb),
                           name=name, name_es=name_es))
        lines.append({'name': f'Robot, floor {int(floor)}', 'name_es': f'Robot, planta {int(floor)}',
                      'color': '#ff3047', 'points': np.round(path[::4] @ turn.T + shift, 2).tolist()})
    target = os.path.join(OUT, 'map.json')
    with open(target) as f:
        scene = json.load(f)
    simulated = scene['views'][-1]
    simulated.update(name='The simulated robot of the example', name_es='El robot simulado del ejemplo')
    scene['views'] = [{'name': 'A real building, three floors', 'name_es': 'Un edificio real, tres plantas',
                       'view': [-0.9, -0.35, 0.5], 'clouds': clouds, 'lines': lines}, simulated]
    with open(target, 'w') as f:
        json.dump(scene, f)
    print(', '.join(f'{c["name"]}: {c["count"]} points' for c in clouds))


def main():
    if sys.argv[1:2] == ['--building']:
        building(sys.argv[2])
        return
    os.makedirs(OUT, exist_ok=True)
    color, z = frame()
    valid = z > 0                       # TUM writes 0 where there is no depth
    v, u = np.nonzero(valid)
    d = z[valid]
    # The back-projection of depth_image_proc
    xyz = np.stack([(u - K[2]) * d / K[0], (v - K[3]) * d / K[1], d], axis=1)
    rgb = color[valid][:, ::-1]
    keep = np.random.default_rng(0).choice(len(xyz), min(len(xyz), 110000), replace=False)
    cloud = save_cloud('frame.bin', xyz[keep], rgb[keep])
    write = [cv2.IMWRITE_WEBP_QUALITY, 90]
    cv2.imwrite(os.path.join(OUT, 'color.webp'), color, write)
    near, far = np.percentile(d, [1, 99])
    grey = np.where(valid, np.clip(255 - 215 * (z - near) / (far - near), 25, 255), 0)
    cv2.imwrite(os.path.join(OUT, 'depth.webp'), grey.astype(np.uint8), write)
    # The cloud launch_demo produces, and the same one as pcl_demo publishes it
    for scene, topic in (('frame', '/stereo/points'), ('processed', '/pcl_processed')):
        with open(os.path.join(OUT, scene + '.json'), 'w') as f:
            json.dump({'up': [0, -1, 0], 'view': [0.25, -0.2, -1],
                       'views': [{'name': '', 'clouds': [dict(cloud, name=topic)]}]}, f)

    folder = sys.argv[1] if len(sys.argv) > 1 else max(glob.glob(os.path.join(DEMO, 'maps', '*')))
    raw = open(os.path.join(folder, 'global_cloud.pcd'), 'rb').read()
    header, _, body = raw.partition(b'DATA binary\n')
    assert b'\nFIELDS x y z\n' in header
    count = int(re.search(rb'\nPOINTS (\d+)', header).group(1))
    points = np.frombuffer(body, '<f4', 3 * count).reshape(-1, 3)
    points = points[np.random.default_rng(0).choice(count, 70000, replace=False)]
    # Without the ceiling, or nothing would be seen from above
    low, high = np.percentile(points[:, 2], [1, 99])
    points = points[points[:, 2] < low + 0.8 * (high - low)]
    t = np.clip((points[:, 2] - low) / (0.8 * (high - low)), 0, 1)[:, None]
    rgb = (1 - t) * np.array([70, 90, 160]) + t * np.array([240, 225, 190])
    path = [[float(r[a]) for a in 'xyz'] for r in
            csv.DictReader(open(os.path.join(folder, 'floor_000', 'keyframes.csv')))]
    truth = np.loadtxt(os.path.join(DEMO, 'data', 'trajectory.tum'))[::60, 1:4]
    truth = truth - truth[0]            # the map starts at the robot's first pose
    with open(os.path.join(OUT, 'map.json'), 'w') as f:
        json.dump({'up': [0, 0, 1], 'view': [-0.5, -0.7, 0.9], 'views': [{
            'name': '', 'clouds': [dict(save_cloud('map.bin', points, rgb), name='global_cloud.pcd')],
            'lines': [{'name': 'StrataSLAM', 'color': '#ff3047', 'points': np.round(path, 3).tolist()},
                      {'name': 'trajectory.tum', 'color': '#3fb950',
                       'points': np.round(truth, 3).tolist()}]}]}, f)
    print(f'{len(keep)} points in the frame, {len(points)} in the map, {len(path)} keyframes')


if __name__ == '__main__':
    main()
