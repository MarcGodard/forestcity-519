"""Adult Rocketbox rigs for the scripted comparison. See rocket_cast.h."""
from pathlib import Path
import struct
import sys
import zlib

import numpy as np
from PIL import Image

import rocket_fbx


def plant(world, names, sex, shoes):
    """Fit the two walk_neutral takes to the soles of this pair of shoes."""
    # Windows measured in the original 30 Hz recordings. The right foot
    # rolls off the toes after the loop wraps around.
    windows = [(7, 24), (23, 40)] if sex == 'm' else [(10, 28), (28, 49)]
    count = len(world) - 1
    assert count == (32 if sex == 'm' else 37)
    legs = []
    lower = np.zeros(count)
    for side, (start, end), (joint, point) in zip('LR', windows, shoes):
        hip, knee, foot, toe = [names.index('Bip01 ' + side + ' ' + k)
                                for k in ('Thigh', 'Calf', 'Foot', 'Toe0')]
        # Skin just the bottom of each shoe in travelling coordinates.
        sole = np.einsum('fvkij,vkj->fvi', world[:, joint, :3], point)
        height = sole[:, :, 1].min(axis=1)
        shift = np.zeros((count, 3))
        for i in range(start, end):
            # Keep the patch touching the ground still. Let it change from
            # heel to ball to tip as the foot turns over it.
            k = i % count
            low = sole[k:k+2, :, 1].mean(axis=0)
            patch = low < low.min() + .003
            slide = np.median(sole[k+1, patch] - sole[k, patch], axis=0)
            shift[(i+1) % count] = shift[k] - slide
        stance = np.arange(start, end+1) % count
        shift[stance] -= shift[stance].mean(axis=0)
        shift[stance, 1] = .0005 - height[stance]
        for i in range(end+1, start+count):
            t = (i - end) / (count + start - end)
            shift[i % count] = shift[end % count] + t*t*(3-2*t) * (shift[start] - shift[end % count])
            shift[i % count, 1] = max(shift[i % count, 1], .018*np.sin(np.pi*t) - height[i % count])
        h, k, a = [world[:-1, j, :3, 3] for j in (hip, knee, foot)]
        reach = np.linalg.norm(k-h, axis=1) + np.linalg.norm(a-k, axis=1) - .004
        x, y, z = (h - a - shift).T
        lower = np.maximum(lower, y - np.sqrt(reach**2 - x*x - z*z))
        legs.append((hip, knee, foot, toe, shift))

    # Ease the pelvis down a little before either leg straightens fully.
    lower = np.maximum.reduce([np.roll(lower, i) - .001*i*i for i in range(-4, 5)])
    # The knee travels several centimetres for a millimetre of height near
    # extension. Round off sharp dips in the bend before solving either leg.
    for _ in range(6):
        for hip, knee, foot, toe, shift in legs:
            h, k, a = [world[:-1, j, :3, 3] for j in (hip, knee, foot)]
            length = np.linalg.norm(k-h, axis=1) + np.linalg.norm(a-k, axis=1)
            x, y, z = (h - a - shift).T
            bend = np.sqrt(np.maximum(0, length**2 - x*x - (y-lower)**2 - z*z))
            rounded = (np.roll(bend, 1) + np.roll(bend, -1)) * .5 - .014
            lower = np.maximum(lower, y - np.sqrt(length**2 - x*x - z*z - rounded**2))
    world[:, :, 1, 3] -= np.r_[lower, lower[0]][:, None]
    def unit(v):
        return v / np.maximum(1e-9, np.linalg.norm(v, axis=1, keepdims=True))
    for hip, knee, foot, toe, shift in legs:
        shift[:, 1] += lower
        shift = np.vstack((shift, shift[0]))
        h, k, a = [world[:, j, :3, 3] for j in (hip, knee, foot)]
        # Solve for the knee in the original plane of flexion. Move the
        # ankle and toe together, keeping both recorded rotations intact.
        d = a + shift - h
        axis = unit(d)
        pole = k-h - unit(a-h)*np.sum((k-h)*unit(a-h), axis=1, keepdims=True)
        pole += [0, 0, .018]
        pole = unit(np.cross(axis, np.cross(pole, axis)))
        sq = lambda v: (v*v).sum(axis=1, keepdims=True)
        along = (sq(k-h) + sq(d) - sq(a-k)) / (2*np.sqrt(sq(d)))
        bend = np.sqrt(np.maximum(0, sq(k-h) - along**2))
        target = h + axis*along + pole*bend
        for j, before, after in [(hip, k-h, target-h), (knee, a-k, a+shift-target)]:
            u, v = unit(before), unit(after)
            cross = np.cross(u, v)[:, None, :]
            r = world[:, j, :3, :3].transpose(0, 2, 1)
            # Shortest turn between the old and new segment directions.
            r += np.cross(cross, r) + np.cross(cross, np.cross(cross, r)) / (1+(u*v).sum(1)[:, None, None])
        k[:] = target
        a += shift
        world[:, toe, :3, 3] += shift


