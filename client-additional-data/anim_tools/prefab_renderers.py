from collections import namedtuple

import prefab_scaffold


SHARED_BONE_BIND_TOLERANCE = 1e-4

PrefabRenderer = namedtuple('PrefabRenderer', 'node mesh textured vertices')
RendererSkin = namedtuple('RendererSkin', 'name bones binds')


def renderer_rank(renderer):
    return renderer.textured, renderer.vertices


def drawn_renderers(nodes, renderers, base):
    root = prefab_scaffold.unit_prefab_root(nodes, base)
    prefab = set(prefab_scaffold.subtree(nodes, root)) if root is not None else set()
    drawn = {}
    for renderer in sorted(renderers, key=renderer_rank, reverse=True):
        if renderer.textured and renderer.node in prefab:
            drawn.setdefault(renderer.mesh, renderer)
    if drawn:
        return list(drawn.values())
    return [max(renderers, key=renderer_rank)] if renderers else []


def mat_from_tt(m):
    if isinstance(m, dict):
        return [[m[f'e{r}{c}'] for c in range(4)] for r in range(4)]
    return [[m[r*4+c] for c in range(4)] for r in range(4)]


def conj_flip_x(M):
    out = [row[:] for row in M]
    for r in range(4):
        for c in range(4):
            if (r == 0) != (c == 0):
                out[r][c] = -M[r][c]
    return out


def inverse_bind_columns(bind):
    M = conj_flip_x(mat_from_tt(bind))
    return tuple(M[r][c] for c in range(4) for r in range(4))


def same_inverse_bind(a, b):
    return all(abs(x - y) <= SHARED_BONE_BIND_TOLERANCE for x, y in zip(a, b))


def merged_skin(skins):
    joints, inverse_binds, joint_maps = [], [], []
    for skin in skins:
        joint_map = []
        for bone, bind in zip(skin.bones, skin.binds, strict=True):
            inverse_bind = inverse_bind_columns(bind)
            if bone not in joints:
                joints.append(bone)
                inverse_binds.append(inverse_bind)
            elif not same_inverse_bind(inverse_binds[joints.index(bone)], inverse_bind):
                raise ValueError(f'{skin.name} binds a shared bone differently from an earlier renderer')
            joint_map.append(joints.index(bone))
        joint_maps.append(joint_map)
    return joints, inverse_binds, joint_maps
