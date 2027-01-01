"""Isolated offline Chromium regression for all 450 district plans.
python -B Rounds/AtlasTest.py [optional-screenshots-directory] [directory-of-raw-native-plans]
Needs Playwright + Chrome, Edge, Playwright Chromium or BROWSER_BIN.
"""
import json, math, os, sys, tempfile
from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
url=(root/'Previews/Atlas.html').as_uri()
out=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else None
native=Path(sys.argv[2]) if len(sys.argv)>2 else None
if out:out.mkdir(exist_ok=True,parents=True)
def validate(plans):
    assert len(plans)==len({p['name'] for p in plans})==450
    assert sorted(p['sector'] for p in plans)==list(range(1,451))
    assert len({p['zone'] for p in plans})==64
    north=[p['g']['north'] for p in plans if 'north' in p['g']]
    assert len(north)==350 and all(len(rows)==1 and len(rows[0])==6 for rows in north)
    assert {rows[0][0] for rows in north}==set(range(12))
    assert len({tuple(rows[0][2:]) for rows in north})==350
    for i,p in enumerate(plans):
        assert i==p['id']
        g=p['g']
        assert ('north' in g)==(i<350)
        if i<350:
            kind,x,y,rise,half,ribs=g['north'][0]
            assert x==11200 and y==(1 if i>=175 else -1)*(4520+80*(i//25%7))
            assert rise==794+42*(i%5) and half==1000+60*(i//5%5) and ribs==3+i//25%7
        assert len(g['C'])==8 and len(g['S'])==5 and len(g['Q'])==3
        assert all(math.hypot(*q)>900 for q in g['Q'])
        if i<24:
            assert p['route']=='WELLS' and len(g['e'])==3 and len(g['y'])>=2 and len(g['p'])>=2
            region=g['t'][0][0]
            assert p['zone']==['Lava Fields','Floodwater','Palm Island','Ochre Desert','Halo Stadium','Cloud Hills'][region]
            assert all(math.hypot(x,y)>=1900 for x,y in g['e'])
            assert all(abs(math.hypot(x-a,y-b)-3520)<.01 and size==1040 for x,y,a,b,size in g['y'])
            assert bool(g.get('w'))==(region<=2)
        assert len(g['n'])==4 and len(set(map(tuple,g['n'])))==4
        assert all(math.dist(a,b)>1764 for j,a in enumerate(g['n']) for b in g['n'][j+1:])
        if i>=350:
            assert p['route']=='PAIR' and len(g['D'])==3
            assert all(x%2000==y%2000==0 for x,y in g['n'])
            assert g['s']==[[[0,1,2,3,0,1,3,2,0,3][(i-350)%10]]]
            if i%10 in (0,4,8):
                kind=i%10//4+1
                assert g['q']==[[kind]] and len(g['o'])>=5
                assert all(w==[1188,1472,864][kind-1] for x,y,u,v,w in g['o'])
                assert sum(y==v==0 and x>0 and u-x==2000 for x,y,u,v,w in g['o'])==4
            else:assert 'o' not in g and 'q' not in g
        else:
            assert g['s']==[[i%4]]
        if 192<=i<350:
            assert p['route']=='FLOW'
            assert len(g['h'])==len(g['m'])==4 and len(g['l'])==2
            assert g['u']==[[[0,1,0,1,2,3,3,2,0,3][(i-192)%10]]]
            assert all(math.hypot(x-u,y-v)>1024 for x,y in g['h'] for u,v in g['h'] if x!=u or y!=v)
        if 180<=i<192:
            assert p['route']=='PADS' and len(g['r'])==2
            assert p['zone']==['Switchback Depot','Glassfen','Signal Cliffs'][(i-180)//4]
            assert g['f']==[[-1010,-992],[3090,992]]
            assert sorted(g['r'])==[[1970,-707],[1970,707]]
            one,two=g['r']
            for k,a,b in [('a',[0,0],one),('b',one,[5000,0]),('c',[0,0],two),('d',two,[5000,0])]:
                assert g[k][0]==a and g[k][-1]==b and len(g[k])>=2
        if 162<=i<180:
            assert p['route']=='BELLS' and len(g['j'])==3
            assert p['zone']==['Solar Cloisters','Tidal Machines','Night Orchard'][(i-162)//6]
            one,two,three=g['j']
            for k,a,b in [('a',[0,0],one),('b',one,two),('c',one,three),('d',two,three)]:
                assert g[k][0]==a and g[k][-1]==b and len(g[k])>=2
        if 128<=i<162:
            assert p['route']==('WIND' if i>=150 else 'U' if i<138 else 'E') and len(g['U'])>=2 and len(g['X'])>=8
            assert len(g['Z'])==3 and [point[2] for point in g['Z']]==([512]*3 if i>=150 else [0,0,512])
            for x,y,z,yaw in g['Z'][1:]:
                assert any(abs(x-u)<=a and abs(y-v)<=b for u,v,a,b in g['X'])
            for x,y,u,v,w in g['U']:
                assert math.hypot(x-u,y-v)==2048 and w==896
        if 104<=i<128:
            assert len(g['J'])==len(g['K'])==2 and p['route']=='J'
            assert len(g['O'])>=2
            assert p['zone']==['Vermilion Fair','Limestone Baths','Cloud Orchard','Ink Observatory'][(i-104)//6]
            assert abs(math.dist(*g['K'])-628)<.02
            assert min(abs(math.dist(*g['J'])-2*(1870+74*j)) for j in range(5))<.02
            for a,b in zip(g['J'],g['K']):
                assert abs(math.dist(a,b)-(math.dist(*g['J'])-628)/2)<.02
        if 80<=i<104:
            assert len(g['F'])==2 and len(g['A'])==1 and len(g['O'])==4
            x,y,u,v,width=g['A'][0]
            assert abs(math.hypot(u-x,v-y)-5120)<.01 and width==920
            for j,(a,b) in enumerate(g['F']):
                fx,fy=a-(u+x)/2,b-(v+y)/2
                assert abs((fx*(u-x)+fy*(v-y))/5120-1430*(2*j-1))<.01
                assert abs((fy*(u-x)-fx*(v-y))/5120-235*(2*j-1))<.01
        if 64<=i<80:
            assert len(g['I'])==len(g['B'])==2
            assert all(abs(math.hypot(u-x,v-y)-5142)<.01 and w==572 for x,y,u,v,w in g['I'])
        if native:
            rows=(native/f'plan{i}.txt').read_text().splitlines()
            assert list(map(int,rows[0].split()))==[p['sector'],i]
            expected={}
            for line in rows[1:]:
                k,*coords=line.split()
                expected.setdefault(k,[]).append([round(float(v),2) for v in coords])
            assert g==expected,i
    print('450 plans, 64 regions, 1,800 relays, 632 pools, 632 towers, 316 new walks, 72 wells, 3,600 cache points, 1,350 possible surveys, 24 tactic pads, 54 bells, 36 gyres, 36 seed beds, 30 water controls, 32 ice lanes, 48 rail pads, 96 sky pads.',flush=True)
    if native:print('Every coordinate matched the native verifier dump.',flush=True)

# Deliberately reconstruct SVG coordinates independently from runtime x-forward/y-right data.
verify=r"""()=>{
 let rects=0,icons=0;
 for(const p of data){
  focus=p.id;render();
  function assert(ok,msg){if(!ok)throw Error(p.name+' '+msg)}
  const chart=document.querySelector('svg.chart'),g=p.g;
  assert(chart.getScreenCTM().a>0,'visible');
  const crown=chart.querySelector('[data-landmark]'),control=document.querySelector('.northjump');
  const gates=[...chart.querySelectorAll('[data-gate]')];
  assert(!!crown===!!g.north&&!!control===!!g.north&&gates.length===(g.north?4:0),'compass');
  if(crown){
   const [kind,x,y]=g.north[0],m=crown.transform.baseVal.getItem(0).matrix;
   assert(m.e===y&&m.f===-x&&+crown.dataset.landmark===kind,'north position');
   assert(crown.querySelector('path').getAttribute('d')===northOutlines[kind],'landmark glyph');
   assert(control.querySelector('path').getAttribute('d')===northOutlines[kind],'card glyph');
   assert(control.getAttribute('aria-label').includes(northNames[kind])&&control.title.includes('View'),'locate button');
   assert(gates.every((n,i)=>n.dataset.gate==='NESW'[i]&&n.textContent===n.dataset.gate),'gate order');
   const bounds=chart.viewBox.baseVal;
   assert(y-575>=bounds.x&&y+575<=bounds.x+bounds.width&&-x-575>=bounds.y,'unclipped north marker');
   control.click();
   const close=chart.viewBox.baseVal;
   assert(control.getAttribute('aria-pressed')==='true'&&Math.abs(close.x+close.width/2-y)<920,'north control');
   assert(close.x<=-540&&close.x+close.width>=540&&close.x<y-575&&close.x+close.width>y+575,'gate and landmark visible together');
   assert(-x-575>=close.y&&-x+575<=close.y+close.height,'unclipped zoom');
   control.click();
   assert(mag===1&&cx===0&&cy===0&&control.getAttribute('aria-pressed')==='false','north reset');
  }
  for(const layer of [0,1,2,3]){
   const source=g.R.filter(v=>v[0]===layer);
   const path=chart.querySelector('[data-kind="'+layer+'"]').getAttribute('d');
   const rows=path.split('M').slice(1);assert(rows.length===source.length,'rect count');
   rows.forEach((r,i)=>{
      const [_,x,y,w,h]=source[i];
      const coords=r.slice(0,-1).split(/[ hv]/).map(Number);
      assert([y-h,-x-w,2*h,2*w,-2*h].every((v,j)=>Math.abs(v-coords[j])<.001),'rect corners');
      rects++;
   })
  }
  for(const k of 'GCSQDOHPMFBTJKjrephmn'){
   const nodes=chart.querySelectorAll('[data-k="'+k+'"]');
   const expected=k==='Q'&&p.sector<3?[]:(g[k]||[]);
   assert(nodes.length===expected.length,k+' count');
   nodes.forEach((node,i)=>{
     const pos=node.getCTM(),base=chart.getCTM(),[x,y]=expected[i];
     assert(Math.abs(pos.e-base.e-y*base.a)<.02&&Math.abs(pos.f-base.f+x*base.d)<.02,k+' XY');
     assert(node.getBoundingClientRect().width>.1,k+' bounds');
     icons++;
   });
  }
  for(const k of 'ULWIAlo'){
    const nodes=chart.querySelectorAll('[data-k="'+k+'"]');
    const expected=g[k]||[];assert(nodes.length===expected.length,k+' lane count');
    nodes.forEach((node,i)=>{
       const [x,y,u,v,w]=expected[i],start=node.getPointAtLength(0),end=node.getPointAtLength(node.getTotalLength());
       assert(Math.hypot(start.x-y,start.y+x)<.03&&Math.hypot(end.x-v,end.y+u)<.03,'lane XY');
       if(w)assert(w===+node.getAttribute('stroke-width'),'width')
    })
  }
  if(g.U){
    const squares=chart.querySelector('[data-k=X]').getAttribute('d').split('M').slice(1);
    assert(squares.length===g.X.length,'deck count');
    squares.forEach((row,i)=>{
      const [x,y,a,b]=g.X[i];
      const coords=row.slice(0,-1).split(/[ hv]/).map(Number);
      assert([y-b,-x-a,2*b,2*a,-2*b].every((v,j)=>Math.abs(v-coords[j])<.001),'platform XY')
    });
    const valves=[...chart.querySelectorAll('[data-k=Z]')];
    assert(valves.length===3,'valve count');
    for(const hi of [false,true]){
      valves.forEach((node,i)=>{
        const [x,y,z]=g.Z[i],visible=node.getBoundingClientRect().width>.1;
        assert(visible===((z>0)===hi),'floor');
        if(visible){
          const pos=node.getCTM(),base=chart.getCTM();
          assert(Math.abs(pos.e-base.e-y*base.a)<.02&&Math.abs(pos.f-base.f+x*base.d)<.02,'wheel XY');
        }
      });
      assert((chart.querySelector('[data-k=C]').getBoundingClientRect().width>.1)!==hi,'lower cache');
      swapFloor();
    }
  }
  if(g.V){
     const loop=chart.querySelector('polygon').points;
     assert(loop.length===180&&g.V.every(([x,y],i)=>Math.hypot(loop[i].x-y,loop[i].y+x)<.03),'transit');
  }
  assert(document.querySelector('.metrics b').textContent===(Math.min(...g.C.map(v=>Math.hypot(...v)))/100).toFixed(1)+' m','cache');
 }
 return {rects,icons}
}"""
gamepad="""window.controller={index:0,mapping:'standard',connected:true,buttons:Array.from({length:17},()=>({pressed:false})),axes:[0,0,0,0]};
window.mocked=false;Object.defineProperty(navigator,'getGamepads',{value:()=>mocked?[controller]:[]});"""
with tempfile.TemporaryDirectory(prefix='atlas-qa-',dir=out or root/'Rounds') as tmp:
    os.environ['TEMP']=os.environ['TMP']=os.environ['TMPDIR']=tmp
    with sync_playwright() as e:
        browser=next((Path(p) for p in [os.environ.get('BROWSER_BIN',''),'C:/Program Files/Google/Chrome/Application/chrome.exe','C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'] if Path(p).is_file()),None)
        cpu=['--disable-gpu','--disable-gpu-compositing','--disable-accelerated-2d-canvas','--disable-3d-apis','--disable-background-networking']
        instance=e.chromium.launch(headless=True,args=cpu,**({'executable_path':str(browser)} if browser else {}))
        p=instance.new_page(offline=True,viewport={'width':1280,'height':720})
        errors=[]
        p.add_init_script(gamepad)
        p.on('pageerror',lambda err:errors.append(str(err)))
        p.on('request',lambda r:errors.append(r.url) if not r.url.startswith('file:') else None)
        p.on('console',lambda m: errors.append(m.text) if m.type=='error' else None)
        p.set_default_timeout(4200)
        p.goto(url)
        L=p.locator;ev=p.evaluate;k=p.keyboard.press
        def wait(expr,arg=None):
            for _ in range(140):
                if ev(expr,arg):return
                p.wait_for_timeout(25)
            raise AssertionError((expr,errors))
        def fit():
            assert not errors,errors
            assert ev("document.documentElement.scrollWidth<=innerWidth"),p.viewport_size
            bad=ev("""[...document.querySelectorAll('button:not(.entry),h2,.clock,.detail,.card,.plot,.tools,aside,.metrics,.tip,.key,.filters')].filter(x=>x.clientWidth&&x.scrollWidth>x.clientWidth+2).map(x=>x.className+' '+x.textContent.slice(0,25))""")
            assert not bad,(p.viewport_size,bad)
        def shot(n):
            if out:p.screenshot(path=str(out/(n+'.png')),full_page=True)
        def tick(t):ev("t=>tick(document.querySelector('.clock'),t)",t)
        plans=json.loads(L('#native').text_content())
        validate(plans)
        assert L('.entry').count()==450
        assert ev('focus>=162&&data[focus].sector===1') and L('.chart [data-k=j]').count()==3
        fit();shot('Atlas1280')
        start=ev('focus')
        k('g');assert ev('mag===2.4&&onNorth(data[focus])')
        assert L('.northjump[aria-pressed=true]').count()==1
        fit();shot('NorthWall')
        k('g');assert ev('mag===1&&cx===0&&cy===0')
        ev('pin=9;focus=350;render()')
        k('g');assert ev('mag===1&&cx===0&&cy===0')
        L('.northjump').click();assert ev('onNorth(data[pin])')
        assert ev("new Set(all('svg.chart').map(c=>c.getAttribute('viewBox'))).size===1")
        fit();shot('NorthCompare')
        L('.northjump').click();assert ev('mag===1&&cx===0&&cy===0')
        ev('focus=249;render()')
        for button_index,target in [(0,'pin'),(1,'focus')]:
            L('.northjump').nth(button_index).click()
            assert ev(f"onNorth(data[{target}])") and L('.northjump[aria-pressed=true]').count()==1
        k('0')
        assert ev('mag===1&&cx===0&&cy===0')
        ev('i=>{pin=null;focus=i;render()}',start)
        assert ev('data.find(v=>v.sector===2).route==="PADS"&&data.find(v=>v.sector===3).id>=192')
        for i in range(24):
            ev('i=>{focus=i;render()}',i)
            assert L('.chart [data-k=e]').count()==3
            for ts in (0,1.2,2.73,6.4,8.1,9.99,10,12.3,12.4,13.93):
                tick(ts)
                marks=ev("Array.from(document.querySelectorAll('[data-k=e] text'),v=>v.textContent)")
                stages=[(ts+14*j/3)%14 for j in range(3)]
                assert marks==['×' if v>=12.4-1e-7 else '!' if v>=10-1e-7 else str(j+1) for j,v in enumerate(stages)],(i,ts,marks)
            fit()
            if i in (0,2,5,7,10,22):
                shot('AtlasWildcoast'+str(i))
                p.set_viewport_size({'width':375,'height':830});fit()
                if i==0:shot('AtlasWildcoastMobile')
                p.set_viewport_size({'width':1280,'height':720})
        L('#q').fill('Wildcoast');assert L('.entry').count()==24
        L('#clear').click()
        L('#q').fill('Rainfront');assert L('.entry').count()==158
        L('#clear').click()
        L('#q').fill('Breakshore');assert L('.entry').count()==100
        L('#clear').click()
        for word in ('sandbar beach','ocean rig','tidal channel'):
            L('#q').fill(word);assert L('.entry').count()==10
            L('#clear').click()
        for i in range(350,450):
            ev('i=>{focus=i;render()}',i)
            assert L('.chart [data-k=n]').count()==4 and L('.chart [data-k=D]').count()==3
            assert '14 s' in L('.tip').inner_text() and '8 s' in L('.tip').inner_text()
            fit()
            if i in (350,354,358,399):
                shot('AtlasBreakshore'+str(i))
                p.set_viewport_size({'width':375,'height':830});fit()
                if i==350:shot('AtlasBreakshoreMobile')
                p.set_viewport_size({'width':1280,'height':720})
        for i in range(192,350):
            ev('i=>{focus=i;render()}',i)
            if i<202:fit()
            if i==192 or i==199:shot('AtlasPool'+str(i))
            assert ev("""i=>{
                const c=document.querySelector('.clock');
                for(const t of [0,1.4,1.8,4.4,7.25,8.2,10,12,28,41.6,44.9]){
                  tick(c,t);
                  if(document.querySelectorAll('[data-k="h"]').length!==4)return false;
                  for(const [j,node] of Array.from(document.querySelectorAll('[data-k="h"]')).entries()){
                    const period=850+50*((i-192+j)%4);
                    const at=(Math.round(t*100)+185*j+29*((i-192)%7))%period;
                    if(node.dataset.open!==String(+(at<180)))return false;
                  }
                }
                return true;
            }""",i),i
        print('PASS 6,952 independent pool timing probes across all 158 Rainfront districts',flush=True)
        for i in range(180,192):
            ev("i=>{focus=i;render()}",i)
            g=plans[i]['g']
            for reverse in [False,True]:
                tick(3.8)
                assert ('Screen' if reverse else 'Slow') in L('.phase').inner_text()
                legs=[g['c'],g['d']] if reverse else [g['a'],g['b']]
                trail=ev("[...document.querySelectorAll('.moving polyline')].map(line=>Array.from(line.points,p=>[-p.y,p.x]))")
                assert len(trail)==2
                for actual,expected in zip(trail,legs):
                    assert len(actual)==len(expected) and all(math.dist(a,b)<.01 for a,b in zip(actual,expected))
                assert ev("['x','y','width','height'].map(k=>+document.querySelector('[data-foyer]').getAttribute(k))")==[-992,-3090,1984,4100]
                k('v')
            if i in (180,184,188):
                fit();shot('AtlasFoyer'+str(i))
                p.set_viewport_size({'width':375,'height':830});fit()
                p.set_viewport_size({'width':1280,'height':720})
        L('#q').fill('foyer')
        assert L('.entry').count()==12
        L('#clear').click()
        for i in range(162,180):
            ev("i=>{focus=i;render()}",i)
            g=plans[i]['g']
            for reverse in [False,True]:
                legs=[g['a'],g['c'] if reverse else g['b'],g['d'][::-1] if reverse else g['d']]
                phrases=['Mana','Shield','Heal'] if reverse else ['Mana','Heal','Shield']
                for j,phrase in enumerate(phrases):
                    tick(j*3+2.7)
                    assert phrase in L('.phase').inner_text()
                    trail=ev("[...document.querySelectorAll('.moving polyline')].map(line=>Array.from(line.points,p=>[-p.y,p.x]))")
                    assert len(trail)==3
                    for actual,expected in zip(trail,legs):
                        assert len(actual)==len(expected) and all(math.dist(a,b)<.01 for a,b in zip(actual,expected))
                L('.reverse').click()
            if i in (162,168,174):
                tick(4.5);fit();shot('AtlasBells'+str(i))
                p.set_viewport_size({'width':375,'height':830})
                fit()
                p.set_viewport_size({'width':1280,'height':720})
        L('#q').fill('waybells')
        assert L('.entry').count()==18
        L('#clear').click()
        for i in range(128,162):
            ev("i=>{focus=i;render()}",i)
            assert L('[data-k=Z]:visible').count()==(0 if i>=150 else 2)
            k('n')
            assert L('[data-k=Z]:visible').count()==(3 if i>=150 else 1) and L('[data-k=Z][data-z="512"]').first.is_visible()
            fit()
            if i==133:shot('AtlasUpper')
            L('.decks').click()
            assert L('[data-k=Z]:visible').count()==(0 if i>=150 else 2)
        ev("focus=133;pin=128;render()")
        k('n')
        assert ev('decks.has(133)&&!decks.has(128)')
        for w,h in [(1920,1080),(2560,1080),(1280,720),(1024,768),(375,830),(320,768)]:
            p.set_viewport_size({'width':w,'height':h});fit()
            if w in [1280,375]:shot('AtlasWater'+str(w))
        k('n')
        p.set_viewport_size({'width':1280,'height':720})
        ev("focus=104;pin=null;render()")
        for i in range(104,128):
            ev('i=>{focus=i;render()}',i)
            assert ['Festival Kite','Pearl Tide','Sun Pear','Orbits in Ink'][(i-104)//6] in L('.tip').inner_text()
            for side in [0,1]:
                if side:L('.reverse').click()
                for ts,phrase in [(0,'Launch to deck'),(.6,'Ascending'),(2,'Turn to cross'),(2.4,'Launch across'),(3.1,'Crossing'),(4.4,'Route complete')]:
                    tick(ts)
                    assert phrase in L('.phase').inner_text()
                    xy=ev("Array.from($('.moving path').getAttribute('d').matchAll(/[-0-9.]+/g),m=>Number(m[0]))")
                    g=plans[i]['g']
                    x,y=(g['K'] if ts<2.4 else g['J'])[side]
                    u,v=g['J'][side if ts<2.4 else 1-side]
                    assert xy==[y,-x,v,-u]
            L('.reverse').click()
            if i in (104,110,116,122):
                p.set_viewport_size({'width':375,'height':830})
                fit()
                if i==104:shot('AtlasSky375')
                p.set_viewport_size({'width':1280,'height':720})
                fit()
        for prize in ['Festival Kite','Pearl Tide','Sun Pear','Orbits in Ink']:
            L('#q').fill(prize);assert L('.entry').count()==6
        L('#clear').click()
        ev("focus=104;pin=122;render()");fit();shot('AtlasSkyCompare')
        ev("focus=104;pin=null;render()")
        print('SVG projection checks',ev(verify),flush=True)
        L('#q').fill('railhead')
        assert L('.entry').count()==25 # 24 new districts + the original Foundation district named Railhead.
        L('#clear').click()
        for route,n in [('PAIR',100),('FLOW',158),('U',10),('BELLS',18),('J',24),('A',24),('I',16),('V',4),('W',12),('L',8),('D',4),('N',12),('WELLS',24)]:
            L('#route').select_option(route)
            assert L('.entry').count()==n
        L('#route').select_option('G')
        assert L('.entry').count()==sum('G' in x['g'] for x in plans)
        L('#clear').click()
        L('#q').fill('nowhere-z')
        assert L('#empty').is_visible() and L('#pin').is_disabled()
        L('#restart').click()
        for query,n in [('gilded',10),('starshard',10),('Tidal Reservoir',5),('Sector 1',1),('Thermal Rift',4),('Librarian',1),('Kite Stations',4)]:
            L('#q').fill(query)
            assert L('.entry').count()==n
        L('#clear').click()
        L('#order').select_option('near')
        assert ev('items.every((v,i)=>!i||v.near>=items[i-1].near)')
        L('#order').select_option('scan')
        assert ev('items.every((v,i)=>!i||v.scan>=items[i-1].scan)')
        L('#order').select_option('key')
        assert ev("items.every((v,i)=>!i||v.name.localeCompare(items[i-1].name)>0)")
        L('.entry[data-id="80"]').click()
        for t,phrase in [(0,'Clear'),(4,'Sprint'),(8,'Sweep'),(11,'Clear'),(20,'Sprint'),(24,'Sweep')]:
            tick(t);assert phrase in L('.phase').inner_text()
        for t in (8,9.5,10.9,24,25.5):
            tick(t)
            x,y,u,v,_=plans[80]['g']['A'][0]
            f=(t-8)/3 if t<16 else (27-t)/3
            i,j=ev("(()=>{const m=$('.bar').transform.baseVal.getItem(0).matrix;return [m.e,m.f]})()")
            assert math.hypot(i-y-(v-y)*f,j+x+(u-x)*f)<.01
        L('.play').click();wait("clocks[80]>25.6");L('.play').click()
        tick(9.2);L('.reverse').click()
        assert '13.5' in L('.phase').inner_text() and L('.bar').get_attribute('d')=='M0 -1350V1350'
        k('v');assert L('.bar').get_attribute('d')=='M0 -460V460'
        L('#pin').click();L('#zone').select_option(label='Floe Harbor')
        L('.entry[data-id="64"]').click()
        assert ev("pin===80&&focus===64&&all('article').length===2")
        ev("tick(all('.clock')[1],16)")
        assert 'seek cover' in L('.phase').last.inner_text()
        for w,h in [(1920,1080),(2560,1080),(1500,1050),(1280,720),(1024,768),(988,872),(820,768),(700,810),(375,830),(320,768)]:
            p.set_viewport_size({'width':w,'height':h})
            wait("(()=>{const a=$('.entry[aria-current=true]').getBoundingClientRect(),b=$('#index').getBoundingClientRect();return a.left>=b.left-1&&a.right<=b.right+1&&a.top>=b.top-1&&a.bottom<=b.bottom+1})()")
            fit()
            if w in (1500,375):shot('AtlasCompare'+str(w))
            if w in (1500,375):shot('Atlas'+str(w))
            k('c');fit();k('c');fit()
            ev("pin=80;focus=64;render()")
        p.set_viewport_size({'width':1280,'height':720})
        k('+');k('d')
        assert ev("cx>0&&mag>1&&new Set(all('.chart').map(e=>e.getAttribute('viewBox'))).size===1")
        k('0');k('1');assert not L('.chart [data-k=C]').first.is_visible()
        k('1');k('c')
        ev("clearFilters();focus=40;render()")
        tick(4.2);assert 'shield' in L('.phase').inner_text()
        tick(8.6);assert 'shield' not in L('.phase').inner_text()
        k('/');assert ev("document.activeElement===$('#q')")
        L('#q').fill('Tea Stair');k('Escape');assert ev('focus===80')
        L('#clear').click()
        box=L('.chart').bounding_box()
        mx,my=box['x']+box['width']/2,box['y']+box['height']/2
        p.mouse.move(mx,my);p.mouse.wheel(0,-150);wait('mag>1')
        p.mouse.down();p.mouse.move(mx+42,my+15);p.mouse.up()
        assert ev('cx<-250&&cy<0')
        k('0')
        # First held button cannot accidentally compare. Chords must not leak a single action on release.
        ev("controller.buttons[0].pressed=true;mocked=true")
        wait("device===0")
        assert ev("pin===null")
        ev("controller.buttons[0].pressed=false")
        wait("arm")
        def button(b):
            ev("b=>controller.buttons[b].pressed=true",b)
            wait("b=>String(b) in repeat",arg=b)
            ev("b=>controller.buttons[b].pressed=false",b)
            wait("b=>!(String(b) in repeat)",arg=b)
        ev("controller.buttons[0].pressed=controller.buttons[1].pressed=true")
        wait("repeat[0]===Infinity&&repeat[1]===Infinity")
        ev("controller.buttons[1].pressed=false");wait("!(1 in repeat)")
        ev("controller.buttons[0].pressed=false");wait("!(0 in repeat)")
        assert ev("pin===null&&mag===1")
        button(8);assert ev('mag===2.4&&onNorth(data[focus])')
        button(8);assert ev('mag===1&&cx===0&&cy===0')
        button(0);assert ev("pin===80&&focus!==pin")
        button(1);button(13);assert L('.entry').count()==158 and ev("focus>=192&&items.every(v=>v.route==='FLOW')")
        current_time=ev("clocks[focus]");button(5);assert ev('clocks[focus]')!=current_time
        button(13);assert L('.entry').count()==10 and ev('128<=focus&&focus<138')
        button(10);assert ev('decks.has(focus)')
        button(10);assert not ev('decks.has(focus)')
        button(13);assert L('.entry').count()==12 and ev("focus>=138&&items.every(v=>v.route==='E')")
        button(10);assert ev('decks.has(focus)')
        button(10);assert not ev('decks.has(focus)')
        button(13);assert L('.entry').count()==12 and ev("focus>=150&&items.every(v=>v.route==='WIND')")
        button(10);assert L('[data-k=Z]:visible').count()==3
        button(10);assert not ev('decks.has(focus)')
        button(13);assert L('.entry').count()==18 and ev("items.every(v=>v.route==='BELLS')")
        button(10);assert ev("reversed[focus]")
        button(10);assert not ev("reversed[focus]")
        button(13);assert L('.entry').count()==12 and ev("items.every(v=>v.route==='PADS')")
        button(10);assert ev("reversed[focus]") and 'Screen' in L('.phase').inner_text()
        button(10);assert not ev("reversed[focus]") and 'Slow' in L('.phase').inner_text()
        button(13);assert L('.entry').count()==24 and ev('104<=focus&&focus<128')
        old=ev('focus');button(15);assert ev('focus')!=old
        button(14);assert ev('focus')==old
        button(7);ev('controller.axes[2]=.65');wait('cx>10')
        ev('controller.axes[2]=0');button(11);assert ev('mag===1&&cx===0')
        button(10);assert ev('reversed[focus]');button(10)
        button(13);assert ev('80<=focus&&focus<104')
        button(10);assert ev('reversed[focus]');button(10)
        button(2);assert ev("off.size>0")
        t=ev("clocks[focus]");button(5);assert ev("clocks[focus]")!=t
        button(9);assert ev('guide.open')
        button(1);button(3);assert ev("!guide.open&&items.length===450")
        fit()
        mobile=instance.new_page(offline=True,has_touch=True,viewport={'width':320,'height':720})
        mobile.on('pageerror',lambda error:errors.append(str(error)))
        mobile.goto(url)
        jump=mobile.locator('.northjump')
        jump.tap()
        assert mobile.evaluate("onNorth(data[focus])&&document.documentElement.scrollWidth<=innerWidth")
        assert mobile.evaluate("""()=>{const svg=document.querySelector('svg.chart').getBoundingClientRect(),n=document.querySelector('[data-gate=N]').getBoundingClientRect();return n.left>svg.left&&n.right<svg.right&&n.top>svg.top&&n.bottom<svg.bottom}""")
        if out:mobile.screenshot(path=str(out/'NorthTouch.png'),full_page=True)
        jump.tap()
        assert mobile.evaluate('mag===1&&cx===0&&cy===0') and not errors,errors
        mobile.close()
        print('PASS offline, 350 north landmarks, 1,400 gate labels, linked scale, navigation, filtering, 10 viewport pairs, timelines, keyboard, drag, wheel and simulated standard gamepad')
        instance.close()