def motion(assets, names, parents, sex, take, neutral, shoes):
    folder = 'all_animations_max_motextr_' + ('xy' if take == 'walk_neutral' else 'static')
    d = rocket_fbx.read(assets / 'Animations' / folder / (sex + '_' + take + '.max.fbx'))
    assert d['fps'] == 30
    world = d['world'][:, [list(d['names']).index(n) for n in names]].astype(float)
    world[:, :, :3, :3] *= 100  # all translations and vertices in metres
    stride = 0.
    if take == 'gestic_talk_neutral_01':
        world = world[180:361]  # seconds 6 through 12
        for joint in ('MJaw', 'REyeBlinkTop', 'R Finger11'):
            k = names.index('Bip01 ' + joint)
            rel = np.linalg.inv(world[:, parents[k]]) @ world[:, k]
            angle = (np.trace(rel[:, :3, :3] @ rel[0, :3, :3].T, axis1=1, axis2=2) - 1) / 2
            dist = np.linalg.norm(rel[:, :3, 3] - rel[0, :3, 3], axis=1)
            print(joint, 'peak degrees %.2f at %.2fs, mm %.2f at %.2fs' %
                  (np.degrees(np.arccos(angle.min().clip(-1, 1))), 6+angle.argmin()/30,
                   1000*dist.max(), 6+dist.argmax()/30))
    elif take == 'walk_neutral':
        stride = world[-1, 0, 2, 3] - world[0, 0, 2, 3]
        plant(world, names, sex, shoes)
        world[:, :, 2, 3] -= np.linspace(0, stride, len(world))[:, None]
        print(sex, 'stride', stride, 'loop difference', np.abs(world[-1] - world[0]).max())
    # Each bone relative to its parent. Keep translations for lips and eyelids.
    local = world.copy()
    local[:, 1:] = np.linalg.inv(world[:, parents[1:]]) @ world[:, 1:]
    jaw = names.index('Bip01 MJaw')
    if take == 'walk_neutral':
        neutral[:] = local[0, jaw, :3, :3]
    else:
        # Relax the wide open stare by about a millimetre, preserving the
        # last frame of closure and the timing of each recorded blink.
        for side in 'LR':
            lid = local[:, names.index('Bip01 ' + side + 'EyeBlinkTop'), :3, 3]
            closed = lid[np.linalg.norm(lid - np.median(lid, axis=0), axis=1).argmax()]
            lid += .10 * (closed - lid)
        if take.startswith('gestic'):
            # The dialogue barely moves the chin. Extend the recorded turn
            # from the closed jaw, then put the axes back at right angles.
            rotation = local[:, jaw, :3, :3]
            u, _, vh = np.linalg.svd(rotation + .65 * (rotation - neutral))
            rotation[:] = u @ vh
    assert np.max(np.abs(np.linalg.det(local[:, :, :3, :3]) - 1)) < .001
    packed = np.rint(local[:, :, :3, [3, 0, 1]].swapaxes(-1, -2) * 30000)
    assert np.max(np.abs(packed)) <= 32767
    return struct.pack('<If', len(world), stride) + packed.astype('<i2').tobytes()


