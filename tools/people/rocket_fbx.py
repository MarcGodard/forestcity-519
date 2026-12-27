"""Read the world matrices of a Rocketbox recording or a rigged adult in metres, Y up."""
import io
import struct
import subprocess
import numpy as np


def read(path, motion=True, reader='build/people/readfbx'):
    raw = io.BytesIO(subprocess.check_output([reader, 'motion' if motion else 'body', path]))

    def word():
        return struct.unpack('=i', raw.read(4))[0]

    def string():
        return raw.read(word()).decode('utf-8')

    def floats(*shape):
        return np.frombuffer(raw.read(4 * int(np.prod(shape))), np.float32).reshape(shape)

    def matrix():
        return np.vstack((floats(3, 4), [0, 0, 0, 1]))

    nodes = [(string(), word(), matrix()) for _ in range(word())]
    names, parent, rest = zip(*nodes)
    fps, start, span = floats(3)
    data = dict(names=names, parent=parent, rest=rest, fps=fps, start=start, span=span)
    if motion:
        frames = word()
        world = np.zeros((frames, len(nodes), 4, 4), np.float32)
        world[:, :, :3] = floats(frames, len(nodes), 3, 4)
        world[:, :, 3, 3] = 1
        data['world'] = world
    else:
        meshes = []
        while (idx := word()) != -1:
            key = 'mesh%d_' % len(meshes)
            meshes.append(idx)
            data[key + 'transform'] = matrix()
            data[key + 'materials'] = [(string(), string()) for _ in range(word())]
            joints = [(word(), matrix(), matrix()) for _ in range(word())]
            data[key + 'bones'], data[key + 'inverse'], data[key + 'bind'] = zip(*joints)
            data[key + 'weights'] = floats(word(), word(), 2)
            # One row per triangle corner. Vertex and material indices, xyz, normal, uv.
            data[key + 'corners'] = floats(word() * 3, 10)
        data['meshes'] = meshes
    assert not raw.read(1)
    return {k: np.asarray(v) for k, v in data.items()}
