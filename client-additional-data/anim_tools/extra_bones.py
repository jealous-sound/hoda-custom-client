import math

from hoda_anim import Xform, qnorm

TRANSFORM_CLASS = 4
POSITION, ROTATION, SCALE = 1, 2, 3
CURVES_PER_ATTRIBUTE = {POSITION: 3, ROTATION: 4, SCALE: 3}
SHORTEST_BONE = 1e-6


def binding_class(binding):
    return binding.get('classID', binding.get('typeID'))


def transform_tracks(clip_json, node_ids, muscle_nodes):
    index_of = {path: index for index, path in enumerate(node_ids)}
    tracks, slot = {}, 0
    for binding in clip_json['m_ClipBindingConstant']['genericBindings']:
        if binding_class(binding) != TRANSFORM_CLASS:
            slot += 1
            continue
        width = CURVES_PER_ATTRIBUTE[binding['attribute']]
        node = index_of.get(binding['path'])
        if node is not None and node not in muscle_nodes:
            tracks.setdefault(node, {})[binding['attribute']] = range(slot, slot + width)
        slot += width
    return tracks


def curve_value(curves, slot, time):
    if slot < curves.stream_curve_count:
        return curves.stream_value(slot, time)
    slot -= curves.stream_curve_count
    if slot < curves.dense_curve_count:
        return curves.dense_value(slot, time)
    return curves.const[slot - curves.dense_curve_count]


def clip_to_rig_units(rest_offset, clip_offset):
    rest, clip = math.hypot(*rest_offset), math.hypot(*clip_offset)
    if rest < SHORTEST_BONE or clip < SHORTEST_BONE:
        return 1.0
    return 10.0 ** round(math.log10(rest / clip))


def pose_at(curves, tracks, avatar, time):
    pose = {}
    for node, track in tracks.items():
        rest = avatar.default_local[node]
        position, rotation = rest.t, rest.q
        if POSITION in track:
            first, now = (
                tuple(curve_value(curves, slot, moment) for slot in track[POSITION]) for moment in (0.0, time))
            unit = clip_to_rig_units(rest.t, first)
            position = tuple(value * unit for value in now)
        if ROTATION in track:
            rotation = qnorm(tuple(curve_value(curves, slot, time) for slot in track[ROTATION]))
        pose[avatar.node_name[node]] = Xform(position, rotation, rest.s)
    return pose
