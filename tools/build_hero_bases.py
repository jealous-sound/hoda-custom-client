#!/usr/bin/env python3

from __future__ import annotations

import argparse
import json
import re
import shutil
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

CLI_DESCRIPTION = (
    'Bake the hero bases the 4.4.0 cache lacks (the cracked Rare and Epic bases, the starred Legendary bases, the '
    'Mythic bases, their front-and-back star rows and the corner light-beam ring of the 5.x client) from an AssetRipper '
    'export of the 5.4.4 cache into extra/bases/, with where each unit prefab carries its base'
)
ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUT = ROOT / 'client-additional-data/extra/bases'
BUNDLE_DIR = 'AssetBundles'
META_SUFFIX = '.meta'
PREFAB_SUFFIX = '.prefab'
PREFAB_ROOT_PREFIX = 'prefab.'
UNIT_ROOT_PREFIX = 'unit.'
UNIT_ROOT_SUFFIX = '_pre'
UNIT_BASE_MARKER = 'base_loc_marker'
UNIT_BASE_MARKERS = 'unit_base_markers.json'
UNIT_MARKER_DIGITS = 5
FLOAT_CHANNEL_FORMAT = 0
UINT16_INDEX_FORMAT = 0
TRIANGLE_TOPOLOGY = 0
POSITION_CHANNEL = 0
NORMAL_CHANNEL = 1
UV0_CHANNEL = 3
MAIN_TEXTURE = '_MainTex'
GLOW_TEXTURE = '_GlowTex'

CRACKED = ('charbase_t3_pre', 'charbase_t4_pre')
STARRED_LEGENDARY = ('charbase_t5_s1_pre', 'charbase_t5_s2_pre', 'charbase_t5_s3_pre')
MYTHIC = ('charbase_t6_pre', 'charbase_t6_s1_pre', 'charbase_t6_s2_pre', 'charbase_t6_s3_pre')
MESHES = {
    'charbase_cracked.obj': CRACKED,
    'charbase_cracked_deep.obj': STARRED_LEGENDARY + MYTHIC,
}
TEXTURES = {
    'Charbase_T3_Cracked.png': ('charbase_t3_pre',),
    'Charbase_T4_Cracked.png': ('charbase_t4_pre',),
    'Charbase_T5_Cracked.png': STARRED_LEGENDARY,
    'Charbase_T6_Cracked.png': MYTHIC,
}
GLOW = 'Charbase_Cracked_GlowParticle.png'
GLOWING = ('charbase_t4_pre',) + STARRED_LEGENDARY + MYTHIC
STAR_OBJECT = 'char_base_star2'
STAR_ROWS = {
    'charbase_stars_1.obj': ('charbase_t5_s1_pre', 'charbase_t6_s1_pre'),
    'charbase_stars_2.obj': ('charbase_t5_s2_pre', 'charbase_t6_s2_pre'),
    'charbase_stars_3.obj': ('charbase_t5_s3_pre', 'charbase_t6_s3_pre'),
}
BEAM_OBJECT = 'LineBurst_Radial_L'
BEAM_RING = 'charbase_beam_ring.obj'
BEAM_RING_BASE = 'charbase_t6_s1_pre'

