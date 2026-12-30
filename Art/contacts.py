"""Build the standalone field guide from the native entries and Blender renders.
Run WildsignalContacts.py, IronfoldCards.py and ContactPosts.py in Blender first.
Pass --draft to exercise the entire layout with only early studio frames.
A draft always lives under Saved and cannot overwrite the finished reader.
"""
from base64 import b64encode
import argparse
import io
import json
from pathlib import Path
import re
from PIL import Image

ART=Path(__file__).resolve().parent
ROOT=ART.parent
SOURCE=ROOT/'Source'/'Flux'
PREVIEWS=ROOT/'Previews'
MEDIA=PREVIEWS/'Contacts'
TARGET=PREVIEWS/'Contacts.html'
DRAFT=ROOT/'Saved/Release13/Classcraft/ContactsPreview.html'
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
  'Look for the gap between the hooks.','Cross the charge lane.','Race it down the lane.','Walk into the return sweep.',(.79,.95))
]
def card(path,dimensions):
    raw=path.read_bytes()
    assert raw[:4]==b'RIFF' and raw[8:12]==b'WEBP' and len(raw)==int.from_bytes(raw[4:8],'little')+8,path
    with Image.open(io.BytesIO(raw)) as image:
        assert image.format=='WEBP' and image.size==dimensions,path
        image.load()
    return 'data:image/webp;base64,'+b64encode(raw).decode('ascii')
def data(draft):
    native=(SOURCE/'FieldSpecies.h').read_text(encoding='utf-8')
    guide=(SOURCE/'FieldGallery.cpp').read_text(encoding='utf-8')
    friendly=dict(re.findall(r'case EKind::(\w+):return TEXT\("([^"]+)"\);',native))
    variants={k:[b.title(),a.title()] for k,a,b in re.findall(
       r'case EKind::(\w+):return Pattern%2\?TEXT\("([^"]+)"\):TEXT\("([^"]+)"\);',native)}
    region=guide.split('FEntry Creatures[]=',1)[1].split('};',1)[0]
    labels=re.findall(r'TEXT\("([^"]+)"\)',region)
    assert len(entries)==len(variants)==len(friendly)==5 and len(labels)==15
    # Deliberately fail a future regeneration if the combat window changes.
    text=re.sub(r'\s+','',native.split('constexpr float Windup',1)[1].split('}',1)[0])
    numbers=[float(x) for x in re.findall(r'([0-9]*[.][0-9]+)f',text)]
    assert numbers==[.84,.62,.66,1.1,1.26,.95,.79],numbers
    assert 'Required=Robot&&U.Kind==EKind::Crawler?2:1' in (SOURCE/'FieldContacts.cpp').read_text(encoding='utf8')
    rows=[]
    for i,(key,pattern,replay,right,wrong,other,warnings) in enumerate(entries):
        name=friendly[key].title()
        style,tell,answer=labels[3*i:3*i+3]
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
        rows.append(dict(key=key,name=name,style=style,tell=tell,answer=answer,pattern=pattern,replay=replay,
            forms=variants[key],duration=[format(x,'.2f') for x in warnings],shots=2 if i==3 else 1,
            answers=[right,wrong,other],wind=wind,attack=attack,poster=poster,images=images))
    figures=[card(MEDIA/(name+'.webp'),(720,405)) for name in ('Longglass','Flight')]
    return dict(contacts=rows,figures=figures)
def build(draft=False):
    template=(ART/'Contacts.html.in').read_text(encoding='utf8')
    info=data(draft)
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
    flags=cli.parse_args()
    f=DRAFT if flags.draft else TARGET
    contents=build(flags.draft)
    if flags.check:
        assert f.read_bytes()==contents,'Run python Art/contacts.py'
    else:
        f.parent.mkdir(parents=True,exist_ok=True)
        f.write_bytes(contents)
    print('PASS',f.name,len(contents),'bytes',('DRAFT' if flags.draft else '347 motion frames and two Signal Works studies'))
