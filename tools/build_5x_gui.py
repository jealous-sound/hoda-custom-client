#!/usr/bin/env python3

from __future__ import annotations

import argparse
import shutil
import struct
import sys
from pathlib import Path

CLI_DESCRIPTION = (
    'Copy the UI textures of the 5.4.4 cache that sit on a 4.4.0 twin of the same size or role (sharper copies of '
    'icons the 4.4.0 PVRTC cache blurs, the trophy squad badge, the gold Featured store frame, the Prestige Rune pack '
    'header and the selected, locked and tome states of the gear slots) from an AssetRipper export into extra/gui/'
)
ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUT = ROOT / 'client-additional-data/extra/gui'
TEXTURE_DIR = 'Texture2D'
PNG_SUFFIX = '.png'
PNG_SIGNATURE = b'\x89PNG\r\n\x1a\n'
PNG_HEADER = struct.Struct('>8sI4sII')
PNG_HEADER_CHUNK = b'IHDR'
GUI_5X_FOLDER = '5x'
GEAR_FOLDER = 'gear'

SHARPER_THAN_PVRTC = {
    'Button_HUD_Full_Store': (128, 128),
    'Button_HUD_Full_Store_active': (128, 128),
    'Button_HUD_Full_History': (128, 128),
    'Button_HUD_Full_History_active': (128, 128),
    'Button_HUD_Full_Heroes': (128, 128),
    'Button_HUD_Full_Heroes_active': (128, 128),
    'Button_HUD_Full_PVE': (128, 128),
    'Button_HUD_Full_PVE_active': (128, 128),
    'Button_HUD_Full_PVP': (128, 128),
    'Button_HUD_Full_PVP_active': (128, 128),
    'Button_HUD_Full_Maps': (128, 128),
    'Button_HUD_Full_Maps_active': (128, 128),
    'Ico_UnitDeployed': (64, 64),
    'tex.shadow_portrait_epic': (128, 128),
    'IconTimer': (64, 64),
    'toggle_squad_select': (128, 128),
    'tex.trophy': (128, 128),
    'tex.trophy_active': (128, 128),
    'star': (64, 64),
    'Bg_SingleLineSeparator': (256, 8),
    'tex.faction_lrgcreature_icon': (64, 64),
    'tex.faction_white_icon': (64, 64),
    'tex.IconGuilds_active': (128, 128),
    'Btn_GuildSettings_active': (128, 128),
    'Btn_Applications': (128, 128),
    'Btn_Applications_active': (128, 128),
    'Btn_Applications_disabled': (128, 128),
    'Btn_Leave': (128, 128),
    'Btn_Leave_active': (128, 128),
    'Btn_Leave_disabled': (128, 128),
    'Btn_ReportAbuse_active': (128, 128),
    'Coin_Warden': (128, 128),
    'Coin_Gold': (128, 128),
    'Coin_Silver': (128, 128),
    'Coin_Bronze_DNU': (128, 128),
    'ButtonShopQuarterSizeDefault': (128, 128),
    'ButtonShopQuarterSizeSelected': (128, 128),
    'tex.Ico_Health': (128, 128),
    'ico_fastforward_active': (128, 128),
    'ico_factionhits': (64, 64),
    'ico_survivors': (64, 64),
}
PLACED_ON_A_4_4_ROLE = {
    'multisquad_defensive_second_slot': (256, 256),
    'multisquad_defensive_second_slot_select': (256, 256),
    'FrameStoreCategory_Featured': (512, 1024),
    'tex.Store_HeaderBGPrestigeRune': (512, 128),
}
GEAR_SLOT_STATES = {
    'Gear_Slot_Add_Select': (512, 512),
    'tex.Ico_Gear_Slot_Selected': (256, 256),
    'tex.Ico_Gear_TomeofAscension_Selected': (256, 256),
    'Gear_Slot_Locked': (256, 256),
    'Gear_TomeofAscension_Locked': (256, 256),
    'Gear_TomeofAscension_Revealed': (256, 256),
}
TEXTURES = {
    **{name: (GUI_5X_FOLDER, size) for name, size in SHARPER_THAN_PVRTC.items()},
    **{name: (GUI_5X_FOLDER, size) for name, size in PLACED_ON_A_4_4_ROLE.items()},
    **{name: (GEAR_FOLDER, size) for name, size in GEAR_SLOT_STATES.items()},
}


def png_size(path: Path) -> tuple[int, int]:
    with path.open('rb') as file:
        header = file.read(PNG_HEADER.size)
    if len(header) < PNG_HEADER.size:
        raise ValueError(f'{path.name}: not a PNG')
    signature, _, chunk, width, height = PNG_HEADER.unpack(header)
    if signature != PNG_SIGNATURE or chunk != PNG_HEADER_CHUNK:
        raise ValueError(f'{path.name}: not a PNG')
    return width, height


def source_of(export: Path, name: str) -> Path:
    path = export / TEXTURE_DIR / f'{name}{PNG_SUFFIX}'
    if not path.is_file():
        raise ValueError(f'{name}: missing from {export / TEXTURE_DIR}')
    expected = TEXTURES[name][1]
    found = png_size(path)
    if found != expected:
        raise ValueError(f'{name}: {found[0]}x{found[1]}, the 4.4.0 twin is {expected[0]}x{expected[1]}')
    return path


def target_of(out: Path, name: str) -> Path:
    return out / TEXTURES[name][0] / f'{name}{PNG_SUFFIX}'


def bake(export: Path, out: Path) -> list[Path]:
    sources = {name: source_of(export, name) for name in TEXTURES}
    written = []
    for name, source in sources.items():
        target = target_of(out, name)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        written.append(target)
    return written


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('export', type=Path, help='the Assets folder of an AssetRipper export of the 5.4.4 cache')
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    try:
        written = bake(args.export, args.out)
    except ValueError as error:
        print(f'build_5x_gui: {error}', file=sys.stderr)
        return 1
    print(f'{len(written)} textures in {args.out}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
