#!/usr/bin/env python3

from __future__ import annotations

import argparse
import copy
import json
import shutil
import sys
from pathlib import Path

import build_5x_gui as gui
import map_prefab as prefab

CLI_DESCRIPTION = (
    'Build data/gauntlet_scenes.json, the Gauntlet map scenes: the Civil War panorama of the 5.4.4 cache and the '
    'Nexus maps of the 4.4.0 cache the other Gauntlets reuse, each closed by a Nexus door at both ends. With --export, '
    'also bake the panorama, the door plate and the event picture the 4.4.0 cache lacks into extra/gauntlet/'
)
RUN_COMMAND = (
    'uv run --offline --with UnityPy --with pillow python tools/build_gauntlet_scenes.py --export <export>/Assets'
)
ROOT = Path(__file__).resolve().parents[1]
NEXUS_SCENES = ROOT / 'data' / 'nexus_scenes.json'
OUTPUT = ROOT / 'data' / 'gauntlet_scenes.json'
ART_DIR = 'client-additional-data/extra/gauntlet'
PANORAMA_REF = f'{ART_DIR}/civil_war_map.png'
DOOR_PLATE_REF = f'{ART_DIR}/nexus_door.png'
EVENT_PICTURE = 'event.png'
EVENT_EMBLEM = gui.UnnamedPicture('tex_565', 'adc57b2e54b898d5')
CAMPAIGN_DOOR_REF = 'cache:map_transit_pre/PVE_endcap'
SCENE_VERSION = 1

SWAMP_MAP = 'nexus_map5_pre'
VALLEY_MAP = 'nexus_map3_pre'
NEXUS_MAP_OF_SCENE = {
    'gauntlet_origins': SWAMP_MAP,
    'gauntlet_metas_ii': SWAMP_MAP,
    'gauntlet_lonely_path': VALLEY_MAP,
}
NEXUS_MAP_DOORS = (9.97, -14.4)

CIVIL_WAR_SCENE = 'gauntlet_civil_war'
CIVIL_WAR_DOORS = (6.42, -52.3)
NODE_TABLE_Y = 15.09556
NODE_PLANE_Y = 1.3283
PANORAMA_Y = 0.747
PANORAMA_LEFT = 6.49
PANORAMA_PANEL_WIDTH = 19.4696
PANORAMA_TOP = 1.7528
PANORAMA_BOTTOM = -3.2
PANORAMA_PANELS = 3
EXPORTED_PANELS = 4
TEXEL_INSET = 0.5 / 2048

DOOR_WIDTH = 5.0
DOOR_TOP = 2.3721
DOOR_BOTTOM = -3.6279
DOOR_Y = 0.9748
DOOR_LAYER_GAP = 0.02
DOOR_UV = (0.00744, 0.99256)
DOOR_PLATE_TINT = [0.65, 0.8, 1.0, 1.0]
VOID_REACH = 40.0
VOID_TOP = 10.0
VOID_BOTTOM = -10.0
WHITE = [1.0, 1.0, 1.0, 1.0]
BLACK = [0.0, 0.0, 0.0, 1.0]


def quad(name, blend, color, texture, left, right, top, bottom, y, uv=(0.0, 1.0, 0.0, 1.0)):
    u_left, u_right, v_top, v_bottom = uv
    return {
        'name': name,
        'blend': blend,
        'color': color,
        'texture': texture,
        'positions': prefab.rounded(
            (left, y, top, left, y, bottom, right, y, bottom, right, y, top), prefab.POSITION_DIGITS
        ),
        'uvs': prefab.rounded(
            (u_left, v_top, u_left, v_bottom, u_right, v_bottom, u_right, v_top), prefab.UV_DIGITS
        ),
        'indices': [0, 1, 2, 0, 2, 3],
    }


def door_layers(centre, outward):
    left, right = centre + DOOR_WIDTH / 2, centre - DOOR_WIDTH / 2
    far = centre + outward * VOID_REACH
    first, last = DOOR_UV
    uv = (first, last, first, last)
    return [
        quad(
            'door/void',
            prefab.OPAQUE,
            BLACK,
            None,
            max(centre, far),
            min(centre, far),
            VOID_TOP,
            VOID_BOTTOM,
            DOOR_Y - DOOR_LAYER_GAP,
        ),
        quad('door/frame', prefab.ALPHA, WHITE, CAMPAIGN_DOOR_REF, left, right, DOOR_TOP, DOOR_BOTTOM, DOOR_Y, uv),
        quad(
            'door/plate',
            prefab.ALPHA,
            DOOR_PLATE_TINT,
            DOOR_PLATE_REF,
            left,
            right,
            DOOR_TOP,
            DOOR_BOTTOM,
            DOOR_Y + DOOR_LAYER_GAP,
            uv,
        ),
    ]


