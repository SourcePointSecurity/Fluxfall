"""Match offline action previews against frames in the game's own reel library.

Run python -B Rounds/PreviewParity.py with OpenCV and NumPy installed.
The optional --reels and --media parameters also work with the extracted
Windows pak and its companion Handbook. No engine, saves or display required.
"""
from pathlib import Path
import argparse
import collections
import json
import struct

import cv2
import numpy as np
from ClassFilms import delivery_files

ROOT=Path(__file__).resolve().parents[1]

def require(test,label):
    if not test:
        raise ValueError(label)

def frame_score(a,b):
    # H.264 is lossy. Use both absolute channel error and similarity so
    # that a different scene or badly shifted color is caught.
    require(a.shape==b.shape,'frame shape mismatch')
    return (float(cv2.matchTemplate(a,b,cv2.TM_CCOEFF_NORMED)[0,0]),
            cv2.norm(a,b,cv2.NORM_L1)/a.size)

def verify(movie,reels,seconds):
    name=movie.stem
    b=(reels/(name+'.ffr')).read_bytes()
    tag,w,h,hz,n=struct.unpack_from('<5I',b)
    require(tag==0x324c5246 and 6<=hz<=30 and 3<=n<=140,name+' header')
    lengths=struct.unpack_from(f'<{n}I',b,20)
    start=20+n*4
    require(start+sum(lengths)+4==len(b),name+' stream length')
    cue=struct.unpack_from('<I',b,len(b)-4)[0]+1
    require(0<cue<n and int(seconds*hz)==cue,name+' effect time')
    cap=cv2.VideoCapture(str(movie),cv2.CAP_FFMPEG,[cv2.CAP_PROP_N_THREADS,1])
    scores=[]
    try:
        require(cap.isOpened(),name+' video open')
        params=(cv2.CAP_PROP_FRAME_WIDTH,cv2.CAP_PROP_FRAME_HEIGHT,cv2.CAP_PROP_FPS,cv2.CAP_PROP_FRAME_COUNT)
        require(all(abs(cap.get(key)-expected)<.001 for key,expected in zip(params,(w,h,hz,n))),name+' video header')
        frames={0,cue,n-1}
        if len(frames)<3:frames.add(n//2)
        for idx,length in enumerate(lengths):
            require(cap.grab(),f'{name} short decode at {idx}')
            if idx in frames:
                ok,shot=cap.retrieve()
                native=cv2.imdecode(np.frombuffer(b,dtype='u1',count=length,offset=start),cv2.IMREAD_COLOR)
                require(ok and native is not None and shot.shape==native.shape==(h,w,3),f'{name} image {idx}')
                correlation,error=frame_score(native,shot)
                require(correlation>=.965 and error<=9.0,
                        f'{name} frame {idx} correlation {correlation:.5f} channel error {error:.3f}')
                scores.append((correlation,error))
            start+=length
        require(not cap.grab(),name+' extra frames')
        require(len(scores)==3,name+' missing sampled frame')
    finally:
        cap.release()
    return n,scores

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--reels',type=Path,default=ROOT/'Content/Reels')
    ap.add_argument('--media',type=Path,default=ROOT/'Previews/ClassesMedia')
    args=ap.parse_args()
    cv2.setNumThreads(1)
    manifest,*files=delivery_files(args.media,ROOT)
    times=json.loads(manifest.read_text(encoding='utf8').split('=',1)[1].strip()[:-1])
    counts=collections.Counter()
    frames=0
    results=[]
    for p in files:
        n,samples=verify(p,args.reels,times[p.stem])
        frames+=n
        results+=samples
        counts[p.stem.rstrip('0123456789')]+=1
        if sum(counts.values())%100==0:
            print('Matched',sum(counts.values()),'clips',flush=True)
    print(f'PASS {len(files)} actions, {frames} decoded frames, {len(results)} image pairs, {len(times)} timed effects')
    print(f'Lowest image correlation {min(s[0] for s in results):.5f}, highest mean channel error {max(s[1] for s in results):.3f}/255',dict(counts))

if __name__=='__main__':
    main()
