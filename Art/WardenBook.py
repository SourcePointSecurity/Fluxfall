"""Project the exact native Highcourt data and first-person films into the field manual."""
import argparse,base64,csv,hashlib,json,os,re,struct,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Source'/'Flux'
HERE=ROOT/'Art'
WEB=ROOT/'Previews'
sys.path.insert(0,str(ROOT/'Rounds'))
import WardenFilms as Films
def strings(text):
    return re.findall(r'TEXT\("([^"]*)"\)',text)
def native(file):
    return (SRC/file).read_text(encoding='utf-8-sig')
def keyshot(n):
    image=Films.keyframe(ROOT,n)
    return 'data:image/jpeg;base64,'+base64.b64encode(image).decode('ascii')
def data(draft):
    doc=json.loads((ROOT/'Rounds'/'WardenStudy.json').read_text('ascii'))
    rules=native('HighcourtRules.h')
    reply=rules.split('namespace Reply',1)[1].split('}',1)[0]
    limits={name.lower():float(value) for name,value in re.findall(r'(\w+)\s*=\s*([\d.]+)f?(?=[,;\s])',reply)}
    if doc.get('reply')!=limits or not {'away','side','forward','back','beyond','turn','home','late','hold'}<=limits.keys():
        raise ValueError('Refresh counter thresholds with Rounds/WardenStudy.cmd --update')
    roster=list(map(int,re.search(r'Original\[18\]=\{([0-9,]+)\}',rules).group(1).split(',')))
    names=strings(native('Campaign.h').split('TCHAR* Name(int32 Type)',1)[1].split('};')[0])
    ss=native('WardenBoard.cpp')
    lessons=strings(ss.split('static const TCHAR* Lesson(',1)[1].split('};')[0])
    risks=strings(ss.split('static const TCHAR* Risk(',1)[1].split('};')[0])
    labels=strings(native('Highcourt.cpp').split('TCHAR* Call(EStrike Strike)',1)[1].split('};')[0])
    demo=Films.illustrated()
    assert len(lessons)==len(roster)==18 and len(names)>=36 and len(risks)==6 and len(labels)==19 and len(demo)==54
    assert len(doc['shapes'])==114 and len(doc['forms'])==54 and sum(x['landed'] for x in doc['shapes'])==169854
    elements=['Cinder','Arc','Brine','Sun','Void','Rime']
    fam=[]
    for i,host in enumerate(roster):
        faces=[f['id'] for f in doc['forms'] if f['host']==host]
        assert len(faces)==3 and faces[-1]==36+i
        fam.append(dict(name=names[host].title(),tip=lessons[i],host=host,faces=[-1]+faces))
        for j in faces:
            x=doc['forms'][j]
            assert int(demo[j]['id'])==j and x['name']==demo[j]['name'] and elements[x['kind']]==demo[j]['element']
            for p,phase in enumerate(x['phase']):
                assert len(phase['turns'])==6 and {turn//6 for turn in phase['turns']}==set(x['moves'])
                assert all(k//2%3==p for k in phase['turns'])
                assert len(phase.get('motion',[]))==(6 if j>=36 else 0)
    if draft:
        films=[]
        for n in range(Films.CLIPS):
            path=Films.MEDIA/f'warden{n:02}.mp4'
            if not path.exists():films.append(None);continue
            _,source,cue=Films.capture(ROOT,n)
            films.append([path.name,Films.info(path),source,cue])
        for row in demo:
            path=Films.MEDIA/Films.artfile(row)
            films.append([path.name,Films.info(path),int(row['id']),row['name']] if path.is_file() else None)
    else:
        films=Films.index()
        assert len(films)==Films.TOTAL and all(films)
    stills=[keyshot(n*3) if films[n*3] else None for n in range(18)]
    return dict(doc,families=fam,elements=elements,risks=risks,labels=labels),films,stills
def build(draft=False,check=False):
    dest=ROOT/'Saved'/'Release14'/'WardensTest'/'Wardens.html' if draft else WEB/'Wardens.html'
    doc,media,pictures=data(draft)
    body=(HERE/'WardenBook.html.in').read_text(encoding='utf-8-sig')
    js=(HERE/'WardenBoard.js').read_text(encoding='utf-8-sig')
    for mark,payload in [('DATA',doc),('MEDIA',media),('STILLS',pictures),('BASE',Path(os.path.relpath(Films.MEDIA,dest.parent)).as_posix()+'/')]:
        key='%%'+mark+'%%'
        assert body.count(key)==1
        body=body.replace(key,json.dumps(payload,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c'))
    assert body.count('%%SCRIPT%%')==1
    body=body.replace('%%SCRIPT%%',js)
    if check:
        if dest.read_bytes()!=body.encode('utf8'):raise ValueError('Stale Warden book')
    else:
        dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_bytes(body.encode('utf8'))
    if not draft:Films.warden_files(Films.MEDIA,ROOT)
    print('PASS Warden guide',len(doc['families']),'families,',len(doc['forms']),'variants,',sum(bool(x) for x in media),'local media files.',dest.stat().st_size,'bytes')
if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--draft',action='store_true')
    cli.add_argument('--check',action='store_true')
    args=cli.parse_args()
    build(args.draft,args.check)
