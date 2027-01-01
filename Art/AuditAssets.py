"""Read-only Fluxfall source and Windows staging manifest audit. Python 3.10+."""
from pathlib import Path
from collections import Counter
from zipfile import BadZipFile,ZipFile
import argparse,ast,sys,struct,math,re,zlib
from contextlib import ExitStack
from itertools import chain

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('source',type=Path,help='Source tree or source zip')
parser.add_argument('--package',type=Path,help='Windows package folder, zip, or UFS manifest')
parser.add_argument('--launch',action='store_true',help='Require the complete set of launch and update art anchors')
parser.add_argument('--full',action='store_true',help='Scan every model row, reel frame, PCM stream, PNG chunk and source ZIP CRC')
args=parser.parse_args() if __name__=='__main__' else None
problems=[]
def problem(s):
    problems.append(s)
    if len(problems)<=35:print('ERROR',s)

def files(p,stack):
    if p.is_dir():
        # Deliberately avoid Saved, logs, intermediate targets and DDC.
        if (p/'Content').is_dir() and (p/'Art').is_dir():
            seq=chain((p/'Content').rglob('*'),(p/'Art').rglob('*'))
            if args.launch and p==args.source:
                seq=chain(seq,(p/key for key in METADATA if not key.startswith('Source/')),
                          (f for f in (p/'Source/Flux').rglob('*') if f.suffix in NATIVE))
        else:seq=p.rglob('*')
        for f in seq:
            if f.is_file():yield f.relative_to(p).as_posix(),f.stat().st_size,lambda f=f:f.open('rb')
    elif p.suffix.lower()=='.zip':
        z=stack.enter_context(ZipFile(p))
        if args.full and p==args.source:
            bad=z.testzip()
            if bad:problem('CRC failure '+bad)
        for entry in z.infolist():
            if not entry.is_dir():yield entry.filename.replace('\\','/'),entry.file_size,lambda e=entry:z.open(e)
    elif p.is_file():
        yield p.name,p.stat().st_size,lambda:p.open('rb')
    else:raise FileNotFoundError(p)

exts={'Models':'.tri','Audio':'.pcm','Portraits':'.png','Finish':'.uasset','Reels':'.ffr'}
PACKED='Content/Models/CombatParts.ffg'
SPLASH='Content/Splash/Splash.png'
STAGER='Rounds/StageReels.py'
NATIVE=('.cpp','.inl','.h')
ATLASES=('CallingMarks','CallingGlyphs','CastActions')
METADATA=('Config/DefaultGame.ini',STAGER)+tuple('Source/Flux/'+n for n in (
    'AcousticBank.h','AudioFX.cpp','ArmatureAssets.inl','ArmatureLayouts.inl',
    'ArsenalRegister.inl','ArsenalCatalog.inl','OperatorModels.inl','OperatorData.inl','KeelModels.inl','KeelMotion.inl','CrewPanel.cpp',
    'DeckhandsTrim.inl','DeckhandsSoles.inl','Deckhands.h','AfterimageRig.cpp',
    'HighcourtArt.inl','SignatureMoments.h','VocationRules.h','AetherBursts.cpp',
    'VocationSeasClasses.inl','VocationSeasMoments.inl','ShorePetShapes.inl','LagoonKit.cpp','Fairwind.cpp','ChannelLife.cpp',
    'ArsenalMetal.h','HighcourtArt.cpp','OperatorModels.cpp','Wardrobe.cpp'))
def clean(s):
    # A loose source file can already start at the project root and contain
    # a second Art directory, e.g. Art/Breakwater/Art/Breakwater.blend.
    path=s.replace('\\','/')
    root=re.search(r'(?:^|/)(?:Content|Art|Source/Flux)/',path)
    if root:return path[root.start():].lstrip('/')
    for key in METADATA:
        if ('/'+path).endswith('/'+key):return key
    return path
def shipping(s):
    return s==PACKED or any(s.startswith('Content/'+k+'/') and s.lower().endswith(e) for k,e in exts.items())
def triangle(line):
    t=line.split()
    if len(t)!=12:return False
    try:
        if not all(0<=int(c)<=255 for c in t[:3]):return False
        return all(math.isfinite(float(x)) for x in t[3:])
    except ValueError:return False


# RailArt::Read has a deliberately stricter layout than FluxShapeData.
# A power can fire and pass non-rendering tests even when its glyph is
# rejected. Scan the COMPLETE bindable set, also in the quick release pass.
ESCORT_PREFIXES=('glyph_','calling_actor_','wildsignal_','shore_',
                  'den_faro_','den_gasket_','den_tock_','partner_rime_',
                  'partner_brim_','partner_fin_','partner_mica_','partner_lux_',
                  'skypet_nori_','skypet_cirrus_','mech_')
RAIL_ROW=re.compile(rb'(?:[0-9]{1,3}[ \t]+){3}(?:-?[0-9]{1,3}(?:\.[0-9]{1,3})?[ \t]+){8}-?[0-9]{1,3}(?:\.[0-9]{1,3})?')
def escort_file(path,size,op):
    count=plain=0
    if size>1024*1024:problem('Overlarge mounted mesh '+path);return
    with op() as f:
        for k,row in enumerate(f,1):
            row=row.strip(b' \t\r\n')
            if not row:continue
            count+=1
            if not RAIL_ROW.fullmatch(row):
                problem(f'{path} row {k} needs strict three-place model data');return
            tokens=row.split()
            rgb=tuple(map(int,tokens[:3]))
            if max(rgb)>255 or (rgb[0]==255 and rgb not in ((255,240,255),(255,53,92))):
                problem(f'{path} invalid lamp ID at {k}');return
            plain+=rgb!=(255,53,92)
            a,b,c,d,e,g,h,i,j=map(float,tokens[3:])
            if max(abs(a),abs(b),abs(c),abs(d),abs(e),abs(g),abs(h),abs(i),abs(j))>160:
                problem(f'{path} unbounded vertex at {k}');return
            x,y,z=d-a,e-b,g-c
            u,v,w=h-a,i-b,j-c
            if (y*w-z*v)**2+(z*u-x*w)**2+(x*v-y*u)**2<1.e-9:
                problem(f'{path} degenerate mounted triangle at {k}');return
    if not 0<plain<=count<=9300:problem(f'{path} invalid plate or empty shell ({count})')


def texture_size(name):
    if name in ('T_Coinsmith','T_Highcourt','T_Lacquer','T_MechPlate','T_OpWeave','T_Whitewater'):return 4096
    return 2048


def portrait_spec(name):
    # The game samples fixed atlas cells. A correctly named file of the
    # wrong size or colour mode would crop or obscure icons.
    if name in NEW_OPERATORS:return 1120,1280,6
    if name.startswith('Keel') and name[4:] in FIRST_WATCH:return 1344,1536,6
    if name in 'Vega Moss Lux Flint Nyx Sol Rook Iris'.split():return 672,768,6
    if name in 'Beryl Briar Cairn Echo Ferris Juno Kest Kora Lyra Orris Rill Suri Tern Vale'.split():return 1008,1152,6
    if name.startswith('Battalion'):return 576,576,6
    if name.startswith('Beacon'):return 640,400,6
    if name.startswith('Caravan') or name in ('Moonsail','Plate7','Plate8','Plate9','Plate10'):return 640,640,6
    if name.startswith('Tackle'):return 720,360,6
    if name.startswith('Inlay'):return 740,740,6
    if name.startswith('HuntCore'):return 768,576,6
    if re.fullmatch('Pet(1[1-9]|20)',name):return 1536,1536,6
    if name=='HighSeasMarks':return 1152,768,6
    if name=='HighSeasGlyphs':return 2880,640,6
    if name=='CrewWall':return 1920,1320,6
    if name=='Frontier':return 1254,1254,2
    if name.startswith('Pet') or name in ('Focus7','Focus8','Furnaceback','Rayvolt'):return 768,768,6
    if name.startswith('GuardianHeart'):return 896,896,2
    if name in ('Departure2','Journeys','Vaults'):return 1024,1536,2
    if name=='Departure6':return 1470,600,6
    if name=='Departure5' or name.startswith('Estuary'):return 972,384,6
    if name.startswith('Departure'):return 960,384,2
    if name.startswith('BrassIsles'):return 1024,896,2
    if name.startswith('Passage'):return 1280,720,2
    if re.fullmatch(r'Watch\d+',name):return 1280,800,6
    if name.startswith('Loom'):return (2022 if name=='Loom2' else 2021),778,2
    if name.startswith('Tandem'):return 1200,768,6
    return dict(Festival=(1024,1024,6),EdgeArts=(1024,3840,6),CastActions=(1152,960,6),
                CallingMarks=(2304,1536,6),Trinkets=(2400,160,6),BenchExpansion=(2400,800,6),
                Fittings=(2400,960,6),CallingGlyphs=(2880,2560,6),Splash=(1200,400,2)).get(name,(512,512,6))