GUID = re.compile(r'^guid: ([0-9a-f]{32})$', re.M)
DOCUMENT = re.compile(r'^--- !u!(\d+) &(\d+)\n', re.M)
ROOT_TRANSFORM = 'm_Father: {fileID: 0}'
GAME_OBJECT_CLASS = 1
TRANSFORM_CLASS = 4
MESH_FILTER_CLASS = 33
PARTICLE_SYSTEM_CLASS = 198
MESH_RENDERER_CLASS = 23
SKINNED_MESH_RENDERER_CLASS = 137
ACTIVE_GAME_OBJECT = 'm_IsActive: 1'
REFERENCE = re.compile(r'\{fileID: \d+, guid: ([0-9a-f]{32}), type: \d\}')
CHANNEL = re.compile(r'- stream: (\d+)\n\s+offset: (\d+)\n\s+format: (\d+)\n\s+dimension: (\d+)')
SUBMESH = re.compile(r'firstByte: (\d+)\n\s+indexCount: (\d+)\n\s+topology: (\d+)')
TEXTURE_SLOT = r'- {slot}:\n\s+m_Texture: \{{fileID: \d+, guid: ([0-9a-f]{{32}}), type: \d\}}'
OWNER = re.compile(r'm_GameObject: \{fileID: (\d+)\}')
FATHER = re.compile(r'm_Father: \{fileID: (\d+)\}')
COMPONENT = re.compile(r'component: \{fileID: (\d+)\}')
COORDINATE = re.compile(r'[xyzw]: ([-+0-9.eE]+)')
CHILDREN = re.compile(r'm_Children:((?:\n\s*- \{fileID: \d+\})*)')
CHILD = re.compile(r'\{fileID: (\d+)\}')
SHAPE_MESH = re.compile(r'ShapeModule:.*?\n\s+m_Mesh: \{fileID: -?\d+(?:, guid: ([0-9a-f]{32}), type: \d)?\}', re.S)


@dataclass(frozen=True)
class Mesh:
    positions: tuple[tuple[float, ...], ...]
    normals: tuple[tuple[float, ...], ...]
    uvs: tuple[tuple[float, ...], ...]
    triangles: tuple[tuple[int, int, int], ...]


@dataclass(frozen=True)
class UnitBaseMarker:
    drop: float
    rise: float | None


@dataclass(frozen=True)
class Base:
    mesh: Path
    main_texture: Path
    glow_texture: Path | None


def guid_index(export: Path) -> dict[str, Path]:
    found = {}
    for meta in export.rglob(f'*{META_SUFFIX}'):
        match = GUID.search(meta.read_text(errors='replace'))
        if match:
            found[match.group(1)] = meta.with_suffix('')
    return found


def field(body: str, name: str) -> str:
    match = re.search(rf'^\s*{name}: (.*)$', body, re.M)
    if not match:
        raise ValueError(f'missing {name}')
    return match.group(1)


def documents(text: str) -> dict[str, tuple[int, str]]:
    parts = DOCUMENT.split(text)
    return {parts[i + 1]: (int(parts[i]), parts[i + 2]) for i in range(1, len(parts), 3)}


def root_name(prefab: Path) -> str:
    objects = documents(prefab.read_text(errors='replace'))
    for class_id, body in objects.values():
        if ROOT_TRANSFORM in body:
            return field(objects[OWNER.search(body).group(1)][1], 'm_Name')
    return ''


def bundle_prefabs(export: Path) -> dict[str, Path]:
    found = {}
    for prefab in sorted((export / BUNDLE_DIR).glob(f'*{PREFAB_SUFFIX}')):
        name = root_name(prefab)
        if name.startswith(PREFAB_ROOT_PREFIX):
            found[name.removeprefix(PREFAB_ROOT_PREFIX)] = prefab
    return found


def component(objects: dict[str, tuple[int, str]], owner: str, class_id: int) -> str:
    return next(objects[c][1] for c in COMPONENT.findall(objects[owner][1]) if objects[c][0] == class_id)


def root_component(objects: dict[str, tuple[int, str]], class_id: int) -> str:
    root = next(body for _, body in objects.values() if ROOT_TRANSFORM in body)
    return component(objects, OWNER.search(root).group(1), class_id)


def material_texture(material: str, slot: str, guids: dict[str, Path]) -> Path | None:
    match = re.search(TEXTURE_SLOT.format(slot=slot), material)
    return guids[match.group(1)] if match else None


