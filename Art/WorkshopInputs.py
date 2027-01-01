"""Audit the physical Gunsmith art and its editable source set.
python -B Art/WorkshopInputs.py --source
python -B Art/WorkshopInputs.py --archive Fluxfall-1.3.0-Source.zip
"""
from pathlib import Path
import argparse,sys
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parents[1]
def models():
    # Trigger, sling, buffer spring, sensor and throw lever.
    for group in range(5):
        for part in range(1,9):yield f'fit_motion_{group}_{part}'
    for station in ('muzzle','barrel','grip','mag','stock','laser'):
        for k in range(1,9):yield f'fit_{station}_{k}'
    yield from ('fit_ray','fit_dot','fit_grip_sleeve','trinket_pin')
    for i in range(1,9):
        for k in range(1,4):yield f'trinket_{i}_{k}'
    for slot in 'quay beacon zenith shoe iron reflex point scout range nocturne marksman sniper'.split():
        yield 'optic_'+slot
    yield 'chased_courier_preview'
    for i,name in enumerate(('sniper ak revolver scatter coil rotary vector pulse lance hammer fang cannon '
                             'prism vortex breaker needle cyclone').split(),5):
        parts=['frame','mag','preview']
        if i<=9 or i==12:parts.append('machined_preview')
        if i>=13:parts.append('action')
        for part in parts:yield f'chased_{name}_{part}'
def inputs():
    for name in models():yield f'Content/Models/{name}.tri'
    for key in ('Fittings','Trinkets'):yield f'Content/Portraits/{key}.png'
    for key in ('FiringHardware','Trinkets','Chasing','WorkshopFittings','LensGallery','OculusStudio'):yield f'Art/{key}.blend'
    for key in ('FiringHardware Trinkets TrinketSeat TrinketFit Chasing ChasingCheck ChasingCuts ChasingStudio '
                'WorkshopInputs WorkshopSeat WorkshopFitCheck WorkshopContact WorkshopForge WorkshopStudio WorkshopMaterial WorkshopTile '
                'AuroraForge TackleForge TallyPose TallySeat ArgentContacts Argent LensMill LensQA LensGallery '
                'OculusData OculusFit OculusGlass OculusProbe OculusQA OculusTrim OculusStudio').split():
        yield f'Art/{key}.py'
    for key in ('WorkshopRig CharmRig OpticMount OpticZoom FluxGlassHUD ChasingFinish').split():
        for ext in ('h','cpp'):yield f'Source/Flux/{key}.{ext}'
    for key in ('CharmRigCheck WorkshopRigTests WorkshopTrial LensTests LensTrial OpticTrial').split():
        yield f'Source/Flux/{key}.cpp'
    for key in ('WorkshopSeats TrinketSeats ChasingCuts LensParts OpticFits OpticCuts').split():
        yield f'Source/Flux/{key}.inl'
    for key in ('Chasing LensAssembly LensRecipe LensStroke OpticRules').split():
        yield f'Source/Flux/{key}.h'
    yield 'Art/Oculus.md'
    yield 'Art/ReceiverFittings.md'
def run():
    if not __debug__:raise SystemExit('Run without -O to retain source checks.')
    cli=argparse.ArgumentParser()
    cli.add_argument('--source',action='store_true')
    cli.add_argument('--archive',type=Path)
    options=cli.parse_args()
    anchors=list(inputs())
    assert len(anchors)==len(set(anchors)) and len(set(models()))==195
    for key in anchors:
        p=root/key
        assert p.is_file() and p.stat().st_size>0,key
        if key.endswith('.py'):compile(p.read_bytes(),key,'exec')
    print('PASS',len(anchors),'receiver source inputs including 195 meshes')
    if options.source or options.archive:
        sys.path.insert(0,str(root/'Rounds'))
        import BundleSource
    if options.source:
        files=BundleSource.enumerate_files()
        assert not set(anchors)-set(files),sorted(set(anchors)-set(files))
        print('PASS source bundle enumeration',len(anchors),'of',len(files))
    if options.archive:
        import zipfile
        with zipfile.ZipFile(options.archive) as archive:
            members=archive.namelist()
            for path in anchors:
                found=[x for x in members if x==path or x.endswith('/'+path)]
                if len(found)!=1:raise ValueError('Expected one archive member for '+path)
                # Compare the exact release representation, including cleaned Blender scenes.
                src=root/path
                expected=BundleSource.portable_bytes(path,src)
                if expected is None:expected=src.read_bytes()
                if archive.read(found[0])!=expected:raise ValueError('Archive bytes differ for '+path)
        print('PASS archive byte comparison',len(anchors))
if __name__=='__main__':run()
