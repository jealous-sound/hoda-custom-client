#!/usr/bin/env python3

from __future__ import annotations

import argparse
import re
import shutil
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

import map_particles as particles
import map_prefab as prefab

CLI_DESCRIPTION = (
    'Bake the winter dressing the 5.4.4 cache switches on in the menu scenes: the winter fern atlas the 4.4.0 cache '
    'lacks, into extra/winter/, and the falling snow of the home screen, the Heroes page and the pack opening into '
    'data/winter_scenes.json. Each emitter sits where 5.4.4 places it and takes its settings from the 4.4.0 copy of '
    'the same snow emitter with the same emission rate, because the export lost the box sizes and garbles other '
    'Shuriken values'
)
RUN_COMMAND = 'uv run --offline --with UnityPy python tools/build_winter_scenes.py <export>/Assets'
ROOT = Path(__file__).resolve().parents[1]
DEFAULT_TEXTURE_OUT = ROOT / 'client-additional-data/extra/winter'
EMITTERS_OUTPUT = ROOT / 'data/winter_scenes.json'
BUNDLE_DIR = 'AssetBundles'
TEXTURE_DIR = 'Texture2D'
PREFAB_SUFFIX = '.prefab'
PNG_SIGNATURE = b'\x89PNG\r\n\x1a\n'
PNG_HEADER = struct.Struct('>8sI4sII')
SNOW_EMITTER = 'particle - snow'
WINTER_TEXTURES = {'plant_atlas_winter.png': (512, 512)}
WINTER_SCENES = {
    'home': 'env.main_screen_scene_pre',
    'heroes': 'prefab.MainMenuContainer',
    'pack': 'prefab.PackOpening_pre',
}
SNOW_DESIGN_BUNDLES = ('PackOpening_pre', 'TrainingAndPromotionsContainer')
PLACEMENT_KEYS = ('name', 'origin', 'shape_axes', 'axes')
MENUS_OPEN_MID_SNOWFALL = {'prewarm': True}
GAME_OBJECT = 1
TRANSFORM = 4
PARTICLE_SYSTEM = 198
DOCUMENT = re.compile(r'^--- !u!(\d+) &(-?\d+)', re.M)
NUMBER = r'(-?[0-9.eE+-]+)'
COORDINATE = re.compile(r'[xyzw]: ' + NUMBER)
OWNER = re.compile(r'm_GameObject: \{fileID: (-?\d+)\}')
FATHER = re.compile(r'm_Father: \{fileID: (-?\d+)\}')
EMISSION_RATE = re.compile(
    r'EmissionModule:.*?rateOverTime:\s*\n\s*serializedVersion: \d+\s*\n\s*minMaxState: \d+\s*\n\s*scalar: ' + NUMBER,
    re.S,
)
NO_PARENT = '0'


@dataclass(frozen=True)
class Placed:
    path: str
    world: tuple
    rotation: tuple
    rate: float


def documents(text: str) -> dict[str, tuple[int, str]]:
    found = {}
    marks = list(DOCUMENT.finditer(text))
    for mark, following in zip(marks, marks[1:] + [None]):
        end = following.start() if following else len(text)
        found[mark.group(2)] = (int(mark.group(1)), text[mark.end() : end])
    return found


def field(body: str, name: str) -> str:
    match = re.search(rf'^\s*{name}: (.*)$', body, re.M)
    if not match:
        raise ValueError(f'missing {name}')
    return match.group(1)


def vector(body: str, name: str) -> tuple[float, ...]:
    return tuple(float(value) for value in COORDINATE.findall(field(body, name)))


def root_name(objects: dict[str, tuple[int, str]]) -> str:
    for class_id, body in objects.values():
        if class_id == TRANSFORM and FATHER.search(body).group(1) == NO_PARENT:
            return field(objects[OWNER.search(body).group(1)][1], 'm_Name')
    return ''


def scene_prefabs(export: Path, roots: set[str]) -> dict[str, dict[str, tuple[int, str]]]:
    found = {}
    for path in sorted((export / BUNDLE_DIR).glob(f'*{PREFAB_SUFFIX}')):
        objects = documents(path.read_text(errors='replace'))
        name = root_name(objects)
        if name in roots:
            found[name] = objects
    missing = roots - set(found)
    if missing:
        raise ValueError(f'{export / BUNDLE_DIR} lacks {", ".join(sorted(missing))}')
    return found


def transform_of(objects: dict[str, tuple[int, str]], game_object: str) -> str:
    return next(
        key
        for key, (class_id, body) in objects.items()
        if class_id == TRANSFORM and OWNER.search(body).group(1) == game_object
    )


def chain(objects: dict[str, tuple[int, str]], transform: str) -> list[str]:
    links = []
    while transform != NO_PARENT:
        links.append(transform)
        transform = FATHER.search(objects[transform][1]).group(1)
    return list(reversed(links))


def owner_body(objects: dict[str, tuple[int, str]], transform: str) -> str:
    return objects[OWNER.search(objects[transform][1]).group(1)][1]