def read_base(prefab: Path, guids: dict[str, Path]) -> Base:
    objects = documents(prefab.read_text(errors='replace'))
    mesh = guids[REFERENCE.search(root_component(objects, MESH_FILTER_CLASS)).group(1)]
    material = guids[REFERENCE.search(root_component(objects, MESH_RENDERER_CLASS)).group(1)].read_text()
    main = material_texture(material, MAIN_TEXTURE, guids)
    if main is None:
        raise ValueError(f'{prefab}: the base material has no {MAIN_TEXTURE}')
    return Base(mesh, main, material_texture(material, GLOW_TEXTURE, guids))


def read_mesh(text: str) -> Mesh:
    count = int(field(text, 'm_VertexCount'))
    data = bytes.fromhex(field(text, '_typelessdata'))
    if int(field(text, 'm_IndexFormat')) != UINT16_INDEX_FORMAT:
        raise ValueError('only 16-bit indices are supported')
    raw_indices = bytes.fromhex(field(text, 'm_IndexBuffer'))
    indices = struct.unpack(f'<{len(raw_indices) // 2}H', raw_indices)
    channels = [tuple(map(int, c)) for c in CHANNEL.findall(text)]
    stride = len(data) // count

    def channel(index: int) -> tuple[tuple[float, ...], ...]:
        stream, offset, data_format, dimension = channels[index]
        if stream != 0 or data_format != FLOAT_CHANNEL_FORMAT or dimension == 0:
            raise ValueError(f'channel {index} is not a float channel of stream 0')
        return tuple(struct.unpack_from(f'<{dimension}f', data, v * stride + offset) for v in range(count))

    triangles = []
    for first_byte, index_count, topology in (tuple(map(int, s)) for s in SUBMESH.findall(text)):
        if topology != TRIANGLE_TOPOLOGY:
            raise ValueError('only triangle submeshes are supported')
        first = first_byte // 2
        part = indices[first : first + index_count]
        triangles.extend(tuple(part[i : i + 3]) for i in range(0, index_count, 3))
    return Mesh(channel(POSITION_CHANNEL), channel(NORMAL_CHANNEL), channel(UV0_CHANNEL), tuple(triangles))


def vector(body: str, name: str) -> tuple[float, ...]:
    return tuple(float(value) for value in COORDINATE.findall(field(body, name)))


def rotate(quaternion: tuple[float, ...], v: tuple[float, ...]) -> tuple[float, ...]:
    x, y, z, w = quaternion
    rows = (
        (1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)),
        (2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)),
        (2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)),
    )
    return tuple(sum(row[i] * v[i] for i in range(3)) for row in rows)


def place(transform: str, v: tuple[float, ...]) -> tuple[float, ...]:
    scaled = tuple(a * b for a, b in zip(v, vector(transform, 'm_LocalScale')))
    turned = rotate(vector(transform, 'm_LocalRotation'), scaled)
    return tuple(a + b for a, b in zip(turned, vector(transform, 'm_LocalPosition')))


def below_root(objects: dict[str, tuple[int, str]], transform: str) -> list[str]:
    chain = []
    while ROOT_TRANSFORM not in objects[transform][1]:
        chain.append(objects[transform][1])
        transform = FATHER.search(objects[transform][1]).group(1)
    return chain


def merge(meshes: list[Mesh]) -> Mesh:
    positions, normals, uvs, triangles = [], [], [], []
    for mesh in meshes:
        first = len(positions)
        triangles += [tuple(first + i for i in triangle) for triangle in mesh.triangles]
        positions += mesh.positions
        normals += mesh.normals
        uvs += mesh.uvs
    return Mesh(tuple(positions), tuple(normals), tuple(uvs), tuple(triangles))


def placed(mesh: Mesh, chain: list[str]) -> Mesh:
    positions, normals = [], []
    for position, normal in zip(mesh.positions, mesh.normals):
        for link in chain:
            position = place(link, position)
            normal = rotate(vector(link, 'm_LocalRotation'), normal)
        positions.append(position)
        normals.append(normal)
    return Mesh(tuple(positions), tuple(normals), mesh.uvs, mesh.triangles)


