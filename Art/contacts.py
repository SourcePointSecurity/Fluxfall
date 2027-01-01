"""Build the field guide using native entries, studio renders and original game captures.

The five established studio models are supplied in Previews/Contacts. Pass
--encoder Saved/Cut/ffmpeg.exe after changing local foe05 through foe14 films.
Comparison reuses and validates the frames already embedded in the guide.
Drafts in Saved/Release14 include only the installed films.
"""
from base64 import b64encode
import argparse
import io
import json
from pathlib import Path
import re
import sys
from PIL import Image

ART=Path(__file__).resolve().parent
ROOT=ART.parent
SOURCE=ROOT/'Source'/'Flux'
PREVIEWS=ROOT/'Previews'
MEDIA=PREVIEWS/'Contacts'
TARGET=PREVIEWS/'Contacts.html'
DRAFT=ROOT/'Saved'/'Release14'/'Contacts'/'ContactsPreview.html'
sys.dont_write_bytecode=True
sys.path.insert(0,str(ROOT/'Rounds'))
import BreakshoreContacts as live
# Timing windows are the unmodified gameplay warnings, in seconds.
entries=[
 ('Dart','A single blue bolt arrives first. On the wider pass, keep moving until the outside bolts go by.',
  'Follow the eye as the wing dips.','Cut across its aim line.','Walk straight back.','Stand under the fan.',(.62,.84)),
 ('Skitter','The landing point stays fixed once the arrow appears. Ember Bite leaves fire where it lands.',
  'Wait for the arrow to settle.','Step across the arrow.','Run along the arrow.','Return to the hot patch.',(.66,.66)),
 ('Kite','Three marks fall in a line. The next pattern puts two marks on the sides and sends a bolt through the middle.',
  'Watch the bank before looking down.','Cross the row of marks.','Follow the line of marks.','Stay between both strikes.',(1.10,1.10)),
 ('Crawler','The armored body takes less damage on its treads. Aim for the exposed body during the rise, then shift to the lens.',
  'Track the central lens as the pods lift.','Hit the lens twice.','Wait for the hull to close.','Fire at the parked treads.',(1.26,1.26)),
 ('Roller','The lane locks before launch. Backhand reaches farther than the first swing, so give the next charge more space.',
  'Look for the gap between the hooks.','Cross the charge lane.','Race it down the lane.','Walk into the return sweep.',(.79,.95)),
 ('Slipfin','The paired needles meet at the same spot at different times. On the split pass, move clear of the storm pool between them.',
  'Keep an eye on the second needle.','Continue moving sideways.','Stop after one needle.','Hold still in the center.',(.85,1.04)),
 ('Embermoth','The first row spreads along your approach. On the fork, two outer rings appear together and the last ring arrives late.',
  'Watch the first row form.','Cross the row from the side.','Follow the row forward.','Wait in the first ring.',(1.18,1.18)),
 ('Rimehorn','The horns drop before a dash. After the charge, its next warning marks three separate stomps.',
  'Watch the head lower.','Dodge across the arrow.','Sprint along its lane.','Meet the charge head-on.',(1.03,1.17)),
 ('Forkfin','The plates reduce body damage while closed. The eye stays exposed. Its second attack sends a fan of four bolts.',
  'Follow the eye between the plates.','Fire at the eye early.','Aim at the closed plates.','Stay inside the center line.',(1.11,1.11)),
 ('Vanguard','The two horns lean toward you before the arm makes contact. A backstep creates space to punish the recovery.',
  'Watch the horn tips drop.','Backstep out of reach.','Rush its raised fist.','Stand still for the hit.',(.32,)),
 ('Lancer','The twin charging rods lift before the barrel recoils. The single fast bolt travels along the locked line.',
  'Look for the rails above the visor.','Cross its line of fire.','Walk straight toward it.','Face the barrel and stop.',(.50,)),
 ('Bulwark','The armored pistons rise with both fists. The delayed blast stays at the strike point as the Bulwark moves away.',
  'Compare the cheek plates to the eyes.','Leave the shock circle.','Chase the descending fists.','Wait inside the ring.',(.50,)),
 ('Wisp','The two blue fins spread to slow the hover. Its single shot leaves enough room for a lateral dodge.',
  'Watch the rudders flatten.','Strafe past the bolt.','Stop as the fins spread.','Retreat along the aim line.',(.50,)),
 ('Hornet','Two wheels turn beside the eyes. The Hornet marks a spot on the ground and leaves a short delay before the blast.',
  'Follow the ivory wheel marks.','Exit the painted circle.','Stay under the pilot.','Wait at the center mark.',(.50,)),
 ('Wasp','The hooks close around the aiming line. Three bolts leave at different speeds. The last two target projected positions.',
  'Watch the two prongs draw together.','Change direction on release.','Keep running in a straight line.','Stop in front of the first bolt.',(.50,))
]
standard=('Punch','Rifle bolt','Shock ring','Hover bolt','Delayed blast','Leading volley')
def card(path,dimensions):
    raw=path.read_bytes()
    assert raw[:4]==b'RIFF' and raw[8:12]==b'WEBP' and len(raw)==int.from_bytes(raw[4:8],'little')+8,path
    with Image.open(io.BytesIO(raw)) as image:
        assert image.format=='WEBP' and image.size==dimensions,path
        image.load()
    return 'data:image/webp;base64,'+b64encode(raw).decode('ascii')
