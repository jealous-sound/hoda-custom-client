#!/usr/bin/env python3

from __future__ import annotations

import argparse
import json
import math
import re
import struct
import sys
from collections import Counter
from dataclasses import dataclass
from pathlib import Path

import build_campaign_node_layout as node_layout
import build_campaign_scenes as campaign
import map_particles as particles
import map_prefab as prefab
import original_cache

CLI_DESCRIPTION = (
    'Build data/battle_arenas.json, the weighted pool battles draw their arena from, and one '
    'data/battle_scenes/<arena>.json per arena with its mesh draws, lightmaps, wind meshes, particle emitters and '
    'ambience, from the original 4.4.0 environment prefabs'
)
ROOT = Path(__file__).resolve().parents[1]
ENVIRONMENT_TABLE = ROOT / 'client-additional-data' / 'data_tables' / 'battle_environments.json'
NEXUS_MAPS = ROOT / 'data' / 'nexus_maps.json'
ARENAS_OUTPUT = ROOT / 'data' / 'battle_arenas.json'
SCENES_DIR = ROOT / 'data' / 'battle_scenes'
RUN_COMMAND = 'uv run --offline --with UnityPy python tools/build_battle_scenes.py'
SCENE_VERSION = 1
ENVIRONMENT_PREFIX = 'env.'
DEFAULT_ARENA = 'bg_plains_01_pre'
ARENAS_WITHOUT_SERVER_WEIGHT = (
    'bg_anvilvoid_01_pre',
    'bg_blackmarsh_ruins_pre',
    'bg_blightcity_arena_01_pre',
    'bg_bmcity_01_pre',
    'bg_drakesfall_01_pre',
    'bg_ortanthaig_01_pre',
    'bg_orzammarproving_01_pre',
)
TABLE_NAME = 'f1'
TABLE_WEIGHT = 'f2'
SCENE_AMBIENT = 0.2
UNITY_LIGHT_GAIN = 2.0
UNLIGHTMAPPED_DIFFUSE_LIGHT = UNITY_LIGHT_GAIN * SCENE_AMBIENT
FULL_LIGHT = 1.0
NO_LIGHTMAP = 255
QUEUE_GEOMETRY = 2000
QUEUE_ALPHA_TEST = 2450
QUEUE_TRANSPARENT = 3000
QUEUE_TRANSPARENT_EARLY = QUEUE_TRANSPARENT - 20
DEFAULT_RENDER_QUEUE = -1
IDENTITY_ST = (1.0, 1.0, 0.0, 0.0)
FIRST_UV_CHANNEL = 0
LIGHTMAP_FOOTPRINT_RESOLUTION = 256
LIGHTMAP_CHART_COLLISION_TEXELS = 256
LIGHTMAP_CHANNEL_SWITCH_GAIN = 4
UNWRAP_OVERLAP_LIMIT = 1.25
TEXEL_CENTRE = 0.5
BITS_PER_BYTE = 8
WHITE = (1.0, 1.0, 1.0, 1.0)
LIGHTMAP_INDICES_SCRIPT = 'EnvironmentLightmapIndices'
ENVIRONMENT_DATA_SCRIPT = 'BattleEnvironmentData'
TEXTURE_SCROLL_SCRIPT = 'VFXTextureScrollController'
COMBAT_GRID_NODE = 'CombatGrid'
AMBIENCE_BUNDLE = 'shared_audiocontainer'
DEFAULT_TEXTURE_PREFIX = 'default:'
UNITY_UNNAMED_TEXTURE_DEFAULT = 'gray'
POINTER = struct.Struct('<ii')
INT = struct.Struct('<i')
FLOAT = struct.Struct('<f')
ALIGNMENT = 4

LIT = 'lit'
SELF_ILLUMINATED = 'self_illuminated'
SPLAT_RGB = 'splat_rgb'
SPLAT_MASK = 'splat_mask'
NORMAL_BLEND = 'normal_blend'
VERTEX_COLOR = 'vertex_color'
SCROLL_ALPHA = 'scroll_alpha'
SCROLL_MASK = 'scroll_mask'
WIND = 'wind'

DIFFUSE_LIGHTING = 'diffuse'
LIGHTMAP_LIGHTING = 'lightmap'
BOOSTED_LIGHTING = 'boosted'
UNLIT = 'unlit'


