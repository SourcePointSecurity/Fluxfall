"""Convert marked local Fluxfall gameplay takes to a standalone frame player.

The first five studio studies stay intact. Each added study keeps all 88 video
frames, the attack marker and the original clock. Encoded frames live inside
the offline document, so publishing never requires a codec or a network URL.
"""
from base64 import b64decode,b64encode
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import struct
import subprocess
import sys

from PIL import Image

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Rounds'))
import StageReels

WORK=ROOT/'Saved'/'Release14'/'Contacts'
MIME='data:image/webp;base64,'
W,H=640,360

def stream(index):
    src=ROOT/'Content'/'Reels'/f'foe{index:02}.ffr'
    _,n,rate=StageReels.check(src)
    data=src.read_bytes()
    assert n==88 and rate==18 and struct.unpack_from('<I',data)[0]==0x324c5246
    cue=struct.unpack_from('<i',data,len(data)-4)[0]
    assert 2<cue<n-6
    return data[20+n*4:-4],dict(take=sha256(data).hexdigest(),fps=rate,attack=cue+1,width=W,height=H,total=n)

def encode(i,bytes_in,info,encoder):
    encoder=Path(encoder).resolve()
    if not encoder.is_file():raise ValueError('Provide the path to a local FFmpeg executable.')
    # The source consists solely of the game's JPEG frames. No container,
    # remote protocols, extra files, sound or playback speed changes.
    proc=subprocess.run([str(encoder),'-nostdin','-v','error','-protocol_whitelist','pipe',
        '-f','image2pipe','-framerate',str(info['fps']),'-threads','2','-c:v','mjpeg','-i','pipe:0',
        '-an','-vf',f'scale={W}:{H}:flags=lanczos,format=yuv420p','-threads','2','-c:v','libwebp',
        '-q:v','65','-compression_level','3','-f','image2pipe','pipe:1'],input=bytes_in,capture_output=True)
    if proc.returncode:raise RuntimeError(proc.stderr.decode('utf8',errors='replace')[-500:])
    out=proc.stdout
    frames=[];pos=0
    while pos<len(out):
        assert out[pos:pos+4]==b'RIFF' and out[pos+8:pos+12]==b'WEBP'
        size=8+struct.unpack_from('<I',out,pos+4)[0]
        assert pos+size<=len(out)
        frames.append(MIME+b64encode(out[pos:pos+size]).decode('ascii'))
        pos+=size
    assert len(frames)==info['total'],(i,len(frames))
    return frames

def verify(images):
    assert len(images)==88 and len(set(images))>64
    stamp=sha256()
    for image in images:
        assert image.startswith(MIME)
        raw=b64decode(image[len(MIME):],validate=True)
        stamp.update(raw)
        with Image.open(BytesIO(raw)) as frame:
            assert frame.size==(W,H) and frame.format=='WEBP'
            frame.load()
            assert max(b-a for a,b in frame.getextrema())>46
    return stamp.hexdigest()

def embedded(page):
    if not page.is_file():return []
    text=page.read_text('utf8')
    chunk=text.split('<script id="data" type="application/json">',1)[1].split('</script>',1)[0]
    return json.loads(chunk)['contacts']

def study(i,stored,encoder=None):
    body,info=stream(i)
    if not encoder and i<len(stored) and all(stored[i].get(k)==v for k,v in info.items()):
        images=stored[i]['images']
        stamp=verify(images)
        assert stamp==stored[i]['imageDigest'],i
    else:
        if not encoder:raise ValueError(f'Changed foe{i:02}.ffr. Rebuild with --encoder Saved/Cut/ffmpeg.exe.')
        bank=WORK/f'foe{i:02}-{info["take"][:12]}.json'
        if bank.is_file():
            cache=json.loads(bank.read_text('ascii'))
            assert cache['take']==info['take']
            images=cache['images'];stamp=verify(images)
            assert stamp==cache['imageDigest']
        else:
            images=encode(i,body,info,encoder)
            stamp=verify(images)
            bank.parent.mkdir(parents=True,exist_ok=True)
            bank.write_text(json.dumps(dict(**info,images=images,imageDigest=stamp)),encoding='ascii')
    return dict(**info,images=images,imageDigest=stamp)

if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser()
    cli.add_argument('--encoder',type=Path,required=True)
    cli.add_argument('seats',type=int,nargs='*')
    args=cli.parse_args()
    for seat in args.seats or range(5,15):
        assert 5<=seat<15
        film=study(seat,[],args.encoder)
        print(f"foe{seat:02}  {film['total']} frames at {film['fps']} fps, cue {film['attack']}, {sum(map(len,film['images'])):,} bytes")
