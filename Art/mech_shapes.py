"""Small bmesh helpers used by build_mech.py. Units are metres, +X forward, +Y left."""
import math

import bmesh
import bpy
from mathutils import Matrix, Vector

SLOTS = {
    'Armor': (0.42, 0.36, 0.25), 'ArmorDark': (0.10, 0.11, 0.115), 'Metal': (0.28, 0.28, 0.27),
    'Accent': (0.85, 0.27, 0.04), 'Rubber': (0.025, 0.025, 0.027), 'Lens': (1.0, 0.45, 0.08),
}


def material(name):
    found = bpy.data.materials.get(name)
    if found:
        return found
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    shader = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    shader.inputs['Base Color'].default_value = (*SLOTS[name], 1)
    shader.inputs['Roughness'].default_value = 0.35 if name in ('Metal', 'Lens') else 0.65
    shader.inputs['Metallic'].default_value = 0.9 if name == 'Metal' else 0.0
    if name == 'Lens':
        shader.inputs['Emission Color'].default_value = (*SLOTS[name], 1)
        shader.inputs['Emission Strength'].default_value = 6
    return mat


class Part:
    """Collects primitives and bakes them into one object with its origin at the joint."""

    def __init__(self, name):
        self.name, self.pieces = name, []

    def _finish(self, bm, slot, bevel):
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        mesh = bpy.data.meshes.new(self.name)
        bm.to_mesh(mesh)
        bm.free()
        mesh.materials.append(material(slot))
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.collection.objects.link(obj)
        if bevel:
            mod = obj.modifiers.new('bevel', 'BEVEL')
            mod.width, mod.segments, mod.limit_method, mod.angle_limit = bevel, 2, 'ANGLE', math.radians(35)
        self.pieces.append(obj)
        return self

    def box(self, center, size, slot='Armor', rot=(0, 0, 0), taper=(1, 1), bevel=0.02):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        for vert in bm.verts:
            top = vert.co.z > 0
            vert.co = Vector((vert.co.x * size[0] * (taper[0] if top else 1),
                              vert.co.y * size[1] * (taper[1] if top else 1), vert.co.z * size[2]))
        self._place(bm, center, rot)
        return self._finish(bm, slot, bevel)

    def prism(self, profile, width, center=(0, 0, 0), slot='Armor', rot=(0, 0, 0), inset=1.0, bevel=0.025):
        """Extrude an XZ outline across Y. `inset` narrows the vertices above z=0."""
        bm = bmesh.new()
        rings = []
        for side in (-0.5, 0.5):
            rings.append([bm.verts.new((x, side * width * (inset if z > 0 else 1), z)) for x, z in profile])
        count = len(profile)
        bm.faces.new(rings[0])
        bm.faces.new(reversed(rings[1]))
        for i in range(count):
            j = (i + 1) % count
            bm.faces.new((rings[0][i], rings[1][i], rings[1][j], rings[0][j]))
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
        self._place(bm, center, rot)
        return self._finish(bm, slot, bevel)

    def tube(self, center, radius, length, axis='X', slot='Metal', radius2=None, sides=20, bevel=0.008):
        bm = bmesh.new()
        bmesh.ops.create_cone(bm, cap_ends=True, segments=sides, radius1=radius,
                              radius2=radius if radius2 is None else radius2, depth=length)
        rot = {'X': (0, 90, 0), 'Y': (90, 0, 0), 'Z': (0, 0, 0)}[axis]
        self._place(bm, center, rot)
        return self._finish(bm, slot, bevel)

    @staticmethod
    def _place(bm, center, rot):
        matrix = Matrix.Translation(center)
        for axis, angle in zip('XYZ', rot):
            matrix = matrix @ Matrix.Rotation(math.radians(angle), 4, axis)
        bmesh.ops.transform(bm, matrix=matrix, verts=bm.verts)

    def bake(self):
        bpy.ops.object.select_all(action='DESELECT')
        for piece in self.pieces:
            piece.select_set(True)
        bpy.context.view_layer.objects.active = self.pieces[0]
        bpy.ops.object.convert(target='MESH')
        if len(self.pieces) > 1:
            bpy.ops.object.join()
        obj = bpy.context.view_layer.objects.active
        obj.name = self.name
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(32))
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.cube_project(cube_size=1.0)
        bpy.ops.object.mode_set(mode='OBJECT')
        return obj