@dataclass(frozen=True)
class ShaderRule:
    program: str
    blend: str
    queue: int
    depth_write: bool
    lighting: str
    textures: tuple[str, ...] = (prefab.MAIN_TEXTURE,)
    color: str | None = None
    color_gain: float = 1.0
    params: tuple[tuple[str, float], ...] = ()
    uses_texture_st: bool = True
    vertex_color: bool = False


def opaque(program, lighting, **options):
    return ShaderRule(program, prefab.OPAQUE, QUEUE_GEOMETRY, True, lighting, **options)


def cutout(lighting, **options):
    return ShaderRule(LIT, prefab.CUTOUT, QUEUE_ALPHA_TEST, True, lighting, **options)


def blended(program, blend, lighting, **options):
    return ShaderRule(program, blend, QUEUE_TRANSPARENT, False, lighting, **options)


SHADERS = {
    'Diffuse': opaque(LIT, DIFFUSE_LIGHTING, color='_Color'),
    'Mobile/Diffuse': opaque(LIT, DIFFUSE_LIGHTING),
    'Self-Illumin/Diffuse': opaque(
        SELF_ILLUMINATED, DIFFUSE_LIGHTING, textures=(prefab.MAIN_TEXTURE, '_Illum'), color='_Color'
    ),
    'Mobile/Unlit (Supports Lightmap)': opaque(LIT, LIGHTMAP_LIGHTING),
    'Unlit/Texture': opaque(LIT, UNLIT),
    'Transparent/Cutout/Diffuse': cutout(DIFFUSE_LIGHTING, color='_Color'),
    'Transparent/Cutout/VertexLit': cutout(DIFFUSE_LIGHTING, color='_Color'),
    'Unlit/Transparent Cutout': cutout(UNLIT),
    'Transparent/Diffuse': blended(LIT, prefab.ALPHA, DIFFUSE_LIGHTING, color='_Color'),
    'Transparent/VertexLit': blended(LIT, prefab.ALPHA, DIFFUSE_LIGHTING, color='_Color'),
    'Unlit/Transparent': blended(LIT, prefab.ALPHA, UNLIT),
    'EA/LightMap/Unlit_Transparent_Boost': ShaderRule(
        LIT, prefab.ALPHA, QUEUE_TRANSPARENT_EARLY, True, BOOSTED_LIGHTING, color='_Color', vertex_color=True
    ),
    'Diffuse_Mixers/diffuse_mixer_big': opaque(
        SPLAT_RGB,
        DIFFUSE_LIGHTING,
        textures=('_Base_texture', '_Detail_tex_Red', '_Mask', '_Detail_tex_Green', '_Detail_tex_Blue'),
        color='_TintColor',
        params=(('_Brightness', 1.0),),
    ),
    'Diffuse_Mixers/diffuse_mixer_msk_ctrl': opaque(
        SPLAT_MASK,
        DIFFUSE_LIGHTING,
        textures=('_Diffuse_1', '_Diffuse_2', '_Mask'),
        color='_TintColor',
        params=(('_brightness', 1.0), ('_mask_brightness', 0.0), ('_mask_contrast', 1.0)),
    ),
    'EA/world_normal_blender': opaque(
        NORMAL_BLEND,
        DIFFUSE_LIGHTING,
        textures=('_Base_Diffuse', '_Diffuse_1', '_Base_Normal'),
        params=(('_blend_ratio', -0.97), ('_blend_hardness', 1.677), ('_baseTex_mult', 5.655)),
    ),
    'EA/Mobile/Particles/Additive Color': blended(
        VERTEX_COLOR, prefab.ADDITIVE, UNLIT, color='_TintColor', color_gain=particles.DOUBLED_TINT
    ),
    'Particles/Additive': blended(
        VERTEX_COLOR, prefab.ADDITIVE, UNLIT, color='_TintColor', color_gain=particles.DOUBLED_TINT
    ),
    'Particles/Alpha Blended': blended(
        VERTEX_COLOR, prefab.ALPHA, UNLIT, color='_TintColor', color_gain=particles.DOUBLED_TINT
    ),
    'Mobile/Particles/Additive': blended(VERTEX_COLOR, prefab.ADDITIVE, UNLIT),
    'Mobile/Particles/Alpha Blended': blended(VERTEX_COLOR, prefab.ALPHA, UNLIT),
    'SF/Vert Alpha Scrolling (Supports Lightmap)': blended(
        SCROLL_ALPHA,
        prefab.ALPHA,
        LIGHTMAP_LIGHTING,
        color='_DiffuseTint',
        params=(('_DiffuseBoost', 0.0), ('_USpeed', 0.0), ('_VSpeed', 0.0)),
        uses_texture_st=False,
    ),
    'SF/Scrolling Additive Mask': opaque(
        SCROLL_MASK,
        UNLIT,
        textures=(prefab.MAIN_TEXTURE, '_ScrollTexMask', '_ScrollTex'),
        params=(('_AdditivePower', 1.0), ('_ScrollTexContrast', 1.0), ('_USpeed', 0.0), ('_VSpeed', 0.0)),
        uses_texture_st=False,
    ),
    campaign.WIND_SHADER: blended(WIND, prefab.ALPHA, UNLIT),
}


