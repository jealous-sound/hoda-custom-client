from __future__ import annotations

import re
from pathlib import Path


GAME_OBJECT = 1
TRANSFORM = 4
PARTICLE_SYSTEM = 198
PARTICLE_RENDERER = 199

BOX_SHAPE = 5
TWO_CURVES = 2
TWO_CONSTANTS = 3
BIRTH_SUB_EMITTER = 0
WORLD_SIMULATION_SPACE = 1
GRADIENT_KEYS = 8
ASSET_GUID = 'guid'
IDENTITY_ROTATION = (0.0, 0.0, 0.0, 1.0)

DOCUMENT = re.compile(r'--- !u!(\d+) &(-?\d+)[^\n]*\n(.*?)(?=\n--- !u!|\Z)', re.S)
ENTRY = re.compile(r'^([^:{}\[\]]+?):(?: (.*))?$')


def scalar(text: str):
    text = text.strip()
    if text.startswith('{'):
        inner = text[1:-1].strip()
        pairs = (pair.split(':', 1) for pair in inner.split(',')) if inner else ()
        entries = ((key.strip(), value.strip()) for key, value in pairs)
        return {key: value if key == ASSET_GUID else scalar(value) for key, value in entries}
    if text == '[]':
        return []
    for convert in (int, float):
        try:
            return convert(text)
        except ValueError:
            continue
    return text


def parse(text: str) -> dict:
    lines = [(len(line) - len(line.lstrip(' ')), line.strip()) for line in text.split('\n') if line.strip()]

    def sequence(at: int, indent: int):
        items = []
        while at < len(lines) and lines[at][0] == indent and lines[at][1].startswith('-'):
            rest = lines[at][1][2:]
            if ENTRY.match(rest) and not rest.startswith('{'):
                lines[at] = (indent + 2, rest)
                item, at = mapping(at, indent + 2)
            else:
                item, at = scalar(rest), at + 1
            items.append(item)
        return items, at

    def nested(at: int, indent: int):
        if at >= len(lines):
            return None, at
        deeper, content = lines[at]
        if content.startswith('- ') and deeper >= indent:
            return sequence(at, deeper)
        return mapping(at, deeper) if deeper > indent else (None, at)

    def mapping(at: int, indent: int):
        values = {}
        while at < len(lines) and lines[at][0] == indent and not lines[at][1].startswith('- '):
            key, value = ENTRY.match(lines[at][1]).groups()
            at += 1
            if value is None:
                values[key], at = nested(at, indent)
            else:
                values[key] = scalar(value)
        return values, at

    return mapping(0, lines[0][0])[0]


def documents(prefab: Path) -> dict[int, tuple[int, dict]]:
    objects = {}
    for match in DOCUMENT.finditer(prefab.read_text(errors='replace')):
        class_id = int(match.group(1))
        body = parse(match.group(3))
        objects[int(match.group(2))] = (class_id, next(iter(body.values())) or {})
    return objects


def vector(node: dict) -> tuple[float, ...]:
    return tuple(float(node[axis]) for axis in ('x', 'y', 'z', 'w') if axis in node)


def packed_rgba(color: dict) -> int:
    channels = (min(255, max(0, round(float(color[name]) * 255))) for name in ('r', 'g', 'b', 'a'))
    return sum(channel << (8 * index) for index, channel in enumerate(channels))


def packed_gradient(gradient: dict) -> dict:
    packed = {key: value for key, value in gradient.items() if not re.fullmatch(r'key\d', key)}
    packed.update({f'key{i}': {'rgba': packed_rgba(gradient[f'key{i}'])} for i in range(GRADIENT_KEYS)})
    return packed


def packed_colors(node: dict) -> dict:
    return {
        'minMaxState': node['minMaxState'],
        'minColor': {'rgba': packed_rgba(node['minColor'])},
        'maxColor': {'rgba': packed_rgba(node['maxColor'])},
        'minGradient': packed_gradient(node['minGradient']),
        'maxGradient': packed_gradient(node['maxGradient']),
    }


def scaled_curve(curve: dict, scale: float) -> dict:
    keys = [{**key, 'value': key['value'] * scale} for key in curve['m_Curve']]
    return {**curve, 'm_Curve': keys}


def flat_curve(value: float) -> dict:
    return {'m_Curve': [{'time': 0.0, 'value': value}, {'time': 1.0, 'value': value}]}


def single_scalar_range(node: dict) -> dict:
    high, low = float(node['scalar']), float(node['minScalar'])
    state = node['minMaxState']
    if state == TWO_CONSTANTS:
        if high == 0.0:
            high, low = low, high
        ratio = low / high if high else 0.0
        return {'scalar': high, 'minMaxState': state, 'maxCurve': flat_curve(1.0), 'minCurve': flat_curve(ratio)}
    if state == TWO_CURVES and high:
        return {**node, 'minCurve': scaled_curve(node['minCurve'], low / high)}
    return node


def emission(module: dict) -> dict:
    legacy = {
        'enabled': module['enabled'],
        'm_Type': 0,
        'rate': single_scalar_range(module['rateOverTime']),
        'm_BurstCount': module['m_BurstCount'],
    }
    for index, burst in enumerate(module['m_Bursts'] or []):
        legacy[f'time{index}'] = burst['time']
        legacy[f'cnt{index}'] = burst['countCurve']['scalar']
    return legacy