def counter_drills():
    """Export the first open lane in each controller, in game units."""
    rules=(SOURCE/'BreakshoreSignalsRules.h').read_text(encoding='utf-8-sig')
    combat=(SOURCE/'BreakshoreSignals.cpp').read_text(encoding='utf-8-sig')
    volume=(SOURCE/'BoltTrack.h').read_text(encoding='utf-8-sig')
    pace=(SOURCE/'Field.cpp').read_text(encoding='utf-8-sig')
    def values(text,pattern):
        m=re.search(pattern,text)
        if not m:
            raise ValueError('Update the offline movement drill for '+pattern)
        return [float(v) for v in m.groups()]
    echo,fuse=values(rules,r'EchoTime=([\d.]+)f,FuseTime=([\d.]+)f')
    pad,side,line=values(rules,r'PadRadius=([\d.]+),SideRadius=([\d.]+),SalvoRadius=([\d.]+)')
    delays=values(rules,r'Index\)\{return Host==Specter\?([\d.]+)f:([\d.]+)f\+([\d.]+)f\*Index;')
    depth=values(rules,r'Depth=K<2\?([\d.]+):')[0]
    turn=values(rules,r'Turn=K<2\?([\d.]+):')[0]
    flanks=values(rules,r'P\.Ring\[0\]=Here\+Right\(Forward\)\*([\d.]+);')[0]
    spacing=values(rules,r'P\.Ring\[1\]=Here\+P\.Axis\*([\d.]+);')[0]
    back,across=values(rules,r'P\.Exit=Here-Forward\*([\d.]+)\+Right\(Forward\)\*\(Side\*([\d.]+)\);')
    crossing=values(rules,r'P\.Exit=Here\+Right\(P\.Axis\)\*\(Side\*([\d.]+)\);')[0]
    speed=values(combat,r'F\.Bolt\(At,B\.Lock,([\d.]+),13\)')[0]
    keepout=values(combat,r'FVector::DistSquared2D\(F.GetActorLocation\(\),Plan.Pad\)>FMath::Square\(([\d.]+)\)')[0]
    size=values(volume,r'Radius=([\d.]+),')[0]
    jog=values(pace,r'Sprint\?1060:(\d+)\)\*BenchStats')[0]
    return dict(wind=[echo,fuse],radius=[side,line],delays=delays,flanks=flanks,spacing=spacing,
                pad=pad,land=[turn,-depth],exit=[[across,back],[crossing,0]],bolt=speed,hit=size,jog=jog,
                keepout=keepout)
