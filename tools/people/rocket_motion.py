"""Fit adult Rocketbox recordings to the Forest City skeleton. See recorded.h."""
from pathlib import Path
import sys

import numpy as np

import rocket_fbx


def unit(v):
    return v / np.maximum(1e-7, np.linalg.norm(v, axis=-1, keepdims=True))


def cycle(x, t):
    """Sample a loop at fractional cycle times."""
    i = t * len(x)
    a = np.floor(i).astype(int)
    return x[a % len(x)] + (i - a)[:, None] * (x[(a + 1) % len(x)] - x[a % len(x)])


def walk(d, running=False):
    # The last frame repeats the first one a stride further along.
    names = list(d['names'])
    xyz = d['world'][:, :, :3, 3][:, :, [2, 1, 0]] * [1., 1., -1.]
    def point(j):
        return xyz[:, names.index('Bip01 ' + j)]

    root = point('Pelvis')
    stride = root[-1, 0] - root[0, 0]
    assert 1 < stride < 4
    duty = .81 / stride if running else .62
    xyz[:, :, 0] -= np.linspace(0, stride, len(root))[:, None]
    xyz[:, :, [0, 2]] -= root[:-1, [0, 2]].mean(0)
    # Register both feet against constant speed. During support the ankle passes
    # under the body about a quarter of a cycle after heel strike.
    times = np.arange(400) / 400
    score = 0
    for side, lag in [('L ', .5), ('R ', 0)]:
        foot = point(side + 'Foot')[:-1]
        for t in (np.linspace(.15, .72, 5) * duty if running else [.13, .20, .27, .34, .41]):
            x, y, _ = cycle(foot, times + lag + t).T
            score += (x - ((duty/2 - t) * stride - .055)) ** 2 + (y - .11) ** 2
    start = times[score.argmin()]
    bob = root.copy()
    bob[:, 1] -= bob[:-1, 1].mean()
    shoulders = (point('R UpperArm') + point('L UpperArm')) / 2
    eyes = (point('REye') + point('LEye')) / 2
    look = unit(eyes - point('Head'))
    # Centre the line of sight. The game adds the direction the person is looking.
    look -= look[:-1].mean(0)
    channels = [bob, unit(point('R Thigh') - point('L Thigh')),
                unit(shoulders - root), unit(point('R UpperArm') - point('L UpperArm')), look]
    for sign, side in [(-1, 'L '), (1, 'R ')]:
        def p(j):
            return point(side + j)
        wrist = p('Hand')
        fingers = p('Finger2') - wrist
        palm = -sign * unit(np.cross(fingers, p('Finger1') - p('Finger4')))
        # Joint bend plane, damped near extension where a tiny position
        # difference would otherwise spin the whole leg around.
        thigh = unit(p('Calf') - p('Thigh'))
        shin = unit(p('Foot') - p('Calf'))
        bend = thigh - shin
        knee = unit(bend + [.2, 0, .025 * sign])
        foot = p('Foot')
        ball = p('Toe0')
        pitch = np.arcsin(unit(ball - foot)[:, 1])
        low = (foot[:, 1] < np.percentile(foot[:, 1], 12 if running else 30) + .002)
        pitch -= np.median(pitch[low])
        # Clearance of the lower end of the shoe and lateral swing off its track.
        clear = np.minimum(foot[:, 1] - np.median(foot[low, 1]) - .06 * np.sin(pitch),
                           ball[:, 1] - np.median(ball[low, 1]))
        shoe = np.column_stack([pitch, clear, foot[:, 2] - np.median(foot[low, 2])])
        channels.extend([unit(p('Forearm') - p('UpperArm')), unit(wrist - p('Forearm')),
                         palm, knee, shoe])
    t = start + np.arange(40) / 40
    data = np.stack([cycle(c[:-1], t) for c in channels], axis=1)
    # The lowest point switches between heel and ball. Round off the kink
    # before using that height to bend the knee of a different length leg.
    shoes = data[:, [9, 14]]
    data[:, [9, 14]] = .5 * shoes + .25 * (np.roll(shoes, 1, axis=0) + np.roll(shoes, -1, axis=0))
    # Some recordings have had the entire lateral translation extracted.
    # Put the weight over the standing foot. Keep any irregularities left in.
    sway = data[:, 0, 2]
    sway += max(0, (.012 if running else .021) - np.ptp(sway) / 2) * np.cos(2 * np.pi * (np.arange(40) / 40 - duty*.47))
    # The game's shorter trunk puts the head behind the hips on some takes.
    lean = (.16 if stride > 3 else .09) if running else -.026
    data[:, 2, 0] -= min(0, data[:, 2, 0].mean() - lean)
    data[:, 2] = unit(data[:, 2])
    print('stride %.3f, start %.3f, mean spine %s' % (stride, start, data[:, 2].mean(0)))
    return data


def main(folder):
    clips = []
    for name in ['walk_neutral', 'walk_neutral_02', 'walk_slow_01', 'run_neutral', 'run_fast_01']:
        for sex in ['m', 'f']:
            path = folder / 'all_animations_max_motextr_xy' / (sex + '_' + name + '.max.fbx')
            print(path.name)
            clips.append(walk(rocket_fbx.read(path), name.startswith('run')))
    a = np.array(clips)
    assert a.shape == (10, 40, 15, 3) and np.max(np.abs(a)) < 1.99
    Path('cities/people.motion').write_bytes(b'FCW2' + np.rint(a * 16384).astype('<i2').tobytes())


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else Path('build/people/box/Assets/Animations'))
