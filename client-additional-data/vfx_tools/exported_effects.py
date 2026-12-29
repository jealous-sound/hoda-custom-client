from __future__ import annotations

import collections
import re
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageStat

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))

import export_particles

EFFECT_PREFABS = "AssetBundles/vfx*.prefab"
EFFECT_ROOT_PREFIX = "vfx."
MESH_RENDER_MODE = 4
BUILTIN_PARTICLE_MATERIALS = (10301, 10754)
BUILTIN_SHADERS = {
    200: "Particles/Additive",
    201: "Particles/~Additive-Multiply",
    202: "Particles/Additive (Soft)",
    203: "Particles/Alpha Blended",
    205: "Particles/Multiply",
    206: "Particles/Multiply (Double)",
    207: "Particles/Alpha Blended Premultiply",
    10720: "Mobile/Particles/Additive",
    10721: "Mobile/Particles/Alpha Blended",
    10723: "Mobile/Particles/Multiply",
}
SUBTRACTIVE_SHADER = "Mobile/Particles/Subtractive"
SUBTRACTIVE_BLEND = (0, 2)
SAME_IMAGE_TOLERANCE = 8.0
SHARED_BUNDLE = "shared_resourcecontainer"
EXPORT_DUPLICATE_SUFFIX = re.compile(r"_\d+$")
GUID = re.compile(r"guid: (\w+)")
SHADER_REFERENCE = re.compile(r"m_Shader: \{fileID: (-?\d+)(?:, guid: (\w+))?")
MAIN_TEXTURE = re.compile(r"_MainTex:\s*\n\s*m_Texture: \{fileID: -?\d+, guid: (\w+)")
SHADER_NAME = re.compile(r'Shader "([^"]+)"')
ROOT_TRANSFORM = re.compile(
    r"--- !u!4 &\d+\n(?:(?!---)[^\n]*\n)*?  m_GameObject: \{fileID: (\d+)\}\n(?:(?!---)[^\n]*\n)*?  m_Father: \{fileID: 0\}"
)
MESH_EXTENT = re.compile(r"m_LocalAABB:.*?m_Extent: (\{[^}]*\})", re.S)


def export_stem(name: str) -> str:
    return EXPORT_DUPLICATE_SUFFIX.sub("", name)


def image_difference(a: Image.Image, b: Image.Image) -> float:
    a, b = a.convert("RGBA"), b.convert("RGBA")
    if a.size != b.size:
        b = b.resize(a.size, Image.Resampling.BOX)
    return sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 4


def root_name(prefab: Path) -> str:
    text = prefab.read_text(errors="replace")
    root = ROOT_TRANSFORM.search(text).group(1)
    return re.search(rf"--- !u!1 &{root}\n(?:(?!---)[^\n]*\n)*?  m_Name: ([^\n]*)", text).group(1)


def mesh_footprint(extent: dict) -> float | None:
    radius = max(extent["x"], extent["z"])
    return None if extent["y"] > radius else 2.0 * radius


class LostBoxSizes:
    def __init__(self):
        self.by_look = {}
        self.common = collections.Counter()

    @staticmethod
    def look(texture: str, system: dict) -> tuple:
        initial = system["InitialModule"]
        return (
            export_stem(texture.rpartition("/")[2]).casefold(),
            round(initial["startLifetime"]["scalar"], 2),
            round(initial["startSize"]["scalar"], 2),
        )

    def learn(self, dumps: dict, probe: dict) -> None:
        for system in dumps.values():
            shape = system["ShapeModule"]
            record = probe.get(system["m_GameObject"]["m_PathID"])
            if not record or not record["tex"] or not shape["enabled"] or shape["type"] != export_particles.BOX_SHAPE:
                continue
            box = tuple(shape[axis] for axis in ("boxX", "boxY", "boxZ"))
            self.by_look.setdefault(self.look(record["tex"], system), box)
            self.common[box] += 1

    def recall(self, texture: str, system: dict) -> tuple[float, float, float]:
        return self.by_look.get(self.look(texture, system)) or self.common.most_common(1)[0][0]


