"""Builds the original RC-07 "Bulwark" light mech. Run: blender -b -P build_mech.py"""
import os
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from mech_shapes import Part, material  # noqa: E402


def torso():
    p = Part('Torso')
    p.prism([(-.55, 0), (.45, 0), (.72, .42), (.52, 1.02), (-.5, 1.08), (-.62, .55)], 1.36, inset=.94)
    p.prism([(.0, -.12), (.42, -.12), (.76, .4), (.62, .5), (.3, .1)], .74, (.03, 0, .04), 'ArmorDark')
    p.box((.66, 0, .72), (.1, .78, .44), rot=(0, -18, 0))
    p.box((.72, .0, .72), (.05, .5, .06), 'ArmorDark', (0, -18, 0))
    p.box((.71, .52, .4), (.08, .14, .1), 'Accent', (0, 28, 0), bevel=.01)
    for y in (-.36, .36):
        p.box((-.78, y, .62), (.42, .46, .82), 'ArmorDark', taper=(.8, .9))
        p.tube((-.92, y, 1.13), .085, .34, 'Z', 'Metal')
        for i in range(4):
            p.box((-1.0, y, .38 + i * .14), (.05, .36, .05), 'Metal', (0, 25, 0), bevel=.005)
    p.box((-.74, 0, .55), (.26, .2, .66), 'Metal')
    for y in (-.74, .74):
        p.tube((-.02, y, .82), .25, .22, 'Y', 'ArmorDark')
    p.box((-.05, 0, 1.07), (.72, .8, .1), 'ArmorDark')
    return p


def head():
    p = Part('Head')
    p.prism([(-.42, 0), (.44, 0), (.56, .13), (.3, .4), (-.3, .43), (-.5, .2)], .92, inset=.8)
    p.box((.47, 0, .17), (.16, .74, .11), 'Rubber', bevel=.01)
    p.prism([(.34, .24), (.62, .2), (.6, .27), (.32, .38)], .84, slot='ArmorDark', bevel=.01)
    p.box((-.1, -.5, .2), (.42, .1, .22), 'ArmorDark')
    p.box((-.12, .5, .2), (.36, .1, .2), 'ArmorDark')
    p.tube((-.32, .42, .62), .014, .6, 'Z', 'Metal', .006, 8, 0)
    p.box((-.1, 0, .42), (.4, .34, .05), 'Accent', bevel=.01)
    return p


def scope():
    p = Part('Scope')
    p.box((-.03, 0, 0), (.1, .16, .085), 'Metal', bevel=.012)
    p.box((.035, 0, 0), (.03, .12, .05), 'Lens', bevel=.006)
    return p


def pelvis():
    p = Part('Pelvis')
    p.prism([(-.34, -.18), (.34, -.18), (.42, .12), (-.4, .12)], .74, slot='ArmorDark')
    p.prism([(.3, .1), (.5, .02), (.42, -.36), (.32, -.36)], .4)
    p.prism([(-.3, .1), (-.5, .02), (-.42, -.34), (-.32, -.34)], .46)
    p.tube((0, 0, -.06), .17, 1.02, 'Y')
    p.tube((0, 0, .15), .3, .12, 'Z')
    return p


def upper_arm():
    p = Part('UpperArm')
    p.prism([(-.3, -.22), (.3, -.22), (.36, .12), (.18, .34), (-.2, .34), (-.36, .1)], .46, inset=.86)
    p.box((0, 0, -.36), (.26, .26, .5), 'ArmorDark')
    p.tube((0, 0, -.62), .15, .36, 'Y')
    p.box((.0, 0, -.18), (.64, .48, .06), 'Accent', bevel=.01)
    return p


def forearm(name, punch):
    p = Part(name)
    p.prism([(-.24, -.2), (.7, -.17), (.74, .15), (-.2, .22)], .38, slot='Armor')
    p.box((.72, 0, -.01), (.1, .42, .36), 'ArmorDark')
    if punch:
        p.box((.2, 0, .26), (.62, .24, .16), 'ArmorDark')
        p.tube((.12, 0, .36), .06, .5, 'X')
        for i in range(3):
            p.tube((-.08 + i * .14, 0, .43), .032, .11, 'Z', 'Accent', sides=10)
    else:
        p.box((.2, 0, .23), (.5, .2, .08), 'ArmorDark')
    return p


def fist():
    p = Part('Fist')
    p.tube((-.3, 0, 0), .1, .8, 'X')
    p.box((.17, 0, 0), (.24, .3, .28), 'ArmorDark')
    for i in range(3):
        p.box((.31, -.1 + i * .1, .01), (.12, .085, .24), 'Metal')
    return p


def gun():
    p = Part('Gun')
    p.box((.1, 0, 0), (.95, .2, .28), 'ArmorDark')
    p.box((.0, 0, .17), (.6, .1, .08), 'Metal')
    p.tube((.98, 0, .03), .075, .8, 'X')
    p.tube((1.46, 0, .03), .1, .2, 'X', 'ArmorDark')
    p.tube((.86, 0, .03), .11, .34, 'X', 'ArmorDark')
    p.tube((.05, -.24, -.12), .23, .26, 'Y', 'ArmorDark', sides=24)
    p.tube((.05, -.375, -.12), .15, .03, 'Y', 'Accent')
    p.box((-.12, 0, -.25), (.14, .12, .28), 'Rubber', (0, 12, 0))
    p.box((-.5, 0, -.02), (.32, .13, .2), 'ArmorDark')
    return p