def both_doors(centres):
    first, last = centres
    return door_layers(first, 1.0) + door_layers(last, -1.0)


def nexus_scene(nexus_scenes, prefab_name):
    return next(scene for scene in nexus_scenes if scene['prefab'] == prefab_name)


def reused_nexus_scene(nexus_scenes, name, source):
    scene = copy.deepcopy(nexus_scene(nexus_scenes, source))
    scene['prefab'] = name
    scene['layers'] += both_doors(NEXUS_MAP_DOORS)
    return scene


def panorama_layers():
    layers = []
    for panel in range(PANORAMA_PANELS):
        left = PANORAMA_LEFT - PANORAMA_PANEL_WIDTH * panel
        uv = (
            TEXEL_INSET,
            1.0 - TEXEL_INSET,
            panel / PANORAMA_PANELS + TEXEL_INSET,
            (panel + 1) / PANORAMA_PANELS - TEXEL_INSET,
        )
        layers.append(
            quad(
                f'panorama/{panel + 1}',
                prefab.OPAQUE,
                WHITE,
                PANORAMA_REF,
                left,
                left - PANORAMA_PANEL_WIDTH,
                PANORAMA_TOP,
                PANORAMA_BOTTOM,
                PANORAMA_Y,
                uv,
            )
        )
    return layers


def civil_war_scene(nexus_scenes):
    source = nexus_scene(nexus_scenes, SWAMP_MAP)
    return {
        'prefab': CIVIL_WAR_SCENE,
        'camera': source['camera'],
        'nodes': {
            'matrix': [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0]
            + [0.0, round(NODE_PLANE_Y - NODE_TABLE_Y, prefab.MATRIX_DIGITS), 0.0, 1.0],
            'unit': source['nodes']['unit'],
        },
        'layers': panorama_layers() + both_doors(CIVIL_WAR_DOORS),
        'emitters': [],
    }


def build() -> dict:
    nexus_scenes = json.loads(NEXUS_SCENES.read_text(encoding='utf-8'))['scenes']
    reused = [reused_nexus_scene(nexus_scenes, name, source) for name, source in NEXUS_MAP_OF_SCENE.items()]
    return {'version': SCENE_VERSION, 'scenes': [civil_war_scene(nexus_scenes), *reused]}


def bake_art(export: Path, out: Path) -> list[Path]:
    from PIL import Image  # type: ignore

    emblem = gui.unnamed_source_of(export, EVENT_PICTURE, EVENT_EMBLEM)
    out.mkdir(parents=True, exist_ok=True)
    textures = export / 'Texture2D'
    exported = Image.open(textures / 'gauntlet_midground_01.png').convert('RGB')
    rows = exported.height * PANORAMA_PANELS // EXPORTED_PANELS
    panorama = exported.crop((0, 0, exported.width, rows))
    door = Image.open(textures / 'PVE_nexus_endcap.png').convert('RGBA')
    for ref, image in ((PANORAMA_REF, panorama), (DOOR_PLATE_REF, door)):
        image.save(out / Path(ref).name, optimize=True)
    shutil.copyfile(emblem, out / EVENT_PICTURE)
    return [out / Path(PANORAMA_REF).name, out / Path(DOOR_PLATE_REF).name, out / EVENT_PICTURE]


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION, epilog=RUN_COMMAND)
    parser.add_argument('--check', action='store_true', help='fail when the committed scenes are stale')
    parser.add_argument('--export', type=Path, help='the Assets folder of an AssetRipper export of the 5.4.4 cache')
    parser.add_argument('--art-out', type=Path, default=ROOT / ART_DIR)
    args = parser.parse_args()
    text = prefab.serialize(build())
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_text(encoding='utf-8') != text:
            print(f'{OUTPUT.relative_to(ROOT)} is stale; rerun tools/build_gauntlet_scenes.py', file=sys.stderr)
            return 1
        return 0
    OUTPUT.write_text(text, encoding='utf-8')
    if args.export:
        for path in bake_art(args.export, args.art_out):
            print(path)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
