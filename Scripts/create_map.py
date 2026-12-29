"""Editor script: lays out /Game/Maps/CityCombat. Keeps an existing map unless REBUILD_CITY=1."""
import os
import random

import unreal

MAP = '/Game/Maps/CityCombat'
PITCH_X, PITCH_Y = 5750, 6400          # distance between street centre lines
COLUMNS, ROWS = (-1.5, -.5, .5, 1.5), (-1.5, -.5, .5, 1.5)
EDGE_X, EDGE_Y = 10075, 11400
KITS = [(unreal.BuildingKit.BRICK_BLOCK, 8, 10), (unreal.BuildingKit.LIMESTONE_TOWER, 7, 8), (unreal.BuildingKit.STONE_TOWER, 3, 4)]
CONTAINERS = [f'/Game/Prop/CONSTRUCTION/Kit_ShippingContainer/Mesh/SM_ShippingContainer_{n}_N1' for n in ('A01', 'A02', 'C01', 'C02')]
BARRIER = '/Game/Prop/FWY/Kit_FWYBarrier/Mesh/SM_FWYBarrier_Sidewall_A01_N1'
BARREL = '/Game/Prop/FWY/Kit_FWYBarrier/Mesh/SM_FWYBarrier_Barrel_A01_N1'
LAMP = '/Game/Prop/Kit_StreetLamp_A/Mesh/SM_StreetLamp_B_Pole_Large'
CUBE = '/Engine/BasicShapes/Cube'
ENEMIES = [(-2600, -6400, 180), (3200, -6500, 0), (500, -1000, 90), (-5750, -900, -90), (5750, -2500, 90),
           (-600, 3600, -90), (5600, 6400, 180), (-5800, 7600, -90), (0, 9800, -90)]
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(11)


def spawn(kind, x, y, z=0.0, yaw=0.0, folder='City', pitch=0.0):
    actor = actors.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
    if not actor:
        raise RuntimeError(f'Could not spawn {kind}')
    actor.set_folder_path(folder)
    return actor


def mesh(path, x, y, z=0.0, yaw=0.0, scale=(1, 1, 1), material=None, solid=True, folder='Street'):
    actor = spawn(unreal.StaticMeshActor, x, y, z, yaw, folder)
    part = actor.static_mesh_component
    part.set_static_mesh(unreal.load_asset(path))
    actor.set_actor_scale3d(unreal.Vector(*scale))
    if material:
        part.set_material(0, unreal.load_asset('/Game/Materials/M_' + material))
    part.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
    return actor


def slab(x, y, z, sx, sy, sz, material, solid=True, folder='Ground'):
    return mesh(CUBE, x, y, z, 0, (sx / 100, sy / 100, sz / 100), material, solid, folder)


def building(x, y, kit, floors, folder='Buildings'):
    actor = spawn(unreal.CityBuilding, x, y, 0, 0, folder)
    actor.set_editor_properties({'kit': kit[0], 'walls_x': kit[1], 'walls_y': kit[2], 'repeated_floors': floors})


def blocks():
    index = 0
    for column in COLUMNS:
        for row in ROWS:
            x, y = column * PITCH_X, row * PITCH_Y
            slab(x, y, 0, 3500, 4250, 30, 'Concrete')
            building(x, y, KITS[index % 3], rng.randint(2, 6))
            index += 1
        index += 1


def streets():
    slab(0, 0, -50, 44000, 48000, 100, 'Asphalt')
    for road in (-1, 0, 1):
        for step in range(-18, 19):
            y, x = step * 620, step * 560
            if abs((y + PITCH_Y / 2) % PITCH_Y - PITCH_Y / 2) > 1500:
                slab(road * PITCH_X, y, 0, 16, 300, 3, 'RoadPaint', False, 'Markings')
            if abs((x + PITCH_X / 2) % PITCH_X - PITCH_X / 2) > 1500:
                slab(x, road * PITCH_Y, 0, 300, 16, 3, 'RoadPaint', False, 'Markings')
        for cross in (-1, 0, 1):
            for bar in range(-5, 6):
                for side in (-1, 1):
                    slab(road * PITCH_X + bar * 190, cross * PITCH_Y + side * 1250, 0, 95, 380, 3, 'RoadPaint', False, 'Markings')
    for road in (-1, 0, 1):
        for row in ROWS:
            for side in (-1, 1):
                for end in (-1, 1):
                    mesh(LAMP, road * PITCH_X + side * 1180, row * PITCH_Y + end * 1100, 15, 180 if side > 0 else 0, solid=False)


