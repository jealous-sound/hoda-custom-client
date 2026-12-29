from __future__ import annotations

import re
import sys
import tempfile
import unittest
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import build_5x_audio as audio

ASSETS = ROOT / 'source/assets.c'
SOUND_5X_REF = re.compile(r'SOUND_5X_DIR "([^"]+)\.wav"')


def write_clip(path: Path, frames: int) -> None:
    with wave.open(str(path), 'wb') as clip:
        clip.setnchannels(1)
        clip.setsampwidth(1)
        clip.setframerate(48000)
        clip.writeframes(bytes(frames))


def write_export(root: Path, clips: dict[str, int]) -> Path:
    folder = root / 'Assets' / audio.AUDIO_DIR
    folder.mkdir(parents=True)
    for name, frames in clips.items():
        write_clip(folder / f'{name}.wav', frames)
    return root / 'Assets'


class BakeTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.out = self.root / 'audio'

    def tearDown(self) -> None:
        self.temp.cleanup()

    def test_every_clip_is_copied_byte_for_byte(self) -> None:
        export = write_export(self.root, audio.CLIP_FRAMES)
        self.assertEqual(len(audio.bake(export, self.out)), len(audio.CLIP_FRAMES))
        for name in audio.CLIP_FRAMES:
            source = export / audio.AUDIO_DIR / f'{name}.wav'
            self.assertEqual((self.out / f'{name}.wav').read_bytes(), source.read_bytes())

    def test_a_clip_of_another_length_is_refused_before_anything_is_written(self) -> None:
        export = write_export(self.root, {**audio.CLIP_FRAMES, 'gui_sell_gear': 10})
        with self.assertRaisesRegex(ValueError, 'gui_sell_gear: 10 frames, expected 80210'):
            audio.bake(export, self.out)
        self.assertFalse(self.out.exists())

    def test_a_missing_clip_is_refused(self) -> None:
        clips = dict(audio.CLIP_FRAMES)
        del clips['fx_cloth_rustle']
        with self.assertRaisesRegex(ValueError, 'fx_cloth_rustle: missing'):
            audio.bake(write_export(self.root, clips), self.out)

    def test_a_file_that_is_not_a_wav_is_refused(self) -> None:
        export = write_export(self.root, audio.CLIP_FRAMES)
        (export / audio.AUDIO_DIR / 'gui_sell_gear.wav').write_bytes(b'not a wav')
        with self.assertRaisesRegex(ValueError, 'gui_sell_gear.wav: not a WAV'):
            audio.bake(export, self.out)


class ReferenceTest(unittest.TestCase):
    def test_the_sound_table_names_exactly_the_baked_clips(self) -> None:
        self.assertEqual(set(SOUND_5X_REF.findall(ASSETS.read_text())), set(audio.CLIP_FRAMES))


if __name__ == '__main__':
    unittest.main()
