"""Read-only screen obstruction check for the twelve new operator movies.

Run with --report to measure an earlier take without asserting acceptance.
The thresholds catch large washed-out effects in these fixed test scenes.
They measure sampled area, not visual comfort or accessibility compliance.
"""
import argparse
import io
from pathlib import Path
import struct
from PIL import Image
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
METRICS=('white','center white','bright','center bright')
CAP=np.array([.11,.19,.17,.26])


def sample(file):
    blob=file.read_bytes()
    tag,w,h,hz,frames=struct.unpack_from('<5I',blob)
    if not(tag in (0x314c5246,0x324c5246) and w*9==h*16 and frames==84 and hz==18):
        raise ValueError(f'unsupported movie {file.name}')
    sizes=struct.unpack_from('<84I',blob,20)
    offset=20+4*frames
    if offset+sum(sizes)+(4 if tag==0x324c5246 else 0)!=len(blob):raise ValueError(file.name)
    checks=[]
    for size in sizes:
        with Image.open(io.BytesIO(blob[offset:offset+size])) as image:
            if image.format!='JPEG' or image.size!=(w,h):raise ValueError(file.name)
            image.draft('RGB',(160,90))
            rgb=np.asarray(image)
        offset+=size
        near_white=(rgb>228).sum(axis=2)>=2
        bright=(np.max(rgb,axis=2)>=230)&(rgb.sum(axis=2)>480)
        dy,dx=near_white.shape
        center=np.s_[dy//4:3*dy//4,dx//3:2*dx//3]
        checks.append([near_white.mean(),near_white[center].mean(),bright.mean(),bright[center].mean()])
    return np.array(checks)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,default=ROOT/'Content/Reels')
    parser.add_argument('--report',action='store_true')
    args=parser.parse_args()
    failing=[]
    for hero in range(48,60):
        values=sample(args.root/f'pilot{hero:02d}.ffr')
        peak=values.max(axis=0)
        at=values.argmax(axis=0)
        print(hero,', '.join(f'{key} {100*rate:.1f}% on frame {frame}' for key,rate,frame in zip(METRICS,peak,at)))
        if (peak>CAP).any():failing.append(hero)
    if failing:
        if args.report:print('Inspect',failing)
        else:raise SystemExit(f'Check the framing and effects of operators {failing}')
    else:print('PASS 1,008 frames within obstruction limits')


if __name__=='__main__':main()
