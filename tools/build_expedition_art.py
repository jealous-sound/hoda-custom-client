#!/usr/bin/env python3

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import NamedTuple

import original_cache

CLI_DESCRIPTION = (
    'Cut the expedition paintings and the board backdrop out of the campaign map paintings of the original 4.4.0 '
    'cache into extra/gui/expeditions/, sized for the expedition rows so the game never loads a whole map bundle '
    'for a thumbnail'
)
RUN_COMMAND = 'uv run --offline --with UnityPy python tools/build_expedition_art.py'
ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUT = ROOT / 'client-additional-data/extra/gui/expeditions'
DEFAULT_EXPEDITIONS = ROOT / 'data/expeditions.json'
ART_FOLDER = 'gui/expeditions/'
ART_SUFFIX = '.png'
BOARD = 'board'
PAINTING_SIZE = (600, 400)
BOARD_SIZE = (960, 640)
ASPECT_TOLERANCE = 0.01
MAP_PANEL = 1024
SMALL_MAP_PANEL = 512
FIRST_MAP_BUNDLE = 'shared_resourcecontainer'


class Layer(NamedTuple):
    bundle: str
    texture: str


class Painting(NamedTuple):
    layers: tuple[Layer, ...]
    box: tuple[int, int, int, int]
    size: tuple[int, int] = PAINTING_SIZE


def campaign_map(number: int) -> tuple[Layer, ...]:
    bundle = FIRST_MAP_BUNDLE if number == 1 else f'map_placeholder{number}_pre'
    return (Layer(bundle, f'pve_midground_{number:02d}'),)


def first_panel(left: int, panel: int = MAP_PANEL) -> tuple[int, int, int, int]:
    return (left, 0, left + panel * 3 // 2, panel)


def second_panel(left: int, panel: int = MAP_PANEL) -> tuple[int, int, int, int]:
    return (left, panel, left + panel * 3 // 2, panel * 2)


THE_FADE = (Layer('map_placeholder11_pre', 'pve_background_11_tex'), Layer('map_placeholder11_pre', 'pve_midground_11'))

PAINTINGS = {
    'lothering': Painting(campaign_map(5), first_panel(256)),
    'storm_coast': Painting(campaign_map(9), first_panel(0)),
    'hinterlands': Painting(campaign_map(8), second_panel(128)),
    'deep_roads': Painting(campaign_map(3), first_panel(0)),
    'fade_rift': Painting(THE_FADE, first_panel(256, SMALL_MAP_PANEL)),
    'orlais': Painting(campaign_map(8), first_panel(0)),
    'western_approach': Painting(campaign_map(1), first_panel(0)),
    'emprise_du_lion': Painting(campaign_map(4), second_panel(0)),
    'arbor_wilds': Painting(campaign_map(2), second_panel(512)),
    'tevinter': Painting(campaign_map(7), second_panel(256)),
    BOARD: Painting(campaign_map(5), second_panel(256), BOARD_SIZE),
}


def expedition_art_names(expeditions: Path) -> list[str]:
    arts = [entry['art'] for entry in json.loads(expeditions.read_text())['expeditions']]
    return [art.removeprefix(ART_FOLDER).removesuffix(ART_SUFFIX) for art in arts]


def table_problems(paintings: dict[str, Painting], art_names: list[str]) -> list[str]:
    found = [f'{name}: no painting is listed for this expedition' for name in art_names if name not in paintings]
    for name, painting in paintings.items():
        if name != BOARD and name not in art_names:
            found.append(f'{name}: no expedition draws this painting')
        left, top, right, bottom = painting.box
        cut_aspect = (right - left) / (bottom - top)
        if abs(cut_aspect - painting.size[0] / painting.size[1]) > ASPECT_TOLERANCE:
            found.append(f'{name}: the cut {painting.box} would be stretched to {painting.size}')
    return found


def cache_problems(paintings: dict[str, Painting]) -> list[str]:
    found = []
    for name, painting in paintings.items():
        for layer in painting.layers:
            ref = original_cache.cache_ref(f'{layer.bundle}/{layer.texture}')
            if not original_cache.resolves(ref, original_cache.TEXTURE_2D):
                found.append(f'{name}: {ref} is not in the original cache')
    return found


def bundle_path(bundle: str) -> Path:
    found = sorted(original_cache.BUNDLE_DIR.glob(f'*/{original_cache.BUNDLE_FILE_PREFIX}{bundle}'))
    if len(found) != 1:
        raise SystemExit(f'{bundle}: expected one original bundle, found {len(found)}')
    return found[0]


def layer_image(unity, layer: Layer):
    for obj in unity.load(str(bundle_path(layer.bundle))).objects:
        if obj.type.name != 'Texture2D':
            continue
        texture = obj.read()
        if texture.m_Name == layer.texture:
            return texture.image.convert('RGBA')
    raise SystemExit(f'{layer.bundle}: no texture named {layer.texture}')


def painting_image(unity, image_module, painting: Painting):
    left, top, right, bottom = painting.box
    cut = image_module.new('RGBA', (right - left, bottom - top))
    for layer in painting.layers:
        cut.alpha_composite(layer_image(unity, layer).crop(painting.box))
    return cut.convert('RGB').resize(painting.size, image_module.LANCZOS)


def build(out: Path, paintings: dict[str, Painting]) -> list[Path]:
    try:
        import UnityPy  # type: ignore
        from PIL import Image  # type: ignore
    except ImportError:
        raise SystemExit(f'this builder needs UnityPy; run {RUN_COMMAND}')
    out.mkdir(parents=True, exist_ok=True)
    written = []
    for name, painting in paintings.items():
        path = out / f'{name}{ART_SUFFIX}'
        painting_image(UnityPy, Image, painting).save(path, optimize=True)
        written.append(path)
    return written


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT)
    parser.add_argument('--expeditions', type=Path, default=DEFAULT_EXPEDITIONS)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    found = table_problems(PAINTINGS, expedition_art_names(args.expeditions)) + cache_problems(PAINTINGS)
    for problem in found:
        print(problem, file=sys.stderr)
    if found:
        return 1
    if args.check:
        print('expedition art: ok')
        return 0
    for path in build(args.out, PAINTINGS):
        print(path)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