def named_objects(objects: dict[str, tuple[int, str]], name: str) -> list[tuple[str, str]]:
    found = []
    for transform, (class_id, body) in objects.items():
        owner = OWNER.search(body).group(1) if class_id == TRANSFORM_CLASS else ''
        if owner and field(objects[owner][1], 'm_Name') == name:
            found.append((transform, owner))
    return found


def read_star_row(prefab: Path, guids: dict[str, Path]) -> Mesh:
    objects = documents(prefab.read_text(errors='replace'))
    stars = []
    for transform, owner in named_objects(objects, STAR_OBJECT):
        star = read_mesh(guids[REFERENCE.search(component(objects, owner, MESH_FILTER_CLASS)).group(1)].read_text())
        stars.append(placed(star, below_root(objects, transform)))
    if not stars:
        raise ValueError(f'{prefab}: no {STAR_OBJECT}')
    return merge(stars)


def read_beam_ring(prefab: Path, guids: dict[str, Path]) -> Mesh:
    objects = documents(prefab.read_text(errors='replace'))
    rings = []
    for transform, owner in named_objects(objects, BEAM_OBJECT):
        shape = SHAPE_MESH.search(component(objects, owner, PARTICLE_SYSTEM_CLASS))
        if shape and shape.group(1):
            rings.append(placed(read_mesh(guids[shape.group(1)].read_text()), below_root(objects, transform)))
    if len(rings) != 1:
        raise ValueError(f'{prefab}: expected one mesh-shaped {BEAM_OBJECT}, found {len(rings)}')
    return rings[0]


def unit_prefabs(export: Path) -> dict[str, Path]:
    found = {}
    for prefab in sorted((export / BUNDLE_DIR).glob(f'*{PREFAB_SUFFIX}')):
        name = root_name(prefab)
        if name.startswith(UNIT_ROOT_PREFIX) and name.endswith(UNIT_ROOT_SUFFIX):
            found[name.removeprefix(UNIT_ROOT_PREFIX).removesuffix(UNIT_ROOT_SUFFIX)] = prefab
    return found


def children(objects: dict[str, tuple[int, str]], transform: str) -> list[str]:
    listed = CHILDREN.search(objects[transform][1])
    return CHILD.findall(listed.group(1)) if listed else []


def first_active_skinned_mesh(objects: dict[str, tuple[int, str]], transform: str) -> str | None:
    owner = objects[OWNER.search(objects[transform][1]).group(1)][1]
    if ACTIVE_GAME_OBJECT not in owner:
        return None
    if any(objects[c][0] == SKINNED_MESH_RENDERER_CLASS for c in COMPONENT.findall(owner) if c in objects):
        return transform
    for child in children(objects, transform):
        found = first_active_skinned_mesh(objects, child)
        if found:
            return found
    return None


def height_in_unit(objects: dict[str, tuple[int, str]], transform: str, root_scale: tuple[float, ...]) -> float:
    origin = (0.0, 0.0, 0.0)
    for link in below_root(objects, transform):
        origin = place(link, origin)
    return origin[1] * root_scale[1]


def read_unit_base_marker(prefab: Path) -> UnitBaseMarker | None:
    objects = documents(prefab.read_text(errors='replace'))
    markers = named_objects(objects, UNIT_BASE_MARKER)
    if not markers:
        return None
    root = next(t for t, (class_id, body) in objects.items() if class_id == TRANSFORM_CLASS and ROOT_TRANSFORM in body)
    root_scale = vector(objects[root][1], 'm_LocalScale')
    base = height_in_unit(objects, markers[0][0], root_scale)
    mesh = first_active_skinned_mesh(objects, root)
    rise = None if mesh is None else round(height_in_unit(objects, mesh, root_scale) - base, UNIT_MARKER_DIGITS)
    return UnitBaseMarker(round(-base, UNIT_MARKER_DIGITS), rise)


