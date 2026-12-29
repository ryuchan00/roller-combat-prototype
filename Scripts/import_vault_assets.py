"""Copy city kits and sounds (with dependencies) from the Epic vault cache.

Usage: python -I import_vault_assets.py <VaultCache dir> <project Content dir> [--dry]
"""
import os
import re
import shutil
import sys

KITS = ['Building/SF/A', 'Building/NY/H', 'Building/CH/D']
PROPS = ['Prop/Kit_StreetLamp_A', 'Prop/Kit_Barricade_A', 'Prop/CONSTRUCTION/Kit_ShippingContainer',
         'Prop/FWY/Kit_FWYBarrier']
REFERENCE = re.compile(rb'/Game/[A-Za-z0-9_/\-]+')


SOUNDS = {
    'ShooterGame_4.27/data/Content': [
        '/Game/Sounds/Impacts/SCue_Impt_Bullet_Default',
        '/Game/Sounds/Impacts/SCue_Impt_Bullet_Metal',
        '/Game/Sounds/Impacts/SCue_Impt_Launcher',
        '/Game/Sounds/Weapons/AssultRifle/SCue_AR_Reload',
        '/Game/Sounds/Weapons/GrenadeLauncher/SCue_Launcher_Shoot',
        '/Game/Sounds/Footsteps/SCue_FS_Metal'],
}


def resolve(root, package):
    """FName numbers are stored apart from the text, so X may mean X_0, X_1..."""
    base = os.path.join(root, package[len('/Game/'):])
    if os.path.isfile(base + '.uasset'):
        return [package]
    folder, stem = os.path.split(base)
    if not stem or not os.path.isdir(folder):
        return []
    numbered = re.compile(re.escape(stem) + r'_\d+\.uasset$', re.I)
    parent = package.rsplit('/', 1)[0]
    return [f'{parent}/{n[:-7]}' for n in os.listdir(folder) if numbered.match(n)]


def closure(root, seeds):
    found, pending = {}, list(seeds)
    while pending:
        package = pending.pop()
        if package in found:
            continue
        path = os.path.join(root, package[len('/Game/'):] + '.uasset')
        found[package] = path
        with open(path, 'rb') as handle:
            names = {m.decode() for m in REFERENCE.findall(handle.read())}
        for name in names:
            pending.extend(resolve(root, name))
    return found


def seeds(root):
    for kit in KITS + PROPS:
        for folder, _, files in os.walk(os.path.join(root, kit)):
            if os.path.basename(folder).lower() != 'mesh':
                continue
            for name in files:
                if name.endswith('.uasset') and 'decal' not in name.lower():
                    rel = os.path.relpath(os.path.join(folder, name[:-7]), root)
                    yield '/Game/' + rel.replace(os.sep, '/')


def copy(assets, target, dry):
    size = sum(map(os.path.getsize, assets.values())) / 1e9
    print(f'{len(assets)} assets, {size:.2f} GB')
    for package, path in assets.items():
        output = os.path.join(target, package[len('/Game/'):] + '.uasset')
        if dry or os.path.exists(output):
            continue
        os.makedirs(os.path.dirname(output), exist_ok=True)
        shutil.copyfile(path, output)


def main():
    vault, target, dry = sys.argv[1], sys.argv[2], '--dry' in sys.argv
    city = os.path.join(vault, 'CitySample_5.4/data/Content')
    copy(closure(city, seeds(city)), target, dry)
    for folder, packages in SOUNDS.items():
        root = os.path.join(vault, folder)
        copy(closure(root, packages), target, dry)


if __name__ == '__main__':
    main()