def active_in_hierarchy(objects: dict[str, tuple[int, str]], links: list[str]) -> bool:
    return all(field(owner_body(objects, link), 'm_IsActive') == '1' for link in links)


def placed_emitters(objects: dict[str, tuple[int, str]], name: str) -> list[Placed]:
    found = []
    for key, (class_id, body) in objects.items():
        if class_id != PARTICLE_SYSTEM:
            continue
        game_object = OWNER.search(body).group(1)
        if field(objects[game_object][1], 'm_Name') != name:
            continue
        links = chain(objects, transform_of(objects, game_object))
        if not active_in_hierarchy(objects, links):
            continue
        world = prefab.IDENTITY
        rotation = prefab.NO_ROTATION
        for link in links:
            local = objects[link][1]
            turn = vector(local, 'm_LocalRotation')
            world = prefab.mat_mul(world, prefab.trs(vector(local, 'm_LocalPosition'), turn, vector(local, 'm_LocalScale')))
            rotation = prefab.quat_mul(rotation, turn)
        path = '/'.join(field(owner_body(objects, link), 'm_Name') for link in links)
        found.append(Placed(path, world, rotation, float(EMISSION_RATE.search(body).group(1))))
    return found


def placement(emitter: Placed) -> dict:
    world = prefab.mat_mul(prefab.FLIP_Z, emitter.world)
    turn = prefab.mat_mul(prefab.FLIP_Z, prefab.rotation_matrix(emitter.rotation))
    return {
        'name': emitter.path,
        'origin': prefab.rounded(prefab.transform_point(world, (0.0, 0.0, 0.0)), prefab.POSITION_DIGITS),
        'shape_axes': prefab.matrix_columns(world),
        'axes': prefab.matrix_columns(turn),
    }


def snow_designs(unity, mesh_handler) -> dict[float, dict]:
    library = prefab.ApkLibrary(unity)
    designs = {}
    for bundle in SNOW_DESIGN_BUNDLES:
        scene = particles.ParticleScene(prefab.Bundles(unity, bundle, library), mesh_handler)
        found = []

        def visit(transform_id, matrix, path, active):
            if path.rsplit('/', 1)[-1] == SNOW_EMITTER:
                components = scene.components(scene.game_object(transform_id))
                found.extend(scene.emitters(transform_id, matrix, path, components))

        for root, transform in scene.transforms.items():
            if transform['m_Father']['m_PathID'] == 0:
                scene.walk(root, scene.local(root), scene.name(root), True, visit)
        for emitter in found:
            design = {key: value for key, value in emitter.items() if key not in PLACEMENT_KEYS}
            known = designs.setdefault(design['rate'], design)
            if known != design:
                raise ValueError(f'{bundle}: two 4.4.0 snow emitters at {design["rate"]}/s differ')
    return designs


def winter_emitters(export: Path, designs: dict[float, dict]) -> dict:
    prefabs = scene_prefabs(export, set(WINTER_SCENES.values()))
    scenes = {}
    for scene, root in WINTER_SCENES.items():
        emitters = []
        for emitter in placed_emitters(prefabs[root], SNOW_EMITTER):
            if emitter.rate not in designs:
                raise ValueError(f'{root}: no 4.4.0 snow emitter runs at {emitter.rate}/s')
            emitters.append({**designs[emitter.rate], **MENUS_OPEN_MID_SNOWFALL, **placement(emitter)})
        if not emitters:
            raise ValueError(f'{root}: no active {SNOW_EMITTER}')
        scenes[scene] = {'emitters': emitters}
    return scenes


def png_size(path: Path) -> tuple[int, int]:
    signature, _, chunk, width, height = PNG_HEADER.unpack(path.read_bytes()[: PNG_HEADER.size])
    if signature != PNG_SIGNATURE or chunk != b'IHDR':
        raise ValueError(f'{path} is not a PNG')
    return width, height


def copy_textures(export: Path, out: Path) -> list[Path]:
    written = []
    out.mkdir(parents=True, exist_ok=True)
    for name, size in WINTER_TEXTURES.items():
        source = export / TEXTURE_DIR / name
        if png_size(source) != size:
            raise ValueError(f'{source} is {png_size(source)}, expected {size}')
        target = out / name
        shutil.copyfile(source, target)
        written.append(target)
    return written


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('export', type=Path, help='the Assets folder of an AssetRipper export of the 5.4.4 cache')
    parser.add_argument('--texture-out', type=Path, default=DEFAULT_TEXTURE_OUT)
    parser.add_argument('--emitters-out', type=Path, default=EMITTERS_OUTPUT)
    args = parser.parse_args()
    unity, mesh_handler = prefab.unitypy(RUN_COMMAND)
    try:
        written = copy_textures(args.export, args.texture_out)
        scenes = winter_emitters(args.export, snow_designs(unity, mesh_handler))
    except (ValueError, KeyError, StopIteration, OSError) as error:
        print(f'build_winter_scenes: {error}', file=sys.stderr)
        return 1
    args.emitters_out.write_text(prefab.serialize(scenes), encoding='utf-8')
    for path in [*written, args.emitters_out]:
        print(path)
    return 0


if __name__ == '__main__':
    sys.exit(main())
