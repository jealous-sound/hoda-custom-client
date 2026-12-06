from __future__ import annotations

import itertools
import struct
import sys
import tempfile
import unittest
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import build_hero_bases as bases

YAML_PREAMBLE = '%YAML 1.1\n%TAG !u! tag:unity3d.com,2011:\n'
ROOT_ROTATION = (-0.7071068, 0.0, 0.0, 0.7071068)
STARS_ROTATION = (0.7071068, 0.0, 0.0, 0.7071068)
IDENTITY = (0.0, 0.0, 0.0, 1.0)
UNUSED_CHANNELS = 4
TRIANGLE = (((0.1, 0.2, 0.3), (0.4, 0.5, 0.6), (0.7, 0.8, 0.9)), ((0, 0, 1),) * 3, ((0, 0), (1, 0), (0, 1)), ((0, 1, 2),))
STAR_POSITION = (0.3, 0.1, 0.7)
STAR_SCALE = 2.0
RING_POSITIONS = ((0.6, 0, 0.4), (0.7, 0, -0.4), (0.4, 0, 0.7))


def vector_text(values: tuple[float, ...]) -> str:
    return '{' + ', '.join(f'{axis}: {value}' for axis, value in zip('xyzw', values)) + '}'


def mesh_text(positions, normals, uvs, triangles) -> str:
    data = b''.join(struct.pack('<8f', *p, *n, *u) for p, n, u in zip(positions, normals, uvs))
    flat = [i for triangle in triangles for i in triangle]
    channels = [(0, 0, 0, 3), (0, 12, 0, 3), (0, 0, 0, 0), (0, 24, 0, 2)] + [(0, 0, 0, 0)] * UNUSED_CHANNELS
    lines = [
        'Mesh:',
        '  m_SubMeshes:',
        '  - serializedVersion: 2',
        '    firstByte: 0',
        f'    indexCount: {len(flat)}',
        '    topology: 0',
        '  m_IndexFormat: 0',
        f'  m_IndexBuffer: {struct.pack(f"<{len(flat)}H", *flat).hex()}',
        '  m_VertexData:',
        f'    m_VertexCount: {len(positions)}',
        '    m_Channels:',
    ]
    for stream, offset, data_format, dimension in channels:
        lines += [
            f'    - stream: {stream}',
            f'      offset: {offset}',
            f'      format: {data_format}',
            f'      dimension: {dimension}',
        ]
    lines.append(f'    _typelessdata: {data.hex()}')
    return YAML_PREAMBLE + '--- !u!43 &4300000\n' + '\n'.join(lines) + '\n'


