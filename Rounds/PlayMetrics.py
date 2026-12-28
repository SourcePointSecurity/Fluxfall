"""Summarize instrumented UE play logs. No performance extrapolation from fixed simulation steps."""
import argparse,json,math,re
from pathlib import Path

def percentile(numbers,p):
    data=sorted(v for v in numbers if v>0)
    return round(data[max(0,math.ceil(len(data)*p/100)-1)],4) if data else None

def group(rows):
    cols=['intervalMs','gameMs','renderMs','gpuMs','drawCalls','primitives']
    result={'samples':len(rows)}
    if rows:
        result['enemiesMax']=max(int(f[4]) for f in rows)
        for i,column in enumerate(cols,5):
            data=[f[i] for f in rows]
            result[column]={'p50':percentile(data,50),'p95':percentile(data,95),
                            'p99':percentile(data,99),'missing':sum(v<=0 for v in data)}
        result['over33ms']=sum(f[5]>100/3 for f in rows)
        result['over50ms']=sum(f[5]>50 for f in rows)
    return result

def report(log, resolution=None):
    s=log.read_text(encoding='utf-8-sig',errors='replace')
    assert 'complete PASS' in s and not any(x in s for x in ('complete FAIL','Fatal error:','Ensure condition failed'))
    match=re.findall(r'FluxPlayClock ([^\r\n]+)',s)
    assert len(match)==1, 'Expected one editor session'
    clock={k:float(v) for k,v in re.findall(r'(\w+)=([-.0-9]+)',match[0])}
    if resolution:
        assert (clock['width'],clock['height'])==resolution,(clock,resolution)
    frames=[list(map(float,row.split())) for row in re.findall(r'FluxPlayFrame ([^\r\n]+)',s)]
    assert len(frames)>60 and all(len(x)==11 and all(math.isfinite(y) for y in x) for x in frames)
    assert all(row[0]==i+1 and row[5]>=0 for i,row in enumerate(frames)), 'Discontinuous measurements'
    fields={}
    scene=None
    age=0
    for f in frames:
        state=int(f[3])
        key=(state,int(f[2]))
        age=age+1 if scene==key else 0
        scene=key
        groupName=['title','practice','menus','between','combat'][state]
        fields.setdefault('whole trial',[]).append(f)
        fields.setdefault(groupName,[]).append(f)
        if age>=30 and state==4:
            fields.setdefault('continuous play',[]).append(f)
            if f[4]>=3:fields.setdefault('three or more active',[]).append(f)
    top=sorted(frames,key=lambda f:f[5],reverse=True)[:8]
    return {'viewport':clock,'groups':{k:group(rows) for k,rows in fields.items()},
            'longest':[{k:v for k,v in zip(('frame','simulationSeconds','sector','phase','enemies','intervalMs'),f)} for f in top],
            'scope':'Editor, offscreen, fixed simulation step. Intervals are real time between ticks. CPU and GPU counters can lag. Missing measurements are excluded from percentiles. Continuous play skips 30 ticks after each recorded state change.'}

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('log',type=Path)
    cli.add_argument('--width',type=int)
    cli.add_argument('--height',type=int)
    cli.add_argument('--out',type=Path)
    opts=cli.parse_args()
    data=report(opts.log,(opts.width,opts.height) if opts.width else None)
    if opts.out:
        assert opts.out.suffix=='.json'
        opts.out.write_text(json.dumps(data,indent=2),encoding='utf8')
    print(data['viewport'])
    print('Group, ticks, median interval, p95 interval, p99 interval, median game/render/GPU ms, draw calls, active foes')
    for name,values in data['groups'].items():
        print(name,values['samples'],*(values['intervalMs'][q] for q in ['p50','p95','p99']),
              *(values[k]['p50'] for k in ['gameMs','renderMs','gpuMs','drawCalls']),values['enemiesMax'])
    print(data['scope'])
