"""Build the portable Fluxfall 1.3.0 spellbook with standard-library Python 3.9+."""
from pathlib import Path
import argparse,base64,hashlib,json,re,struct
here=Path(__file__).resolve().parent
project=here.parent
def spell_cards(header, mana=False):
    source=(project/'Source/Flux'/header).read_text('utf-8')
    rows=source.split('inline constexpr FCard Cards[]={',1)[1].split('};',1)[0]
    cards=[]
    for row in rows.splitlines():
        if not row.strip():continue
        text=re.findall(r'"([^"]+)"',row)
        if len(text)!=4:raise ValueError('Unexpected spell card '+row)
        if mana:text[3]=int(row.rsplit('"',1)[-1].split(',')[1])
        cards.append(text)
    if len(cards)!=8:raise ValueError('Expected eight spell cards for '+header)
    return json.dumps(cards,ensure_ascii=True,separators=(',',':')).replace('<',r'\u003c')

def build(dest,crew):
    template=(here/'spellbook.html.in').read_text('utf-8')
    template=template.replace('@CANTICLES@',spell_cards('CanticleRules.h'))
    template=template.replace('@RECASTS@',spell_cards('RecastRules.h',True))
    for i,name in enumerate(('Moonwell0.png','Moonwell1.png','Moonwell2.png','Focus5.png','Focus6.png','Focus7.png','Focus8.png')):
        data=(project/'Content/Portraits'/name).read_bytes()
        size=768 if i>=5 else 512
        if data[:8]!=b'\x89PNG\r\n\x1a\n' or struct.unpack('>IIBB',data[16:26])!=(size,size,8,6):
            raise ValueError(f'Expected a {size}-square RGBA portrait for {name}')
        slot=f'@PORTRAIT{i}@'
        assert template.count(slot)==1
        template=template.replace(slot,'data:image/png;base64,'+base64.b64encode(data).decode('ascii'))
    partner=dest.with_name('Crew.html')
    link='<a href="Crew.html" target="_blank" rel="noopener">Open Crew planner in a new tab</a>' if crew and partner.is_file() else ''
    template=template.replace('@CREW@',link)
    out=template.replace('\r\n','\n').encode('utf-8')
    dest.parent.mkdir(parents=True,exist_ok=True)
    dest.write_bytes(out)
    print(dest,len(out),'bytes',hashlib.sha256(out).hexdigest())
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=project/'Previews/Spellbook.html')
    parser.add_argument('--standalone',action='store_true',help='Remove the optional link to the companion Crew.html file')
    args=parser.parse_args()
    build(args.output,not args.standalone)
