"""Isolated offline Chromium regression for all 162 district plans.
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
    assert len(plans)==len({p['name'] for p in plans})==162
    assert sorted(p['sector'] for p in plans)==list(range(1,163))
    assert len({p['zone'] for p in plans})==33
    for i,p in enumerate(plans):
        assert i==p['id']
        g=p['g']
        assert len(g['C'])==8 and len(g['S'])==5 and len(g['Q'])==3
        assert all(math.hypot(*q)>900 for q in g['Q'])
        if i>=128:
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
    print('162 plans, 33 regions, 1,296 cache points, 486 possible surveys, 36 gyres, 36 seed beds, 30 water controls, 32 ice lanes, 48 rail pads, 96 sky pads.',flush=True)
    if native:print('Every coordinate matched the native verifier dump.',flush=True)

# Deliberately reconstruct SVG coordinates independently from runtime x-forward/y-right data.
verify=r"""()=>{
 let rects=0,icons=0;
 for(const p of data){
  focus=p.id;render();
  function assert(ok,msg){if(!ok)throw Error(p.name+' '+msg)}
  const chart=document.querySelector('svg.chart'),g=p.g;
  assert(chart.getScreenCTM().a>0,'visible');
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
  for(const k of 'GCSQDOHPMFBTJK'){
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
  for(const k of 'ULWIA'){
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
        instance=e.chromium.launch(headless=True,**({'executable_path':str(browser)} if browser else {}))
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
        assert L('.entry').count()==162
        assert ev('focus===128') and L('.chart [data-k=U]').count()>=2
        fit();shot('Atlas1280')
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
        for route,n in [('U',10),('J',24),('A',24),('I',16),('V',4),('W',12),('L',8),('D',4),('N',36)]:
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
        button(0);assert ev("pin===80&&focus!==pin")
        button(1);button(13);assert L('.entry').count()==10 and ev('focus>=128')
        button(10);assert ev('decks.has(focus)')
        button(10);assert not ev('decks.has(focus)')
        button(13);assert L('.entry').count()==12 and ev("focus>=138&&items.every(v=>v.route==='E')")
        button(10);assert ev('decks.has(focus)')
        button(10);assert not ev('decks.has(focus)')
        button(13);assert L('.entry').count()==12 and ev("focus>=150&&items.every(v=>v.route==='WIND')")
        button(10);assert L('[data-k=Z]:visible').count()==3
        button(10);assert not ev('decks.has(focus)')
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
        button(1);button(3);assert ev("!guide.open&&items.length===162")
        fit()
        print('PASS offline, navigation, filtering, 10 viewport pairs, timelines, keyboard, drag, wheel and simulated standard gamepad')
        instance.close()
