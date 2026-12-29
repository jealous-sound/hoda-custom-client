from __future__ import annotations

import json
import re
import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import build_5x_gui as gui

ASSETS = ROOT / 'source/assets.c'
GEAR_VIEW = ROOT / 'source/gear_view.c'
LOADING_SCREEN = ROOT / 'source/loading_screen.c'
STORE_PACKS = ROOT / 'data/store_packs.json'
GUI_5X_REF = re.compile(r'GUI_5X_DIR "([^"]+)\.png"')
GUI_TABLE_ENTRY = re.compile(r'^\s*\[(GUI_\w+)\] = (.+),$', re.MULTILINE)
QUOTED = re.compile(r'"([^"]*)"')
GUI_4_4_TABLE = 'gui_paths'
GUI_5X_TABLE = 'gui_5x_paths'
REDRAWN_IN_5X = {'GUI_EVENT_CALLOUT'}
STORE_EXTRA_PREFIX = 'gui/5x/'
TRUE_COLOUR_WITH_ALPHA = 6


def png_bytes(width: int, height: int) -> bytes:
    header = struct.pack('>IIBBBBB', width, height, 8, TRUE_COLOUR_WITH_ALPHA, 0, 0, 0)
    chunk = b'IHDR' + header
    return gui.PNG_SIGNATURE + struct.pack('>I', len(header)) + chunk + struct.pack('>I', zlib.crc32(chunk))


def write_export(root: Path, sizes: dict[str, tuple[int, int]]) -> Path:
    folder = root / 'Assets' / gui.TEXTURE_DIR
    folder.mkdir(parents=True)
    for name, (width, height) in sizes.items():
        (folder / f'{name}.png').write_bytes(png_bytes(width, height))
    return root / 'Assets'


def pinned_sizes() -> dict[str, tuple[int, int]]:
    return {name: size for name, (_, size) in gui.TEXTURES.items()}


def gui_table(name: str) -> dict[str, str]:
    source = ASSETS.read_text()
    start = source.index(f'static const char *const {name}[GUI_COUNT] = {{')
    body = source[start:source.index('\n};', start)]
    return {gui_id: QUOTED.findall(value)[-1] for gui_id, value in GUI_TABLE_ENTRY.findall(body)}


def texture_name(ref: str) -> str:
    return ref.rpartition('/')[2].removeprefix('cache:').removeprefix('apk:').removesuffix('.png')


class BakeTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.out = self.root / 'gui'

    def tearDown(self) -> None:
        self.temp.cleanup()

    def test_every_texture_is_copied_byte_for_byte_into_its_folder(self) -> None:
        export = write_export(self.root, pinned_sizes())
        written = gui.bake(export, self.out)
        self.assertEqual(len(written), len(gui.TEXTURES))
        for name, (folder, _) in gui.TEXTURES.items():
            target = self.out / folder / f'{name}.png'
            self.assertEqual(target.read_bytes(), (export / gui.TEXTURE_DIR / f'{name}.png').read_bytes())

    def test_gear_states_land_beside_the_other_gear_art(self) -> None:
        gui.bake(write_export(self.root, pinned_sizes()), self.out)
        for name in gui.GEAR_SLOT_STATES:
            self.assertTrue((self.out / gui.GEAR_FOLDER / f'{name}.png').is_file())

    def test_a_texture_whose_size_differs_from_its_twin_is_refused(self) -> None:
        sizes = pinned_sizes()
        sizes['IconTimer'] = (32, 32)
        export = write_export(self.root, sizes)
        with self.assertRaisesRegex(ValueError, 'IconTimer: 32x32, expected 64x64'):
            gui.bake(export, self.out)
        self.assertFalse(self.out.exists())

    def test_a_recut_texture_still_at_its_4_4_square_size_is_refused(self) -> None:
        sizes = pinned_sizes()
        sizes['ButtonBuy'] = (512, 512)
        with self.assertRaisesRegex(ValueError, 'ButtonBuy: 512x512, expected 512x128'):
            gui.bake(write_export(self.root, sizes), self.out)

    def test_recut_textures_land_with_the_other_5x_art(self) -> None:
        gui.bake(write_export(self.root, pinned_sizes()), self.out)
        for name in gui.RECUT_TO_TRUE_ASPECT:
            self.assertTrue((self.out / gui.GUI_5X_FOLDER / f'{name}.png').is_file())

    def test_every_recut_texture_is_pinned_at_a_true_non_square_aspect(self) -> None:
        for name, (width, height) in gui.RECUT_TO_TRUE_ASPECT.items():
            self.assertNotEqual(width, height, name)

    def test_a_missing_texture_is_refused(self) -> None:
        sizes = pinned_sizes()
        del sizes['Gear_Slot_Locked']
        with self.assertRaisesRegex(ValueError, 'Gear_Slot_Locked: missing'):
            gui.bake(write_export(self.root, sizes), self.out)

    def test_a_file_that_is_not_a_png_is_refused(self) -> None:
        export = write_export(self.root, pinned_sizes())
        (export / gui.TEXTURE_DIR / 'star.png').write_bytes(b'not a png at all, just text bytes')
        with self.assertRaisesRegex(ValueError, 'star.png: not a PNG'):
            gui.bake(export, self.out)


class ReferenceTest(unittest.TestCase):
    def test_the_gui_table_and_the_store_name_exactly_the_baked_5x_textures(self) -> None:
        drawn = set(GUI_5X_REF.findall(ASSETS.read_text()))
        packs = json.loads(STORE_PACKS.read_text())['packs']
        headers = {pack['header_art'].removeprefix(STORE_EXTRA_PREFIX).removesuffix('.png')
                   for pack in packs if 'header_art' in pack}
        baked = {name for name, (folder, _) in gui.TEXTURES.items() if folder == gui.GUI_5X_FOLDER}
        self.assertEqual(drawn | headers, baked)

    def test_every_recut_texture_replaces_the_4_4_texture_of_the_same_name(self) -> None:
        old = gui_table(GUI_4_4_TABLE)
        recut = {gui_id: texture_name(ref) for gui_id, ref in gui_table(GUI_5X_TABLE).items()
                 if texture_name(ref) in gui.RECUT_TO_TRUE_ASPECT}
        self.assertEqual(set(recut.values()), set(gui.RECUT_TO_TRUE_ASPECT))
        for gui_id, name in recut.items():
            self.assertEqual(texture_name(old[gui_id]), name, gui_id)

    def test_the_store_tiles_draw_their_original_pictures(self) -> None:
        tiles = gui_table(GUI_5X_TABLE)
        drawn = {texture_name(tiles[gui_id]) for gui_id in ('GUI_STORE_CATEGORY_HEROES', 'GUI_STORE_CATEGORY_FEATURED')}
        self.assertEqual(drawn, set(gui.STORE_TILE_PICTURES))

    def test_the_loading_screen_draws_the_baked_startup_picture(self) -> None:
        self.assertEqual(GUI_5X_REF.findall(LOADING_SCREEN.read_text()), [gui.STARTUP_PICTURE])

    def test_art_that_5x_redrew_keeps_its_4_4_texture(self) -> None:
        self.assertFalse(REDRAWN_IN_5X & set(gui_table(GUI_5X_TABLE)))

    def test_gear_view_draws_every_gear_state(self) -> None:
        source = GEAR_VIEW.read_text()
        for name in gui.GEAR_SLOT_STATES:
            self.assertIn(f'"{name}"', source)


if __name__ == '__main__':
    unittest.main()