class Export:
    def __init__(self, root: Path) -> None:
        self.root = root / 'Assets'
        self.ids = itertools.count(1000)
        self.prefabs = itertools.count()

    def asset(self, folder: str, name: str, content: str | bytes) -> str:
        path = self.root / folder / name
        path.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, bytes):
            path.write_bytes(content)
        else:
            path.write_text(content)
        guid = uuid.uuid4().hex
        path.with_name(path.name + bases.META_SUFFIX).write_text(f'fileFormatVersion: 2\nguid: {guid}\n')
        return guid

    def mesh(self, name: str, positions, normals, uvs, triangles) -> str:
        return self.asset('Mesh', f'{name}.asset', mesh_text(positions, normals, uvs, triangles))

    def material(self, name: str, main: str, glow: str | None) -> str:
        slots = [('_GlowTex', glow), ('_MainTex', main)]
        lines = ['Material:', '  m_SavedProperties:', '    m_TexEnvs:']
        for slot, guid in slots:
            if guid:
                lines += [f'    - {slot}:', f'        m_Texture: {{fileID: 2800000, guid: {guid}, type: 3}}']
        return self.asset('Material', f'{name}.mat', YAML_PREAMBLE + '--- !u!21 &2100000\n' + '\n'.join(lines) + '\n')

    def game_object(self, name: str, components: list[int]) -> tuple[int, str]:
        game_object = next(self.ids)
        listed = ''.join(f'  - component: {{fileID: {c}}}\n' for c in components)
        return game_object, f'--- !u!1 &{game_object}\nGameObject:\n  m_Component:\n{listed}  m_Name: {name}\n'

    def transform(self, transform: int, owner: int, father: int, position, rotation, scale=(1, 1, 1)) -> str:
        return (
            f'--- !u!4 &{transform}\nTransform:\n  m_GameObject: {{fileID: {owner}}}\n'
            f'  m_LocalRotation: {vector_text(rotation)}\n  m_LocalPosition: {vector_text(position)}\n'
            f'  m_LocalScale: {vector_text(scale)}\n  m_Children: []\n  m_Father: {{fileID: {father}}}\n'
        )

    def prefab(self, base: str, mesh: str, material: str, stars: int = 0, star_mesh: str = '', beams=()) -> None:
        transform, filter_id, renderer = next(self.ids), next(self.ids), next(self.ids)
        owner, text = self.game_object(f'{bases.PREFAB_ROOT_PREFIX}{base}', [transform, filter_id, renderer])
        text += self.transform(transform, owner, 0, (0, 0, 0), ROOT_ROTATION)
        text += f'--- !u!33 &{filter_id}\nMeshFilter:\n  m_GameObject: {{fileID: {owner}}}\n'
        text += f'  m_Mesh: {{fileID: 4300000, guid: {mesh}, type: 2}}\n'
        text += f'--- !u!23 &{renderer}\nMeshRenderer:\n  m_GameObject: {{fileID: {owner}}}\n'
        text += f'  m_Materials:\n  - {{fileID: 2100000, guid: {material}, type: 2}}\n'
        if stars:
            row = next(self.ids)
            row_owner, row_text = self.game_object('Stars', [row])
            text += row_text + self.transform(row, row_owner, transform, (0, 0, 0), STARS_ROTATION)
            for star in range(stars):
                star_transform, star_filter = next(self.ids), next(self.ids)
                star_owner, star_text = self.game_object(bases.STAR_OBJECT, [star_transform, star_filter])
                position = (STAR_POSITION[0] + star, *STAR_POSITION[1:])
                text += star_text + self.transform(star_transform, star_owner, row, position, IDENTITY, (STAR_SCALE,) * 3)
                text += f'--- !u!33 &{star_filter}\nMeshFilter:\n  m_GameObject: {{fileID: {star_owner}}}\n'
                text += f'  m_Mesh: {{fileID: 4300000, guid: {star_mesh}, type: 2}}\n'
        for shape_mesh in beams:
            beam_transform, system = next(self.ids), next(self.ids)
            beam_owner, beam_text = self.game_object(bases.BEAM_OBJECT, [beam_transform, system])
            text += beam_text + self.transform(beam_transform, beam_owner, transform, (0, 0, 0), ROOT_ROTATION)
            reference = f'{{fileID: 4300000, guid: {shape_mesh}, type: 2}}' if shape_mesh else '{fileID: 0}'
            text += f'--- !u!198 &{system}\nParticleSystem:\n  m_GameObject: {{fileID: {beam_owner}}}\n'
            text += f'  ShapeModule:\n    type: 6\n    m_Mesh: {reference}\n'
        index = next(self.prefabs)
        (self.root / bases.BUNDLE_DIR).mkdir(parents=True, exist_ok=True)
        (self.root / bases.BUNDLE_DIR / f'prefab_{index}{bases.PREFAB_SUFFIX}').write_text(YAML_PREAMBLE + text)


def star_count(base: str) -> int:
    return next((int(name[-5]) for name, owners in bases.STAR_ROWS.items() if base in owners), 0)


def build_export(root: Path, overrides: dict[str, dict] | None = None) -> Export:
    export = Export(root)
    cracked = export.mesh('Charbase_Cracked', *TRIANGLE)
    deep = export.mesh('Charbase_Cracked3', *TRIANGLE[:3], ((0, 2, 1),))
    star = export.mesh('pCylinder2', ((1, 0, 0), (0, 1, 0), (0, 0, 1)), *TRIANGLE[1:])
    ring = export.mesh(
        'Charbase_Cracked_ParticleEmitter_Mesh', RING_POSITIONS, ((0, 1, 0),) * 3, *TRIANGLE[2:]
    )
    glow = export.asset('Texture2D', 'Charbase_Cracked_GlowParticle.png', b'glow')
    textures = {name: export.asset('Texture2D', name, name.encode()) for name in bases.TEXTURES}
    overrides = overrides or {}
    for target, names in bases.TEXTURES.items():
        for base in names:
            options = overrides.get(base, {})
            main = options.get('main') or textures[target]
            material = export.material(f'{base}_mat', main, glow if base in bases.GLOWING else None)
            mesh = cracked if base in bases.MESHES['charbase_cracked.obj'] else deep
            beams = options.get('beams', (ring,) if base == bases.BEAM_RING_BASE else ())
            export.prefab(base, mesh, material, options.get('stars', star_count(base)), star, beams)
    return export


