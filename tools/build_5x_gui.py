#!/usr/bin/env python3

from __future__ import annotations

import argparse
import hashlib
import shutil
import struct
import sys
from pathlib import Path
from typing import NamedTuple

CLI_DESCRIPTION = (
    'Copy the UI textures of the 5.4.4 cache that sit on a 4.4.0 twin of the same size or role (sharper copies of '
    'icons the 4.4.0 PVRTC cache blurs, the trophy squad badge, the gold Featured store frame, the Prestige Rune pack '
    'header and the selected, locked and tome states of the gear slots), and the ones 5.4.4 re-cut to their true '
    'aspect where 4.4.0 stretched the same art to a square, from an AssetRipper export into extra/gui/, with the '
    'original pictures of the store tiles, pack covers, item rarity tiles and Nexus events that 4.4.0 lacks and, given '
    '--apk, the startup picture of the 5.4.4 APK'
)
RUN_COMMAND = (
    'uv run --offline --with UnityPy --with pillow python tools/build_5x_gui.py <export>/Assets '
    '--apk client-additional-data/heroes-of-dragon-age-5-4-4.apk'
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
STORE_FOLDER = 'store'
NEXUS_FOLDER = 'nexus_events'
UNNAMED_PICTURE_DIR = 'AssetBundles'
FINGERPRINT_LENGTH = 16
STARTUP_PICTURE = 'Bg_DASplash'
STARTUP_PICTURE_SIZE = (1024, 576)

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
RECUT_TO_TRUE_ASPECT = {
    'bg_HUDbake': (1024, 128),
    'playerlevel_bar_empty': (256, 128),
    'tex.EnergyStaminaContainer': (512, 128),
    'Btn_homesquare': (256, 128),
    'Btn_homesquare_active': (256, 128),
    'Btn_homesquare_inactive': (256, 128),
    'codex_category': (256, 64),
    'codex_filter': (256, 64),
    'codex_filter_select': (256, 64),
    'ButtonMainQuest': (256, 128),
    'ButtonMainQuestActive': (256, 128),
    'Btn_TrainSmall': (256, 128),
    'Btn_TrainSmall_active': (256, 128),
    'Btn_RuneSmall': (256, 128),
    'Btn_RuneSmall_active': (256, 128),
    'Btn_SquadSmall': (256, 128),
    'Btn_SquadSmall_active': (256, 128),
    'ButtonBuy': (512, 128),
    'ButtonBuyActive': (512, 128),
    'Bg_Overlay': (1024, 512),
    'FrameInformation': (256, 128),
    'bg_unittray_squads': (256, 512),
    'tex.rowbonus_front_health': (512, 256),
    'bg_achievement': (512, 128),
    'Btn_Buy_active': (256, 64),
    'pve_node_progress_bar': (512, 128),
    'tabs_4b_unselected': (256, 64),
    'tabs_4b_selected': (256, 64),
    'tabs_featured_unselected': (128, 64),
    'tabs_featured_selected': (128, 64),
    'tab_spacer': (16, 64),
    'Btn_PvP_Short': (128, 64),
    'Btn_PvP_Short_Active': (128, 64),
    'Bg_Rank_Reward_Tiers': (512, 256),
    'Bg_Rank_Reward_Column': (128, 256),
    'event_reward_meter': (64, 256),
    'Bg_Exp_Background': (128, 16),
    'Bg_FrameCommon': (512, 128),
    'Bg_FrameUncommon': (512, 128),
    'Bg_FrameRare': (512, 128),
    'Bg_FrameEpic': (512, 128),
    'Bg_FrameLegendary': (512, 128),
    'tex.Bg_FrameMythic': (512, 128),
    'tex.battle_initiative_quick': (64, 128),
    'tex.battle_initiative_normal': (64, 128),
    'tex.battle_initiative_slow': (64, 128),
    'Bg_Reward_Brush': (256, 64),
    'pve_node_energycost': (256, 128),
    'bg_maptraybake2': (1024, 128),
    'pve_map': (512, 256),
    'quote_container': (256, 512),
    'cta_container': (512, 128),
    'ico_nodecomplete': (128, 256),
    'ico_nodecomplete_selected': (128, 256),
    'ico_nodeboss_locked': (128, 256),
    'ico_nodeboss_locked_selected': (128, 256),
    'ico_nodegrind': (128, 256),
    'ico_nodegrind_selected': (128, 256),
    'tex.FrameInfoTab': (256, 64),
    'NewsfeedAdSpaceFrame': (128, 64),
    'FrameQuestTickerTitleTone': (512, 64),
    'FortifyFlyText': (512, 128),
    'FrameStaticHeaderLg': (1024, 256),
    'BG_RewardsTagShort': (128, 64),
    'squad_slot_container': (512, 128),
    'MessagingBG': (256, 64),
    'Bg_InitiativeMessaging': (512, 128),
    'BG_PvPUpperLeftFlouish': (512, 128),
    'ftue_container': (1024, 256),
    'Bg_Battle_Results': (512, 128),
    'Bg_MasteryBase': (1024, 512),
    'Bg_MasteryInProgressHighlight': (256, 512),
    'Bg_MasteryHighlight': (256, 512),
    'Btn_Store_HalfSize': (128, 64),
    'Btn_Store_HalfSize_Active': (128, 64),
    'Btn_ResultsHeroesDefault2': (128, 64),
    'Btn_ResultsHeroesDefault2_active': (128, 64),
    'Btn_PVEDefault2': (128, 64),
    'Btn_PVEDefault2_active': (128, 64),
    'victory_defeat_inksmear': (512, 128),
    'bg_unittraybake': (256, 512),
    'MeterBaseConsume': (512, 64),
    'FrameStaticHeaderLgWidth': (1024, 256),
    'FrameFlyText': (512, 256),
    'IconCombine': (128, 64),
    'tex.bg_trainingcritstats': (256, 64),
    'Btn_Category_Default': (256, 64),
    'Btn_Category_Select': (256, 64),
    'Btn_PVEHUB': (128, 64),
    'Btn_PVEHUB_active': (128, 64),
    'Btn_PVPDefault2': (256, 128),
    'Btn_PVPDefault2_active': (256, 128),
    'health_power_speed': (512, 128),
    'faction_colors': (512, 256),
    'quick_normal_slow': (256, 64),
    'LB_frame_no_corners': (1024, 512),
    'toggle_on': (256, 128),
    'toggle_off': (256, 128),
    'FortifyStatsFrame': (512, 256),
    'FortifyStatsFrameHighlight': (512, 256),
    'GuideArrow': (128, 64),
    'PathLongDefault': (512, 128),
    'PathLongBrillFill': (512, 128),
    'PathMedDefault': (256, 128),
    'PathMedBrillFill': (256, 128),
    'PathShortDefault': (64, 128),
    'PathShortBrillFill': (64, 128),
    'PathOutputDefault': (128, 64),
    'PathOutputBrillFill': (128, 64),
    'FortifyStatsConfirm': (512, 256),
}
STORE_TILE_PICTURES = {
    'tex.StoreCategoryUNITS': (512, 512),
    'tex.StoreCategoryFEATURED': (512, 1024),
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
    **{name: (GUI_5X_FOLDER, size) for name, size in RECUT_TO_TRUE_ASPECT.items()},
    **{name: (GUI_5X_FOLDER, size) for name, size in STORE_TILE_PICTURES.items()},
    **{name: (GEAR_FOLDER, size) for name, size in GEAR_SLOT_STATES.items()},
}


class UnnamedPicture(NamedTuple):
    file: str
    fingerprint: str


GEAR_RARITY_TILES = {
    'tex.shadow_gear_common': UnnamedPicture('tex_178', 'af1decff56b65142'),
    'tex.shadow_gear_uncommon': UnnamedPicture('tex_181', '71be4531508f450a'),
    'tex.shadow_gear_rare': UnnamedPicture('tex_259', '5d72efa6aae8c798'),
    'tex.shadow_gear_epic': UnnamedPicture('tex_258', '4ec12c25f6c736dc'),
    'tex.shadow_gear_legendary': UnnamedPicture('tex_179', '0d57d2b4c2e77596'),
    'tex.shadow_gear_mythic': UnnamedPicture('tex_180', 'efc5f9285538b287'),
}
HERO_AND_RUNE_RARITY_TILES = {
    'tex.shadow_portrait_mythic': UnnamedPicture('tex_754', '1f8cb73a71a1f0a3'),
    'tex.shadow_portrait_mythic_borderless': UnnamedPicture('tex_1297', '08e83603e5d8a17f'),
    'tex.shadow_rune_mythic': UnnamedPicture('tex_910', '2544108236d2c398'),
    'tex.shadow_rune_prestige': UnnamedPicture('tex_911', 'f80ac0da371e485d'),
}
STORE_WALL_PICTURES = {
    'tex.StoreCategoryITEMS': UnnamedPicture('tex_422', '4d088550ec50679e'),
    'tex.StoreCategoryVAULT': UnnamedPicture('tex_90', '4c04ca099c6feca6'),
}
PACK_HEADERS = {
    'store_header_purple': UnnamedPicture('tex_514', 'b396add058035f11'),
}
PACK_COVERS = {
    'pack_mercenary': UnnamedPicture('tex_410', 'af2c0cc571a98948'),
    'pack_lyrium_vein': UnnamedPicture('tex_119', '03907ffaed36f204'),
    'pack_goat': UnnamedPicture('tex_435', '732589116c34acc0'),
    'pack_nug': UnnamedPicture('tex_418', '26e1e65676167444'),
    'pack_dragon': UnnamedPicture('tex_413', 'dd61bbf1d7e00d54'),
    'pack_romance': UnnamedPicture('tex_121', 'ff212af8d0414135'),
    'pack_wintersend': UnnamedPicture('tex_356', 'd02163924f45b23e'),
    'pack_harvest': UnnamedPicture('tex_118', 'a8fc68c4caba9ed2'),
    'pack_anniversary': UnnamedPicture('tex_89', 'bc94447485a82a3a'),
    'pack_library': UnnamedPicture('tex_352', 'ea250fe5879be042'),
    'pack_speed_kills': UnnamedPicture('tex_420', 'd09ebcb4a3115e09'),
    'pack_ancient_lore': UnnamedPicture('tex_436', 'fb27fe905b804bd7'),
    'pack_grab_bag': UnnamedPicture('tex_417', '6a0e1af3a573a4ba'),
    'pack_prestige_runes': UnnamedPicture('tex_266', 'cf9ae751dc981aeb'),
    'pack_peasant': UnnamedPicture('tex_264', '6bc348d8784076e0'),
    'pack_novice': UnnamedPicture('tex_354', '95c0d4fc682094b7'),
    'pack_journeyman': UnnamedPicture('tex_261', 'b6887610beec0df1'),
    'pack_masterwork': UnnamedPicture('tex_262', '2155ab4096cbccc2'),
    'pack_armory': UnnamedPicture('tex_263', '507d2ea6fe589fb0'),
}
NEXUS_EVENT_PICTURES = {
    'banished_plane': UnnamedPicture('tex_167', '61a93dd1da86a7ae'),
    'friday_multifaction': UnnamedPicture('tex_265', 'd06226f05193160f'),
    'nature_nexus': UnnamedPicture('tex_330', '826fb444b2a8ea2c'),
}
UNNAMED_PICTURES = {
    GUI_5X_FOLDER: {**HERO_AND_RUNE_RARITY_TILES, **STORE_WALL_PICTURES, **PACK_HEADERS},
    GEAR_FOLDER: GEAR_RARITY_TILES,
    STORE_FOLDER: PACK_COVERS,
    NEXUS_FOLDER: NEXUS_EVENT_PICTURES,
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
        raise ValueError(f'{name}: {found[0]}x{found[1]}, expected {expected[0]}x{expected[1]}')
    return path


def target_of(out: Path, name: str) -> Path:
    return out / TEXTURES[name][0] / f'{name}{PNG_SUFFIX}'


def unnamed_source_of(export: Path, name: str, picture: UnnamedPicture) -> Path:
    path = export / UNNAMED_PICTURE_DIR / f'{picture.file}{PNG_SUFFIX}'
    if not path.is_file():
        raise ValueError(f'{name}: {picture.file} is missing from {export / UNNAMED_PICTURE_DIR}')
    fingerprint = hashlib.sha256(path.read_bytes()).hexdigest()[:FINGERPRINT_LENGTH]
    if fingerprint != picture.fingerprint:
        raise ValueError(f'{name}: {picture.file} is another picture in this export ({fingerprint})')
    return path


def bake(export: Path, out: Path) -> list[Path]:
    sources = {target_of(out, name): source_of(export, name) for name in TEXTURES}
    for folder, pictures in UNNAMED_PICTURES.items():
        for name, picture in pictures.items():
            sources[out / folder / f'{name}{PNG_SUFFIX}'] = unnamed_source_of(export, name, picture)
    written = []
    for target, source in sources.items():
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        written.append(target)
    return written


def bake_startup_picture(apk: Path, out: Path) -> Path:
    try:
        import UnityPy
    except ImportError as error:
        raise ValueError(f'--apk needs UnityPy: {RUN_COMMAND}') from error
    for obj in UnityPy.load(str(apk)).objects:
        if obj.type.name != 'Texture2D' or obj.peek_name() != STARTUP_PICTURE:
            continue
        picture = obj.read().image
        if picture.size != STARTUP_PICTURE_SIZE:
            raise ValueError(f'{STARTUP_PICTURE}: {picture.size}, expected {STARTUP_PICTURE_SIZE}')
        target = out / GUI_5X_FOLDER / f'{STARTUP_PICTURE}{PNG_SUFFIX}'
        target.parent.mkdir(parents=True, exist_ok=True)
        picture.convert('RGB').save(target)
        return target
    raise ValueError(f'{STARTUP_PICTURE}: missing from {apk.name}')


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('export', type=Path, help='the Assets folder of an AssetRipper export of the 5.4.4 cache')
    parser.add_argument('--apk', type=Path, help='the 5.4.4 APK, for the startup picture')
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    try:
        written = bake(args.export, args.out)
        if args.apk:
            written.append(bake_startup_picture(args.apk, args.out))
    except ValueError as error:
        print(f'build_5x_gui: {error}', file=sys.stderr)
        return 1
    print(f'{len(written)} textures in {args.out}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
