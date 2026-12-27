"""Other adult actions for the scripted lineup. Bake in the same space as walks."""
from pathlib import Path
import struct
import sys

import numpy as np

import rocket_fbx
from rocket_motion import unit


# Numbered from 1 in play's action cue. Keep both sexes together.
actions = [('static', 'idle_neutral_01'), ('static', 'gestic_talk_neutral_01'),
           ('static', 'sit_chair_idle_neutral_01'), ('xyz', 'turn_left_90'),
           ('xy', 'run_neutral'), ('xy', 'run_fast_01')]


def channels(d, running, seated):
    names = list(d['names'])
    xyz = d['world'][:, :, :3, 3][:, :, [2, 1, 0]] * [1., 1., -1.]
    def p(j):
        return xyz[:, names.index('Bip01 ' + j)]

    root = p('Pelvis')
    if running:
        stride = root[-1, 0] - root[0, 0]
        xyz[:, :, 0] -= np.linspace(0, stride, len(root))[:, None]
    right = unit(p('R Thigh') - p('L Thigh'))
    up = np.tile([0., 1., 0.], (len(root), 1))
    front = unit(np.cross(up, right))
    shoulders = (p('R UpperArm') + p('L UpperArm')) / 2
    spine = unit(shoulders - root)
    # Shoulder midpoint sits further back than our spine. Keep the changes
    # in lean, with a forward pitch for a runner on the shorter trunk.
    lean = -.01
    if running:
        lean = .12 if stride / d['span'] < 4 else .20
    spine = unit(spine + front * max(0, lean - np.mean((spine * front).sum(1))))
    eyes = unit((p('REyeNub') - p('REye')) + (p('LEyeNub') - p('LEye')))
    if not running and not seated:
        # These clips start facing forward. Follow the skull from there.
        # Eye darts already have their own track in the game and otherwise
        # turn the entire head when the speaker glances to one side.
        head = d['world'][:, names.index('Bip01 Head'), :3, :3]
        forward = unit(head @ np.linalg.solve(head[0], [0., .015, 1.]))
        eyes = forward[:, [2, 1, 0]] * [1., 1., -1.]
    hips = root.copy()
    hips[:, 1] += (.578 if seated else .945 if not running else .909) - root[:, 1].mean()
    tracks = [hips, right, spine, unit(p('R UpperArm') - p('L UpperArm')), eyes]
    toes = []
    for sign, side in [(-1, 'L '), (1, 'R ')]:
        def joint(k):
            return p(side + k)
        hand = joint('Hand')
        palm = -sign * unit(np.cross(joint('Finger2') - hand, joint('Finger1') - joint('Finger4')))
        thigh = unit(joint('Calf') - joint('Thigh'))
        shin = unit(joint('Foot') - joint('Calf'))
        knee = unit(thigh - shin + .18 * front)
        # Toe tips bend on push-off. Use the toe base for shoe pitch.
        foot, ball = joint('Foot'), joint('Toe0')
        low = foot[:, 1] < np.percentile(foot[:, 1], 20) + .003
        angle = np.arctan2((ball - foot)[:, 1], ((ball - foot) * front).sum(1))
        pitch = np.clip(angle - np.median(angle[low]), -1.45, .7)
        aim = unit((ball - foot) * [1, 0, 1])
        aim = unit(aim + (front - aim) * np.clip((-pitch[:, None] - .38) * 3, 0, 1))
        toe = aim * np.cos(pitch[:, None]) + up * np.sin(pitch[:, None])
        toes.append(toe)
        ankle = foot.copy()
        ankle[:, 1] += .082 - np.median(foot[low, 1])
        # Lift the shoe when its heel or ball would pass through the road.
        floor = .082 * np.cos(pitch) + np.maximum(.06 * toe[:, 1], -.13 * toe[:, 1])
        if seated:
            ankle[:, 1] = floor
        elif running:
            ankle[:, 1] = np.maximum(ankle[:, 1], floor)
        else:
            ankle[:, 1] = np.maximum(floor, ankle[:, 1] - .008)
        delta = hips + .095 * sign * right - .03 * up - ankle
        hips[:, 1] -= np.maximum(0, delta[:, 1] - np.sqrt(np.maximum(.01, .848**2 - delta[:, 0]**2 - delta[:, 2]**2)))
        tracks.extend([unit(joint('Forearm') - joint('UpperArm')), unit(hand - joint('Forearm')),
                       palm, knee, ankle])
    return np.stack(tracks + toes, axis=1)


def main(folder):
    with open('cities/people.actions', 'wb') as out:
        out.write(b'FCA1')
        for sub, name in actions:
            for sex in ['m', 'f']:
                path = folder / ('all_animations_max_motextr_' + sub) / (sex + '_' + name + '.max.fbx')
                d = rocket_fbx.read(path)
                data = channels(d, sub == 'xy', name.startswith('sit'))
                print(path.name, len(data), 'hips', data[:, 0, 1].min(), data[:, 0, 1].max(),
                      'eyes', data[0, 4], data[-1, 4])
                assert data.shape[1:] == (17, 3) and np.max(np.abs(data)) < 1.99
                assert abs(d['fps'] - 30) < .001
                out.write(struct.pack('<I', len(data)))
                out.write(np.rint(16384 * data).astype('<i2').tobytes())


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else Path('build/people/box/Assets/Animations'))