class RawFields:
    def __init__(self, data: bytes):
        self.data = data
        self.pos = 0

    def integer(self) -> int:
        (value,) = INT.unpack_from(self.data, self.pos)
        self.pos += INT.size
        return value

    def number(self) -> float:
        (value,) = FLOAT.unpack_from(self.data, self.pos)
        self.pos += FLOAT.size
        return value

    def flag(self) -> bool:
        value = self.data[self.pos] != 0
        self.pos += ALIGNMENT
        return value

    def pointer(self) -> dict:
        file_id, path_id = POINTER.unpack_from(self.data, self.pos)
        self.pos += POINTER.size
        return {'m_FileID': file_id, 'm_PathID': path_id}

    def text(self) -> str:
        length = self.integer()
        value = self.data[self.pos : self.pos + length].decode('utf-8')
        self.pos += (length + ALIGNMENT - 1) // ALIGNMENT * ALIGNMENT
        return value

    def pointers(self) -> list[dict]:
        return [self.pointer() for _ in range(self.integer())]

    def integers(self) -> list[int]:
        return [self.integer() for _ in range(self.integer())]


@dataclass
class Behaviour:
    script: str
    game_object: int
    owner: object
    fields: RawFields


def behaviour(bundles, obj) -> Behaviour:
    fields = RawFields(obj.get_raw_data())
    game_object = fields.pointer()['m_PathID']
    fields.flag()
    script_obj, _ = bundles.resolve(obj, fields.pointer())
    fields.text()
    script = script_obj.read_typetree()['m_ClassName'] if script_obj is not None else ''
    return Behaviour(script, game_object, obj, fields)


@dataclass
class LightmapLayout:
    draws: list
    lightmap: str
    packed: bool
    footprints: tuple[int, ...]
    unwraps: tuple[bool, ...]
    channel: int


def texels_inside(corners, resolution=LIGHTMAP_FOOTPRINT_RESOLUTION) -> list[int]:
    (ax, ay), (bx, by), (cx, cy) = corners
    winding = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
    if winding == 0:
        return []
    first_x = max(0, math.ceil(min(ax, bx, cx) - TEXEL_CENTRE))
    last_x = min(resolution - 1, math.floor(max(ax, bx, cx) - TEXEL_CENTRE))
    first_y = max(0, math.ceil(min(ay, by, cy) - TEXEL_CENTRE))
    last_y = min(resolution - 1, math.floor(max(ay, by, cy) - TEXEL_CENTRE))
    inside = []
    for y in range(first_y, last_y + 1):
        py = y + TEXEL_CENTRE
        for x in range(first_x, last_x + 1):
            px = x + TEXEL_CENTRE
            edges = (
                (bx - px) * (cy - py) - (cx - px) * (by - py),
                (cx - px) * (ay - py) - (ax - px) * (cy - py),
                (ax - px) * (by - py) - (bx - px) * (ay - py),
            )
            if all(edge * winding >= 0 for edge in edges):
                inside.append(y * resolution + x)
    return inside


def footprint_texels(uvs, triangles, st, resolution=LIGHTMAP_FOOTPRINT_RESOLUTION) -> list[int]:
    texels = []
    for triangle in triangles:
        corners = [
            ((uvs[i][0] * st[0] + st[2]) * resolution, (uvs[i][1] * st[1] + st[3]) * resolution) for i in triangle
        ]
        texels.extend(texels_inside(corners, resolution))
    return texels


