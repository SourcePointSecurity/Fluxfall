"""Build the three atmospheric event assemblies and their working studio."""
import sys
sys.dont_write_bytecode=True
from pathlib import Path
home=Path(__file__).resolve().parent
sys.path.insert(0,str(home))
import argparse,importlib,json
from Sculpt import *
cli=argparse.ArgumentParser()
cli.add_argument('mode',choices=['draft','final','export'],default='export',nargs='?')
cli.add_argument('--out',type=Path,default=Path.cwd()/'AtlasExport')
cli.add_argument('--models',type=Path)
cli.add_argument('--source',type=Path)
cli.add_argument('--shots',nargs='+',default=['Approach'])
cli.add_argument('--only',type=int,nargs='+',default=[1,2,3])
cli.add_argument('--size',type=int,default=800)
cli.add_argument('--samples',type=int,default=12)
cli.add_argument('--threads',type=int,default=4)
args=cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
out=args.out.resolve()
models=(args.models or out/'Models').resolve()
source=(args.source or out).resolve()
for d in (models,out,source):d.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
names={1:'Hearthrift',2:'Frostharp',3:'Rainwright'}
tables={};curtains={};scenes={}
for i,c in enumerate(args.only):
    art=importlib.import_module(names[c])
    parts,sheets=art.make()
    sc=bpy.context.scene if i==0 else bpy.data.scenes.new(art.title)
    sc.name=art.title
    assemblies=bpy.data.collections.new('01   Assembly   /   '+art.name)
    sc.collection.children.link(assemblies)
    active=[part.mesh(assemblies,art.lamps) for part in parts]
    print(art.name,'sizes',[len(o.data.polygons) for o in active],flush=True)
    records=[export(o,models) for o in active]
    tables[c]=dict(name=art.name,parts=records)
    curtains[c]=sheets
    scenes[c]=(sc,active,art)
    air=sum(len(r.grid()[1]) for r in sheets)
    print(art.name,sum(r['faces'] for r in records),'opaque',air,'atmosphere triangles',flush=True)
if sorted(args.only)==[1,2,3]:
    header(tables,curtains,source/'AtlasCatalog.h')
(out/'Catalog.json').write_bytes((json.dumps(tables,indent=1)+'\n').encode('ascii'))
if args.mode!='export':
    import Studio
    Studio.finish(args,out,scenes,curtains)
