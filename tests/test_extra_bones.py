from __future__ import annotations

import math
from pathlib import Path
import sys
import types
import unittest


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "client-additional-data" / "anim_tools"))

import extra_bones
from hoda_anim import Xform


HIPS, TAIL, TAIL_TIP = 0, 1, 2
HIPS_PATH, TAIL_PATH, TAIL_TIP_PATH, UNKNOWN_PATH = 11, 22, 33, 44
NODE_PATHS = [HIPS_PATH, TAIL_PATH, TAIL_TIP_PATH]
ANIMATOR_CLASS = 95
IDENTITY = (0.0, 0.0, 0.0, 1.0)
TAIL_LENGTH_IN_CENTIMETRES = 52.0
QUARTER_TURN = (0.0, 0.0, math.sqrt(0.5), math.sqrt(0.5))


def binding(path: int, attribute: int, class_id: int = extra_bones.TRANSFORM_CLASS) -> dict:
    return {"path": path, "attribute": attribute, "classID": class_id}


def clip(*bindings: dict) -> dict:
    return {"m_ClipBindingConstant": {"genericBindings": list(bindings)}}


def constant_curves(values: list[float]) -> types.SimpleNamespace:
    return types.SimpleNamespace(stream_curve_count=0, dense_curve_count=0, const=values)


def rig() -> types.SimpleNamespace:
    bone = Xform((-TAIL_LENGTH_IN_CENTIMETRES, 0.0, 0.0), IDENTITY, (1.0, 1.0, 1.0))
    return types.SimpleNamespace(default_local=[bone] * 3, node_name=["hips", "tail", "tail_tip"])


class TransformTracksTest(unittest.TestCase):
    def test_tail_curves_are_found_between_muscle_curves(self) -> None:
        tracks = extra_bones.transform_tracks(
            clip(
                binding(0, 7, ANIMATOR_CLASS),
                binding(TAIL_PATH, extra_bones.ROTATION),
                binding(0, 8, ANIMATOR_CLASS),
                binding(TAIL_TIP_PATH, extra_bones.POSITION),
            ),
            NODE_PATHS,
            set(),
        )
        self.assertEqual(list(tracks[TAIL][extra_bones.ROTATION]), [1, 2, 3, 4])
        self.assertEqual(list(tracks[TAIL_TIP][extra_bones.POSITION]), [6, 7, 8])

    def test_muscle_driven_and_unknown_bones_are_left_alone(self) -> None:
        tracks = extra_bones.transform_tracks(
            clip(
                binding(HIPS_PATH, extra_bones.ROTATION),
                binding(UNKNOWN_PATH, extra_bones.SCALE),
                binding(TAIL_PATH, extra_bones.ROTATION),
            ),
            NODE_PATHS,
            {HIPS},
        )
        self.assertEqual(set(tracks), {TAIL})
        self.assertEqual(list(tracks[TAIL][extra_bones.ROTATION]), [7, 8, 9, 10])


class PoseTest(unittest.TestCase):
    def test_tail_takes_the_clip_rotation_and_keeps_its_rest_offset(self) -> None:
        tracks = {TAIL: {extra_bones.ROTATION: range(0, 4)}}
        pose = extra_bones.pose_at(constant_curves(list(QUARTER_TURN)), tracks, rig(), 0.0)
        self.assertEqual(set(pose), {"tail"})
        for got, wanted in zip(pose["tail"].q, QUARTER_TURN):
            self.assertAlmostEqual(got, wanted)
        self.assertEqual(pose["tail"].t, (-TAIL_LENGTH_IN_CENTIMETRES, 0.0, 0.0))

    def test_offsets_in_metres_do_not_shrink_a_rig_in_centimetres(self) -> None:
        offsets_in_metres = [-TAIL_LENGTH_IN_CENTIMETRES / 100.0, 0.0, 0.0]
        tracks = {TAIL: {extra_bones.POSITION: range(0, 3)}}
        pose = extra_bones.pose_at(constant_curves(offsets_in_metres), tracks, rig(), 0.0)
        self.assertAlmostEqual(pose["tail"].t[0], -TAIL_LENGTH_IN_CENTIMETRES)

    def test_a_real_offset_change_survives_the_unit_conversion(self) -> None:
        self.assertEqual(extra_bones.clip_to_rig_units((0.113, 0.036, 0.0), (15.3, 1.4, 1.5)), 0.01)
        self.assertEqual(extra_bones.clip_to_rig_units((1.0, 0.0, 0.0), (1.4, 0.0, 0.0)), 1.0)
        self.assertEqual(extra_bones.clip_to_rig_units((0.0, 0.0, 0.0), (1.4, 0.0, 0.0)), 1.0)


if __name__ == "__main__":
    unittest.main()
