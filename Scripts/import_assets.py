"""Editor script: materials, Blender meshes and synthesised sounds. Existing materials are kept;
delete Content/Materials first to regenerate them."""
import glob
import os

import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
MEL = unreal.MaterialEditingLibrary
PROP = unreal.MaterialProperty
NOISE = '/Engine/MapTemplates/TilingNoise05'
SURFACES = {  # name: (colour, roughness, metallic, tiling in cm (0 = mesh UVs), noise strength)
    'Asphalt': ((.045, .047, .05), .85, 0, 1700, .3), 'Concrete': ((.3, .29, .275), .85, 0, 700, .35),
    'RoadPaint': ((.62, .6, .54), .7, 0, 350, .5), 'Hazard': ((.75, .3, .03), .6, 0, 300, .35),
    'MechArmor': ((.36, .29, .18), .55, .15, 0, .22), 'MechArmorDark': ((.05, .052, .056), .5, .4, 0, .35),
    'MechMetal': ((.32, .32, .31), .32, .95, 0, .25), 'MechAccent': ((.85, .22, .02), .5, 0, 0, .35),
    'MechRubber': ((.018, .018, .02), .85, 0, 0, .2),
}
GLOWS = {'MechLens': (.25, 1, .5, 14), 'Tracer': (1, .5, .14, 40)}


def new_material(name):
    path = f'/Game/Materials/M_{name}'
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return None
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    return tools.create_asset(f'M_{name}', '/Game/Materials', unreal.Material, unreal.MaterialFactoryNew())


def node(mat, kind, x=-400, y=0, **props):
    expression = MEL.create_material_expression(mat, getattr(unreal, 'MaterialExpression' + kind), x, y)
    for key, value in props.items():
        expression.set_editor_property(key, value)
    return expression


def color_parameter(mat, color):
    return node(mat, 'VectorParameter', parameter_name='Color', default_value=unreal.LinearColor(*color, 1))


