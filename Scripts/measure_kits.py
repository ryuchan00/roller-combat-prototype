import json
import unreal

rows = {}
registry = unreal.AssetRegistryHelpers.get_asset_registry()
for root in ('/Game/Building', '/Game/Prop'):
    for data in registry.get_assets_by_path(root, True):
        if str(data.asset_class_path.asset_name) != 'StaticMesh':
            continue
        mesh = data.get_asset()
        box = mesh.get_bounding_box()
        rows[str(data.package_name)] = [[round(v) for v in (box.min.x, box.min.y, box.min.z)],
                                        [round(v) for v in (box.max.x, box.max.y, box.max.z)],
                                        [str(s.material_interface.get_name()) if s.material_interface else None
                                         for s in mesh.static_materials]]
with open(unreal.Paths.project_saved_dir() + 'kits.json', 'w') as handle:
    json.dump(rows, handle, indent=0)