def unit_base_markers(export: Path) -> dict[str, UnitBaseMarker]:
    found = {}
    for name, prefab in unit_prefabs(export).items():
        marker = read_unit_base_marker(prefab)
        if marker is not None:
            found[name] = marker
    if not found:
        raise ValueError(f'{export}: no unit prefab carries a {UNIT_BASE_MARKER}')
    return found


def unit_base_markers_json(markers: dict[str, UnitBaseMarker]) -> str:
    table = {name: {'drop': m.drop, 'rise': m.rise} for name, m in sorted(markers.items())}
    return json.dumps(table, separators=(',', ':'), sort_keys=True) + '\n'


def obj_text(mesh: Mesh, name: str) -> str:
    lines = [f'o {name}']
    lines += [f'v {-x:.9g} {y:.9g} {z:.9g}' for x, y, z in mesh.positions]
    lines += [f'vt {u:.9g} {v:.9g}' for u, v in mesh.uvs]
    lines += [f'vn {-x:.9g} {y:.9g} {z:.9g}' for x, y, z in mesh.normals]
    for a, b, c in mesh.triangles:
        lines.append('f ' + ' '.join(f'{i + 1}/{i + 1}/{i + 1}' for i in (a, c, b)))
    return '\n'.join(lines) + '\n'


def shared(paths: list[Path], what: str, read=Path.read_bytes) -> Path:
    first = read(paths[0])
    for other in paths[1:]:
        if read(other) != first:
            raise ValueError(f'{what}: {paths[0].name} and {other.name} differ')
    return paths[0]


def bake(export: Path, out: Path) -> list[Path]:
    guids = guid_index(export)
    prefabs = bundle_prefabs(export)
    wanted = (*MESHES.values(), *TEXTURES.values(), *STAR_ROWS.values(), (BEAM_RING_BASE,))
    missing = sorted(name for names in wanted for name in names if name not in prefabs)
    if missing:
        raise ValueError(f'{export}: no bundle prefab for {", ".join(missing)}')
    bases = {name: read_base(prefabs[name], guids) for names in MESHES.values() for name in names}
    written = []
    out.mkdir(parents=True, exist_ok=True)
    for target, names in MESHES.items():
        source = shared([bases[name].mesh for name in names], target, lambda p: read_mesh(p.read_text()))
        (out / target).write_text(obj_text(read_mesh(source.read_text()), Path(target).stem))
        written.append(out / target)
    for target, names in TEXTURES.items():
        shutil.copyfile(shared([bases[name].main_texture for name in names], target), out / target)
        written.append(out / target)
    glows = [bases[name].glow_texture for name in GLOWING]
    if None in glows:
        raise ValueError(f'a glowing base has no {GLOW_TEXTURE}')
    shutil.copyfile(shared(glows, GLOW), out / GLOW)
    written.append(out / GLOW)
    for target, names in STAR_ROWS.items():
        row = shared([prefabs[name] for name in names], target, lambda p: read_star_row(p, guids))
        (out / target).write_text(obj_text(read_star_row(row, guids), Path(target).stem))
        written.append(out / target)
    ring = read_beam_ring(prefabs[BEAM_RING_BASE], guids)
    (out / BEAM_RING).write_text(obj_text(ring, Path(BEAM_RING).stem))
    written.append(out / BEAM_RING)
    (out / UNIT_BASE_MARKERS).write_text(unit_base_markers_json(unit_base_markers(export)))
    written.append(out / UNIT_BASE_MARKERS)
    return written


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('export', type=Path, help='the Assets folder of an AssetRipper export of the 5.4.4 cache')
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    try:
        written = bake(args.export, args.out)
    except (ValueError, KeyError, StopIteration) as error:
        print(f'build_hero_bases: {error}', file=sys.stderr)
        return 1
    for path in written:
        print(path)
    return 0


if __name__ == '__main__':
    sys.exit(main())
