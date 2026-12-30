"""Convert 30 fps offscreen Unreal PNG sequences to portable, silent jump lessons.

Run FluxSkystep (SkyRoute=0 / FluxSkystepView) or FluxSkyRange with
-FluxSkyFilm -FluxTrial -RenderOffscreen -FPS=60 -UseFixedTimeStep at
1920 by 1080 in an isolated test profile. Use a fresh directory every time.
Never combine with -FluxShots. Point --input to that profile's Saved/Screenshots.
With no --input, verify an existing delivery without any raw frames.
"""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
LESSONS = {'field': 'SkystepRun121.mp4', 'range': 'SkyRange121.mp4'}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def encode(exe, source, output):
    from PIL import Image
    frames = sorted(source.glob('Guide_*.png'))
    require(100 <= len(frames) < 420, f'{len(frames)} frames, expected a full lesson')
    raw = sha256()
    for i, frame in enumerate(frames):
        require(frame.name == f'Guide_{i:04d}.png', 'Gap at '+str(i))
        require(not frame.is_symlink(), str(frame))
        raw.update(frame.read_bytes())
        with Image.open(frame) as pic:
            require(pic.size == (1920,1080) and pic.format=='PNG', str(frame))
            pic.verify()
    require(output.parent.is_dir(), str(output.parent))
    # Only publish the file once the encoder and every decoded frame have passed.
    with tempfile.TemporaryDirectory(dir=source.parent) as cache:
        temp = Path(cache)/output.name
        src = ['-framerate', '30', '-start_number', '0', '-i', str(source/'Guide_%04d.png')]
        subprocess.run(exe + src + ['-an','-map_metadata','-1','-movflags','+faststart',
                       '-vf','setsar=1','-c:v','libx264','-threads','3','-preset','fast',
                       '-pix_fmt','yuv420p','-crf','17','-g','30',str(temp)], check=True,timeout=400)
        check(exe, temp, src, len(frames))
        if output.exists():
            require(temp.read_bytes() == output.read_bytes(), 'Existing lesson differs. Review first.')
        else:
            temp.replace(output)
    print('Sequence SHA-256', raw.hexdigest())


def check(exe, video, sequence=None, count=None):
    import numpy as np
    def decode(source):
        p=subprocess.run(exe+source+['-map','0:v:0','-an','-pix_fmt','gray','-threads','1',
                          '-vf','scale=96:54:flags=area','-f','rawvideo','pipe:1'],
                         check=True,timeout=330,capture_output=True)
        return np.frombuffer(p.stdout,np.uint8).reshape(-1,54,96).astype(np.int16)
    raw=video.read_bytes()
    require(raw.find(b'ftyp')==4 and 0<raw.index(b'moov')<raw.index(b'mdat'), 'Missing fast-start header')
    require(b'avc1' in raw and b'soun' not in raw[:raw.index(b'mdat')], 'Expected silent AVC file')
    p=subprocess.run([exe[0],'-hide_banner','-i',str(video),'-t','0.01','-f','null','-'],
                     check=True,timeout=45,capture_output=True)
    report=p.stderr.decode(errors='replace')
    require('Audio:' not in report and re.search(r'Video: h264.*yuv420p.*1920x1080.*30 fps',report),report)
    sample=decode(['-i',str(video)])
    n=len(sample)
    require(100<=n<420 and (count is None or n==count),f'Unexpected {n} frames')
    require(sample.std(axis=(1,2)).min()>12., 'Near-flat frame detected')
    motion=np.abs(np.diff(sample,axis=0)).mean(axis=(1,2))
    require((motion>2).sum()>55 and motion.max()<100, f'Unexpected motion span {motion.max()}')
    if sequence:
        ref=decode(sequence)
        require(ref.shape==sample.shape,f'Reference {ref.shape} != MP4 {sample.shape}')
        errors=np.abs(ref-sample).mean(axis=(1,2))
        require(errors.max()<4, f'Frame mismatch {int(errors.argmax())} error {errors.max():.2f}')
        print(f'Worst mean frame error {errors.max():.2f} / 255')
    print(f'PASS {video.name} | {n} frames, {n/30:.2f}s, {int((motion>2).sum())} moving pairs | {sha256(raw).hexdigest()}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--encoder',default='ffmpeg')
    parser.add_argument('--input',type=Path)
    parser.add_argument('--lesson',choices=LESSONS)
    parser.add_argument('--folder',type=Path,default=ROOT/'Previews')
    args=parser.parse_args()
    exe=shutil.which(args.encoder)
    if not exe or (args.input and not args.lesson):
        parser.error('Provide --encoder path to FFmpeg. To create a new lesson use both --input and --lesson.')
    command=[exe,'-nostdin','-v','error','-xerror','-threads','2']
    for key,name in LESSONS.items():
        if args.lesson and args.lesson!=key:
            continue
        if args.input:
            encode(command,args.input.resolve(),args.folder/name)
        else:
            check(command,args.folder/name)
