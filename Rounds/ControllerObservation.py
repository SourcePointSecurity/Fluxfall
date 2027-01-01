"""Check a passive PadHardware observation. Only aggregate counts leave the fixture."""
from pathlib import Path
import argparse
import hashlib
import json
import re
from ReleaseChecks import ROOT, check, decode

PREFIX='LogTemp: Display: FluxPadHardware '


def counts(text):
    entries=[x.partition(PREFIX)[2].strip() for x in text.splitlines() if PREFIX in x]
    check(len(entries)>=5 and entries[0].startswith(
        'manual observer begin samples=120 input=ignored simulation=off '),'missing passive controller start')
    check(re.fullmatch(r'Win64 policy=3 refreshRequests=\d+',entries[-3]),'wrong XInput policy')
    window=re.fullmatch(r'window seconds=(\d+) wallMs=(\d+) largestIntervalMs=(\d+\.\d+) '
                        r'losses=(\d+) recovered=(\d+) longestGapMs=(\d+\.\d+)',entries[-2])
    finish=re.match(r'^complete frames=(\d+) observedFrames=(\d+) routedFrames=(\d+) '
                    r'firstRouted=(\d+) transitions=(\d+) final=([A-Z_]+) ',entries[-1])
    check(window and finish,'incomplete controller sample')
    duration,elapsed,losses,restored=(int(window[i]) for i in (1,2,4,5))
    frames,observed,routed,first,changes=(int(finish[i]) for i in range(1,6))
    peak,gap=float(window[3]),float(window[6])
    check((0<=duration<=600 and elapsed>=duration*1000 and frames>=120 and
           (duration or frames==120) and 0<=gap<=elapsed+1 and 0<peak<=elapsed+1),
          'invalid wall interval')
    check(observed or int(entries[-3].split('=')[-1])>0,'missing discovery request')
    rows=[]
    for row in entries[1:-3]:
        sample=re.fullmatch(r'frame=(\d+) state=(ROUTED|OTHER_USER|UNASSIGNED|NO_XINPUT|NO_LOCAL_PLAYER) '
                            r'player=-?\d+ allConnected=\d+ xinput=(\d+) routed=(\d+) source=\S+.*',row)
        check(sample,'bad route observation')
        frame,state,pads,ready=int(sample[1]),sample[2],int(sample[3]),int(sample[4])
        check(0<=ready<=pads and (state=='ROUTED')==bool(ready) and
              (not rows or frame>rows[-1][0]),'device route sequence')
        rows.append((frame,state,bool(pads),bool(ready)))
    # Native code writes frame one, all state changes, periodic checks and the last frame.
    step=300 if duration else 30
    ids={r[0] for r in rows}
    check(rows and rows[0][0]==1 and rows[-1][0]==frames and rows[-1][1]==finish[6]
          and set(range(step,frames+1,step))<=ids,'incomplete periodic samples')
    seen=local=start=drops=returns=0
    for i,(frame,state,pads,ready) in enumerate(rows):
        span=(rows[i+1][0] if i+1<len(rows) else frames+1)-frame
        if pads: seen+=span
        if ready:
            local+=span
            if not start:start=frame
        if i and rows[i-1][3] and not ready:drops+=1
        if returns<drops and ready:returns+=1
    check((observed,routed,first,losses,restored)==(seen,local,start,drops,returns)
          and losses+restored<=changes<len(rows) and (drops or gap==0),'route totals disagree')
    return dict(seconds=duration,elapsedMs=elapsed,samples=frames,observed=observed,routed=routed,
                losses=losses,recovered=restored,maxSampleIntervalMs=peak,longestRoutingGapMs=gap)


def digest(value):
    return hashlib.sha256(value).hexdigest()


def read(folder,build):
    base=(ROOT/'Saved/Verification').resolve()
    folder=folder.resolve()
    check(folder.parent==base and re.fullmatch('PadHardware-[0-9a-f]{32}',folder.name),
          'use the isolated PadHardware directory')
    def payload(name):
        f=folder/name
        check(f.resolve()==f and f.is_file() and not f.is_symlink(),'missing controller evidence')
        return f.read_bytes()
    raw=payload('PadHardware.log')
    image=payload('Saved/Screenshots/PadHardwareRoute.png')
    receipt=json.loads(payload('Observation.json').decode('utf-8-sig'))
    check(receipt==dict(editorSha256=build,logSha256=digest(raw),frameSha256=digest(image)),
          'different module, frame or observation')
    check(image[:8]==b'\x89PNG\r\n\x1a\n' and image[16:24]==bytes.fromhex('00000500000002d0'),
          'wrong controller capture')
    text=decode(raw)
    result=counts(text)
    cmds=[l.partition('LogInit: Command Line: ')[2] for l in text.splitlines() if 'LogInit: Command Line: ' in l]
    check(len(cmds)==1 and not re.search(r'Error:|Assert failed|Ensure condition failed|Fatal error:',text)
          and 'Log file closed,' in text and 'LogExit: Exiting.' in text,'controller host did not finish cleanly')
    args=set(cmds[0].lower().split())
    check({'-game','-fluxtrial','-fluxpadhardware','-renderoffscreen','-multiprocess','-fluxshots'}<=args
          and '-nogamepad' not in args and '-disableplugins=xinputdevice' not in args
          and '-userdir=' in cmds[0].lower(),'unexpected input or display flags')
    expected={'-fluxobserveseconds='+str(result['seconds'])} if result['seconds'] else set()
    check({s for s in args if s.startswith('-fluxobserveseconds=')}==expected,'incorrect sample window')
    check(not any(folder.rglob('*.sav')),'unexpected save in passive diagnostic')
    return result


def note(data):
    return (f'- During a {data["elapsedMs"]/1000:.1f}-second passive check, Unreal routed an XInput device '
            f'to the local player in {data["routed"]:,} of {data["samples"]:,} observations. '
            f'The sampler saw {data["losses"]} losses and {data["recovered"]} recoveries. '
            f'The largest sampling interval was {data["maxSampleIntervalMs"]:.2f} ms. '
            'This check ignores button input. It cannot establish stick feel or catch every brief interruption.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('directory',type=Path)
    result=read(p.parse_args().directory,digest((ROOT/'Binaries/Win64/UnrealEditor-Flux.dll').read_bytes()))
    print(note(result))