class ExportedEffects:
    def __init__(self, export: Path, cache_textures, shader_class, cylinder_shape):
        assets = export / "Assets"
        self.cache_textures = cache_textures
        self.shader_class = shader_class
        self.cylinder_shape = cylinder_shape
        self.paths = {}
        for folder in ("Material", "Mesh", "Shader", "Texture2D"):
            for meta in (assets / folder).glob("*.meta"):
                found = GUID.search(meta.read_text(errors="replace"))
                if found:
                    self.paths[found.group(1)] = meta.with_suffix("")
        self.prefabs = {}
        for prefab in assets.glob(EFFECT_PREFABS):
            self.prefabs[root_name(prefab).removeprefix(EFFECT_ROOT_PREFIX)] = prefab
        self.texture_refs = {}

    def texture_ref(self, path: Path) -> str | None:
        if path not in self.texture_refs:
            self.texture_refs[path] = self.match_texture(path)
        return self.texture_refs[path]

    def match_texture(self, path: Path) -> str | None:
        exported = Image.open(path)
        names = dict.fromkeys((path.stem, export_stem(path.stem)))
        candidates = [candidate for name in names for candidate in self.cache_textures(name)]
        candidates.sort(key=lambda candidate: candidate[0] != SHARED_BUNDLE)
        for bundle, name, image in candidates:
            if image_difference(image(), exported) <= SAME_IMAGE_TOLERANCE:
                return f"cache:{bundle}/{name}"
        return None

    def shader_name(self, material: str) -> str:
        file_id, guid = SHADER_REFERENCE.search(material).groups()
        path = self.paths.get(guid)
        if path:
            return SHADER_NAME.search(path.read_text(errors="replace")).group(1)
        return BUILTIN_SHADERS.get(int(file_id), "")

    def material(self, reference: dict) -> tuple[str | None, tuple[int, int]]:
        if reference.get("fileID") in BUILTIN_PARTICLE_MATERIALS:
            return "cache:Default-Particle", (1, 0)
        path = self.paths.get(reference.get("guid"))
        if path is None:
            return None, (0, 0)
        text = path.read_text(errors="replace")
        shader = self.shader_name(text)
        blend = SUBTRACTIVE_BLEND if shader == SUBTRACTIVE_SHADER else self.shader_class(shader)
        texture = MAIN_TEXTURE.search(text)
        texture_path = self.paths.get(texture.group(1)) if texture else None
        return (self.texture_ref(texture_path) if texture_path else None), blend

    def mesh_look(self, renderer: dict) -> tuple[float | None, tuple[float, float] | None]:
        path = self.paths.get(renderer["m_Mesh"].get("guid"))
        if renderer["m_RenderMode"] != MESH_RENDER_MODE or path is None:
            return 0.0, None
        extent = export_particles.scalar(MESH_EXTENT.search(path.read_text(errors="replace")).group(1))
        cylinder = self.cylinder_shape(export_stem(path.stem), extent)
        return (0.0 if cylinder else mesh_footprint(extent)), cylinder

    def record(self, objects: dict, renderer: dict) -> dict:
        game_object = renderer["m_GameObject"]["fileID"]
        offset, rotation, scale = export_particles.placement(
            export_particles.transforms_to_root(objects, game_object)
        )
        texture, (additive, keyout) = self.material((renderer["m_Materials"] or [{}])[0])
        width, cylinder = self.mesh_look(renderer)
        return {
            "offset": (offset[0], offset[1], -offset[2]),
            "rot": rotation,
            "scale": scale,
            "mode": renderer["m_RenderMode"],
            "mesh_width": width or 0.0,
            "cylinder": cylinder,
            "max_screen_size": float(renderer["m_MaxParticleSize"]),
            "length_scale": float(renderer["m_LengthScale"]),
            "velocity_scale": float(renderer["m_VelocityScale"]),
            "additive": additive,
            "keyout": keyout,
            "tex": texture if width is not None else None,
            "note": "standing mesh is not drawn" if width is None else "no material or no cache texture",
        }

    def systems(self, name: str, lost_boxes: LostBoxSizes) -> tuple[dict, dict]:
        objects = export_particles.documents(self.prefabs[name])
        probe = {
            body["m_GameObject"]["fileID"]: self.record(objects, body)
            for class_id, body in objects.values()
            if class_id == export_particles.PARTICLE_RENDERER
        }
        dumps = {}
        for key, (class_id, body) in objects.items():
            if class_id != export_particles.PARTICLE_SYSTEM:
                continue
            system = export_particles.legacy_particle_system(body)
            texture = probe[system["m_GameObject"]["m_PathID"]]["tex"]
            if texture and system["ShapeModule"]["type"] == export_particles.BOX_SHAPE:
                system = export_particles.legacy_particle_system(body, lost_boxes.recall(texture, system))
            dumps[key] = system
        return dumps, probe