def footprint_bits(texels, resolution=LIGHTMAP_FOOTPRINT_RESOLUTION) -> int:
    bits = bytearray(-(-resolution * resolution // BITS_PER_BYTE))
    for texel in texels:
        bits[texel // BITS_PER_BYTE] |= 1 << (texel % BITS_PER_BYTE)
    return int.from_bytes(bits, 'little')


def lightmap_layout(draws, lightmap, st, uv_channels, triangles) -> LightmapLayout:
    texels = [footprint_texels(uvs, triangles, st) for uvs in uv_channels]
    return LightmapLayout(
        draws=draws,
        lightmap=lightmap,
        packed=tuple(st) != IDENTITY_ST,
        footprints=tuple(footprint_bits(channel) for channel in texels),
        unwraps=tuple(len(channel) <= UNWRAP_OVERLAP_LIMIT * len(set(channel)) for channel in texels),
        channel=len(uv_channels) - 1,
    )


def settle_lightmap_channels(layouts: list[LightmapLayout]) -> None:
    packed = [layout for layout in layouts if layout.packed]
    switched = True
    while switched:
        switched = False
        for layout in sorted(packed, key=lambda candidate: -candidate.footprints[candidate.channel].bit_count()):
            if layout.channel == FIRST_UV_CHANNEL or not layout.unwraps[FIRST_UV_CHANNEL]:
                continue
            others = 0
            for other in packed:
                if other is not layout and other.lightmap == layout.lightmap:
                    others |= other.footprints[other.channel]
            sampled = (layout.footprints[layout.channel] & others).bit_count()
            first = (layout.footprints[FIRST_UV_CHANNEL] & others).bit_count()
            if sampled >= LIGHTMAP_CHART_COLLISION_TEXELS and first * LIGHTMAP_CHANNEL_SWITCH_GAIN <= sampled:
                layout.channel = FIRST_UV_CHANNEL
                switched = True


def resource_ref(bundles, owner, pointer, class_id) -> str:
    obj, bundle = bundles.resolve(owner, pointer)
    if obj is None:
        raise SystemExit(f'{bundles.prefab}: unresolved {pointer}')
    ref = f'{original_cache.CACHE_REF_PREFIX}{bundle}/{obj.read_typetree()["m_Name"]}'
    if not original_cache.resolves(ref, class_id):
        raise SystemExit(f'{bundles.prefab}: {ref} is not in the original cache')
    return ref


def texture_st(material_obj, slot):
    for key, value in material_obj.read_typetree()['m_SavedProperties']['m_TexEnvs']:
        if key['name'] == slot:
            return (value['m_Scale']['x'], value['m_Scale']['y'], value['m_Offset']['x'], value['m_Offset']['y'])
    return IDENTITY_ST


def shader_rule(bundles, material_obj, path) -> ShaderRule:
    shader = bundles.shader(material_obj)
    if shader not in SHADERS:
        raise SystemExit(f'{bundles.prefab}: no arena rule for shader {shader} on {path}')
    return SHADERS[shader]


def render_queue(material_obj, rule) -> int:
    custom = material_obj.read_typetree().get('m_CustomRenderQueue', DEFAULT_RENDER_QUEUE)
    return custom if custom != DEFAULT_RENDER_QUEUE else rule.queue


class ArenaScene(particles.ParticleScene):
    def __init__(self, bundles, mesh_handler):
        super().__init__(bundles, mesh_handler)
        self.behaviours = [
            behaviour(bundles, obj) for obj in bundles.local.values() if obj.type.name == 'MonoBehaviour'
        ]
        self.meshes = []
        self.mesh_index = {}
        self.mesh_layouts = {}
        self.lightmap_layouts = []

    def live_root(self):
        roots = [
            transform_id
            for transform_id, transform in self.transforms.items()
            if transform['m_Father']['m_PathID'] == 0
            and self.name(transform_id) == f'{ENVIRONMENT_PREFIX}{self.bundles.prefab}'
        ]
        if len(roots) != 1:
            raise SystemExit(f'{self.bundles.prefab}: expected one {ENVIRONMENT_PREFIX} root, found {len(roots)}')
        return roots[0]

    def scripts(self, script):
        return [entry for entry in self.behaviours if entry.script == script]

    def lightmaps(self):
        found = {}
        for entry in self.scripts(LIGHTMAP_INDICES_SCRIPT):
            textures = entry.fields.pointers()
            indices = entry.fields.integers()
            for pointer, index in zip(textures, indices):
                if pointer['m_PathID'] == 0:
                    continue
                found[index] = resource_ref(self.bundles, entry.owner, pointer, original_cache.TEXTURE_2D)
        return found

    def ambience(self):
        for entry in self.scripts(ENVIRONMENT_DATA_SCRIPT):
            pointer = entry.fields.pointer()
            if pointer['m_PathID']:
                return resource_ref(self.bundles, entry.owner, pointer, original_cache.AUDIO_CLIP)
        return None

    def texture_scrolls(self):
        scrolls = {}
        for entry in self.scripts(TEXTURE_SCROLL_SCRIPT):
            fields = entry.fields
            scroll_x, scroll_y = fields.flag(), fields.flag()
            speed_x, speed_y = fields.number(), fields.number()
            material_name, texture_name = fields.text(), fields.text()
            if texture_name != prefab.MAIN_TEXTURE:
                continue
            speed = (speed_x if scroll_x else 0.0, speed_y if scroll_y else 0.0)
            scrolls[entry.game_object] = (material_name, speed)
        return scrolls

    def mesh_slot(self, mesh_obj, bundle):
        key = (bundle, mesh_obj.path_id)
        if key not in self.mesh_index:
            self.mesh_index[key] = len(self.meshes)
            self.meshes.append({'bundle': bundle, 'path_id': mesh_obj.path_id})
        return self.mesh_index[key]

    def build(self):
        root = self.live_root()
        transform = self.transforms[root]
        placed_root = prefab.trs(
            (0.0, 0.0, 0.0), prefab.xyzw(transform['m_LocalRotation']), prefab.xyz(transform['m_LocalScale'])
        )
        lightmaps = self.lightmaps()
        scrolls = self.texture_scrolls()
        draws, emitters = [], []

        def visit(transform_id, matrix, path, active):
            if not active or COMBAT_GRID_NODE in path.split('/'):
                return
            game_object_id = self.transforms[transform_id]['m_GameObject']['m_PathID']
            components = self.components(self.game_object(transform_id))
            if 'MeshRenderer' in components and 'MeshFilter' in components:
                draws.extend(
                    self.mesh_draws(transform_id, matrix, path, components, lightmaps, scrolls.get(game_object_id))
                )
            emitters.extend(self.emitters(transform_id, matrix, path, components))

        self.walk(root, placed_root, '', True, visit)
        settle_lightmap_channels(self.lightmap_layouts)
        for layout in self.lightmap_layouts:
            if layout.channel == FIRST_UV_CHANNEL and len(layout.footprints) > 1:
                for draw in layout.draws:
                    draw['lightmap_uv'] = FIRST_UV_CHANNEL
        scene = {'version': SCENE_VERSION, 'arena': self.bundles.prefab, 'meshes': self.meshes, 'draws': draws}
        ambience = self.ambience()
        if ambience:
            scene['ambience'] = ambience
        scene['emitters'] = emitters
        return scene

    def mesh_draws(self, transform_id, matrix, path, components, lightmaps, scroll):
        renderer_obj = components['MeshRenderer']
        renderer = renderer_obj.read_typetree()
        if not renderer.get('m_Enabled', True):
            return []
        filter_obj = components['MeshFilter']
        mesh_obj, bundle = self.bundles.resolve(filter_obj, filter_obj.read_typetree()['m_Mesh'])
        if mesh_obj is None or not isinstance(bundle, str):
            return []
        submeshes = len(mesh_obj.read_typetree()['m_SubMeshes'])
        lightmap = lightmaps.get(renderer['m_LightmapIndex']) if renderer['m_LightmapIndex'] != NO_LIGHTMAP else None
        lightmap_st = prefab.xyzw(renderer['m_LightmapTilingOffset'])
        draws = []
        for submesh, pointer in enumerate(renderer['m_Materials'][:submeshes]):
            material_obj, _ = self.bundles.resolve(renderer_obj, pointer)
            if material_obj is None:
                continue
            rule = shader_rule(self.bundles, material_obj, path)
            draw = {'name': path, 'mesh': self.mesh_slot(mesh_obj, bundle), 'submesh': submesh}
            draw.update(self.placement_of(transform_id, matrix, rule, material_obj))
            draw.update(self.material_entry(material_obj, rule, path))
            draw.update(lighting_entry(material_obj, rule, lightmap, lightmap_st))
            material_name = material_obj.read_typetree()['m_Name']
            if scroll and scroll[0] in material_name:
                draw['scroll'] = prefab.rounded(scroll[1])
            draws.append(draw)
        lightmapped = [draw for draw in draws if 'lightmap' in draw]
        if lightmapped:
            uv_channels, triangles = self.mesh_layout(mesh_obj, bundle)
            drawn = [triangle for draw in lightmapped for triangle in triangles[draw['submesh']]]
            self.lightmap_layouts.append(lightmap_layout(lightmapped, lightmap, lightmap_st, uv_channels, drawn))
        return draws

    def mesh_layout(self, mesh_obj, bundle):
        key = (bundle, mesh_obj.path_id)
        if key not in self.mesh_layouts:
            handler = self.mesh_handler(mesh_obj.read())
            handler.process()
            uv_channels = [channel for channel in (handler.m_UV0, handler.m_UV1) if channel]
            self.mesh_layouts[key] = (uv_channels, handler.get_triangles())
        return self.mesh_layouts[key]

    def placement_of(self, transform_id, matrix, rule, material_obj):
        if rule.program != WIND:
            return {'matrix': prefab.column_major(prefab.mat_mul(prefab.FLIP_Z, matrix))}
        model, baked = campaign.renderer_placement(matrix, self.rotation_chain(transform_id))
        colors, floats = prefab.material_properties(material_obj)
        wind = colors.get('_Wind', WHITE)
        inverse = node_layout.invert_affine(model)
        local_wind = tuple(sum(inverse[row][k] * wind[k] for k in range(3)) for row in range(3))
        origin = prefab.transform_point(model, (0.0, 0.0, 0.0))
        return {
            'matrix': prefab.column_major(prefab.mat_mul(prefab.FLIP_Z, model)),
            'bake': prefab.column_major(baked),
            'params': prefab.rounded(
                (
                    *local_wind,
                    wind[3],
                    sum(origin),
                    floats.get('_WindEdgeFlutter', 0.5),
                    floats.get('_WindEdgeFlutterFreqScale', 0.5),
                    floats.get('_VertColorScale', 1.0),
                    floats.get('_VertColorShift', 0.0),
                )
            ),
        }

    def texture_default(self, material_obj, slot, path):
        shader, _ = self.bundles.resolve(material_obj, material_obj.read_typetree()['m_Shader'])
        default = declared_texture_default(shader.read_typetree()['m_Script'], slot)
        if default is None:
            raise SystemExit(f'{self.bundles.prefab}: {path} has no {slot} texture and its shader declares no default')
        return default

    def double_sided(self, material_obj):
        shader, _ = self.bundles.resolve(material_obj, material_obj.read_typetree()['m_Shader'])
        return declares_cull_off(shader.read_typetree()['m_Script'])

    def material_entry(self, material_obj, rule, path):
        colors, floats = prefab.material_properties(material_obj)
        textures, sts = [], []
        for slot in rule.textures:
            ref, _, _ = self.bundles.texture_ref(material_obj, slot)
            textures.append(ref or DEFAULT_TEXTURE_PREFIX + self.texture_default(material_obj, slot, path))
            sts.append(prefab.rounded(texture_st(material_obj, slot) if rule.uses_texture_st else IDENTITY_ST))
        color = prefab.material_tint(colors, rule.color, rule.color_gain)
        if rule.lighting == BOOSTED_LIGHTING:
            color = tuple(c * floats.get('_BaseBoost', 1.0) for c in color[:3]) + (color[3],)
        entry = {
            'program': rule.program,
            'blend': rule.blend,
            'queue': render_queue(material_obj, rule),
            'depth_write': rule.depth_write,
            'textures': textures,
            'st': sts,
            'color': prefab.rounded(color, prefab.COLOR_DIGITS),
        }
        if rule.vertex_color:
            entry['vertex_color'] = True
        if self.double_sided(material_obj):
            entry['double_sided'] = True
        if rule.blend == prefab.CUTOUT or rule.lighting == BOOSTED_LIGHTING:
            entry['cutoff'] = round(floats.get('_Cutoff', prefab.DEFAULT_CUTOFF), prefab.COLOR_DIGITS)
        if rule.params:
            entry['params'] = prefab.rounded(floats.get(name, default) for name, default in rule.params)
        return entry


def declares_cull_off(shader_script: str) -> bool:
    return re.search(r'\bCull\s+Off\b', shader_script) is not None


def declared_texture_default(shader_script: str, slot: str) -> str | None:
    declaration = re.search(
        rf'^\s*{re.escape(slot)}\s*\("[^"]*",\s*2D\)\s*=\s*"(\w*)"', shader_script, re.MULTILINE
    )
    if declaration is None:
        return None
    return declaration.group(1) or UNITY_UNNAMED_TEXTURE_DEFAULT


def lighting_entry(material_obj, rule, lightmap, lightmap_st):
    if rule.lighting == UNLIT or (lightmap is None and rule.lighting != DIFFUSE_LIGHTING):
        return {'light': [FULL_LIGHT] * 3}
    if lightmap is None:
        return {'light': [UNLIGHTMAPPED_DIFFUSE_LIGHT] * 3}
    light = (FULL_LIGHT,) * 3
    if rule.lighting == BOOSTED_LIGHTING:
        colors, floats = prefab.material_properties(material_obj)
        boost = floats.get('_LightMapBoost', 1.0)
        light = tuple(c * boost for c in colors.get('_LightMapColor', WHITE)[:3])
    return {'light': prefab.rounded(light), 'lightmap': lightmap, 'lightmap_st': prefab.rounded(lightmap_st)}


def arena_name(environment: str) -> str:
    return environment.removeprefix(ENVIRONMENT_PREFIX)


def server_weights() -> dict[str, int]:
    table = json.loads(ENVIRONMENT_TABLE.read_text(encoding='utf-8'))
    return {arena_name(row[TABLE_NAME]): int(row.get(TABLE_WEIGHT, 0)) for row in table}


def nexus_arenas() -> set[str]:
    found = set()

    def visit(node):
        if isinstance(node, dict):
            for key, value in node.items():
                if key == 'battle_environment' and value:
                    found.add(arena_name(value))
                else:
                    visit(value)
        elif isinstance(node, list):
            for value in node:
                visit(value)

    visit(json.loads(NEXUS_MAPS.read_text(encoding='utf-8')))
    return found


def arena_pool() -> list[dict]:
    weights = server_weights()
    usual = Counter(weight for weight in weights.values() if weight).most_common(1)[0][0]
    for arena in ARENAS_WITHOUT_SERVER_WEIGHT:
        weights.setdefault(arena, usual)
    for arena, weight in weights.items():
        if not weight:
            weights[arena] = usual
    return [{'arena': arena, 'weight': weights[arena]} for arena in sorted(weights)]


def build() -> tuple[dict, dict[str, dict]]:
    unity, mesh_handler = prefab.unitypy(RUN_COMMAND)
    library = prefab.ApkLibrary(unity)
    pool = arena_pool()
    names = sorted({entry['arena'] for entry in pool} | nexus_arenas() | {DEFAULT_ARENA})
    ambience = prefab.Bundles.objects(unity.load(str(prefab.Bundles.path(AMBIENCE_BUNDLE))))
    scenes = {}
    for name in names:
        bundles = prefab.Bundles(unity, name, library)
        bundles.shared[AMBIENCE_BUNDLE] = ambience
        scenes[name] = ArenaScene(bundles, mesh_handler).build()
    return {'version': SCENE_VERSION, 'default': DEFAULT_ARENA, 'pool': pool}, scenes


def outputs() -> dict[Path, str]:
    arenas, scenes = build()
    files = {ARENAS_OUTPUT: prefab.serialize(arenas)}
    for name, scene in scenes.items():
        files[SCENES_DIR / f'{name}.json'] = prefab.serialize(scene)
    return files


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('--check', action='store_true', help='fail when the committed arenas are stale')
    args = parser.parse_args()
    files = outputs()
    if args.check:
        stale = [path for path, text in files.items() if not path.exists() or path.read_text(encoding='utf-8') != text]
        known = set(files)
        stale += [path for path in SCENES_DIR.glob('*.json') if path not in known]
        for path in stale:
            print(f'{path.relative_to(ROOT)} is stale; rerun {RUN_COMMAND}', file=sys.stderr)
        return 1 if stale else 0
    SCENES_DIR.mkdir(parents=True, exist_ok=True)
    for path in SCENES_DIR.glob('*.json'):
        if path not in files:
            path.unlink()
    for path, text in files.items():
        path.write_text(text, encoding='utf-8')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
