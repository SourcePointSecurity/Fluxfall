"""Test the five-mode comparison across sizes and presets without running Unreal.

python -B Rounds/CheckFrameTable.py --self-test
python -B Rounds/CheckFrameTable.py [path/to/Release Notes.html]
"""
import argparse
import copy
import hashlib
import math
import os
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright
import FrameTable as bench

ROOT=Path(__file__).resolve().parents[1]
DIMS=(1440,1190,1080,1030,940,866,865,768,586,585,420,390,360,320)


def sample():
    """Made-up figures in memory for testing only. No output or capture files."""
    def checksum(v):return hashlib.sha256(str(v).encode('ascii')).hexdigest()
    records=[]
    for height,setting in sorted(bench.NEEDED|{(2160,'Auto120')}):
        rows=[]
        for n,mode in enumerate(bench.review.MODES):
            row=dict(mode=mode,traceSha256=checksum((height,setting,mode)))
            for j,name in enumerate(bench.GROUPS):
                ticks=(4-j)*187+n*39
                row[name]=dict(ticks=ticks,peak=12,over33=6-j,over50=3-j,median=4.131+n,
                               p95=8.83+n+j*.1+height*.001,p99=31.,missing=0,gpuMedian=4.,missingGpu=0,
                               calls=120.,trianglesAndOtherPrimitives=1300.,
                               dynamic=None if setting=='Detail' else
                               dict(samples=ticks,low=84,median=100,high=100))
            rows.append(row)
        records.append(dict(height=height,width=height*16//9,preset=setting,modes=rows))
    scripts={name:bench.sha(bench.TABLE.parent/name) for name in
                ('ProfileCampaign.ps1','FrameReview.py','PlayMetrics.py','RecordTake.py')}
    scripts['UnrealEditor-Flux.dll']=checksum('synthetic')
    return dict(measurements=records,gpu='Synthetic test device',sourceSha256=scripts)


def challenges(data):
    def failure(func):
        bad=copy.deepcopy(data)
        func(bad)
        try:bench.validate(bad)
        except (ValueError,KeyError):return
        raise AssertionError('accepted broken frame evidence')
    failure(lambda d:d['measurements'].pop(0))
    failure(lambda d:d['sourceSha256'].update({'FrameReview.py':'f'*64}))
    failure(lambda d:d.update(gpu='<script>'))
    failure(lambda d:d['measurements'][0]['modes'].pop())
    failure(lambda d:d['measurements'][0].update(width=511))
    failure(lambda d:d['measurements'][0]['modes'][0].update(
                                  traceSha256=d['measurements'][-1]['modes'][-1]['traceSha256']))
    for key,value in dict(ticks=0,median=75,p95=999,missing=1,calls=0,over50=8888,peak=-1,
                          dynamic=dict(samples=51,low=103,median=96,high=84)).items():
        failure(lambda d:d['measurements'][0]['modes'][0]['play'].update({key:value}))


def examine(data,page,path):
    issues=[]
    page.on('pageerror',lambda e:issues.append(str(e)))
    def request(route):
        if route.request.url.startswith(('http:','https:')):
            issues.append(route.request.url)
            route.abort()
        else:route.continue_()
    page.route('**/*',request)
    if path is None:
        style=(ROOT/'Rounds/FarShoreNotes.html.in').read_text('utf-8').split('<style>',1)[1].split('</style>',1)[0]
        page.set_content('<!doctype html><meta charset=utf-8><style>'+style+'</style><main><section class=wrap>'
                         '<article>'+bench.panel(data)+'</article><aside></aside></section></main>')
    else:
        dest=path.resolve(strict=True)
        assert bench.panel(data).strip() in dest.read_text('utf-8-sig')
        page.goto(dest.as_uri(),wait_until='domcontentloaded')
    panel=page.locator('#renderlog')
    assert panel.count()==1
    panel.locator('summary').focus()
    page.keyboard.press('Enter')
    holder=panel.locator('#benchRows')
    holder.wait_for(state='visible')
    for width in DIMS:
        page.set_viewport_size(dict(width=width,height=865))
        for idx,batch in enumerate(data['measurements']):
            page.select_option('#benchSize',index=idx)
            for view in ('play','contact','all'):
                page.select_option('#benchScene',value=view)
                stats=holder.evaluate("""node=>Array.from(node.children,row=>{
                  const r=row.getBoundingClientRect(),bar=row.querySelector('i'),e=bar.getBoundingClientRect();
                  const insets=[...row.children].map(x=>x.getBoundingClientRect());
                  const hit=insets.some((a,i)=>insets.slice(0,i).some(b=>
                    Math.min(a.right,b.right)-Math.max(a.left,b.left)>0.5 &&
                    Math.min(a.bottom,b.bottom)-Math.max(a.top,b.top)>0.5));
                  return {name:row.firstChild.textContent,med:row.children[2].textContent,
                    long:row.children[3].textContent,foot:row.lastChild.textContent,
                    width:e.width,cut:hit||r.left<0||r.right>innerWidth+.5||
                    [...row.children].some(x=>x.scrollWidth>x.clientWidth+1),
                    short:parseFloat(row.style.getPropertyValue('--med')),
                    end:parseFloat(row.style.getPropertyValue('--long'))}
                })""")
                assert len(stats)==5
                ticks=over=0
                axis=max(5,5*math.ceil(max(m[view]['p95'] for b in data['measurements'] for m in b['modes'])/5))
                for s,m in zip(stats,batch['modes']):
                    values=m[view]
                    assert s['name']==m['mode'] and not s['cut'] and s['width']>32,(width,view,s)
                    assert abs(float(s['med'])-values['median'])<=.00501
                    assert abs(float(s['long'])-values['p95'])<=.00501
                    assert abs(s['short']*axis/100-values['median'])<.001
                    assert abs(s['end']*axis/100-values['p95'])<.001
                    assert f'{values["ticks"]:,} ticks' in s['foot'] and f'{values["over50"]:,} over' in s['foot']
                    ticks+=values['ticks']
                    over+=values['over50']
                assert page.locator('#benchNote').inner_text().startswith(f'{over:,} of {ticks:,} ticks')
        assert page.evaluate("""()=>[...document.querySelectorAll('.render-controls select')].every(el=>{
          let a=el.getBoundingClientRect();return a.width>=174&&a.height>40&&a.left>=0&&a.right<=innerWidth+.1;})""")
    panel.locator('summary').focus()
    page.keyboard.press('Space')
    assert holder.is_hidden() and not issues,issues
    print('PASS',len(DIMS),'widths,',len(data['measurements']),'presets, three views,',
          len(DIMS)*len(data['measurements'])*3*5,'timing rows and no external requests')


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--self-test',action='store_true')
    ap.add_argument('file',type=Path,nargs='?',default=ROOT/'Previews/FarShore.html')
    opt=ap.parse_args()
    if opt.self_test:
        data=sample()
        challenges(data)
    else:data=bench.published()
    paths=[Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',
           Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    exe=next((p for p in paths if p.is_file()),None)
    with sync_playwright() as pw:
        browser=pw.chromium.launch(headless=True,executable_path=str(exe) if exe else None,
          args=['--disable-gpu','--disable-background-networking','--no-first-run'])
        try:
            examine(data,browser.new_page(offline=True,reduced_motion='reduce'),None if opt.self_test else opt.file)
        finally:browser.close()


if __name__=='__main__':
    if not __debug__:sys.exit('Run without -O')
    main()
