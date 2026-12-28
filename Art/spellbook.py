"""Build the portable Glass Garden spellbook with standard-library Python 3.9+."""
from pathlib import Path
import argparse,base64,hashlib,struct
here=Path(__file__).resolve().parent
project=here.parent
def build(dest,crew):
    template=(here/'spellbook.html.in').read_text('utf-8')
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