def actor(assets, category, name, pixels):
    folder = assets / 'Avatars' / category / name
    d = rocket_fbx.read(folder / 'Export' / (name + '.fbx'), False)
    bones = list(d['mesh0_bones'])
    order = np.argsort(bones)
    names = list(d['names'][sorted(bones)])
    parents = [sorted(bones).index(d['parent'][k]) if d['parent'][k] in bones else -1 for k in sorted(bones)]
    assert len(bones) == 80 and names[0] == 'Bip01 Pelvis' and parents.count(-1) == 1
    inv = d['mesh0_inverse'][order].copy()
    inv[:, :3, 3] *= .01
    corners = d['mesh0_corners'].round(5)
    if name == 'Male_Adult_03':
        # Detached wisps catch the light across both temples. Keep the hair
        # painted into the scalp and the separate lashes below the brow.
        tri = corners.reshape(-1, 3, 10)
        wisps = (tri[:, 0, 1] == 2) & ((tri[:, :, 4].mean(axis=1) > 171) |
                                        (abs(tri[:, :, 2]).mean(axis=1) > 5.5))
        corners = tri[~wisps].reshape(-1, 10)
    c, indices = np.unique(corners, axis=0, return_inverse=True)
    skin = d['mesh0_weights'][c[:, 0].astype(int)]
    assert skin.shape[1] <= 4 and len(c) < 65536
    skin = np.pad(skin, ((0, 0), (0, 4 - skin.shape[1]), (0, 0)))
    joints = np.argsort(order)[skin[:, :, 0].astype(int)]
    weight = np.rint(255 * skin[:, :, 1]).astype(int)
    weight[np.arange(len(c)), weight.argmax(1)] += 255 - weight.sum(1)
    assert weight.min() >= 0 and weight.max() <= 255
    print(name, len(c), 'vertices', indices.size // 3, 'triangles', (weight > 0).sum(), 'influences')
    print('weighted vertices', {n: int(((joints == i) & (weight > 0)).any(1).sum())
                                for i, n in enumerate(names) if n[6:] in ('MJaw', 'R Finger11', 'REyeBlinkTop')})
    mesh = bytearray(struct.pack('<III', len(c), indices.size, names.index('Bip01 Head')))
    mesh += np.array(parents, 'i1').tobytes() + inv.transpose(0, 2, 1).astype('<f4').tobytes()
    parts = ['body', 'head', 'opacity']
    layers = [parts.index(m.rsplit('_', 1)[1].lower()) for m, _ in d['mesh0_materials']]
    assert sorted(layers) in ([0, 1], [0, 1, 2])
    # Baked eye whites and teeth need the shade of the sockets and lips.
    eye = np.isin(joints, [names.index('Bip01 ' + s + 'Eye') for s in 'LR'])
    shade = (eye * weight).sum(axis=1)
    lip = d['rest'][list(d['names']).index('Bip01 MUpperLip'), :3, 3]
    x, depth, height = c[:, 2:5].T * .01
    inside = (abs(x) < .034) & (abs(height - lip[1]) < .024) & (-depth < lip[2] - .004) & (-depth > lip[2] - .05)
    shade[inside] = 255
    for v, j, w, s in zip(c, joints, weight, shade):
        mesh += struct.pack('<8f10B2x', *(v[2:5]*.01), *v[5:], *j, *w, layers[int(v[1])], s)
    mesh += indices.astype('<u2').tobytes()
    for k in range(3):
        if k not in layers:
            pixels.extend(bytes(768 * 768 * 4))
            continue
        material = d['mesh0_materials'][layers.index(k), 0]
        image = Image.open(folder / 'Textures' / (material + '_color.tga')).convert('RGBA')
        image = image.resize((768, 768), Image.Resampling.LANCZOS).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        pixels.extend(image.tobytes())
    sex = 'm' if 'Male' in name.split('_') else 'f'
    shoes = []
    for sign in (1, -1):
        shoe = (height < .15) & (sign*x > 0)
        j = joints[shoe]
        p = np.c_[c[shoe, 2:5]*.01, np.ones(shoe.sum())]
        shoes.append((j, np.einsum('vkij,vj,vk->vki', inv[j], p, weight[shoe]/255.)))
    neutral = np.empty((3, 3))
    for take in ['walk_neutral', 'gestic_talk_neutral_01', 'idle_neutral_01']:
        mesh += motion(assets, names, parents, sex, take, neutral, shoes)
    return mesh


CAST = [('Adults', 'Male_Adult_03'), ('Adults', 'Female_Adult_03'),
        ('Professions', 'Business_Female_01'), ('Adults', 'Male_Adult_05'),
        ('Adults', 'Female_Adult_01'), ('Adults', 'Male_Adult_12'),
        ('Adults', 'Male_Adult_10'), ('Adults', 'Female_Adult_08')]


def main(assets, cast=CAST):
    out = bytearray(struct.pack('<4sI', b'FCR2', len(cast)))
    for category, name in cast:
        pixels = bytearray()
        data = actor(assets, category, name, pixels)
        assert len(pixels) == 3 * 768 * 768 * 4
        texture = zlib.compress(pixels)
        print(name, 'geometry and motion', len(data), 'pixels', len(pixels), 'compressed pixels', len(texture))
        out += data + struct.pack('<I', len(texture)) + texture
    Path('cities/people.rigs').write_bytes(out)


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else Path('build/people/box/Assets'))