def shape(module: dict, box: tuple[float, float, float] | None) -> dict:
    size = box or (1.0, 1.0, 1.0)
    return {
        'enabled': module['enabled'],
        'type': module['type'],
        'angle': module['angle'],
        'radius': module['radius']['value'],
        'boxX': size[0],
        'boxY': size[1],
        'boxZ': size[2],
        'randomDirection': module['randomDirectionAmount'] > 0,
    }


def sub_emitters(module: dict) -> dict:
    births = [
        entry['emitter']['fileID']
        for entry in module.get('subEmitters') or []
        if entry['type'] == BIRTH_SUB_EMITTER and entry['emitter']['fileID']
    ]
    legacy = {'enabled': module['enabled']}
    for name, emitter in zip(('subEmitterBirth', 'subEmitterBirth1'), births):
        legacy[name] = {'m_PathID': emitter}
    return legacy


def legacy_particle_system(system: dict, box: tuple[float, float, float] | None = None) -> dict:
    initial = system['InitialModule']
    velocity = system['InheritVelocityModule']
    axes = ('x', 'y', 'z')
    return {
        'm_GameObject': {'m_PathID': system['m_GameObject']['fileID']},
        'lengthInSec': system['lengthInSec'],
        'startDelay': system['startDelay']['scalar'],
        'looping': system['looping'],
        'prewarm': system['prewarm'],
        'playOnAwake': system['playOnAwake'],
        'moveWithTransform': system['moveWithTransform'] != WORLD_SIMULATION_SPACE,
        'InitialModule': {
            'startLifetime': single_scalar_range(initial['startLifetime']),
            'startSpeed': single_scalar_range(initial['startSpeed']),
            'startSize': single_scalar_range(initial['startSize']),
            'startRotation': single_scalar_range(initial['startRotation']),
            'startColor': packed_colors(initial['startColor']),
            'gravityModifier': initial['gravityModifier']['scalar'],
            'maxNumParticles': initial['maxNumParticles'],
            'inheritVelocity': velocity['m_Curve']['scalar'] if velocity['enabled'] else 0.0,
        },
        'EmissionModule': emission(system['EmissionModule']),
        'ShapeModule': shape(system['ShapeModule'], box),
        'SubModule': sub_emitters(system['SubModule']),
        'ForceModule': {
            'enabled': system['ForceModule']['enabled'],
            **{axis: single_scalar_range(system['ForceModule'][axis]) for axis in axes},
        },
        'VelocityModule': {
            'enabled': system['VelocityModule']['enabled'],
            'inWorldSpace': system['VelocityModule']['inWorldSpace'],
            **{axis: single_scalar_range(system['VelocityModule'][axis]) for axis in axes},
        },
        'ClampVelocityModule': {
            'enabled': system['ClampVelocityModule']['enabled'],
            'dampen': system['ClampVelocityModule']['dampen'],
        },
        'SizeModule': {
            'enabled': system['SizeModule']['enabled'],
            'curve': single_scalar_range(system['SizeModule']['curve']),
        },
        'ColorModule': {
            'enabled': system['ColorModule']['enabled'],
            'gradient': packed_colors(system['ColorModule']['gradient']),
        },
        'RotationModule': {
            'enabled': system['RotationModule']['enabled'],
            'curve': single_scalar_range(system['RotationModule']['curve']),
        },
        'UVModule': {
            'enabled': system['UVModule']['enabled'],
            'tilesX': system['UVModule']['tilesX'],
            'tilesY': system['UVModule']['tilesY'],
            'animationType': system['UVModule']['animationType'],
            'cycles': system['UVModule']['cycles'],
            'frameOverTime': single_scalar_range(system['UVModule']['frameOverTime']),
        },
    }


def rotated(rotation: tuple[float, ...], point: tuple[float, ...]) -> tuple[float, float, float]:
    x, y, z, w = rotation
    vx, vy, vz = point
    tx, ty, tz = 2 * (y * vz - z * vy), 2 * (z * vx - x * vz), 2 * (x * vy - y * vx)
    return (vx + w * tx + y * tz - z * ty, vy + w * ty + z * tx - x * tz, vz + w * tz + x * ty - y * tx)


def multiplied(a: tuple[float, ...], b: tuple[float, ...]) -> tuple[float, float, float, float]:
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (
        aw * bx + ax * bw + ay * bz - az * by,
        aw * by - ax * bz + ay * bw + az * bx,
        aw * bz + ax * by - ay * bx + az * bw,
        aw * bw - ax * bx - ay * by - az * bz,
    )


def transforms_to_root(objects: dict[int, tuple[int, dict]], game_object: int) -> list[dict]:
    owners = {body['m_GameObject']['fileID']: key for key, (kind, body) in objects.items() if kind == TRANSFORM}
    chain = []
    key = owners.get(game_object)
    while key in objects:
        body = objects[key][1]
        chain.append(body)
        key = body['m_Father']['fileID']
    return chain[::-1]


def placement(chain: list[dict]) -> tuple[tuple[float, ...], tuple[float, ...], float]:
    position, rotation, scale = (0.0, 0.0, 0.0), IDENTITY_ROTATION, 1.0
    for depth, transform in enumerate(chain):
        if depth > 0:
            local = tuple(scale * value for value in vector(transform['m_LocalPosition']))
            position = tuple(a + b for a, b in zip(position, rotated(rotation, local)))
        rotation = multiplied(rotation, vector(transform['m_LocalRotation']))
        scale *= float(transform['m_LocalScale']['x'])
    return position, rotation, scale
