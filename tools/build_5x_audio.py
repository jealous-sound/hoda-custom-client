#!/usr/bin/env python3

from __future__ import annotations

import argparse
import shutil
import sys
import wave
from pathlib import Path

CLI_DESCRIPTION = (
    'Copy the gear sounds that 4.4.0 never had (equip, sell, slot unlock and Tome of Ascension) from an AssetRipper '
    'export of the 5.4.4 cache into extra/audio/5x/'
)
ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUT = ROOT / 'client-additional-data/extra/audio/5x'
AUDIO_DIR = 'AudioClip'
WAV_SUFFIX = '.wav'

CLIP_FRAMES = {
    'fx_cloth_rustle': 77737,
    'gui_sell_gear': 80210,
    'gui_fx_unlock_tome_slot': 242974,
    'gui_tome_use_ascend_shorter': 365506,
}


def wav_frames(path: Path) -> int:
    try:
        with wave.open(str(path), 'rb') as clip:
            return clip.getnframes()
    except (wave.Error, EOFError) as error:
        raise ValueError(f'{path.name}: not a WAV') from error


def source_of(export: Path, name: str) -> Path:
    path = export / AUDIO_DIR / f'{name}{WAV_SUFFIX}'
    if not path.is_file():
        raise ValueError(f'{name}: missing from {export / AUDIO_DIR}')
    expected = CLIP_FRAMES[name]
    found = wav_frames(path)
    if found != expected:
        raise ValueError(f'{name}: {found} frames, expected {expected}')
    return path


def bake(export: Path, out: Path) -> list[Path]:
    sources = [source_of(export, name) for name in CLIP_FRAMES]
    out.mkdir(parents=True, exist_ok=True)
    return [Path(shutil.copyfile(source, out / source.name)) for source in sources]


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('export', type=Path, help='the Assets folder of an AssetRipper export of the 5.4.4 cache')
    parser.add_argument('--out', type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    try:
        written = bake(args.export, args.out)
    except ValueError as error:
        print(f'build_5x_audio: {error}', file=sys.stderr)
        return 1
    print(f'{len(written)} sounds in {args.out}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