def obj_lines(path: Path, kind: str) -> list[list[str]]:
    return [line.split()[1:] for line in path.read_text().splitlines() if line.split()[:1] == [kind]]


class BuildHeroBasesTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.out = self.root / 'out'

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def test_bake_writes_every_mesh_texture_star_row_and_the_beam_ring(self) -> None:
        build_export(self.root)
        written = bases.bake(self.root / 'Assets', self.out)
        expected = {*bases.MESHES, *bases.TEXTURES, bases.GLOW, *bases.STAR_ROWS, bases.BEAM_RING}
        self.assertEqual({path.name for path in written}, expected)
        self.assertEqual((self.out / 'Charbase_T4_Cracked.png').read_bytes(), b'Charbase_T4_Cracked.png')
        self.assertEqual((self.out / bases.GLOW).read_bytes(), b'glow')

    def test_obj_mirrors_x_and_reverses_the_winding(self) -> None:
        build_export(self.root)
        bases.bake(self.root / 'Assets', self.out)
        vertices = obj_lines(self.out / 'charbase_cracked.obj', 'v')
        self.assertEqual([round(float(v), 6) for v in vertices[0]], [-0.1, 0.2, 0.3])
        self.assertEqual(obj_lines(self.out / 'charbase_cracked.obj', 'f'), [['1/1/1', '3/3/3', '2/2/2']])

    def test_star_rows_carry_the_authored_star_transforms(self) -> None:
        build_export(self.root)
        bases.bake(self.root / 'Assets', self.out)
        vertices = [[float(v) for v in vertex] for vertex in obj_lines(self.out / 'charbase_stars_3.obj', 'v')]
        self.assertEqual(len(vertices), 9)
        x, y, z = STAR_POSITION
        expected_first = (-(x + STAR_SCALE), -z, y)
        for got, want in zip(vertices[0], expected_first):
            self.assertAlmostEqual(got, want, places=5)
        self.assertAlmostEqual(vertices[3][0], expected_first[0] - 1, places=5)

    def test_the_beam_ring_lies_on_the_base_plane(self) -> None:
        build_export(self.root)
        bases.bake(self.root / 'Assets', self.out)
        vertices = [[float(v) for v in vertex] for vertex in obj_lines(self.out / bases.BEAM_RING, 'v')]
        self.assertEqual([round(v, 5) for v in vertices[0]], [-0.6, 0.4, 0.0])
        normals = {tuple(round(float(v), 5) + 0.0 for v in normal) for normal in obj_lines(self.out / bases.BEAM_RING, 'vn')}
        self.assertEqual(normals, {(0.0, 0.0, -1.0)})

    def test_bases_that_should_share_a_texture_but_differ_are_rejected(self) -> None:
        export_root = self.root
        odd = Export(export_root).asset('Texture2D', 'odd.png', b'odd')
        build_export(export_root, {'charbase_t5_s2_pre': {'main': odd}})
        with self.assertRaisesRegex(ValueError, 'Charbase_T5_Cracked'):
            bases.bake(export_root / 'Assets', self.out)

    def test_star_rows_that_differ_between_legendary_and_mythic_are_rejected(self) -> None:
        build_export(self.root, {'charbase_t6_s2_pre': {'stars': 1}})
        with self.assertRaisesRegex(ValueError, 'charbase_stars_2'):
            bases.bake(self.root / 'Assets', self.out)

    def test_the_ring_base_needs_exactly_one_mesh_shaped_beam(self) -> None:
        build_export(self.root, {bases.BEAM_RING_BASE: {'beams': ('',)}})
        with self.assertRaisesRegex(ValueError, 'found 0'):
            bases.bake(self.root / 'Assets', self.out)

    def test_a_missing_base_prefab_is_rejected(self) -> None:
        build_export(self.root)
        prefab = next(
            path
            for path in (self.root / 'Assets' / bases.BUNDLE_DIR).glob('*.prefab')
            if bases.root_name(path) == 'prefab.charbase_t3_pre'
        )
        prefab.unlink()
        with self.assertRaisesRegex(ValueError, 'charbase_t3_pre'):
            bases.bake(self.root / 'Assets', self.out)


if __name__ == '__main__':
    unittest.main()