def png_file(path,size,op):
    with op() as f:
        header=f.read(33)
        if len(header)!=33 or not header.startswith(b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR'):
            problem('Invalid PNG '+path);return
        w,h,depth,mode=struct.unpack('>IIBB',header[16:26])
        if (not w or not h or (args.launch and
                (depth!=8 or (w,h,mode)!=portrait_spec(Path(path).stem)))):
            problem(f'Unexpected PNG atlas size or format {w}x{h}, {depth}-bit mode {mode} '+path)
        if zlib.crc32(header[12:29])!=int.from_bytes(header[29:],'big'):
            problem('PNG header CRC mismatch '+path);return
        if not args.full:return
        has_image=False
        while f.tell()<size:
            pos=f.tell()
            chunk=f.read(8)
            count=int.from_bytes(chunk[:4],'big')
            if len(chunk)!=8 or count>size-pos-12 or count>64<<20:break
            kind=chunk[4:]
            crc=zlib.crc32(f.read(count),zlib.crc32(kind))
            if crc!=int.from_bytes(f.read(4),'big'):
                problem(f'Bad PNG chunk CRC at {pos} '+path);return
            if kind==b'IDAT' and count:has_image=True
            if kind==b'IEND':
                if has_image and count==0 and f.tell()==size:return
                break
        problem('Missing image data or bad PNG length '+path)


def unreal_file(path,size,op,dependencies):
    name=Path(path).stem
    with op() as f:
        header=f.read(65536)
        if size<8:problem('Truncated UE asset '+path);return
        f.seek(-4,2)
        if header[:4]!=b'\xc1\x83\x2a\x9e' or f.read(4)!=header[:4]:
            problem('Invalid UE package header or tail '+path);return
    if not args.launch:return
    kind=dict(T=b'Texture2D',TC=b'TextureCube',M=b'Material',NS=b'NiagaraSystem').get(name.partition('_')[0])
    if not kind or kind not in header or ('/Game/Finish/'+name).encode() not in header[:8192]:
        problem('UE package name or asset class mismatch '+path)
    if kind in (b'Texture2D',b'TextureCube'):
        side=texture_size(name)
        dims='4096x2048' if kind==b'TextureCube' else f'{side}x{side}'
        if b'\0'+dims.encode()+b'\0' not in header:problem('Expected texture '+dims+' in '+path)
    if dependencies is not None:
        dependencies[name]={key.decode() for key in re.findall(rb'/Game/Finish/([A-Za-z0-9_]+)',header)}-{name}


def reel_file(path,size,op):
    with op() as f:
        header=f.read(20)
        if len(header)!=20:problem('Invalid reel '+path);return
        tag,w,h,hz,n=struct.unpack('<5I',header)
        if (tag not in (0x314c5246,0x324c5246) or not 2<=n<=140 or not 6<=hz<=30
                or w*9!=h*16 or not 256<=w<=1280 or not 144<size<24<<20):
            problem('Invalid reel header '+path);return
        if Path(path).name.startswith('warden') and (tag!=0x324c5246 or (n,hz)!=(48,16)):
            problem('Expected marked 48-frame Warden take at 16 Hz '+path);return
        lengths=f.read(4*n)
        if len(lengths)!=4*n:problem('Truncated reel '+path);return
        frames=struct.unpack('<%dI'%n,lengths)
        if min(frames)<=128 or max(frames)>524288 or 20+4*n+sum(frames)+4*(tag==0x324c5246)!=size:
            problem('Invalid reel lengths '+path);return
        if args.full:
            for i,length in enumerate(frames):
                frame=f.read(length)
                if not frame.startswith(b'\xff\xd8') or not frame.endswith(b'\xff\xd9'):
                    problem(f'Bad JPEG frame {i} '+path);return
        if tag==0x324c5246:
            if not args.full:f.seek(size-4)
            if struct.unpack('<I',f.read(4))[0]>=n:problem('Bad reel cue '+path)
        elif Path(path).name.startswith(('path','skill','foe','form','echo','power')):problem('Missing effect cue '+path)


def inspect(path,size,op,dependencies=None):
    if size<=0:problem('Empty '+path);return
    if path.endswith('.tri'):
        if Path(path).stem.startswith(ESCORT_PREFIXES):return escort_file(path,size,op)
        found=False
        with op() as f:
            for k,row in enumerate(f,1):
                if not row.strip():continue
                found=True
                if not triangle(row):problem(f'{path} invalid triangle row {k}');break
                if not args.full:break
        if not found:problem('No triangles '+path)
    elif path.endswith('.png'):png_file(path,size,op)
    elif path.endswith('.pcm'):
        if size%2:problem('Odd 16-bit audio length '+path)
        with op() as f:
            first=f.read(4)
            if first==b'RIFF':problem('WAV header in raw PCM '+path)
            if args.full:
                active=any(first)
                for chunk in iter(lambda:f.read(65536),b''):
                    active=active or any(chunk)
                if not active:problem('Silent PCM '+path)
    elif path.endswith('.ffr'):reel_file(path,size,op)
    elif path.endswith('.uasset'):unreal_file(path,size,op,dependencies)
    elif path.endswith('.blend'):
        with op() as f:header=f.read(8)
        if size<128 or not header.startswith((b'\x28\xb5\x2f\xfd',b'BLENDER')):
            problem('Invalid Blender scene '+path)
    elif path.endswith('.tga'):
        with op() as f:header=f.read(18)
        side=texture_size(Path(path).stem)
        if (len(header)!=18 or header[:3]!=b'\0\0\2' or struct.unpack('<HHB',header[12:17])!=(side,side,32)
                or size-4*side*side not in (18,44)):
            problem(f'Expected {side}x{side} 32-bit source texture '+path)

# Deliberately independent of a source directory listing. The same catalog
# checks loose trees, arbitrary source ZIPs and unpacked Windows manifests.
FIRST_WATCH='Vega Moss Lux Flint Nyx Sol Rook Iris Tern Briar Lyra Beryl'.split()
DECKHANDS='echo ferris kora vale juno cairn rill orris suri kest'.split()
DECK_PIECES='thigh_l shin_l boot_l thigh_r shin_r boot_r'.split()
KEEL_PARTS='body head upper_l lower_l hand_l upper_r lower_r hand_r panel_l panel_r device waist thigh_l shin_l boot_l thigh_r shin_r boot_r stand pin fitting'.split()
NEW_OPERATORS = (
    'Ziva Garr Ione Hexa Omar Seya Nox Tycho Oona Brax Tala Orin Vexa Ulix Zeno '
    'Amra Ivo Reko Opia Wren Neve Doro Suko Jada Voss Myra '
    'Aris Beck Ceto Dian Enzo Faye Goro Hali Ivar Lumi Pax Yara'
).split()
RECEIVERS = (
    'abyssal analemma ananke barbel bellowsong bessemer briar calliope campana caroler '
    'celestine chancery chorister clawfoot coronet corsair cowrie croton cruet dross dulcet '
    'equinox estrella gemina gritter hardpan hazel janus kettle khepri kumquat lunette '
    'mackerel meteora morel murex narwhal nautilus nebula nectar nightshade oarfish '
    'obelisk octave orison paddle petrel pipefish quench rattlepin remora riser scarab '
    'serpentis skate snappea sorrel striker sundew sundial swage timbrel tocsin trawler '
    'tuyere whalefall wisteria '
    'gantline lanyard hawser marline rigger bowline splice ratline halyard carrick bower shackle '
    'deadeye clipper bobstay flemish sailmaker rimeguard floe albedo moraine niveus icefall firn '
    'nunatak glissade snowcap vitrice rookery facet driftglass halite skater whiteout'
).split()
MOUNT_PARTS='action cam frame iron mag pawl_l pawl_r preview rotor trigger'.split()
# One count per blueprint, matching the authored link table in ArmatureLayouts.inl.
ARMATURE_LINKS = tuple(map(int,
    '579595797957' '222222222222' '333333333333' '567556755675'
    '333333333333' '222222222222' '444444444444' '666666666666'
    '444444444444' '333333333333' '333333333333' '444444444444'
    '333333333333' '555555555555' '333333333333' '555555555555' '444444444444' '333333333333'))
HIGHCOURT_LINKS = (
    23,26,18,18,23,19,23,17,19,22,12,16,25,18,25,19,17,13,
    16,15,21,24,25,20,14,14,14,29,20,37,21,26,27,20,19,28)
CUE_TOTAL = 3240
SHORE_PETS = 'nacre ora skip rasp chit flit pogo coil burr silt'.split()
WILDLIFE = 'sailfish courier kingfisher'.split()
FLEET = 'karst caldera citadel spire arch beacon zeppelin glider caravel cutter tug'.split()
LAGOON = 'trade leeward atoll islet shell fan rush shingle star caisson fender bush'.split()

def shoreline_bones(name):
    yield from 'crest_l crest_r eye_l eye_r head hull jaw'.split()
    if name in ('ora','coil'):
        for tentacle in range(8):
            for joint in range(3):yield f'cord{tentacle}_{joint}'
        return
    if name in ('nacre','skip','burr','chit','pogo'):
        crab=name in ('chit','pogo')
        for limb in ('arm','shin','sole'):
            for number in range(6 if crab else 4):yield limb+str(number)
        if crab:yield from 'claw_l0 claw_l1 claw_r0 claw_r1 palm_l palm_r'.split()
        else:yield from ('pannier_l','pannier_r')
    else:
        yield from ('wing_l','wing_r')
        if name=='flit':yield from ('plume_l','plume_r')
    length=dict(nacre=1,skip=4,rasp=4,chit=0,flit=2,pogo=4,burr=5,silt=8)[name]
    for n in range(length):yield 'tail'+str(n)

SILENT_IDS = frozenset((204,435,518))  # Explicitly skipped by AudioFX.cpp.
REELS = dict(power=23,pilot=60,gun=168,edge=30,pet=20,spell=8,path=69,foe=15,warden=72,
             skill=414,form=138,echo=345)
COUNTS = dict(Models=10829, Audio=CUE_TOTAL-len(SILENT_IDS), Portraits=617, Finish=131, Blender=214, Packed=1)

def read_layout(text):
    # Read the literal from a source ZIP without executing code from that ZIP.
    tables=[n.value for n in ast.parse(text).body if isinstance(n,ast.Assign)
            and any(isinstance(t,ast.Name) and t.id=='LAYOUT' for t in n.targets)]
    if len(tables)!=1:raise ValueError('Expected one LAYOUT in '+STAGER)
    layout=ast.literal_eval(tables[0])
    if (not isinstance(layout,dict) or any(layout.get(k)!=v for k,v in REELS.items())
            or any(not isinstance(k,str) or not re.fullmatch('[a-z]+',k)
                   or type(v)!=int or not 1<=v<=9999 for k,v in layout.items())):
        raise ValueError('Unexpected release film layout in '+STAGER)
    return layout

def current_layout():
    return read_layout((Path(__file__).resolve().parents[1]/STAGER).read_text(encoding='utf-8-sig'))

def court_counts(text):
    """Read the engine's expected per-joint triangle counts and each chassis total."""
    groups=re.findall(r'inline constexpr FLink Joint(\d+)\[\]=\{(.*?)\n\};',text,re.S)
    cards=re.findall(r'^\s*\{(\d+),\d+,(\d+),(\d+),.*?,Joint(\d+)\},',text,re.M)
    if len(groups)!=len(HIGHCOURT_LINKS) or len(cards)!=len(groups):
        raise ValueError('Expected 36 complete Highcourt chassis')
    counts={}
    for i,((key,body),(boss,links,total,card),expected) in enumerate(zip(groups,cards,HIGHCOURT_LINKS)):
        values=list(map(int,re.findall(r'^\s*\{-?\d+,\d+,\d+,(\d+),',body,re.M)))
        if key!=f'{i:02d}' or card!=key or len(values)!=expected or int(links)!=expected or sum(values)!=int(total):
            raise ValueError('Wrong Highcourt links or triangle counts for Joint'+key)
        for j,count in enumerate(values):counts[f'hca_{key}_{j:02d}']=count
    if sum(counts.values())!=580360:raise ValueError('Highcourt triangle budget differs from exported rigs')
    return counts
SHADES = ('Arcadia','Cerulean','Ember','Gilt','Kintsugi','Mangrove')
ATELIER = ('Astral','Bell','Coal','Flint','Ivy','Knot','Nacre','Wing')
COURT_TINTS = ('Cinder','Arc','Brine','Sun','Void','Rime')
BATTALION = (0,1,2,3,4,7,8,9,10,15,16,17,18,19,20,27,28,29)
LEGACY_SCENES = (
    'ArcReview Arcanum ArmatureWorks Arsenal ArsenalWorks Battalion Beacon Bestiary Blackout '
    'Breadcrumb Breakline BreaklineReview Carillon Citadel Crucible Drift Eclipse EclipseReview '
    'Fathom FieldKite FlightDeck Focus ForgeReview Foundry Galleria Gear Glassworks Helix HighCourt '
    'HighcourtArt Highline HighlinePilots Hydra Ironclad Ironwork Kerbworks Kiln Lodestar Longreach Nightglass '
    'Operators Operators48 Orrery Outriders Pathfinders PrismMount Prismforge Proofroom Props '
    'Railhead Raincatcher Rainfront Receiver Regalia Regent RelicGallery Rootwake Siege Sightline '
    'Signal SignalWorks Slipstream Sounder Sovereigns Starfall StormGuard Tailor Tempest Transit '
    'Undertow UndertowStories Vector VectorInteriors Vigil WardBell Whitecap Wildhunt Windlass'
).split()


def new_models():
    for i in range(50):yield f'outlands_yard_{i:02d}'
    for piece in ('foot','drum','cage','vane','finial'):yield 'docklight_'+piece
    for i in range(12):
        for part in KEEL_PARTS:yield f'keel{i:02}_{part}'
    for name in DECKHANDS:
        for piece in (*DECK_PIECES,'stand'):yield f'{name}_snd_{piece}'
    for fish in WILDLIFE:
        for part in ('','_port','_star','_stern'):yield 'pool_'+fish+part
    for key in FLEET:yield 'fleet_'+key
    for key in LAGOON:yield 'lagoon_'+key
    for pet in SHORE_PETS:
        yield 'bond_'+pet
        for item in shoreline_bones(pet):
            for suffix in ('','_lo'):yield f'shore_{pet}_{item}{suffix}'
    for name in NEW_OPERATORS:
        stem=name.lower()
        yield stem
        yield 'deck_'+stem
        for part in ('device','head','stand','waist'):
            yield stem+'_'+part
        for part in ('boot','hand','lower','panel','shin','thigh','upper'):
            for side in ('l','r'):
                yield f'{stem}_{part}_{side}'
    for name in RECEIVERS:
        for part in MOUNT_PARTS:
            yield name+'_'+part
    for i,links in enumerate(ARMATURE_LINKS,144):
        yield f'armature{i}'
        yield f'armbody{i}'
        for j in range(links):yield f'armjoint{i}_{j}'
    for i in range(10):
        for part in ('collar','turn','pan','needle'):yield f'rain_{i:02d}_{part}'
    for i,links in enumerate(HIGHCOURT_LINKS):
        for j in range(links):yield f'hca_{i:02d}_{j:02d}'


def additional_sources():
    yield 'Art/CrewWall.ps1'
    for key in ('Founders.py','Keelworks.py','Keelworks.blend'):yield 'Art/'+key
    for key in ('Deckhands.py','DeckhandsStudio.py','DeckhandsAudit.py','Deckhands.blend'):yield 'Art/'+key
    for name in FIRST_WATCH:yield 'Content/Portraits/Keel'+name+'.png'
    yield 'Content/Portraits/CrewWall.png'
    for name in ('ArmatureTide','ArsenalTide','HighSeas','Lagoon','Operators60','ShorePets','Fairwind','BreakshoreCrest','Tidepool','Docklight','OutlandsYard'):
        yield f'Art/{name}.blend'
        yield f'Art/{name}.py'
    for key in ('Lagoon','LifelineWear','Fairwind','Spindrift','Mainsail'):yield f'Content/Finish/M_{key}.uasset'
    for name in ('LagoonMaterial CoastalGraph SpindriftMaterial MainsailMaterial CheckFinish FairwindMaterial LifelineBatch Operators60Foundry Operators60Motion Operators60Sounds '
                 'ShoreVoices ShoreStudio BakeShore BreakshoreCrestStudio FarVoices HighSeasCatalog HighSeasForge HighSeasSigns '
                 'HighSeasSounds HighSeasStudio ArsenalTideFit BreakshorePlate BreakshorePlateSound').split():
        yield 'Art/'+name+'.py'
    yield 'Art/ShorePoses.z'
    for key in ('Frontier','HighSeasGlyphs','HighSeasMarks'):yield f'Content/Portraits/{key}.png'
    for i in range(11,21):yield f'Content/Portraits/Pet{i}.png'
    yield 'Art/Skystep.py'
    yield PACKED
    yield SPLASH
    yield from METADATA
    for name in ATLASES:yield f'Art/{name}.svg'
    for name in LEGACY_SCENES:
        yield f'Art/{name}.blend'
    for name in ('AuditAssets validate WorkshopInputs CombatParts '
                 'ArmatureDesign ArmatureSpec ArmatureForge ArmatureStudio ArmatureVoices '
                 'ArsenalBake ArsenalDesign ArsenalForge ArsenalMetal ArsenalStudio ArsenalVoices '
                 'CallingActors CallingAtelier CallingMarks CallingGlyphs CastActions CallingSounds '
                 'ClassesCinema ClassesCinemaTest OperatorModels OperatorProfiles OperatorRoster '
                 'OperatorWeave OperatorBake OperatorSounds OperatorPortrait Operators48Foundry '
                 'Rainfront RainfrontSound PartnerForge PartnerMaterial PartnerStudio PartnerVoices '
                 'MantleForge MantleSound MechFoundry MechPlate MechBake MechSounds '
                 'Runearms RunearmsJoints RuneSounds GunLegacySound FieldcraftSound SpellVerseSound '
                 'SpellEvolutionSound HighcourtArtCheck HighcourtIndex HighcourtFinish HighcourtBake '
                 'HighcourtSound HighcourtFoundry HighcourtRoster').split():
        yield f'Art/{name}.py'
    for file in ('HighcourtCatalog.z','HighcourtArt.tsv','ClassesCinema.z','ClassesCinema.cpp',
                 'ClassesRehearsal.js','ClassesRoster.js'):
        yield 'Art/'+file
    for name in ('Cladding','Corona','Enamel','Fathom','Highcourt','Nightglass','ProofSurface',
                 'RainGlass','StarGlass','Whitewater'):
        yield f'Content/Finish/M_{name}.uasset'
    for name in ('Galleria','Nightglass','Whitewater','Workshop'):
        yield f'Content/Finish/T_{name}.uasset'
    for name in ('Argent','Assay','Cistern','Galleria','Lacquer','Millwork','Nightglass','Whitewater',
                 'Workshop','Str_Celeste','Str_Ember','Str_Lichen','Str_Rime'):
        yield f'Art/T_{name}.tga'
    for shade in SHADES:
        yield f'Art/T_Outfit{shade}.tga'
    for mark in ATELIER:
        yield f'Art/T_Atelier_{mark}.tga'
        yield f'Content/Finish/T_Atelier_{mark}.uasset'
    # Operator and Highcourt source images are reproducible by their
    # authored generators. Shipping uses the imported Unreal textures.
    for mark in (*SHADES,'Weave'):
        yield f'Content/Finish/T_Op{mark}.uasset'
    yield 'Content/Finish/T_Highcourt.uasset'
    for tint in COURT_TINTS:yield f'Content/Finish/T_Highcourt_{tint}.uasset'
    for name in ('Vega Moss Lux Flint Nyx Sol Rook Iris Tern Briar Lyra Beryl BenchExpansion'.split()
                 + NEW_OPERATORS):
        yield f'Content/Portraits/{name}.png'
    for name,ids in (('Battalion',BATTALION),('Focus',range(1,5)),('Moonwell',range(3)),
                     ('Plate',range(1,7)),('Prism',range(1,9)),('Relic',range(1,16)),
                     ('Skyvault',range(4)),('Vanguard',range(1,5))):
        for i in ids:yield f'Content/Portraits/{name}{i}.png'
    for cue in range(396):
        if cue not in SILENT_IDS:yield f'Content/Audio/{cue:02d}.pcm'


def highwater(layout=None):
    yield 'Art/Skystep.blend'
    yield 'Art/WildhuntForge.blend'
    yield 'Art/WildhuntForge.py'
    yield 'Art/WildhuntForgeStudio.py'
    for key in ('hull','tread','alloy','weapon','tome'):
        yield f'Content/Models/skystep_{key}.tri'
    # All runtime mounts, live hand and inspection fits, campaign sites
    # and full source scenes are required together for a complete release.
    import WorkshopInputs
    for p in WorkshopInputs.inputs():
        if p.startswith('Content/') or p.endswith('.blend'):yield p
    yield 'Content/Finish/M_Counterpoint.uasset'
    for key in ('CallingMarks','CallingGlyphs','CastActions'):
        yield f'Content/Portraits/{key}.png'
    # Only the first 23 classes use disk films. The other 4,171 actions
    # are generated by VocationCinema.cpp in Unreal and the browser.
    for kind,count in (current_layout() if layout is None else layout).items():
        digits=3 if kind in ('skill','form','echo') else 2
        for i in range(count):yield f'Content/Reels/{kind}{i:0{digits}d}.ffr'
    for stem in new_models():yield f'Content/Models/{stem}.tri'
    yield 'Art/Standards.blend'
    for shape in range(3):
        for wing in ("port","starboard"):yield f'Content/Models/standard_{shape}_{wing}.tri'
    for key in ('Filament','Coinsmith','MechPlate','Partner'):
        yield f'Content/Finish/M_{key}.uasset'
        for suffix in (('Rime','Brim','Fin','Mica','Lux') if key=='Partner' else ('',)):
            tex=key+('_'+suffix if suffix else '')
            yield f'Content/Finish/T_{tex}.uasset'
            yield f'Art/T_{tex}.tga'
    for model in ('MechFoundry','PartnerWorks'):
        yield f'Art/{model}.blend'
    yield 'Art/PartnerPoses.z'
    for family,count in enumerate((18,22,16,18,22),1):
        for index in range(count):
            for suffix in ('','_lo'):
                yield f'Content/Models/mech_{family}_{index:02d}{suffix}.tri'
    companion={
        'brim':'arm calf ember eye frill_l frill_r gill_l gill_r head heel hull jaw keel neck palm rudder thigh vane wrist',
        'fin':'barb disc elbow_l elbow_r eye_l eye_r head horn_l horn_r jaw keel link reed shoulder_l shoulder_r tip_l tip_r',
        'lux':'abdomen eye_l eye_r fan_l fan_r fore_l fore_r hand_l hand_r head hind_l hind_r leg_l leg_r silk_l silk_r siphon thorax',
        'mica':'arm calf crown eye head heel hip_l hip_r hull link mantle_l mantle_r neck palm scute spade spur thigh wrist',
        'rime':'arm bob calf ear_l ear_r eye head heel hull jaw neck palm plume ruff_l ruff_r thigh wrist',
    }
    for a,parts in companion.items():
        yield f'Content/Models/bond_{a}.tri'
        for p in parts.split():
            for suffix in ('','_lo'):yield f'Content/Models/partner_{a}_{p}{suffix}.tri'
    for i in range(6,11):yield f'Content/Portraits/Pet{i}.png'
    yield 'Art/FieldSuit.blend'
    yield 'Art/FieldSuitCycle.z'
    for part in 'hips spine chest neck upper fore palm thigh calf foot digit tip stage'.split():yield f'Content/Models/suit_{part}.tri'
    for i in range(60):yield f'Content/Models/suit_pilot_{i:02d}.tri'
    for i in range(320):yield f'Content/Models/suit_gear_{i:03d}.tri'
    for part in 'catch foot fork head'.split():yield f'Content/Models/springworks_jack_{part}.tri'
    for part in 'bell foot tongue yoke'.split():yield f'Content/Models/springworks_bell_{part}.tri'
    for part in 'bow cap flywheel foot'.split():yield f'Content/Models/springworks_reel_{part}.tri'
    for part in 'caliper crown dial lantern lens nave pendulum piston port portpin seal shank shoe starboard starpin stay thigh visor'.split():yield f'Content/Models/marshal_{part}.tri'
    for part in 'anchor bead bill buckle cab caudal chain comb crop derrick drum face flight fly foot guard hock jaw keel plume pulley ring rod roller rope rudder sail seed shuttle spine torch trace track upper vent'.split():yield f'Content/Models/lastwatch_{part}.tri'

    for i in range(120):yield f'Content/Models/calling{i:02d}.tri'
    for i in range(1,4):yield f'Content/Models/calling_crest{i}.tri'
    for i in range(360):yield f'Content/Models/glyph_{i:02d}.tri'
    for i in range(18):yield f'Content/Models/glyph_r{i:02d}.tri'
    for role,links in enumerate((7,7,7,5,17,8,9,9)):
        for index in range(links):
            for suffix in ('','_lo'):yield f'Content/Models/calling_actor_{role}_{index:02d}{suffix}.tri'
    for species,links in enumerate((11,14,13),1):
        for index in range(links):
            for suffix in ('','_lo'):yield f'Content/Models/wildsignal_{species}_{index:02d}{suffix}.tri'
    # Check every animated mount and both levels of detail for the
    # transforming enemies, including the small moving pieces.
    for stem in ('Ironfold', 'RivetArms', 'RivetGuard'):
        yield f'Art/{stem}.blend'
    for model, parts in (
        ('crawler', 'bore driver flue hull0 hull1 hull2 hull3 keel link pod0 pod1 pod2 pod3 shank shutter sight tail track yoke'),
        ('roller', 'clutch cradle elbow fan haunch hook iris nave0 nave1 nave2 nave3 ram rim0 rim1 rim2 rim3 sickle stilt talon')):
        for part in parts.split():
            for lod in ('', '_lo'):
                yield f'Content/Models/ironfold_{model}_{part}{lod}.tri'
    for archetype in 'bastion bulwark harvester lancer mender monk reaper sapper scorpion sentinel vanguard'.split():
        for lod in ('', '_mid', '_far'):
            yield f'Content/Models/rivearm_{archetype}{lod}.tri'
        for section in ('head', 'torso', 'upper'):
            yield f'Content/Models/rivetguard_{archetype}_{section}.tri'
    for weight in ('slim', 'standard', 'heavy'):
        yield f'Content/Models/rivearm_{weight}.tri'
    yield 'Art/Wildsignal.blend'
    yield 'Art/Wildcoast.blend'
    yield 'Art/Crownfall.blend'
    yield 'Art/CrownfallCycle.z'
    for form in ('regent','furnace','toll'):
        for part in ('hull heart diadem ring tail aft rivet sail shoulder_l shoulder_r wrist_l wrist_r '
                     'wing_l wing_r spar_l spar_r horn_l horn_r sash_l sash_r').split():
            yield f'Content/Models/cfall_{form}_{part}.tri'
    for court in 'prism shoal coal ember garden lantern'.split():
        for piece in ('gate','sky'):
            yield f'Content/Models/cfall_{court}_{piece}.tri'
    for key in ('salvo','arc','lance'):
        yield f'Content/Models/cfall_key_{key}.tri'
    yield 'Art/SaltVow.blend'
    yield 'Art/SaltVowCycle.z'
    for form in ('lance','vane','halo','mason'):
        for part in 'oyster mask belt shell port starboard fin sash thigh shin boot upper vambrace fist'.split():
            yield f'Content/Models/saltvow_{form}_{part}.tri'
    yield 'Art/Glasswing.blend'
    for form in ('glasswing','bellwing'):
        for part in 'hull iris blade lace horn tail keel femur tibia'.split():
            yield f'Content/Models/{form}_{part}.tri'
    yield 'Art/VictoryMantles.blend'
    yield 'Art/Tideplates.blend'
    yield 'Content/Finish/M_Tideplate.uasset'
    for mark in ('Hart','Crab','Drake','Chart'):
        yield 'Content/Models/tideplate_'+mark.lower()+'.tri'
        yield f'Art/T_Tide_{mark}.tga'
        yield f'Content/Finish/T_Tide_{mark}.uasset'
    for suit in range(1,6):
        for part in [f'{i:02}' for i in range(14)]+['crown','fin','dial']:
            yield f'Content/Models/victor_{suit:02}_{part}.tri'
    yield 'Art/GuardianHearts.blend'
    for i in range(3):yield f'Content/Portraits/GuardianHeart{i}.png'
    for form in ('hart','crab','drake'):
        for part in ('face','halo','rim'):yield f'Content/Models/heart_{form}_{part}.tri'
    yield 'Art/BrassIsles.blend' 
    for i in range(3):yield f'Content/Portraits/BrassIsles{i}.png'
    for form,parts in {'hart':'body collar head antler haunch shin crown',
        'crab':'body furnace mask arm claw thumb thigh hook',
        'dragon':'body neck head jaw plume fin spar wing talon'}.items():
        for part in parts.split():yield f'Content/Models/brassisl_{form}_{part}.tri'
    yield 'Art/CoastRun.blend'
    yield 'Content/Portraits/EdgeArts.png'
    for figure in ('stripe', 'geyser', 'paddle', 'ray', 'port', 'starboard', 'kite', 'standard', 'terrace', 'seed'):
        yield f'Content/Models/coastrun_{figure}.tri'
    for family in ('lava','tide','island','dune','team','hill'):
        for part in ('landmark','grove','coast'):
            if family!='team' or part!='coast':
                yield f'Content/Models/wildcoast_{family}_{part}.tri'
    yield 'Content/Finish/M_Wardrobe.uasset'
    for shade in ('Arcadia','Cerulean','Ember','Gilt','Kintsugi','Mangrove'):
        yield f'Content/Finish/T_Outfit{shade}.uasset'
    for stem in ('BondArts Broadside CallingActors CallingGlyphs CallingPins Canticles Causeway ConvoyGiants Crossrail GlassMarshal Highwater Archipelago Pressureworks Recasts WakeEngines '
                 'ShellBeasts Tackle ThreadGate').split():
        yield f'Art/{stem}.blend'
    for name in 'gannet killick snowline thresher fulmar catspaw polestar cutwater helmsman shearwater'.split():
        for part in 'action cam frame iron mag pawl_l pawl_r preview rotor trigger'.split():
            yield f'Content/Models/{name}_{part}.tri'
    for i in range(360):yield f'Content/Portraits/Tackle{i:02d}.png'
    for i in range(36):yield f'Content/Models/tackle{i:02d}.tri'
    for name in ('fist','cuff'):
        for variant in ('','_1','_2','_3'):yield f'Content/Models/tackle_{name}{variant}.tri'
    for stem,parts in (
        ('bond','cirrus faro gasket nori tock'),
        ('broadside','vane'),
        ('canticle','briar frost mirror relay skyfall starling sun surge wing_l wing_r'),
        ('convoy_ferry','anchor bridge drive gap hammer hull mark rod stack vent visor wheel'),
        ('convoy_ray','core fin fork halo hull line mark port relay rotor starboard tail'),
        ('crossrail','cliff_gate cliff_motion fen_gate fen_motion pad tram_gate tram_motion'),
        ('recast','eclipse ember fang fount frost mirror nest wire'),
        ('shell_kilncrab','arm claw heart hull jaw shin stack thigh'),
        ('shell_needletail','gun heart hull shin spine thigh tine wing'),
        ('threadgate','jamb sill wheel wing')):
        for part in parts.split():yield f'Content/Models/{stem}_{part}.tri'
    for theme in ('brine','fig','sun'):
        for part in ('frame','rose','wheel'):yield f'Content/Models/causeway_{theme}_{part}.tri'

def required(layout=None):
    from validate import legacy_model_names
    for stem in legacy_model_names():yield f'Content/Models/{stem}.tri'
    yield from additional_sources()
    yield from highwater(layout)
    # PennantsA
    yield 'Art/StormPennants.blend'
    for stem in """
        cis_stormseal_bolt_console cis_stormseal_buckler cis_stormseal_flame_console
    """.split():yield f'Content/Models/{stem}.tri'
    # LightTripA
    yield 'Art/Illuminator.blend'
    for stem in """
        cis_illuminator_bridge cis_illuminator_corona cis_illuminator_foot cis_illuminator_guide
        cis_illuminator_idle_lo cis_illuminator_lens_console cis_illuminator_reed cis_illuminator_swallow
    """.split():yield f'Content/Models/{stem}.tri'
    # SpillwayA
    yield 'Art/Sliprace.blend'
    yield 'Art/Sliprace.png'
    for stem in """
        sliprace_coin sliprace_grate sliprace_rotor sliprace_sluice
        sliprace_spray sliprace_tide
    """.split():yield f'Content/Models/{stem}.tri'
    # PrizewindA
    yield 'Art/Prizewind.blend'
    for stem in """
        cis_prizewind_bellows cis_prizewind_bellows_arm cis_prizewind_shuttle cis_prizewind_shuttle_arm
        cis_prizewind_turnkey cis_prizewind_turnkey_arm
    """.split():yield f'Content/Models/{stem}.tri'
    # CartoucheA
    yield 'Art/Cartouche.blend'
    yield 'Art/CartoucheStudy.png'
    for stem in """
        cartouche_bore_boot cartouche_bore_shield cartouche_dynamo_boot cartouche_dynamo_shield
        cartouche_locks_boot cartouche_locks_shield cartouche_nacre_boot cartouche_nacre_shield
        cartouche_spire_boot cartouche_spire_shield cartouche_weaver_boot cartouche_weaver_shield
    """.split():yield f'Content/Models/{stem}.tri'
    # CourtA
    yield 'Art/FoldedCourt.blend'
    yield 'Art/FoldedCourtStudy.png'
    for stem in """
        fold_gold_arm fold_gold_arm_lo fold_gold_back fold_gold_back_lo
        fold_gold_beater fold_gold_beater_lo fold_gold_drum fold_gold_drum_lo
        fold_gold_foot fold_gold_foot_lo fold_gold_heart fold_gold_heart_lo
        fold_gold_mantle_l fold_gold_mantle_l_lo fold_gold_mantle_r fold_gold_mantle_r_lo
        fold_gold_mask fold_gold_mask_lo fold_gold_shin fold_gold_shin_lo
        fold_gold_thigh fold_gold_thigh_lo fold_gold_tongue fold_gold_tongue_lo
        fold_gold_wrist fold_gold_wrist_lo fold_red_arm fold_red_arm_lo
        fold_red_back fold_red_back_lo fold_red_claw fold_red_claw_lo
        fold_red_foot fold_red_foot_lo fold_red_heart fold_red_heart_lo
        fold_red_mantle_l fold_red_mantle_l_lo fold_red_mantle_r fold_red_mantle_r_lo
        fold_red_mask fold_red_mask_lo fold_red_shin fold_red_shin_lo
        fold_red_talon fold_red_talon_lo fold_red_thigh fold_red_thigh_lo
        fold_red_wrist fold_red_wrist_lo fold_teal_arm fold_teal_arm_lo
        fold_teal_arrow fold_teal_arrow_lo fold_teal_back fold_teal_back_lo
        fold_teal_bow fold_teal_bow_lo fold_teal_draw fold_teal_draw_lo
        fold_teal_foot fold_teal_foot_lo fold_teal_heart fold_teal_heart_lo
        fold_teal_mantle_l fold_teal_mantle_l_lo fold_teal_mantle_r fold_teal_mantle_r_lo
        fold_teal_mask fold_teal_mask_lo fold_teal_shin fold_teal_shin_lo
        fold_teal_string fold_teal_string_lo fold_teal_thigh fold_teal_thigh_lo
        fold_teal_wrist fold_teal_wrist_lo fold_veil_arm fold_veil_arm_lo
        fold_veil_back fold_veil_back_lo fold_veil_crest_l fold_veil_crest_l_lo
        fold_veil_crest_r fold_veil_crest_r_lo fold_veil_heart fold_veil_heart_lo
        fold_veil_hind_l fold_veil_hind_l_lo fold_veil_hind_r fold_veil_hind_r_lo
        fold_veil_mantle_l fold_veil_mantle_l_lo fold_veil_mantle_r fold_veil_mantle_r_lo
        fold_veil_mask fold_veil_mask_lo fold_veil_silk_l fold_veil_silk_l_lo
        fold_veil_silk_r fold_veil_silk_r_lo fold_veil_tassel fold_veil_tassel_lo
        fold_veil_wand fold_veil_wand_lo fold_veil_wrist fold_veil_wrist_lo
    """.split():yield f'Content/Models/{stem}.tri'
    # SunprintA
    yield 'Art/Sunprint.blend'
    yield 'Content/Portraits/Kest.png'
    yield 'Content/Portraits/Suri.png'
    for stem in """
        deck_kest deck_suri kest kest_boot_l
        kest_boot_r kest_device kest_hand_l kest_hand_r
        kest_head kest_lower_l kest_lower_r kest_panel_l
        kest_panel_r kest_shin_l kest_shin_r kest_stand
        kest_thigh_l kest_thigh_r kest_upper_l kest_upper_r
        kest_waist suri suri_boot_l suri_boot_r
        suri_device suri_hand_l suri_hand_r suri_head
        suri_lower_l suri_lower_r suri_panel_l suri_panel_r
        suri_shin_l suri_shin_r suri_stand suri_thigh_l
        suri_thigh_r suri_upper_l suri_upper_r suri_waist
    """.split():yield f'Content/Models/{stem}.tri'
    # AfterstormA
    yield 'Art/AfterstormReceivers.blend'
    yield 'Art/AfterstormSamples.z'
    yield 'Art/AfterstormReceivers.jpg'
    yield 'Art/AfterstormField.jpg'
    for stem in """
        crosstie_action crosstie_cam crosstie_frame crosstie_iron
        crosstie_mag crosstie_pawl_l crosstie_pawl_r crosstie_preview
        crosstie_rotor crosstie_trigger mainspring_action mainspring_cam
        mainspring_frame mainspring_iron mainspring_mag mainspring_pawl_l
        mainspring_pawl_r mainspring_preview mainspring_rotor mainspring_trigger
        palisade_action palisade_cam palisade_frame palisade_iron
        palisade_mag palisade_pawl_l palisade_pawl_r palisade_preview
        palisade_rotor palisade_trigger turnstile_action turnstile_cam
        turnstile_frame turnstile_iron turnstile_mag turnstile_pawl_l
        turnstile_pawl_r turnstile_preview turnstile_rotor turnstile_trigger
    """.split():yield f'Content/Models/{stem}.tri'
    # Armorer
    yield 'Art/Armorer.blend'
    yield 'Content/Portraits/Plate10.png'
    yield 'Content/Portraits/Plate7.png'
    yield 'Content/Portraits/Plate8.png'
    yield 'Content/Portraits/Plate9.png'
    for stem in """
        plate10 plate7 plate8 plate9
    """.split():yield f'Content/Models/{stem}.tri'
    # AirworksA
    yield 'Art/Airworks.blend'
    yield 'Content/Finish/M_Anneal.uasset'
    for stem in """
        airworks_brine airworks_brine_rotor airworks_brine_trunk airworks_dynamo
        airworks_dynamo_rotor airworks_dynamo_trunk airworks_smelter airworks_smelter_rotor
        airworks_smelter_trunk
    """.split():yield f'Content/Models/{stem}.tri'
    # AtlasA
    yield 'Art/Atlas/Atlas.blend'
    yield 'Art/Atlas/Motion.z'
    yield 'Art/Atlas/T_AtlasStrata.tga'
    yield 'Content/Finish/T_AtlasStrata.uasset'
    yield 'Content/Finish/M_AtlasSurface.uasset'
    yield 'Content/Finish/M_AtlasRidge.uasset'
    yield 'Art/Atlas/Catalog.json'
    yield 'Content/Finish/M_Draft.uasset'
    yield 'Content/Finish/T_Draft.uasset'
    yield 'Art/T_Draft.tga'
    for stem in """
        atlas_frostharp atlas_frostharp_east atlas_frostharp_lift atlas_frostharp_summit
        atlas_frostharp_west atlas_hearthrift atlas_rainwright atlas_rainwright_left
        atlas_rainwright_right
    """.split():yield f'Content/Models/{stem}.tri'
    # TallyA
    yield 'Art/WeatherTally.blend'
    for stem in """
        beacon_tally_arm beacon_tally_hinge beacon_tally_kiln beacon_tally_kiln_l
        beacon_tally_kiln_r beacon_tally_storm beacon_tally_storm_l beacon_tally_storm_r
    """.split():yield f'Content/Models/{stem}.tri'
    # ThunderA
    yield 'Art/Furnaceback.blend'
    yield 'Art/Rayvolt/Rayvolt.blend'
    yield 'Content/Portraits/Furnaceback.png'
    yield 'Content/Portraits/Rayvolt.png'
    yield 'Art/KilnLOD.png'
    yield 'Art/KilnStudy.png'
    for stem in """
        furnaceback_arm furnaceback_arm_lo furnaceback_bellow furnaceback_bellow_lo
        furnaceback_ear_l furnaceback_ear_l_lo furnaceback_ear_r furnaceback_ear_r_lo
        furnaceback_eye furnaceback_eye_lo furnaceback_flue furnaceback_flue_lo
        furnaceback_fore furnaceback_fore_lo furnaceback_ham furnaceback_ham_lo
        furnaceback_heel furnaceback_heel_lo furnaceback_hood furnaceback_hood_lo
        furnaceback_kiln furnaceback_kiln_lo furnaceback_mantle furnaceback_mantle_lo
        furnaceback_maw furnaceback_maw_lo furnaceback_neck furnaceback_neck_lo
        furnaceback_nozzle furnaceback_nozzle_lo furnaceback_pad furnaceback_pad_lo
        furnaceback_root furnaceback_root_lo furnaceback_scour furnaceback_scour_lo
        furnaceback_skull furnaceback_skull_lo furnaceback_tusk_l furnaceback_tusk_l_lo
        furnaceback_tusk_r furnaceback_tusk_r_lo furnaceback_vent furnaceback_vent_lo
        rayvolt_arm_l rayvolt_arm_l_lo rayvolt_arm_r rayvolt_arm_r_lo
        rayvolt_barb rayvolt_barb_lo rayvolt_brow rayvolt_brow_lo
        rayvolt_cheek rayvolt_cheek_lo rayvolt_clasper_l rayvolt_clasper_l_lo
        rayvolt_clasper_r rayvolt_clasper_r_lo rayvolt_coil rayvolt_coil_lo
        rayvolt_crown rayvolt_crown_lo rayvolt_eye rayvolt_eye_lo
        rayvolt_fluke rayvolt_fluke_lo rayvolt_foil_l rayvolt_foil_l_lo
        rayvolt_foil_r rayvolt_foil_r_lo rayvolt_horn_l rayvolt_horn_l_lo
        rayvolt_horn_r rayvolt_horn_r_lo rayvolt_hub rayvolt_hub_lo
        rayvolt_keel rayvolt_keel_lo rayvolt_mask rayvolt_mask_lo
        rayvolt_root rayvolt_root_lo rayvolt_sail_l rayvolt_sail_l_lo
        rayvolt_sail_r rayvolt_sail_r_lo rayvolt_shutter rayvolt_shutter_lo
        rayvolt_spine rayvolt_spine_lo rayvolt_whip rayvolt_whip_lo
    """.split():yield f'Content/Models/{stem}.tri'
    # EscortA
    yield 'Art/DenSanctuary.blend'
    yield 'Art/Roost/Roost.blend'
    yield 'Content/Portraits/Pet1.png'
    yield 'Content/Portraits/Pet2.png'
    yield 'Content/Portraits/Pet3.png'
    yield 'Content/Portraits/Pet4.png'
    yield 'Content/Portraits/Pet5.png'
    for stem in """
        den_faro_arm den_faro_arm_lo den_faro_ear_l den_faro_ear_l_lo
        den_faro_ear_r den_faro_ear_r_lo den_faro_eye den_faro_eye_lo
        den_faro_front den_faro_front_lo den_faro_haunch den_faro_haunch_lo
        den_faro_head den_faro_head_lo den_faro_hock den_faro_hock_lo
        den_faro_horn_l den_faro_horn_l_lo den_faro_horn_r den_faro_horn_r_lo
        den_faro_hull den_faro_hull_lo den_faro_neck den_faro_neck_lo
        den_faro_rear den_faro_rear_lo den_faro_tuft den_faro_tuft_lo
        den_faro_wrist den_faro_wrist_lo den_gasket_door_l den_gasket_door_l_lo
        den_gasket_door_r den_gasket_door_r_lo den_gasket_drum den_gasket_drum_lo
        den_gasket_eye den_gasket_eye_lo den_gasket_femur den_gasket_femur_lo
        den_gasket_head den_gasket_head_lo den_gasket_hull den_gasket_hull_lo
        den_gasket_pedestal den_gasket_pedestal_lo den_gasket_tibia den_gasket_tibia_lo
        den_gasket_toe den_gasket_toe_lo den_tock_arm den_tock_arm_lo
        den_tock_ear_l den_tock_ear_l_lo den_tock_ear_r den_tock_ear_r_lo
        den_tock_eye den_tock_eye_lo den_tock_front den_tock_front_lo
        den_tock_haunch den_tock_haunch_lo den_tock_head den_tock_head_lo
        den_tock_hock den_tock_hock_lo den_tock_hull den_tock_hull_lo
        den_tock_neck den_tock_neck_lo den_tock_rear den_tock_rear_lo
        den_tock_tail den_tock_tail_lo den_tock_whisk_l den_tock_whisk_l_lo
        den_tock_whisk_r den_tock_whisk_r_lo den_tock_wrist den_tock_wrist_lo
        skypet_cirrus_arm_l skypet_cirrus_arm_l_lo skypet_cirrus_arm_r skypet_cirrus_arm_r_lo
        skypet_cirrus_crown skypet_cirrus_crown_lo skypet_cirrus_eye_l skypet_cirrus_eye_l_lo
        skypet_cirrus_eye_r skypet_cirrus_eye_r_lo skypet_cirrus_fan_l skypet_cirrus_fan_l_lo
        skypet_cirrus_fan_r skypet_cirrus_fan_r_lo skypet_cirrus_flight_l skypet_cirrus_flight_l_lo
        skypet_cirrus_flight_r skypet_cirrus_flight_r_lo skypet_cirrus_head skypet_cirrus_head_lo
        skypet_cirrus_jaw skypet_cirrus_jaw_lo skypet_cirrus_shell skypet_cirrus_shell_lo
        skypet_cirrus_tail skypet_cirrus_tail_lo skypet_cirrus_talon_l skypet_cirrus_talon_l_lo
        skypet_cirrus_talon_r skypet_cirrus_talon_r_lo skypet_cirrus_wrist_l skypet_cirrus_wrist_l_lo
        skypet_cirrus_wrist_r skypet_cirrus_wrist_r_lo skypet_nori_caudal skypet_nori_caudal_lo
        skypet_nori_eye_l skypet_nori_eye_l_lo skypet_nori_eye_r skypet_nori_eye_r_lo
        skypet_nori_fin skypet_nori_fin_lo skypet_nori_foot_l skypet_nori_foot_l_lo
        skypet_nori_foot_r skypet_nori_foot_r_lo skypet_nori_frill_l skypet_nori_frill_l_lo
        skypet_nori_frill_r skypet_nori_frill_r_lo skypet_nori_head skypet_nori_head_lo
        skypet_nori_jaw skypet_nori_jaw_lo skypet_nori_palm_l skypet_nori_palm_l_lo
        skypet_nori_palm_r skypet_nori_palm_r_lo skypet_nori_plume_l skypet_nori_plume_l_lo
        skypet_nori_plume_r skypet_nori_plume_r_lo skypet_nori_shell skypet_nori_shell_lo
        skypet_nori_silk_l skypet_nori_silk_l_lo skypet_nori_silk_r skypet_nori_silk_r_lo
        skypet_nori_veil skypet_nori_veil_lo
    """.split():yield f'Content/Models/{stem}.tri'
    # Aviary
    yield 'Art/Moonsail.blend'
    yield 'Art/Skyline/Skyline.blend'
    yield 'Content/Portraits/Moonsail.png'
    for stem in """
        beacon_astrolabe_charts beacon_astrolabe_citadel beacon_astrolabe_cradle beacon_astrolabe_hand
        beacon_astrolabe_moon beacon_astrolabe_spindrift moonsail_bill moonsail_bill_lo
        moonsail_boom moonsail_boom_lo moonsail_calf moonsail_calf_lo
        moonsail_claw moonsail_claw_lo moonsail_flag moonsail_flag_lo
        moonsail_foil_l moonsail_foil_l_lo moonsail_foil_r moonsail_foil_r_lo
        moonsail_head moonsail_head_lo moonsail_heel moonsail_heel_lo
        moonsail_hour moonsail_hour_lo moonsail_iris moonsail_iris_lo
        moonsail_keel moonsail_keel_lo moonsail_lantern moonsail_lantern_lo
        moonsail_lower moonsail_lower_lo moonsail_objective moonsail_objective_lo
        moonsail_rudder moonsail_rudder_lo moonsail_sail_l moonsail_sail_l_lo
        moonsail_sail_r moonsail_sail_r_lo moonsail_sextant moonsail_sextant_lo
        moonsail_sextuple moonsail_sextuple_lo moonsail_spyglass moonsail_spyglass_lo
        moonsail_thigh moonsail_thigh_lo moonsail_upper moonsail_upper_lo
    """.split():yield f'Content/Models/{stem}.tri'
    # Caravan
    yield 'Art/CaravanGuard.blend'
    yield 'Art/CaravanArms/Arsenal.blend'
    yield 'Content/Portraits/Caravan1.png'
    yield 'Content/Portraits/Caravan2.png'
    yield 'Content/Portraits/Caravan3.png'
    yield 'Content/Portraits/HuntCore1.png'
    yield 'Content/Portraits/HuntCore2.png'
    yield 'Content/Portraits/HuntCore3.png'
    for stem in """
        beacon_gear_cask_body beacon_gear_cask_jet beacon_gear_cask_ring beacon_gear_cask_seed
        beacon_gear_cask_valve beacon_gear_cask_wheel beacon_gear_gilt_body beacon_gear_gilt_break
        beacon_gear_gilt_crown beacon_gear_gilt_feed beacon_gear_gilt_shot beacon_gear_wing_body
        beacon_gear_wing_dart beacon_gear_wing_lower beacon_gear_wing_upper caravan_cask_body
        caravan_cask_body_lo caravan_cask_head caravan_cask_head_lo caravan_cask_lens
        caravan_cask_lens_lo caravan_cask_muzzle caravan_cask_muzzle_lo caravan_cask_sled
        caravan_cask_sled_lo caravan_cask_turret caravan_cask_turret_lo caravan_cask_vault
        caravan_cask_vault_lo caravan_cask_vent caravan_cask_vent_lo caravan_cask_wheel
        caravan_cask_wheel_lo caravan_kite_body caravan_kite_body_lo caravan_kite_flap_l
        caravan_kite_flap_l_lo caravan_kite_flap_r caravan_kite_flap_r_lo caravan_kite_head
        caravan_kite_head_lo caravan_kite_lens caravan_kite_lens_lo caravan_kite_reel
        caravan_kite_reel_lo caravan_kite_shoulder_l caravan_kite_shoulder_l_lo caravan_kite_shoulder_r
        caravan_kite_shoulder_r_lo caravan_kite_skirt_l caravan_kite_skirt_l_lo caravan_kite_skirt_r
        caravan_kite_skirt_r_lo caravan_kite_vane_l caravan_kite_vane_l_lo caravan_kite_vane_r
        caravan_kite_vane_r_lo caravan_kite_wing_l caravan_kite_wing_l_lo caravan_kite_wing_r
        caravan_kite_wing_r_lo caravan_ram_arm caravan_ram_arm_lo caravan_ram_body
        caravan_ram_body_lo caravan_ram_head caravan_ram_head_lo caravan_ram_hip
        caravan_ram_hip_lo caravan_ram_hock caravan_ram_hock_lo caravan_ram_hoof
        caravan_ram_hoof_lo caravan_ram_horn_l caravan_ram_horn_l_lo caravan_ram_horn_r
        caravan_ram_horn_r_lo caravan_ram_leg caravan_ram_leg_lo caravan_ram_lens
        caravan_ram_lens_lo caravan_ram_step caravan_ram_step_lo
    """.split():yield f'Content/Models/{stem}.tri'
    # Waywatch
    yield 'Art/Spellhand.blend'
    for stem in """
        spellhand_brake_heart spellhand_brake_left spellhand_brake_right spellhand_bud_heart
        spellhand_bud_left spellhand_bud_right spellhand_line spellhand_quill_heart
        spellhand_quill_left spellhand_quill_right
    """.split():yield f'Content/Models/{stem}.tri'
    # Firefly, Caravan, Moonsail and pet effects
    yield 'Art/Firefly.blend'
    yield 'Art/Charms/Firefly.blend'
    for n in ('Rill','Orris'):yield f'Content/Portraits/{n}.png'
    for cue in range(748,CUE_TOTAL):yield f'Content/Audio/{cue}.pcm'
    for stem in """
        beacon_foxfire_brush1 beacon_foxfire_brush2 beacon_foxfire_brush3 beacon_foxfire_earl
        beacon_foxfire_earr beacon_foxfire_forel beacon_foxfire_forel_paw beacon_foxfire_forel_shin
        beacon_foxfire_forer beacon_foxfire_forer_paw beacon_foxfire_forer_shin beacon_foxfire_hindl
        beacon_foxfire_hindl_paw beacon_foxfire_hindl_shin beacon_foxfire_hindr beacon_foxfire_hindr_paw
        beacon_foxfire_hindr_shin beacon_foxfire_hull beacon_foxfire_mask beacon_peal_clapper
        beacon_peal_crown beacon_peal_cup beacon_peal_note1 beacon_peal_note2
        beacon_peal_note3 beacon_peal_note4 beacon_peal_note5 beacon_peal_note6
        beacon_peal_ripple deck_orris deck_rill orris
        orris_boot_l orris_boot_r orris_device orris_hand_l
        orris_hand_r orris_head orris_lower_l orris_lower_r
        orris_panel_l orris_panel_r orris_shin_l orris_shin_r
        orris_stand orris_thigh_l orris_thigh_r orris_upper_l
        orris_upper_r orris_waist rill rill_boot_l
        rill_boot_r rill_device rill_hand_l rill_hand_r
        rill_head rill_lower_l rill_lower_r rill_panel_l
        rill_panel_r rill_shin_l rill_shin_r rill_stand
        rill_thigh_l rill_thigh_r rill_upper_l rill_upper_r
        rill_waist
    """.split():yield f'Content/Models/{stem}.tri'
    # Parallax
    for stem in """
        skyline_bellgarden_cradle skyline_bellgarden_flight skyline_bellgarden_hull
        skyline_bellgarden_port skyline_bellgarden_starboard skyline_lifeline_cradle
        skyline_lifeline_flight skyline_lifeline_hull skyline_lifeline_port skyline_lifeline_starboard
        skyline_rookery_cradle skyline_rookery_flight skyline_rookery_hull skyline_rookery_port
        skyline_rookery_starboard skyline_tidewing_cradle skyline_tidewing_flight skyline_tidewing_hull
        skyline_tidewing_port skyline_tidewing_starboard
    """.split():
        yield f'Content/Models/{stem}.tri'
    for stem in """
        M_Strato T_Str_Celeste T_Str_Ember T_Str_Lichen T_Str_Rime
    """.split():
        yield f'Content/Finish/{stem}.uasset'
    yield 'Art/ParallaxStudio.blend'
    yield 'Art/Strato.blend'
    for cue in range(743,748):yield f'Content/Audio/{cue}.pcm'
    # Zephyr
    for stem in """
        cis_nacre_apron cis_nacre_base cis_nacre_base_lo cis_nacre_eave cis_nacre_facade
        cis_nacre_foyer cis_nacre_gust cis_nacre_plate cis_nacre_portal cis_nacre_rotor
        cis_nacre_rotor_lo cis_nacre_sail cis_nacre_seal cis_nacre_shrine cis_nacre_sky cis_nacre_stall
        cis_silk_apron cis_silk_base cis_silk_base_lo cis_silk_eave cis_silk_facade cis_silk_foyer
        cis_silk_gust cis_silk_plate cis_silk_portal cis_silk_rotor cis_silk_rotor_lo cis_silk_sail
        cis_silk_seal cis_silk_shrine cis_silk_sky cis_silk_stall cis_vane_apron cis_vane_base
        cis_vane_base_lo cis_vane_eave cis_vane_facade cis_vane_foyer cis_vane_gust cis_vane_plate
        cis_vane_portal cis_vane_rotor cis_vane_rotor_lo cis_vane_sail cis_vane_seal cis_vane_shrine
        cis_vane_sky cis_vane_stall
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Art/Zephyr.blend'
    for cue in range(733,743):yield f'Content/Audio/{cue}.pcm'
    # Vantage
    for stem in """
        pursuit_ram_far_thigh pursuit_ram_far_torso pursuit_ram_far_upper pursuit_ram_mid_thigh
        pursuit_ram_mid_torso pursuit_ram_mid_upper pursuit_ram_near_fist pursuit_ram_near_head
        pursuit_ram_near_shin pursuit_ram_near_shoe pursuit_ram_near_thigh pursuit_ram_near_torso
        pursuit_ram_near_upper pursuit_razor_far_thigh pursuit_razor_far_torso pursuit_razor_far_upper
        pursuit_razor_mid_thigh pursuit_razor_mid_torso pursuit_razor_mid_upper pursuit_razor_near_fist
        pursuit_razor_near_head pursuit_razor_near_shin pursuit_razor_near_shoe
        pursuit_razor_near_thigh pursuit_razor_near_torso pursuit_razor_near_upper
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Art/PursuitDuel.blend'
    # Windstep
    for cue in range(729,733):yield f'Content/Audio/{cue}.pcm'
    # Confluence
    yield 'Content/Portraits/Festival.png'
    yield 'Art/FestivalMint.blend'
    for cue in range(726,729):yield f'Content/Audio/{cue}.pcm'
    # Prism
    for stem in """
        witness_harrier_hood witness_harrier_iris witness_harrier_lid witness_haven_hood
        witness_haven_iris witness_haven_lid witness_kiln_hood witness_kiln_iris witness_kiln_lid
        witness_loom_hood witness_loom_iris witness_loom_lid witness_piledriver_hood
        witness_piledriver_iris witness_piledriver_lid witness_vesper_hood witness_vesper_iris
        witness_vesper_lid witness_zenith_hood witness_zenith_iris witness_zenith_lid
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Art/WitnessIrons.blend'
    for cue in range(722,726):yield f'Content/Audio/{cue}.pcm'
    # Redoubt
    for stem in """
        watch_brass_arch watch_brass_arrow watch_brass_attic watch_brass_axle watch_brass_balcony
        watch_brass_banner watch_brass_barricade watch_brass_basket watch_brass_beam
        watch_brass_bearing watch_brass_brace watch_brass_bridge watch_brass_building
        watch_brass_chestnut watch_brass_cliff watch_brass_column watch_brass_course watch_brass_crown
        watch_brass_depot watch_brass_drop watch_brass_fillet watch_brass_frame watch_brass_frieze
        watch_brass_gallery watch_brass_insignia watch_brass_lamp watch_brass_lantern watch_brass_lever
        watch_brass_marquee watch_brass_needle watch_brass_nimbus watch_brass_orbit watch_brass_pad
        watch_brass_plate watch_brass_post watch_brass_pylon watch_brass_rail watch_brass_runner
        watch_brass_sacks watch_brass_screen watch_brass_sea watch_brass_shell watch_brass_shield
        watch_brass_signal watch_brass_skyline watch_brass_slat watch_brass_spire watch_brass_spray
        watch_brass_stack watch_brass_strut watch_brass_swarm watch_brass_tile watch_brass_track
        watch_brass_tread watch_brass_tree watch_brass_triumph watch_brass_wall watch_brass_wedge
        watch_brass_window watch_brass_works watch_jade_arch watch_jade_arrow watch_jade_attic
        watch_jade_axle watch_jade_balcony watch_jade_banner watch_jade_barricade watch_jade_basket
        watch_jade_beam watch_jade_bearing watch_jade_brace watch_jade_bridge watch_jade_building
        watch_jade_chestnut watch_jade_cliff watch_jade_column watch_jade_course watch_jade_crown
        watch_jade_depot watch_jade_drop watch_jade_fillet watch_jade_frame watch_jade_frieze
        watch_jade_gallery watch_jade_insignia watch_jade_lamp watch_jade_lantern watch_jade_lever
        watch_jade_marquee watch_jade_needle watch_jade_nimbus watch_jade_orbit watch_jade_pad
        watch_jade_plate watch_jade_post watch_jade_pylon watch_jade_rail watch_jade_runner
        watch_jade_sacks watch_jade_screen watch_jade_sea watch_jade_shell watch_jade_shield
        watch_jade_signal watch_jade_skyline watch_jade_slat watch_jade_spire watch_jade_spray
        watch_jade_stack watch_jade_strut watch_jade_swarm watch_jade_tile watch_jade_track
        watch_jade_tread watch_jade_tree watch_jade_triumph watch_jade_wall watch_jade_wedge
        watch_jade_window watch_jade_works watch_mill_arch watch_mill_arrow watch_mill_attic
        watch_mill_axle watch_mill_balcony watch_mill_banner watch_mill_barricade watch_mill_basket
        watch_mill_beam watch_mill_bearing watch_mill_brace watch_mill_bridge watch_mill_building
        watch_mill_chestnut watch_mill_cliff watch_mill_column watch_mill_course watch_mill_crown
        watch_mill_depot watch_mill_drop watch_mill_fillet watch_mill_frame watch_mill_frieze
        watch_mill_gallery watch_mill_insignia watch_mill_lamp watch_mill_lantern watch_mill_lever
        watch_mill_marquee watch_mill_needle watch_mill_nimbus watch_mill_orbit watch_mill_pad
        watch_mill_plate watch_mill_post watch_mill_pylon watch_mill_rail watch_mill_runner
        watch_mill_sacks watch_mill_screen watch_mill_sea watch_mill_shell watch_mill_shield
        watch_mill_signal watch_mill_skyline watch_mill_slat watch_mill_spire watch_mill_spray
        watch_mill_stack watch_mill_strut watch_mill_swarm watch_mill_tile watch_mill_track
        watch_mill_tread watch_mill_tree watch_mill_triumph watch_mill_wall watch_mill_wedge
        watch_mill_window watch_mill_works watchrig_bore watchrig_cage watchrig_carriage watchrig_case
        watchrig_catch watchrig_compass watchrig_dial watchrig_drum watchrig_fan watchrig_finder
        watchrig_flux watchrig_fork watchrig_governor watchrig_guide watchrig_halo watchrig_hood
        watchrig_horn watchrig_leaf watchrig_mask watchrig_mount watchrig_pad watchrig_pintle
        watchrig_plant watchrig_prism watchrig_prize watchrig_rail watchrig_rotor watchrig_ruff
        watchrig_seed watchrig_spool watchrig_station watchrig_switch watchrig_tower watchrig_tray
        watchrig_vane
    """.split():
        yield f'Content/Models/{stem}.tri'
    for stem in """
        Watch0 Watch1 Watch2 WatchChest WatchConsole WatchDecoy WatchGenerator WatchSnare WatchTurret
    """.split():
        yield f'Content/Portraits/{stem}.png'
    yield 'Art/RedoubtEngines.blend'
    yield 'Art/Watch/Watch.blend'
    for cue in range(688,722):yield f'Content/Audio/{cue}.pcm'
    # Traverse
    for stem in """
        pass_dig_array pass_dig_arrow pass_dig_axle pass_dig_barrier pass_dig_bench pass_dig_bus
        pass_dig_cliff pass_dig_clue pass_dig_coffer pass_dig_column pass_dig_crate pass_dig_crest
        pass_dig_disc pass_dig_door pass_dig_edge pass_dig_firepan pass_dig_flag pass_dig_flap
        pass_dig_frieze pass_dig_horizon pass_dig_house pass_dig_key pass_dig_lamp pass_dig_lid
        pass_dig_lintel pass_dig_needle pass_dig_portal pass_dig_post pass_dig_rail pass_dig_range
        pass_dig_ripple pass_dig_roof pass_dig_roofline pass_dig_rotor pass_dig_runner pass_dig_shrine
        pass_dig_shrub pass_dig_sign pass_dig_skirt pass_dig_span pass_dig_spool pass_dig_station
        pass_dig_stone pass_dig_terminal pass_dig_tile pass_dig_trace pass_dig_tread pass_dig_tree
        pass_dig_vehicle pass_dig_wall pass_dig_wares pass_dig_window pass_rain_array pass_rain_arrow
        pass_rain_axle pass_rain_barrier pass_rain_bench pass_rain_bus pass_rain_cliff pass_rain_clue
        pass_rain_coffer pass_rain_column pass_rain_crate pass_rain_crest pass_rain_disc pass_rain_door
        pass_rain_edge pass_rain_firepan pass_rain_flag pass_rain_flap pass_rain_frieze
        pass_rain_horizon pass_rain_house pass_rain_key pass_rain_lamp pass_rain_lid pass_rain_lintel
        pass_rain_needle pass_rain_portal pass_rain_post pass_rain_rail pass_rain_range
        pass_rain_ripple pass_rain_roof pass_rain_roofline pass_rain_rotor pass_rain_runner
        pass_rain_shrine pass_rain_shrub pass_rain_sign pass_rain_skirt pass_rain_span pass_rain_spool
        pass_rain_station pass_rain_stone pass_rain_terminal pass_rain_tile pass_rain_trace
        pass_rain_tread pass_rain_tree pass_rain_vehicle pass_rain_wall pass_rain_wares
        pass_rain_window pass_rise_array pass_rise_arrow pass_rise_axle pass_rise_barrier
        pass_rise_bench pass_rise_bus pass_rise_cliff pass_rise_clue pass_rise_coffer pass_rise_column
        pass_rise_crate pass_rise_crest pass_rise_disc pass_rise_door pass_rise_edge pass_rise_firepan
        pass_rise_flag pass_rise_flap pass_rise_frieze pass_rise_horizon pass_rise_house pass_rise_key
        pass_rise_lamp pass_rise_lid pass_rise_lintel pass_rise_needle pass_rise_portal pass_rise_post
        pass_rise_rail pass_rise_range pass_rise_ripple pass_rise_roof pass_rise_roofline
        pass_rise_rotor pass_rise_runner pass_rise_shrine pass_rise_shrub pass_rise_sign
        pass_rise_skirt pass_rise_span pass_rise_spool pass_rise_station pass_rise_stone
        pass_rise_terminal pass_rise_tile pass_rise_trace pass_rise_tread pass_rise_tree
        pass_rise_vehicle pass_rise_wall pass_rise_wares pass_rise_window wardenride_rook_arm
        wardenride_rook_cord wardenride_rook_eye wardenride_rook_head wardenride_rook_heart
        wardenride_rook_hull wardenride_rook_inner wardenride_rook_jaw wardenride_rook_lid_l
        wardenride_rook_lid_r wardenride_rook_outer wardenride_rook_phase wardenride_rook_quill
        wardenride_rook_rim wardenride_rook_shin wardenride_rook_tail wardenride_rook_talon
        wardenride_rook_tether wardenride_rook_thigh wardenride_rook_wire wardenride_sun_arm
        wardenride_sun_eye wardenride_sun_foot wardenride_sun_fore wardenride_sun_frame
        wardenride_sun_hand wardenride_sun_haunch wardenride_sun_head wardenride_sun_heart
        wardenride_sun_hull wardenride_sun_lid_l wardenride_sun_lid_r wardenride_sun_lower
        wardenride_sun_mantlet wardenride_sun_needle wardenride_sun_phase wardenride_sun_rim
        wardenride_sun_sand wardenride_sun_shin wardenride_sun_thigh wardenride_veil_arm
        wardenride_veil_blade wardenride_veil_cloth wardenride_veil_eye wardenride_veil_foot
        wardenride_veil_fore wardenride_veil_hand wardenride_veil_hat wardenride_veil_head
        wardenride_veil_heart wardenride_veil_hull wardenride_veil_lid_l wardenride_veil_lid_r
        wardenride_veil_mantlet wardenride_veil_phase wardenride_veil_rim wardenride_veil_shin
        wardenride_veil_silk wardenride_veil_thigh wardenride_veil_trail
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Content/Portraits/Passage0.png'
    yield 'Content/Portraits/Passage1.png'
    yield 'Content/Portraits/Passage2.png'
    for material in ('M_Temper','M_Hearth','M_Rivet','M_Rill','M_Trace','M_Diopter','M_AtlasWake','M_Intaglio','M_AssayDial','T_Assay','T_Millwork','M_Refinery','M_Louver','TC_Meridian','TC_Smelter','TC_Firn','TC_Cobalt'):
        yield f'Content/Finish/{material}.uasset'
    yield 'Content/Finish/M_Kindling.uasset'
    yield 'Content/Finish/M_Passage.uasset'
    yield 'Art/Custodians.blend'
    yield 'Art/Passages/Passages.blend'
    for cue in range(646,688):yield f'Content/Audio/{cue}.pcm'
    # Filigree
    for stem in """
        inlay0 inlay1 inlay10 inlay11 inlay12 inlay13 inlay14 inlay15 inlay16 inlay17 inlay18 inlay19
        inlay2 inlay20 inlay21 inlay22 inlay23 inlay3 inlay4 inlay5 inlay6 inlay7 inlay8 inlay9
    """.split():
        yield f'Content/Models/{stem}.tri'
    for stem in """
        Inlay0 Inlay1 Inlay10 Inlay11 Inlay12 Inlay13 Inlay14 Inlay15 Inlay16 Inlay17 Inlay18 Inlay19
        Inlay2 Inlay20 Inlay21 Inlay22 Inlay23 Inlay3 Inlay4 Inlay5 Inlay6 Inlay7 Inlay8 Inlay9
    """.split():
        yield f'Content/Portraits/{stem}.png'
    yield 'Art/Finery.blend'
    for cue in range(638,646):yield f'Content/Audio/{cue}.pcm'
    # Opaline
    for stem in """
        opal_b_cord opal_b_hood opal_b_lash opal_b_oar_l opal_b_oar_r opal_b_pearl opal_c_antenna_l
        opal_c_antenna_r opal_c_arm opal_c_breast opal_c_comb opal_c_fluke opal_c_flute opal_c_frill_l
        opal_c_frill_r opal_c_key opal_c_lid_l opal_c_lid_r opal_c_mask opal_c_pearl opal_c_prong
        opal_c_sail_l opal_c_sail_r opal_c_scale opal_c_tip opal_c_veil_l opal_c_veil_r opal_c_wand
        opal_r_claw opal_r_coat opal_r_hip opal_r_pincer_l opal_r_pincer_r opal_r_shin opera_arch
        opera_badge opera_balcony opera_banner opera_basket opera_beaconpost opera_bench opera_box
        opera_bridge opera_buoy opera_choir opera_chord opera_clapper opera_corbel opera_cord
        opera_crawl opera_crown opera_curtain opera_dial opera_door opera_drapery opera_drawer
        opera_drum opera_echo opera_entrance opera_fan opera_filigree opera_finial opera_foil
        opera_foot opera_gill opera_goblet opera_grotto opera_harp opera_irispoint opera_karst
        opera_keystone opera_kiosk opera_lamp opera_lid opera_lock opera_lunette opera_mandala
        opera_marquee opera_mask opera_mirror opera_moulding opera_nave opera_partition opera_pearl
        opera_pedestal opera_pier opera_pilaster opera_pipe opera_plate opera_portal opera_prism
        opera_rack opera_radius opera_rail opera_reef opera_relief opera_ribbon opera_roll opera_rope
        opera_roundel opera_sailshell opera_score opera_seam opera_shell opera_ship opera_skylight
        opera_spindle opera_spire opera_splice opera_stand opera_steps opera_stipe opera_support
        opera_surf opera_traction opera_tribune opera_twig opera_vanity opera_vault opera_vellum
        opera_wardrobe opera_wave opera_winch
    """.split():
        yield f'Content/Models/{stem}.tri'
    for stem in """
        Departure1 Departure2 Departure3 Departure4 Departure5 Departure6 Departure7 Departure8
        Departure9
    """.split():
        yield f'Content/Portraits/{stem}.png'
    yield 'Art/OpalCourt.blend'
    yield 'Art/Theatre/Theatre.blend'
    for cue in range(608,638):yield f'Content/Audio/{cue}.pcm'
    # Palimpsest
    yield 'Content/Models/printing_die_1.tri'
    yield 'Content/Models/printing_die_2.tri'
    yield 'Content/Models/printing_die_3.tri'
    yield 'Content/Portraits/Pattern1.png'
    yield 'Content/Portraits/Pattern2.png'
    yield 'Content/Portraits/Pattern3.png'
    yield 'Art/Coinage.blend'
    # Rehearsal
    for stem in """
        semaphore_arrows_l semaphore_arrows_r semaphore_chain_l semaphore_chain_r semaphore_seal_l
        semaphore_seal_r semaphore_tooth
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Art/SemaphoreStudy.blend'
    # Estuary
    for stem in """
        estuary_armature estuary_barrel estuary_basket estuary_bloom estuary_bract estuary_bulb
        estuary_chest estuary_cloud estuary_comb estuary_courier estuary_court estuary_crate
        estuary_delta estuary_drain estuary_elder estuary_fern estuary_field estuary_fin estuary_finlet
        estuary_fruit estuary_fruiting estuary_fulgur estuary_gantry estuary_glass estuary_grille
        estuary_grove estuary_hawser estuary_hedge estuary_hive estuary_iris estuary_kite
        estuary_ladder estuary_ladle estuary_lichen estuary_lid estuary_lightning estuary_lily
        estuary_lintel estuary_orange estuary_packet estuary_path estuary_pearled estuary_pomelo
        estuary_press estuary_pump estuary_reed estuary_reel estuary_rib estuary_risers estuary_rope
        estuary_sail estuary_shelf estuary_shoal estuary_sign estuary_skiff estuary_stamp estuary_stem
        estuary_stream estuary_strut estuary_turbine estuary_vane estuary_viaduct estuary_vine
        estuary_water estuary_weather estuary_weir estuary_wheel estuary_wildrice terrace_n_bee
        terrace_n_bent terrace_n_cane terrace_n_eye terrace_n_graft terrace_n_heart terrace_n_hood
        terrace_n_hose terrace_n_hull terrace_n_lid_l terrace_n_lid_r terrace_n_lip terrace_n_phase
        terrace_n_rim terrace_n_roots terrace_n_stem terrace_n_wing terrace_s_bridle terrace_s_cord
        terrace_s_drop terrace_s_eye terrace_s_heart terrace_s_hull terrace_s_lid_l terrace_s_lid_r
        terrace_s_phase terrace_s_rim terrace_s_skirt terrace_s_spindle terrace_s_storm terrace_s_trail
        terrace_t_claw_l terrace_t_claw_r terrace_t_eye terrace_t_fore terrace_t_haunch terrace_t_heart
        terrace_t_hull terrace_t_lid_l terrace_t_lid_r terrace_t_paddle terrace_t_phase terrace_t_rim
        terrace_t_shin terrace_t_toe
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Content/Portraits/Estuary0.png'
    yield 'Content/Portraits/Estuary1.png'
    yield 'Content/Portraits/Estuary2.png'
    yield 'Art/Estuary/Estuary.blend'
    yield 'Art/TideWardens.blend'
    for cue in range(576,608):yield f'Content/Audio/{cue}.pcm'
    # Rivet
    for stem in """
        ak_machined_dial ak_machined_jacket ak_machined_preview coil_machined_dial coil_machined_jacket
        coil_machined_preview pulse_machined_dial pulse_machined_jacket pulse_machined_preview
        revolver_machined_dial revolver_machined_jacket revolver_machined_preview rivet_10_drive
        rivet_10_rail rivet_11_drive rivet_11_rail rivet_12_drive rivet_12_rail rivet_5_drive
        rivet_5_rail rivet_6_drive rivet_6_rail rivet_7_drive rivet_7_rail rivet_8_drive rivet_8_rail
        rivet_9_drive rivet_9_rail rivet_hull rivet_link rivet_rifle rivet_short rivet_valve
        rivet_vapor scatter_machined_dial scatter_machined_jacket scatter_machined_preview
        sniper_machined_dial sniper_machined_jacket sniper_machined_preview
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Content/Portraits/Loom1.png'
    yield 'Content/Portraits/Loom2.png'
    yield 'Content/Portraits/Loom3.png'
    yield 'Art/MachinedFrames.blend'
    yield 'Art/RivetFoundry.blend'
    for cue in range(570,576):yield f'Content/Audio/{cue}.pcm'
    # Beacon
    for stem in """
        beacon_arch beacon_basin beacon_cap beacon_chime beacon_cloth beacon_cog beacon_cutter
        beacon_flag beacon_fresnel beacon_gallery beacon_garden beacon_isle beacon_key beacon_locker
        beacon_rose beacon_sextant beacon_stack beacon_tablet beacon_wreck keeper_beard keeper_boot
        keeper_chain keeper_crown keeper_davit keeper_ecliptic keeper_epaulette keeper_equator
        keeper_halo keeper_helm keeper_hull keeper_mantle keeper_piston keeper_plinth keeper_shutter_l
        keeper_shutter_r keeper_stay keeper_sun keeper_toll keeper_weight longspur_northglass_frame
        longspur_northglass_preview longspur_northglass_rose signal_bell signal_needle signal_wings
        tapper_breaksong_choir tapper_breaksong_frame tapper_breaksong_preview tine_twinflash_frame
        tine_twinflash_key tine_twinflash_mirror_l tine_twinflash_mirror_r tine_twinflash_preview
    """.split():
        yield f'Content/Models/{stem}.tri'
    for stem in """
        Beacon415 Beacon431 Beacon447 SignalBell SignalNeedle SignalWings
    """.split():
        yield f'Content/Portraits/{stem}.png'
    for stem in """
        Breakwater/Art/Breakwater KeeperInstruments KeeperSignals Palinor/Art/Palinor
    """.split():
        yield f'Art/{stem}.blend'
    for cue in range(545,570):yield f'Content/Audio/{cue}.pcm'
    # Aether
    for stem in """
        aegisguard_harrier_arm aegisguard_harrier_arm_lo aegisguard_harrier_belt
        aegisguard_harrier_calf aegisguard_harrier_calf_lo aegisguard_harrier_fan_l
        aegisguard_harrier_fan_l_lo aegisguard_harrier_fan_r aegisguard_harrier_fan_r_lo
        aegisguard_harrier_hood aegisguard_harrier_hood_lo aegisguard_harrier_hull
        aegisguard_harrier_hull_lo aegisguard_harrier_iris aegisguard_harrier_port
        aegisguard_harrier_shoulder aegisguard_harrier_shoulder_lo aegisguard_harrier_tab
        aegisguard_harrier_thigh aegisguard_harrier_thigh_lo aegisguard_harrier_toe
        aegisguard_harrier_toe_lo aegisguard_harrier_tool aegisguard_harrier_tool_lo
        aegisguard_piledriver_arm aegisguard_piledriver_arm_lo aegisguard_piledriver_belt
        aegisguard_piledriver_calf aegisguard_piledriver_calf_lo aegisguard_piledriver_fan_l
        aegisguard_piledriver_fan_l_lo aegisguard_piledriver_fan_r aegisguard_piledriver_fan_r_lo
        aegisguard_piledriver_hood aegisguard_piledriver_hood_lo aegisguard_piledriver_hull
        aegisguard_piledriver_hull_lo aegisguard_piledriver_iris aegisguard_piledriver_port
        aegisguard_piledriver_shoulder aegisguard_piledriver_shoulder_lo aegisguard_piledriver_tab
        aegisguard_piledriver_thigh aegisguard_piledriver_thigh_lo aegisguard_piledriver_toe
        aegisguard_piledriver_toe_lo aegisguard_piledriver_tool aegisguard_piledriver_tool_lo
        aegisguard_vesper_arm aegisguard_vesper_arm_lo aegisguard_vesper_belt aegisguard_vesper_calf
        aegisguard_vesper_calf_lo aegisguard_vesper_fan_l aegisguard_vesper_fan_l_lo
        aegisguard_vesper_fan_r aegisguard_vesper_fan_r_lo aegisguard_vesper_hood
        aegisguard_vesper_hood_lo aegisguard_vesper_hull aegisguard_vesper_hull_lo
        aegisguard_vesper_iris aegisguard_vesper_port aegisguard_vesper_shoulder
        aegisguard_vesper_shoulder_lo aegisguard_vesper_tab aegisguard_vesper_thigh
        aegisguard_vesper_thigh_lo aegisguard_vesper_toe aegisguard_vesper_toe_lo
        aegisguard_vesper_tool aegisguard_vesper_tool_lo tithe_body tithe_cannon tithe_coffer
        tithe_fork tithe_lid tithe_sail_l tithe_sail_r tithe_tail tithe_vane
    """.split():
        yield f'Content/Models/{stem}.tri'
    for stem in """
        Aether1 Aether2 Aether3 SkyTithe
    """.split():
        yield f'Content/Portraits/{stem}.png'
    for stem in """
        M_AetherCrown M_AetherFoil M_AetherPearl M_AetherPetal M_AetherQuill NS_AetherAnvil
        NS_AetherBank NS_AetherBloom NS_AetherBrine NS_AetherCoal NS_AetherCrit NS_AetherFence
        NS_AetherIce NS_AetherLock NS_AetherMote NS_AetherParry NS_AetherPress NS_AetherReceipt
        NS_AetherShatter NS_AetherShear NS_AetherSkip NS_AetherSpark NS_AetherSun NS_AetherThorn
        NS_AetherVent
    """.split():
        yield f'Content/Finish/{stem}.uasset'
    yield 'Art/GiltCourt.blend'
    yield 'Art/SkyTithe/Kite.blend'
    for cue in range(524,545):yield f'Content/Audio/{cue}.pcm'
    # Tandem
    for stem in """
        cis_ohm_cradle cis_ohm_crown_console cis_ohm_tread_console cis_pearl_cradle
        cis_pearl_crown_console cis_pearl_tread_console cis_weft_cradle cis_weft_crown_console
        cis_weft_tread_console raidmark_anvil_base raidmark_anvil_base_aureate raidmark_anvil_dial
        raidmark_anvil_dial_aureate raidmark_nacre_base raidmark_nacre_base_aureate raidmark_nacre_dial
        raidmark_nacre_dial_aureate raidmark_weaver_base raidmark_weaver_base_aureate
        raidmark_weaver_dial raidmark_weaver_dial_aureate tandem_cradle_hull tandem_cradle_jaw_l
        tandem_cradle_jaw_r tandem_cradle_screw_l tandem_cradle_screw_r tandem_cradle_spool
        tandem_cradle_trim_l tandem_cradle_trim_r tandem_cradle_winch_l tandem_cradle_winch_r
        tandem_finch_chin tandem_finch_cowl tandem_finch_fan_l tandem_finch_fan_r tandem_finch_hull
        tandem_finch_iris tandem_finch_spar_l tandem_finch_spar_r
    """.split():
        yield f'Content/Models/{stem}.tri'
    yield 'Content/Portraits/TandemCradle.png'
    yield 'Content/Portraits/TandemFinch.png'
    yield 'Art/Court.blend'
    yield 'Art/TandemFlight.blend'
    yield 'Art/TriptychClock.blend'
    for cue in range(510,524):
        if cue not in (518,):yield f'Content/Audio/{cue}.pcm'
    for s in ('Afterimage','Brassline','Solstice','Cistern','Lens','Argent','Vanguard','VanguardElites','Crown','Skyvault','Maelstrom','Moonwell','Concourse','Horizon','Courier','Heirloom','Portraits/Portraits','Showcase/Showcase'):
        yield 'Art/'+s+'.blend'
    for s in ('M_Argent','T_Argent','M_Cistern','M_Torrent','T_Cistern','M_Signal','M_Galleria','M_Workshop','M_Lacquer','T_Lacquer'):
        yield 'Content/Finish/'+s+'.uasset'
    for x in ('heirloom_lid','courier_mag','deck_vega_head'):
        yield 'Content/Models/'+x+'.tri'
    yield 'Art/VaultLandmarks.blend'
    for s,tags in (('spire','glint meridian solarium'),('bore','eccentric ladle press ram'),('locks','aqueduct glassfin reef rudder tack')):
        for t in ('horizon pediment seal '+tags).split():
            yield f'Content/Models/cis_{s}_{t}.tri'
    for n in range(490,510):yield f'Content/Audio/{n}.pcm'
    for n in ('SalvageScout','ZenithInsignia'):yield f'Art/{n}.blend'
    for s in ('orbit','relay','thurible'):
        for t in ('pack','port','star'):yield f'Content/Models/zenith_{s}_{t}.tri'
    for s in ('body','dish','drum','flag','foot'):yield f'Content/Models/letter_{s}.tri'
    for n in range(454,490):yield f'Content/Audio/{n}.pcm'
    for n in ('Vaults','Breeze','AuroraFoundry'):yield f'Art/{n}.blend'
    yield 'Content/Portraits/Vaults.png'
    for s in ('spire','bore','locks'):
        for t in 'arm branch chest console exit_console header leaf lid machine mural niche one relief stack three two'.split():
            yield f'Content/Models/cis_{s}_{t}.tri'
    for s in ('cup','iris','kiln','snow'):
        for t in ('mast','vane'):yield f'Content/Models/cis_draft_{s}_{t}.tri'
    for s,tags in (
            ('fanlight','bow_l bow_r nock sunspoke sunspoke_preview'),
            ('tapper','gauge pump pistons'),
            ('stoker','coil counterflow counterflow_preview jaw_l jaw_r'),
            ('longspur','hammer lifter loop'),
            ('cicada','fin_l fin_r hub lockwing_preview tape'),
            ('tine','bridge fork_l fork_r')):
        for t in ('action frame iron mag preview trigger '+tags).split():
            yield f'Content/Models/{s}_{t}.tri'
    for n in range(424,454):
        if n!=435:yield f'Content/Audio/{n}.pcm'
    for n in ('SummitWardens','Sanctums'):yield f'Art/{n}.blend'
    for s in ('pearl','ohm','weft'):
        for t in 'choir console dial dish flag frieze iris key post ring rug vault'.split():
            yield f'Content/Models/cis_{s}_{t}.tri'
    for s,tags in (
            ('a','drive eye guard_l guard_r heart hull lever phase ram rim shock stack vent wheel'),
            ('n','arm banner_l banner_r crest_l crest_r eye fan_l fan_r foot heart hull lower mantle phase rim shin thigh'),
            ('w','barb_l barb_r cloak_l cloak_r elbow eye guard_l guard_r heart high_l high_r hull low_l low_r mid_l mid_r orbit phase rim tape tassel')):
        for t in tags.split():yield f'Content/Models/summit_{s}_{t}.tri'
    for n in range(400,418):yield f'Content/Audio/{n}.pcm'
    for n in ('Journeys','Juno','Cairn','Focus7','Focus8'):yield f'Content/Portraits/{n}.png'
    for n in ('Furnace','Garden'):yield f'Art/{n}.blend'
    for n in ('juno','cairn'):
        for part in ('', '_device', '_head', '_stand', '_waist'):
            yield f'Content/Models/{n}{part}.tri'
        yield f'Content/Models/deck_{n}.tri'
        for part in 'boot hand lower panel shin thigh upper'.split():
            for side in 'lr':yield f'Content/Models/{n}_{part}_{side}.tri'
    for n in ('focus7','focus8','furnace_disc','furnace_cart','furnace_barrel','furnace_turret'):
        yield f'Content/Models/{n}.tri'
    for part in 'crown facet seed_heart seed_orbit stem sun_heart sun_orbit'.split():
        yield f'Content/Models/garden_{part}.tri'
    for n in range(396,400):yield 'Content/Audio/'+str(n)+'.pcm'
    for n in ('Echo','Ferris','Kora','Vale','Focus5','Focus6'):
        yield 'Content/Portraits/'+n+'.png'
    for n in ('bobbin','ratchet','accord','shrike'):
        for k in ('frame','mag','action','preview'):
            yield f'Content/Models/{n}_{k}.tri'
    for n in ('bobbin_shuttle','bobbin_spindle','ratchet_cam','ratchet_pump','accord_cover','accord_belt','accord_roller','shrike_fin_l','shrike_fin_r','shrike_rocket','bobbin_trigger','ratchet_trigger','accord_trigger','shrike_trigger'):
        yield 'Content/Models/'+n+'.tri'
    yield 'Art/Glasshouse.blend'
    for n in range(418,424):yield f'Content/Audio/{n}.pcm'
    for name in 'palm copper ceramic citrus'.split():
        parts='base rotor base_lo rotor_lo portal facade bough story0 story1 story2 garland carrier'.split()
        if name in ('palm','citrus'):parts.append('arch')
        for part in parts:yield f'Content/Models/cis_{name}_{part}.tri'
    for part in 'console wheel alert seed'.split():yield f'Content/Models/cis_bed_{part}.tri'
    for t in ('reservoir','clock'):
        for k in 'base rotor base_lo rotor_lo portal facade story0 story1 story2 story3 story4 console valve rail endpost rib'.split():
            yield f'Content/Models/cis_{t}_{k}.tri'
    for t in ('g','m','a'):
        parts='sleeve_left sleeve_right meter distal shuttle cast_flex cup_flex point_flex'.split()
        parts+=['hand_'+k for k in 'right trigger vertical cradle pair box load cast cup point ready cast_index cup_index point_index'.split()]
        for k in parts:yield f'Content/Models/argent_{t}_{k}.tri'


def verify_combat(source):
    if PACKED not in source:return
    with source[PACKED]() as f:data=f.read((12<<20)+1)
    first=16+312*(48+8)
    if not first<len(data)<=12<<20:
        problem('Wrong CombatParts.ffg payload length');return
    tag,count,crc=struct.unpack_from('<8sII',data)
    prefixes=('fold_', 'guild_', 'mael_', 'witness_', 'aegisguard_')
    paths=sorted((name for name in source if name.startswith('Content/Models/') and name.endswith('.tri')
                  and Path(name).stem.startswith(prefixes)),key=lambda name:Path(name).stem)
    names=b''.join(Path(name).stem.encode('utf-8').ljust(48,b'\0') for name in paths)
    if (tag!=b'FFGCOM01' or count!=312 or count!=len(paths) or zlib.crc32(names)!=0x5741AB45
            or data[16:16+len(names)]!=names or zlib.crc32(memoryview(data)[16:])!=crc):
        problem('Invalid CombatParts.ffg key table or checksum');return
    pos=first
    for i,name in enumerate(paths):
        start,size=struct.unpack_from('<II',data,16+len(names)+8*i)
        if start!=pos or not 0<size<=1<<20 or start+size>len(data):
            problem('Invalid CombatParts.ffg span '+name);return
        with source[name]() as f:
            if data[start:start+size]!=f.read(size+1):problem('Stale CombatParts.ffg mesh '+name)
        pos+=size
    if pos!=len(data):problem('Trailing CombatParts.ffg bytes')


def verify_catalogs(source,layout):
    # These are the shipping runtime tables. Compare them with the independent
    # launch inventory instead of accepting two directories that are both stale.
    paths=(*METADATA,'Art/HighcourtArt.tsv',*(f'Art/{name}.svg' for name in ATLASES))
    if any(path not in source for path in paths):return  # Missing paths already reported.
    tables={}
    for path in paths:
        with source[path]() as f:tables[Path(path).name]=f.read().decode('utf-8-sig')
    def require(condition,reason):
        if not condition:problem(reason)
    require(read_layout(tables['StageReels.py'])==layout,'Source and audit reel layouts differ')
    settings=set(tables['DefaultGame.ini'].splitlines())
    for group in ('Models','Audio','Portraits','Reels'):
        require(f'+DirectoriesToAlwaysStageAsUFS=(Path="{group}")' in settings,'Unstaged game directory '+group)
    require('+DirectoriesToAlwaysStageAsNonUFS=(Path="Splash")' in settings,'Splash is absent from Windows staging')
    require('+DirectoriesToAlwaysCook=(Path="/Game/Finish")' in settings,'Finish is absent from cooking')

    audio=re.sub(r'\s+','',tables['AudioFX.cpp'])
    bank=re.sub(r'\s+','',tables['AcousticBank.h'])
    require('HighcourtFirst=2423;' in bank and 'Total=ShoreChainFirst+72*2;' in bank
            and 'ShoreChainFirst=ShoreCallingFirst+24*4;' in bank and 'ShoreCallingFirst=3000' in bank
            and 3000+24*4+72*2==CUE_TOTAL and 'SoundCount=FluxAcoustic::Total,Rate=48000;' in audio
            and 'TEXT("%02d.pcm")' in audio,'Audio bank, sample rate or path differs from PCM inventory')
    require('if(Id<0||Id>=SoundCount'+''.join(f'||Id=={i}' for i in sorted(SILENT_IDS))+')returnnullptr;' in audio,
            'Reserved sound IDs differ from the audio loader')
    indexed=lambda name:[(int(i),key) for i,key in re.findall(r'// (\d+) (\w+)',tables[name])]
    keels=re.findall(r'TEXT\("([^"]+)"\)',tables['KeelModels.inl'])
    require(keels==[f'keel{i:02}_{piece}' for i in range(12) for piece in KEEL_PARTS],'First Watch model binding')
    boots=re.findall(r'TEXT\("([^"]+)"\)',tables['DeckhandsTrim.inl'])
    require(boots==[f'{name}_snd_{piece}' for name in DECKHANDS for piece in DECK_PIECES]+
            [f'{name}_snd_stand' for name in DECKHANDS],'Deckhands model binding')
    require('#include "DeckhandsSoles.inl"' in tables['Deckhands.h'] and
            '#include "DeckhandsTrim.inl"' in tables['AfterimageRig.cpp'] and
            'Deckhands::Stage(' in tables['AfterimageRig.cpp'],'Deckhands stage or foot support binding')
    require(re.findall(r'// (\w+)\n',tables['KeelMotion.inl'].replace('\r',''))[-12:]==FIRST_WATCH,'First Watch motion order')
    require(re.findall(r'TEXT\("Keel(\w+)\.png"\)',tables['CrewPanel.cpp'])==FIRST_WATCH,'First Watch portraits')
    require(indexed('OperatorData.inl')==list(enumerate(NEW_OPERATORS,22)),'Operator ID or model order mismatch')
    keys=re.findall(r'TEXT\("([^"]+)"\)',tables['OperatorModels.inl'])
    require(len(keys)==len(NEW_OPERATORS)*21==len(set(keys)),'Operator model count mismatch')
    for i,name in enumerate(NEW_OPERATORS):
        stem=name.lower()
        row=keys[21*i:21*(i+1)]
        require(row[:1]==['deck_'+stem] and row[-2:]==[stem,f'suit_pilot_{22+i}']
                and all(key.startswith(stem+'_') for key in row[1:-2]),'Wrong operator rig '+name)
    for key in keys:
        require(f'Content/Models/{key}.tri' in source,'Missing operator model '+key)

    assets=re.findall(r'TEXT\("([^"]+)"\)',tables['ArmatureAssets.inl'])
    require(assets==[f'armature{i}' for i in range(144,360)],'Melee display index mismatch')
    links=[(int(i),int(body.split(',')[-2])) for body,i in
           re.findall(r'\{([^{}]+)\}, // (\d+) ',tables['ArmatureLayouts.inl'])]
    require(links==list(enumerate(ARMATURE_LINKS,144)),'Melee articulation index mismatch')
    mounts=indexed('ArsenalRegister.inl')
    require([i for i,_ in mounts]==list(range(67,168)) and {k.lower() for _,k in mounts}==set(RECEIVERS),
            'Receiver register differs from the 101 new rigs')
    weapons=re.findall(r'^\{TEXT\("([^"]+)"\), (\d+),',tables['ArsenalCatalog.inl'],re.M)
    uses=Counter(int(i) for _,i in weapons)
    require(len(weapons)==840 and set(uses)==set(range(67,168)) and set(uses.values())=={8,9},
            'New gun blueprints do not cover the 101 receiver rigs')
    display_names={150:'Jackstay',151:'Rimewing'}
    require(all((display_names.get(i,name),str(i)) in weapons for i,name in mounts),'Receiver and its base blueprint disagree')

    court=tables['HighcourtArt.inl']
    for key in court_counts(court):
        require('Content/Models/'+key+'.tri' in source,'Missing Highcourt model '+key)
    names=re.findall(r'^// \d+ (.+)$',court,re.M)
    ids=re.findall(r'^\s*\{(\d+),\d+,\d+,\d+,.*?,Joint\d+\},',court,re.M)
    rows=[line.split('\t')[:2] for line in tables['HighcourtArt.tsv'].splitlines() if line.strip()]
    require(len(rows)==36 and rows==[[i,key] for i,key in zip(ids,names)],'Highcourt boss/rig order mismatch')
    for name in SHORE_PETS:
        found=re.findall(r'"shore_'+name+r'_(\w+)"',tables['ShorePetShapes.inl'])
        require(sorted(found)==sorted(shoreline_bones(name)),'Shore rig mismatch '+name)
    require(all('TEXT("'+k+'")' in tables['LagoonKit.cpp'] for k in LAGOON),'Lagoon kit mismatch')
    require(all('TEXT("'+k+'")' in tables['Fairwind.cpp'] for k in FLEET),'Fairwind Fleet mismatch')
    require(all('TEXT("'+k+'")' in tables['ChannelLife.cpp'] for k in WILDLIFE),'Channel wildlife binding mismatch')
    require(all('M_Fairwind.M_Fairwind' in tables[c] for c in ('ChannelLife.cpp','Fairwind.cpp')),'Missing Fairwind material')
    for owner,seas in (('VocationRules.h','VocationSeasClasses.inl'),('SignatureMoments.h','VocationSeasMoments.inl')):
        text=re.sub(r'//[^\n]*','',tables[seas])
        tables[owner]=tables[owner].replace('#include "'+seas+'"',text)
    classes=re.search(r'enum EKind:int\s*\{(.*?),\s*Count\s*\}',tables['VocationRules.h'],re.S)
    roles=[s.strip() for s in classes[1].split(',')] if classes else []
    cues=re.findall(r'\{FluxClasses::(\w+),(\d+),"',tables['SignatureMoments.h'])
    require(len(roles)==120 and [k for k,_ in cues]==roles and all(f=='45' for _,f in cues[23:]),
            'Live and recorded signature previews differ from the 120 class IDs')
    for name,ids in zip(ATLASES,(roles[:96],[f'power-{i:02d}' for i in range(288)],[f'action-{i:02d}' for i in range(1,25)])):
        svg=tables[name+'.svg']
        w,h,_=portrait_spec(name)
        require(f'width="{w}" height="{h}"' in svg[:256] and
                re.findall(r'<g [^>]*\bid="([^"]+)"',svg)==ids,'Source atlas order or size mismatch '+name)


def verify_finishes(source,dependencies):
    # Follow literal LoadObject paths, the five suffix tables used in formatted
    # paths, and references in Unreal package headers. This catches a missing
    # material even when another .uasset took its place in the file count.
    suffixes={'NS_Aether%s':'Tags','T_Op%s':'Tiles','T_Outfit%s':'Tiles',
              'T_Highcourt_%s':'Dies','T_Atelier_%s':'Keys'}
    referenced=set()
    for path,op in source.items():
        if not path.startswith('Source/Flux/') or not path.endswith(NATIVE):continue
        with op() as f:data=f.read()
        if b'/Game/Finish/' not in data:continue
        text=data.decode('utf-8-sig')
        for name,obj in re.findall(r'"/Game/Finish/([\w%]+)\.([\w%]+)"',text):
            if obj!=name:problem('Package and object names differ in '+path)
            if '%' not in name:
                referenced.add(name)
                continue
            key=suffixes.get(name)
            table=key and re.search(r'\b'+key+r'\[\d*\]\s*=\s*\{([^}]*)\}',text)
            if not table:problem('Unknown texture or effect suffix table in '+path);continue
            keys=re.findall(r'TEXT\("(\w+)"\)',table[1])
            if name=='T_Highcourt_%s' and tuple(keys)!=COURT_TINTS:
                problem('Highcourt elements and material keys disagree')
            referenced.update(name%value for value in keys)
    pending=list(referenced)
    while pending:
        key=pending.pop()
        for dependency in dependencies.get(key,()):
            if dependency not in referenced:
                referenced.add(dependency)
                pending.append(dependency)
    for key in sorted(referenced-dependencies.keys()):problem('Unresolved UE dependency /Game/Finish/'+key)
    for key in sorted(dependencies.keys()-referenced):problem('Unused UE package /Game/Finish/'+key)



def check_manifest(text,expected,launch):
    package=set()
    for line in text.splitlines():
        path=line.split('\t')[0].replace('\\','/')
        if '/Flux/Content/' not in '/'+path:continue
        name=clean(path)
        if launch and name.startswith('Content/Finish/') and name.endswith('.ubulk'):
            if name[:-6]+'.uasset' not in expected:problem('Stale texture payload '+name)
        if not shipping(name) and not (launch and name.startswith('Content/Finish/') and name.endswith('.uexp')):continue
        if name in package:problem('Duplicate staged asset '+name)
        package.add(name)
    game_files=len(expected)
    if launch:
        expected=expected|{n[:-7]+'.uexp' for n in expected if n.endswith('.uasset')}
    for name in sorted(expected-package):problem('Unstaged '+name)
    for name in sorted(package-expected):problem('Stale '+name)
    print('Manifest',len(package),'entries compared to',game_files,'source game files and',
          len(expected)-game_files,'cooked UE exports')


def audit(stack):
    source={};paths=set();counts=Counter();dependencies={}
    for path,size,op in files(args.source,stack):
        n=clean(path)
        staged=shipping(n)
        native=args.launch and n.startswith('Source/Flux/') and n.endswith(NATIVE)
        if not staged and not native and not n.startswith('Art/') and n not in METADATA and n!=SPLASH:continue
        if n.casefold() in paths:problem('Duplicate path '+n)
        paths.add(n.casefold())
        source[n]=op
        if staged:
            counts['Packed' if n==PACKED else n.split('/')[1]]+=1
        if n.endswith('.blend'):counts['Blender']+=1
        if staged or n==SPLASH or n.endswith('.blend') or (args.launch and n.endswith('.tga') and Path(n).name.startswith('T_')):
            inspect(n,size,op,dependencies)
    print('Source',dict(counts))
    for k in (*exts,'Blender'):
        if not counts[k]:problem('Missing asset class '+k)
    verify_combat(source)
    expected={n for n in source if shipping(n)}
    if args.launch:
        layout=current_layout()
        catalog=set(required(layout))
        totals=dict(COUNTS,Reels=sum(layout.values()))
        for kind,total in totals.items():
            if counts[kind]!=total:problem(f'{kind} expected {total}, found {counts[kind]}')
        for n in sorted(catalog-source.keys()):problem('Missing or mis-cased '+n)
        for n in sorted(expected-catalog):problem('Unexpected shipping asset '+n)
        verify_catalogs(source,layout)
        verify_finishes(source,dependencies)
    if not args.package:return
    manifest=None;pak=False;splash=False
    for path,size,op in files(args.package,stack):
        if path.endswith('.pak') and size>0:pak=True
        if ('/'+path).endswith('/Flux/'+SPLASH):
            if splash:problem('Multiple packaged splash images')
            splash=True
            inspect(SPLASH,size,op)
            if SPLASH in source:
                with source[SPLASH]() as original,op() as staged:
                    if original.read()!=staged.read():problem('Packaged splash differs from source')
        if path.split('/')[-1]=='Manifest_UFSFiles_Win64.txt':
            if manifest is not None:problem('Multiple Windows UFS manifests')
            with op() as f:manifest=f.read().decode('utf-8-sig')
    if manifest is None:problem('No Windows UFS manifest');return
    if args.package.suffix.lower()!='.txt':
        if not pak:problem('No nonempty .pak in package')
        if args.launch and not splash:problem('No loose Windows splash image')
    check_manifest(manifest,expected,args.launch)

if __name__=='__main__':
    try:
        with ExitStack() as stack:audit(stack)
    except (OSError,BadZipFile,ValueError,SyntaxError,IndexError,struct.error) as exc:
        problem(str(exc))
    print(f'FAIL ({len(problems)})' if problems else 'PASS inventory and selected format checks')
    sys.exit(bool(problems))