def missile_pod():
    p = Part('MissilePod')
    p.box((0, 0, .24), (.86, .5, .44))
    p.box((0, 0, -.01), (.3, .26, .12), 'Metal')
    p.box((.43, 0, .24), (.04, .44, .38), 'Rubber', bevel=.008)
    for y in (-.12, .12):
        for z in (.15, .33):
            p.tube((.45, y, z), .078, .06, 'X', 'Metal')
            p.tube((.47, y, z), .058, .07, 'X', 'Accent', .012)
    p.box((-.2, 0, .47), (.28, .52, .03), 'Accent', bevel=.006)
    return p


def thigh():
    p = Part('Thigh')
    p.tube((0, 0, 0), .19, .34, 'Y')
    p.prism([(-.2, .08), (.24, .08), (.27, -.5), (-.2, -.56)], .38)
    p.box((0, 0, -.6), (.24, .26, .2), 'ArmorDark')
    return p


def shin():
    p = Part('Shin')
    p.tube((0, 0, 0), .17, .44, 'Y')
    p.prism([(-.24, .02), (.2, .14), (.37, .02), (.34, -.5), (-.3, -.5)], .5)
    p.prism([(.2, .22), (.42, .1), (.4, -.12), (.24, -.12)], .36, slot='ArmorDark')
    p.tube((-.27, 0, -.2), .055, .46, 'Z')
    p.box((.36, 0, -.32), (.04, .3, .07), 'Accent', bevel=.01)
    return p


def foot():
    p = Part('Foot')
    p.tube((0, 0, 0), .13, .4, 'Y')
    p.prism([(-.5, -.3), (.66, -.3), (.72, -.2), (.36, .02), (-.34, .04), (-.54, -.12)], .58)
    p.box((.1, 0, -.32), (.9, .4, .08), 'ArmorDark')
    for y in (-.33, .33):
        p.box((.02, y, -.2), (.62, .08, .16), 'ArmorDark')
    return p


def wheel():
    p = Part('Wheel')
    p.tube((0, 0, 0), .13, .5, 'Y', 'Rubber', sides=24)
    p.tube((0, 0, 0), .07, .54, 'Y', 'Metal', sides=6)
    return p


def pick():
    p = Part('Pick')
    p.box((0, 0, .12), (.13, .13, .3), 'ArmorDark')
    p.tube((0, 0, -.2), .012, .4, 'Z', 'Metal', .05, 12)
    return p


# name -> joint position in the assembled pose (mirrors RollerMechVisuals.cpp)
ASSEMBLY = [
    ('Pelvis', (0, 0, 1.78)), ('Torso', (0, 0, 1.95)), ('Head', (.12, 0, 3.05)), ('Scope', (.65, -.12, 3.22)),
    ('MissilePod', (-.1, -.62, 3.12)), ('UpperArm', (0, .98, 2.76)), ('UpperArm', (0, -.98, 2.76)),
    ('ForearmPunch', (0, .98, 2.14)), ('Fist', (.8, .98, 2.14)), ('ForearmGun', (0, -.98, 2.14)),
    ('Gun', (.75, -.98, 1.98)), ('Thigh', (0, .42, 1.72)), ('Thigh', (0, -.42, 1.72)), ('Shin', (0, .42, 1.04)),
    ('Shin', (0, -.42, 1.04)), ('Foot', (0, .42, .4)), ('Foot', (0, -.42, .4)),
    ('Wheel', (.42, .42, .13)), ('Wheel', (-.3, .42, .13)), ('Wheel', (.42, -.42, .13)), ('Wheel', (-.3, -.42, .13)),
    ('Pick', (-.1, .86, .5)), ('Pick', (-.1, -.86, .5)),
]


def export(obj):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(HERE, 'fbx', f'SM_Mech_{obj.name}.fbx'), use_selection=True,
                             apply_unit_scale=True, mesh_smooth_type='FACE', object_types={'MESH'},
                             add_leaf_bones=False, bake_anim=False)


def preview(parts):
    for obj in parts.values():
        obj.hide_render = True
    for name, spot in ASSEMBLY:
        copy = bpy.data.objects.new('view', parts[name].data)
        copy.location = spot
        bpy.context.collection.objects.link(copy)
    bpy.ops.mesh.primitive_plane_add(size=60)
    bpy.context.object.data.materials.append(material('ArmorDark'))
    scene = bpy.context.scene
    scene.render.engine = 'BLENDER_EEVEE_NEXT'
    scene.render.resolution_x, scene.render.resolution_y = 900, 900
    next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.5, .6, .75, 1)
    bpy.ops.object.light_add(type='SUN', rotation=(.7, .3, .4))
    bpy.context.object.data.energy = 3.5
    target = bpy.data.objects.new('target', None)
    target.location = (0, 0, 1.9)
    bpy.context.collection.objects.link(target)
    camera = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
    bpy.context.collection.objects.link(camera)
    scene.camera = camera
    track = camera.constraints.new('TRACK_TO')
    track.target = target
    camera.data.lens = 50
    for label, spot in (('front', (7.5, 5, 3)), ('back', (-7, -5.5, 4))):
        camera.location = spot
        scene.render.filepath = os.path.join(HERE, f'preview_{label}.png')
        bpy.ops.render.render(write_still=True)


def main():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    builders = [torso(), head(), scope(), pelvis(), upper_arm(), forearm('ForearmPunch', True),
                forearm('ForearmGun', False), fist(), gun(), missile_pod(), thigh(), shin(), foot(), wheel(), pick()]
    parts = {builder.name: builder.bake() for builder in builders}
    for obj in parts.values():
        export(obj)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, 'mech.blend'))
    preview(parts)


main()
