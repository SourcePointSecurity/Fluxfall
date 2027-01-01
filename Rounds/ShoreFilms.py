"""Native 1080p playable examples for the Far Shore player guide.

RecordTake writes one private receipt per 1080p, 30 Hz detail take.
Select five to eight CHAPTERS keys covering every mode in FarShoreNotes.MOVIES.
Use --preflight lift=Windlift01 ... --ffmpeg PATH to check the full selection
without copying clips. Use --publish with the same arguments to install them.
With no arguments, audit the shipped assets. Pass --ffmpeg to decode them.
No UE process is started by this script.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess

ROOT=Path(__file__).resolve().parents[1]
CAPTURES=ROOT/'Saved/MotionReviews'
PREVIEWS=ROOT/'Previews'
INDEX=Path(__file__).with_suffix('.json')
DLL=ROOT/'Binaries/Win64/UnrealEditor-Flux.dll'
ROUTES=('Campaign','Expedition','Swarm','Lifeline','Outlands')
# Key in MOVIES -> RecordTake scene, first simulation tick, frame count.
# A new take label or a different cue within the same clip is fine. Moving
# a shot to another point in the replay requires an explicit change here.
CHAPTERS={
    'lift':       ('Lifeline',  2050,210),
    'lantern':    ('Outlands',   560,210),
    'tender':     ('Lifeline',  1195,210),
    'storm':      ('Outlands',  4395,225),
    'gates':      ('Swarm',      615,225),
    'expedition': ('Expedition',7920,210),
    'warden':     ('Campaign',  9810,210),
    'hangar':     ('Keelworks', 1655,198),
}


def require(ok,why):
    if not ok:raise ValueError(why)


def digest(src):
    h=hashlib.sha256()
    with src.open('rb') as f:
        for block in iter(lambda:f.read(1<<20),b''):h.update(block)
    return h.hexdigest()


def encode(doc):
    return (json.dumps(doc,ensure_ascii=True,sort_keys=True,indent=2,allow_nan=False)+'\n').encode('ascii')


def regular(src):
    require(src.is_file() and src.resolve()==src and not src.is_symlink(),'unexpected file '+src.name)
    return src


def pixels(ffmpeg,source,frames):
    import numpy as np
    cmd=[str(ffmpeg),'-nostdin','-hide_banner','-xerror','-v','error','-threads','2',
         *map(str,source),'-map','0:v:0','-an','-pix_fmt','gray','-threads','1',
         '-vf','scale=96:54:flags=area','-f','rawvideo','pipe:1']
    decoded=subprocess.run(cmd,check=True,capture_output=True,timeout=330)
    samples=np.frombuffer(decoded.stdout,dtype=np.uint8)
    require(len(samples)==frames*96*54,'wrong decoded frame count')
    return samples.reshape(-1,54,96).astype(np.int16)


def examine(exe,video,count):
    import numpy as np
    head=video.open('rb')
    with head:header=head.read(65536)
    require(header[4:8]==b'ftyp' and 4<header.find(b'moov')<header.find(b'mdat') and
            b'soun' not in header[:header.find(b'mdat')],'expected a fast-start silent clip')
    proc=subprocess.run([str(exe),'-hide_banner','-nostdin','-threads','1','-i',str(video),'-frames:v','1',
                        '-f','null','-'],check=True,capture_output=True,timeout=40)
    info=proc.stderr.decode(errors='replace')
    require('Audio:' not in info and re.search(r'Video: h264.*yuv420p.*1920x1080.*30 fps',info),'unexpected clip format')
    frames=pixels(exe,['-i',video],count)
    energy=np.abs(np.diff(frames,axis=0)).mean(axis=(1,2))
    changed=int((energy>.22).sum())
    detail=float(frames.std(axis=(1,2)).min())
    require(changed>count//4 and detail>10.,'static or near-flat playback '+video.name)
    return frames,dict(changed=changed,contrast=round(detail,3))


def transcript(text,scene,first,count):
    """Match the private Editor invocation and both ends of the actual capture."""
    from RecordTake import routes
    require(scene in routes,'unknown gameplay scene')
    marker,rate,command=routes[scene]
    require(rate==30 and 1<=first<=144000 and 2<=count<=360,'wrong tick range or rate')
    params=re.findall(r'(?m)^LogInit: Command Line: ([^\r\n]+)',text)
    require(len(params)==1,'missing or ambiguous launch command')
    switches=re.findall(r'(?:^|\s)(-[^ \r\n]+)',params[0])
    for flag in ['-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice','-unattended','-UseFixedTimeStep',
                 '-NoSound','-FPS=30','-ResX=1920','-ResY=1080','-RenderOffscreen','-NoVSync',
                 '-FluxTrial',*command.split(),'-FluxSequence',f'-SequenceFirst={first}',f'-SequenceCount={count}',
                 '-FluxAperture','-FluxGrade=2','-FluxEdges=3','-FluxPace=60']:
        tag=flag.split('=')[0].casefold()
        require([s for s in switches if s.split('=')[0].casefold()==tag]==[flag],'unexpected flag '+flag)
    others={s for s in switches if s.lower().startswith(('-flux','-classic','-sequence','-nullrhi'))}
    require(others=={'-FluxTrial',*command.split(),'-FluxSequence',f'-SequenceFirst={first}',f'-SequenceCount={count}',
                    '-FluxAperture','-FluxGrade=2','-FluxEdges=3','-FluxPace=60'},'unapproved recording mode')
    require(params[0].lower().count('-userdir=')==1 and
            re.search(r'(?i)-userdir="?[^"\r\n]*?[/\\]Saved[/\\]MotionReviews[/\\]take-[a-z0-9_-]+[/\\]"?(?: |$)',params[0]),
            'missing private motion folder')
    frames=re.findall(r'FluxSequence frame=(\d+) of=(\d+) time=([0-9.]+)',text)
    require([(int(i),int(n)) for i,n,_ in frames]==[(1,count),(count,count)],'missing sequence endpoints')
    start,end=(float(t) for _,_,t in frames)
    require(start>=0. and abs(end-start-(count-1)/rate)<.09,'sequence is outside the fixed step')
    require(text.count(marker+' complete PASS')==1 and 'LogExit: Exiting.' in text and 'Log file closed,' in text and
            not re.search(r'complete FAIL|Fatal error:|: Error:|Ensure condition failed|Failed to compile Material|FluxSequence (blocked|rejected)',text),
            'trial did not finish cleanly')
    return [start,end]


def save(exe,first,scene,video,log,folder,count,distinct,hold,module):
    """Compare the encoded result while the native sequence still exists."""
    import numpy as np
    require(video.parent==CAPTURES and log.parent==CAPTURES and digest(DLL)==module,'capture changed during recording')
    decoded,stats=examine(exe,video,count)
    expected=pixels(exe,['-f','image2','-framerate','30','-start_number','0','-i',folder/'Sequence%05d.png'],count)
    errors=np.abs(expected-decoded).mean(axis=(1,2))
    require(errors.max()<4.,f'decoded frame differs at {int(errors.argmax())}')
    source=hashlib.sha256()
    for n in range(count):
        source.update(bytes.fromhex(digest(regular(folder/f'Sequence{n:05d}.png'))))
    receipt=dict(scene=scene,first=first,count=count,fps=30,width=1920,height=1080,detail=True,
                 editorSha256=module,nativeSequenceSha256=source.hexdigest(),logSha256=digest(log),
                 sha256=digest(video),bytes=video.stat().st_size,distinct=distinct,longestHold=hold,
                 maxMeanError=round(float(errors.max()),4),**stats)
    with video.with_suffix('.json').open('xb') as f:f.write(encode(receipt))
    print('PASS native comparison',scene,count,'frames, worst mean error',receipt['maxMeanError'],'/255')


def catalogue():
    from FarShoreNotes import MOVIES
    require(MOVIES and len({m[0] for m in MOVIES})==len(MOVIES),'set the release chapter list first')
    result={}
    for k,_,_,_,cue,hz,_,_ in MOVIES:
        require(k in CHAPTERS and re.fullmatch(r'[A-Za-z][A-Za-z0-9_-]{0,25}',k) and hz==30,
                'unknown chapter or wrong rate '+str(k))
        require(type(cue) is int and 0<cue<CHAPTERS[k][2],'cue outside chapter '+k)
        result[k]=('Shore-'+k+'-130.mp4',cue)
    missing=set(ROUTES)-{CHAPTERS[k][0] for k in result}
    require(not missing,'missing gameplay footage '+str(sorted(missing)))
    return result


def validate(data,editor,exe=None,*,private=False):
    chapters=catalogue()
    require(set(chapters)==set(data),'mismatched field clip list')
    from RecordTake import routes
    scenes=set()
    controls=set()
    sources=set()
    for k,(video,cue) in chapters.items():
        doc=data[k]
        require((doc['scene'],doc['first'],doc['count'])==CHAPTERS[k],
                f'wrong take for {k}, expected {CHAPTERS[k]}')
        require(re.fullmatch(r'[A-Za-z][A-Za-z0-9_-]{1,48}',doc['take']),'invalid take label '+k)
        path=regular(CAPTURES/(doc['take']+'.mp4') if private else PREVIEWS/video)
        require(doc['editorSha256']==editor and doc['file']==video and doc['first']>=1 and
                doc['width']==1920 and doc['height']==1080 and doc['fps']==30 and doc['detail'] is True and
                doc['cue']==cue and 0<cue<doc['count']<=360 and doc['bytes']==path.stat().st_size,'wrong chapter '+k)
        require(0<=doc['maxMeanError']<4 and doc['count']//4<doc['changed']<doc['count'] and
                10.<doc['contrast']<=128. and doc['count']*.92<=doc['distinct']<=doc['count'] and
                1<=doc['longestHold']<8,'invalid motion evidence '+k)
        require(doc['scene'] in routes and routes[doc['scene']][1]==doc['fps'] and
                doc['first']<=144000 and doc['nativeSequenceSha256'] not in sources and
                len(doc['clock'])==2 and doc['clock'][0]>=0. and
                abs(doc['clock'][1]-doc['clock'][0]-(doc['count']-1)/30)<.09,'invalid source sequence '+k)
        sources.add(doc['nativeSequenceSha256'])
        for field in ('editorSha256','nativeSequenceSha256','logSha256','sha256'):
            require(re.fullmatch('[0-9a-f]{64}',doc[field]),'invalid provenance '+k)
        require(digest(path)==doc['sha256'] and doc['sha256'] not in controls,'duplicate or changed clip '+k)
        if exe:examine(exe,path,doc['count'])
        controls.add(doc['sha256'])
        scenes.add(doc['scene'])
    require(set(ROUTES)<=scenes,'missing gameplay footage '+str(set(ROUTES)-scenes))


def report(data):
    print('PASS',len(data),'native highlights,',sum(x['count'] for x in data.values()),'verified frames, five modes')

def release():
    screens=json.loads((INDEX.parent/'FarShoreFrames.json').read_text('ascii'))
    return screens['editorSha256']


def preflight(takes,exe):
    """Check every source take and destination before creating any output."""
    chapters=catalogue()
    require(exe and CAPTURES.resolve()==CAPTURES and PREVIEWS.resolve()==PREVIEWS,'provide a local FFmpeg encoder')
    # BundleSource checks for exact membership. A smaller second edit must
    # not silently inherit a previously installed, now unlisted highlight.
    expected={name for name,_ in chapters.values()}
    extra={p.name for p in PREVIEWS.iterdir() if re.fullmatch(r'Shore-.*-130\.mp4',p.name,re.I)}-expected
    require(not extra,'unlisted release highlights '+str(sorted(extra)))
    module=digest(regular(DLL))
    require(release()==module,'recapture release stills from this build')
    selected={}
    for take in takes:
        key,_,label=take.partition('=')
        require(re.fullmatch(r'[A-Za-z][A-Za-z0-9_-]{1,48}',label) and key in chapters
                and key not in selected,'expected a distinct chapter=take')
        video,cue=chapters[key]
        original=regular(CAPTURES/(label+'.mp4'))
        row=json.loads(regular(original.with_suffix('.json')).read_text('ascii'))
        log=regular(original.with_suffix('.log'))
        require(digest(log)==row['logSha256'] and digest(original)==row['sha256']
                and row['editorSha256']==module and original.stat().st_mtime_ns>=DLL.stat().st_mtime_ns,
                'stale or changed source take '+label)
        text=log.read_text('utf8',errors='replace')
        require('complete PASS' in text and 'FluxSequence frame='+str(row['count'])+' of='+str(row['count']) in text
                and not re.search(r'complete FAIL|Fatal error:|Ensure condition failed|Failed to compile Material',text),
                'bad source log '+label)
        clock=transcript(text,row['scene'],row['first'],row['count'])
        selected[key]=dict(row,cue=cue,file=video,take=label,clock=clock)
    require(set(selected)==set(chapters),'incomplete chapter selection')
    validate(selected,module,exe,private=True)
    for row in selected.values():
        target=PREVIEWS/row['file']
        require(not target.is_symlink() and target.resolve()==target,'unexpected output path')
        if target.exists():
            require(digest(regular(target))==row['sha256'],'existing release highlight differs '+target.name)
    require(digest(regular(DLL))==release()==module,'editor or release stills changed during preflight')
    return selected,module


def publish(takes,exe):
    selected,module=preflight(takes,exe)
    pending=INDEX.with_suffix('.json.new')
    created=[]
    try:
        with pending.open('xb') as f:
            created.append(pending)
            f.write(encode(selected))
        for row in selected.values():
            target=PREVIEWS/row['file']
            if target.exists():continue
            original=regular(CAPTURES/(row['take']+'.mp4'))
            with original.open('rb') as src,target.open('xb') as dst:
                created.append(target)
                shutil.copyfileobj(src,dst,1<<20)
        # The full decode ran on the originals. Recheck every installed
        # digest, including reused clips, before committing the receipt.
        validate(selected,module)
        require(digest(regular(DLL))==release()==module,'editor or release stills changed during publication')
        pending.replace(INDEX)
    except BaseException:
        # Only roll back files we created with exclusive opens in this call.
        for path in reversed(created):path.unlink(missing_ok=True)
        raise
    report(selected)


def verify(exe=None):
    payload=regular(INDEX).read_bytes()
    data=json.loads(payload)
    require(encode(data)==payload,'changed clip receipt')
    validate(data,release(),exe)
    report(data)
    return data


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    action=parser.add_mutually_exclusive_group()
    action.add_argument('--preflight',nargs='+',help='check chapter=take pairs without writing media or index')
    action.add_argument('--publish',nargs='+',help='chapter=take, one entry per MOVIES item')
    parser.add_argument('--ffmpeg',type=Path,help='local executable for complete decode')
    args=parser.parse_args()
    if args.preflight:
        selected,_=preflight(args.preflight,args.ffmpeg)
        print('PASS preflight',len(selected),'native highlights, five modes, no files written')
    elif args.publish:publish(args.publish,args.ffmpeg)
    else:verify(args.ffmpeg)