def surface(name, color, roughness, metallic, tiling, strength):
    mat = new_material(name)
    if not mat:
        return
    sample = node(mat, 'TextureSample', -900, 200, texture=unreal.load_asset(NOISE), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    if tiling:
        mask = node(mat, 'ComponentMask', -1300, 200, r=True, g=True, b=False, a=False)
        scale = node(mat, 'Divide', -1100, 200, const_b=float(tiling))
        MEL.connect_material_expressions(node(mat, 'WorldPosition', -1500, 200), '', mask, '')
        MEL.connect_material_expressions(mask, '', scale, 'A')
        MEL.connect_material_expressions(scale, '', sample, 'UVs')
    shade = node(mat, 'LinearInterpolate', -600, 200, const_a=1 - strength, const_b=1 + strength)
    MEL.connect_material_expressions(sample, 'R', shade, 'Alpha')
    tint = node(mat, 'Multiply', -200, 0)
    MEL.connect_material_expressions(color_parameter(mat, color), '', tint, 'A')
    MEL.connect_material_expressions(shade, '', tint, 'B')
    MEL.connect_material_property(tint, '', PROP.MP_BASE_COLOR)
    rough = node(mat, 'Multiply', -200, 300, const_b=float(roughness))
    MEL.connect_material_expressions(shade, '', rough, 'A')
    MEL.connect_material_property(rough, '', PROP.MP_ROUGHNESS)
    MEL.connect_material_property(node(mat, 'Constant', r=float(metallic)), '', PROP.MP_METALLIC)
    finish(mat)


def glow(name, r, g, b, power):
    mat = new_material(name)
    if not mat:
        return
    mat.set_editor_property('used_with_instanced_static_meshes', True)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    out = node(mat, 'Multiply', -200, 0, const_b=float(power))
    MEL.connect_material_expressions(color_parameter(mat, (r, g, b)), '', out, 'A')
    MEL.connect_material_property(out, '', PROP.MP_EMISSIVE_COLOR)
    finish(mat)


def puff():
    """Soft billboard: per-instance data 0 is opacity, 1 is heat (smoke to fire)."""
    mat = new_material('Puff')
    if not mat:
        return
    mat.set_editor_properties({'shading_model': unreal.MaterialShadingModel.MSM_UNLIT, 'blend_mode': unreal.BlendMode.BLEND_TRANSLUCENT,
                               'two_sided': True, 'used_with_instanced_static_meshes': True})
    sample = node(mat, 'TextureSample', -900, 200, texture=unreal.load_asset(NOISE), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    opacity = node(mat, 'PerInstanceCustomData', -900, 400, data_index=0, const_default_value=0.0)
    heat = node(mat, 'PerInstanceCustomData', -900, 500, data_index=1, const_default_value=0.0)
    shape = node(mat, 'Custom', -500, 300, code='float d = length(UV - 0.5) * 2; float body = saturate(1 - d); '
                 'return saturate(body * body * 1.7 * (0.35 + N * 1.3)) * Opacity;', output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    color = node(mat, 'Custom', -500, 0, code='float3 smoke = lerp(float3(0.05, 0.047, 0.043), float3(0.17, 0.16, 0.145), N); float3 fire = lerp(float3(2.2, 0.35, 0.03), float3(14, 6.5, 1.8), N * Heat); '
                 'return lerp(smoke, fire, saturate(Heat * 1.6));', output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    for target, names in ((shape, ('UV', 'N', 'Opacity')), (color, ('N', 'Heat'))):
        inputs = []
        for label in names:
            entry = unreal.CustomInput()
            entry.set_editor_property('input_name', label)
            inputs.append(entry)
        target.set_editor_property('inputs', inputs)
    MEL.connect_material_expressions(node(mat, 'TextureCoordinate', -900, 100), '', shape, 'UV')
    for target in (shape, color):
        MEL.connect_material_expressions(sample, 'R', target, 'N')
    MEL.connect_material_expressions(opacity, '', shape, 'Opacity')
    MEL.connect_material_expressions(heat, '', color, 'Heat')
    soft = node(mat, 'DepthFade', -200, 300, fade_distance_default=60.0)
    MEL.connect_material_expressions(shape, '', soft, 'Opacity')
    MEL.connect_material_property(color, '', PROP.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(soft, '', PROP.MP_OPACITY)
    finish(mat)


def finish(mat):
    mat.set_editor_property('used_with_instanced_static_meshes', True)
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)


def import_file(path, folder, options=None):
    task = unreal.AssetImportTask()
    for key, value in {'filename': path, 'destination_path': folder, 'automated': True, 'replace_existing': True,
                       'save': True, 'options': options}.items():
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    name = os.path.splitext(os.path.basename(path))[0]
    asset = unreal.load_asset(f'{folder}/{name}')
    if not asset:
        raise RuntimeError('Import failed: ' + path)
    return asset


def import_meshes():
    options = unreal.FbxImportUI()
    for key, value in {'import_mesh': True, 'import_as_skeletal': False, 'import_materials': False, 'import_textures': False,
                       'automated_import_should_detect_type': False, 'mesh_type_to_import': unreal.FBXImportType.FBXIT_STATIC_MESH}.items():
        options.set_editor_property(key, value)
    data = options.static_mesh_import_data
    data.set_editor_property('combine_meshes', True)
    data.set_editor_property('auto_generate_collision', True)
    data.set_editor_property('normal_import_method', unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    for path in sorted(glob.glob(ROOT + 'Art/fbx/*.fbx')):
        mesh = import_file(path, '/Game/Mech', options)
        for index, slot in enumerate(mesh.static_materials):
            mesh.set_material(index, unreal.load_asset(f'/Game/Materials/M_Mech{slot.material_slot_name}'))
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
        box = mesh.get_bounding_box()
        unreal.log(f'MESH {mesh.get_name()} {[str(s.material_slot_name) for s in mesh.static_materials]} '
                   f'{box.min.x:.0f},{box.min.y:.0f},{box.min.z:.0f} .. {box.max.x:.0f},{box.max.y:.0f},{box.max.z:.0f}')


def import_sounds():
    for path in sorted(glob.glob(ROOT + 'Art/audio/*.wav')):
        sound = import_file(path, '/Game/Audio')
        sound.set_editor_property('looping', sound.get_name() == 'S_Rollers')
        unreal.EditorAssetLibrary.save_loaded_asset(sound)


for surface_name, values in SURFACES.items():
    surface(surface_name, *values)
for glow_name, values in GLOWS.items():
    glow(glow_name, *values)
puff()
import_meshes()
import_sounds()
unreal.log('IMPORT COMPLETE')