def data(draft,encoder=None):
    native=(SOURCE/'FieldSpecies.h').read_text(encoding='utf-8')
    guide=(SOURCE/'FieldGallery.cpp').read_text(encoding='utf-8')
    friendly=dict(re.findall(r'case EKind::(\w+):return TEXT\("([^"]+)"\);',native))
    variants={k:[b.title(),a.title()] for k,a,b in re.findall(
       r'case EKind::(\w+):return Pattern%2\?TEXT\("([^"]+)"\):TEXT\("([^"]+)"\);',native)}
    region=guide.split('FEntry Creatures[]=',1)[1].split('};',1)[0]
    labels=re.findall(r'TEXT\("([^"]+)"\)',region)
    guards=guide.split('TCHAR* Regulars[]=',1)[1].split('};',1)[0]
    regulars=re.findall(r'TEXT\("([^"]+)"\)',guards)
    assert len(entries)==15 and len(variants)==len(friendly)==9 and len(labels)==45
    assert len(standard)==len(regulars)==6
    for i,raw in enumerate(regulars):
        key=entries[9+i][0]
        assert key==raw.title(),(key,raw)
        friendly[key]=raw
        variants[key]=[standard[i]]
    # Deliberately fail a future regeneration if the combat window changes.
    text=re.sub(r'\s+','',native.split('constexpr float Windup',1)[1].split('}',1)[0])
    numbers=[float(x) for x in re.findall(r'([0-9]*[.][0-9]+)f',text)]
    assert numbers==[.84,.62,.66,1.1,1.26,.95,.79],numbers
    coast=(SOURCE/'BreakshoreFaunaRules.h').read_text(encoding='utf8')
    coastal=[float(x) for x in re.findall(r'([0-9]*[.][0-9]+)f',coast.split('constexpr float TellTime',1)[1].split('}',1)[0])]
    assert coastal==[1.04,.85,1.18,1.17,1.03,1.11]
    assert 'Type==0?.32f:Type==19?.72f:Type==18?.64f:.5f' in (SOURCE/'Tactics.h').read_text(encoding='utf8')
    assert 'ERole::Warden?.8f' in (SOURCE/'Tactics.h').read_text(encoding='utf8')
    assert 'T==10?.72f' in (SOURCE/'FlankRules.h').read_text(encoding='utf8')
    assert 'TEXT("Mender")' in (SOURCE/'Campaign.h').read_text(encoding='utf8')
    assert 'Required=Robot&&U.Kind==EKind::Crawler?2:1' in (SOURCE/'FieldContacts.cpp').read_text(encoding='utf8')
    stored=live.embedded(DRAFT if draft else TARGET) if encoder is None else []
    rows=[]
    for i,(key,pattern,replay,right,wrong,other,warnings) in enumerate(entries):
        name=friendly[key].title()
        style,tell,answer=labels[3*i:3*i+3]
        fields=dict(key=key,name=name,style=style,tell=tell,answer=answer,pattern=pattern,replay=replay,
            forms=variants[key],duration=[format(x,'.2f') for x in warnings],shots=2 if i==3 else 1 if i<9 else 0,
            answers=[right,wrong,other])
        if i>=5:
            if draft and not (ROOT/'Content'/'Reels'/f'foe{i:02}.ffr').is_file():break
            livefilm=live.study(i,stored,encoder)
            wind=max(1,livefilm['attack']-round(warnings[0]*livefilm['fps']))
            poster=max(wind,livefilm['attack']-2)
            rows.append(dict(**fields,**livefilm,wind=wind,poster=poster))
            continue
        count,wind,attack,poster=(45,10,20,14) if i<3 else (106,59,70,27)
        images=[]
        directory=MEDIA/key
        for frame in range(1,count+1):
            src=directory/f'{frame:03d}.webp'
            if draft and not src.is_file():
                src=directory/'001.webp'
                if not src.is_file():src=MEDIA/'Crawler/001.webp'
            images.append(card(src,(720,450)))
        if not draft:
            assert len(set(images))>count*.8,(key,'stale or duplicate frames')
            assert len(list(directory.glob('*.webp')))==count,(key,'stale files')
        rows.append(dict(**fields,wind=wind,attack=attack,poster=poster,images=images,width=720,height=450,fps=15))
    figures=[card(MEDIA/(name+'.webp'),(720,405)) for name in ('Longglass','Flight')]
    # The portable study exports these polygons from the runtime drawing
    # function. They are included directly, so the page needs no server.
    marks=json.loads((ROOT/'Rounds'/'BreakshoreSignals.json').read_text(encoding='utf8'))
    assert marks['percent']==[0,42,76] and len(marks['models'])==6
    for phases in marks['models']:
        assert len(phases)==3 and len(set(map(str,phases)))==3
        for phase in phases:
            assert 10<=len(phase)<=16
            for ink,z,*points in phase:
                assert re.fullmatch('#[a-f0-9]{6}',ink) and z in range(4)
                assert len(points)==8 and all(type(v)==int and abs(v)<500 for v in points)
    return dict(contacts=rows,figures=figures,marks=marks,drills=counter_drills())
def build(draft=False,encoder=None):
    template=(ART/'Contacts.html.in').read_text(encoding='utf8')
    info=data(draft,encoder)
    for field in ('css','js'):
        template=template.replace('%%'+field.upper()+'%%',(ART/('Contacts.'+field)).read_text(encoding='utf-8'))
    page=template.replace('%%DATA%%',json.dumps(info,separators=(',',':')).replace('<',r'\u003c'))
    assert '%%' not in page and not re.search(r'https?://',page)
    assert all((PREVIEWS/link).is_file() for link in re.findall(r'href="([^"#]+\.html)"',page))
    return page.encode('utf8')
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--draft',action='store_true')
    cli.add_argument('--check',action='store_true')
    cli.add_argument('--encoder',type=Path)
    flags=cli.parse_args()
    f=DRAFT if flags.draft else TARGET
    contents=build(flags.draft,flags.encoder)
    if flags.check:
        assert f.read_bytes()==contents,'Run python Art/contacts.py'
    else:
        f.parent.mkdir(parents=True,exist_ok=True)
        f.write_bytes(contents)
    print('PASS',f.name,len(contents),'bytes',('DRAFT' if flags.draft else '15 opponents, 1,227 frames, two squad studies and two counter drills'))