def cover():
    for x, y, yaw in [(500, -8300, 10), (-600, -4600, 82), (700, -2600, 95), (-500, 1500, 5), (650, 4900, 88), (-700, 7900, 15),
                      (-5300, -3600, 90), (-6200, 2600, 0), (-5400, 5000, 80), (5300, -4800, 5), (6200, 900, 90), (5400, 4000, 10),
                      (2900, 500, 90), (-2900, -500, 0), (3000, 5900, 5), (-2800, 6900, 88)]:
        mesh(rng.choice(CONTAINERS), x, y, 0, yaw)
        if rng.random() < .35:
            mesh(rng.choice(CONTAINERS), x, y, 290, yaw + rng.uniform(-6, 6))
    for x, y in [(-900, -7300), (300, -5200), (-300, 800), (5300, 2500), (-6100, -5200), (900, 7000), (-3600, 200), (2500, -300)]:
        for index in range(3):
            mesh(BARRIER, x + index * 195, y, 0, 0)
        mesh(BARREL, x - 260, y + 40)


def street_end(x, y, along_x):
    """Container wall, an invisible blocker, and a backdrop building past it."""
    out = 1 if (x if along_x else y) > 0 else -1
    for lane in range(-2, 3):
        offset = lane * 610
        spot = (x, y + offset) if along_x else (x + offset, y)
        for level in range(2 if lane % 2 else 3):
            mesh(rng.choice(CONTAINERS[:2]), *spot, level * 290, (0 if along_x else 90) + rng.uniform(-2, 2), folder='Edge')
    blocker = slab(x, y, 2000, 260 if along_x else 3400, 3400 if along_x else 260, 4000, 'Concrete', folder='Edge')
    blocker.set_actor_hidden_in_game(True)
    blocker.static_mesh_component.set_editor_property('cast_shadow', False)
    blocker.static_mesh_component.set_collision_response_to_channel(unreal.CollisionChannel.ECC_VISIBILITY, unreal.CollisionResponseType.ECR_IGNORE)
    away = (x + out * 4300, y) if along_x else (x, y + out * 4600)
    building(*away, rng.choice(KITS), rng.randint(4, 8), 'Backdrop')


def lighting():
    sun = spawn(unreal.DirectionalLight, 0, 0, 5000, 52, 'Lighting', -40)
    light = sun.light_component
    light.set_mobility(unreal.ComponentMobility.MOVABLE)
    light.set_editor_properties({'intensity': 7.0, 'light_color': unreal.Color(r=255, g=226, b=190, a=255), 'atmosphere_sun_light': True})
    spawn(unreal.SkyAtmosphere, 0, 0, folder='Lighting')
    sky = spawn(unreal.SkyLight, 0, 0, 3000, folder='Lighting').light_component
    sky.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky.set_editor_properties({'real_time_capture': True, 'intensity': 1.6})
    fog = spawn(unreal.ExponentialHeightFog, 0, 0, 0, folder='Lighting').component
    fog.set_editor_properties({'fog_density': .012, 'fog_height_falloff': .08})
    volume = spawn(unreal.PostProcessVolume, 0, 0, folder='Lighting')
    volume.set_editor_property('unbound', True)
    settings = volume.get_editor_property('settings')
    settings.set_editor_properties({'override_bloom_intensity': True, 'bloom_intensity': .55, 'override_vignette_intensity': True,
                                    'vignette_intensity': .35, 'override_motion_blur_amount': True, 'motion_blur_amount': .12,
                                    'override_auto_exposure_method': True, 'auto_exposure_method': unreal.AutoExposureMethod.AEM_HISTOGRAM,
                                    'override_auto_exposure_min_brightness': True, 'auto_exposure_min_brightness': -1.5,
                                    'override_auto_exposure_max_brightness': True, 'auto_exposure_max_brightness': 3.0,
                                    'override_auto_exposure_bias': True, 'auto_exposure_bias': .4})
    volume.set_editor_property('settings', settings)


def main():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    exists = unreal.EditorAssetLibrary.does_asset_exist(MAP)
    if exists and os.environ.get('REBUILD_CITY') != '1':
        unreal.log('CityCombat exists; set REBUILD_CITY=1 to regenerate it.')
        return
    if exists:
        levels.load_level(MAP)
        actors.destroy_actors([a for a in actors.get_all_level_actors() if not isinstance(a, unreal.WorldSettings)])
    elif not levels.new_level(MAP):
        raise RuntimeError('Failed to create map')
    streets()
    blocks()
    cover()
    for road in (-1, 0, 1):
        for side in (-1, 1):
            street_end(side * EDGE_X, road * PITCH_Y, True)
            street_end(road * PITCH_X, side * EDGE_Y, False)
    lighting()
    spawn(unreal.PlayerStart, 0, -10300, 200, 90, 'Gameplay')
    for x, y, yaw in ENEMIES:
        spawn(unreal.EnemyMech, x, y, 200, yaw, 'Gameplay')
    if not levels.save_current_level():
        raise RuntimeError('Failed to save map')
    unreal.log(f'MAP COMPLETE {len(actors.get_all_level_actors())} actors')


main()
