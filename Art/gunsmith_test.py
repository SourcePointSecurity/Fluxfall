"""Exercise the offline planner in a disposable, network-disabled browser."""
from pathlib import Path
import argparse, os
import re
from playwright.sync_api import sync_playwright

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--page',type=Path,default=ROOT/'Previews/Gunsmith.html')
p.add_argument('--views',type=Path)
p.add_argument('--quick',action='store_true')
args=p.parse_args()
if args.views:args.views.mkdir(parents=True,exist_ok=True)
with sync_playwright() as pw:
    local=next((x for x in [Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),Path(pw.chromium.executable_path)] if x.is_file()),None)
    assert local, 'Install Playwright Chromium or use a Windows development system with Microsoft Edge.'
    browser=pw.chromium.launch(headless=True,executable_path=local,args=['--disable-gpu','--disable-background-networking'])
    context=browser.new_context(viewport={'width':1440,'height':1080},offline=True)
    page=context.new_page()
    errors=[]
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.on('request',lambda r:None if r.url.startswith(('file:','data:','blob:'))else errors.append(r.url))
    # Copy exercises its resolved and denied paths without touching Windows.
    page.add_init_script("Object.defineProperty(navigator,'clipboard',{value:{writeText:async t=>{if(window.deny)throw Error('test');window.clip=t;}}})")
    page.goto(args.page.resolve().as_uri())
    def settled():
        page.wait_for_function('()=> (Number(document.querySelector("#model").dataset.rendered)===revision && pendingFrame===0) || document.querySelector("#status").textContent.includes("unavailable")',timeout=10000)
        assert not page.locator('#status').inner_text(),(page.locator('#status').inner_text(),errors)
    def shot(name):
        settled()
        if args.views:page.screenshot(path=args.views/(name+'.png'),full_page=True)
    def seal_pixels():
        # Compare a real render with the identical view minus the two seals.
        # This also catches a correct socket whose crest is buried in the frame.
        settled()
        return page.evaluate("""()=>{
            const m=$('model'),ctx=m.getContext('2d',{willReadFrequently:true});
            const capture=()=>new Uint32Array(ctx.getImageData(0,0,m.width,m.height).data.buffer);
            const original=scene,withSeals=capture();
            try {
                scene=original.filter(p=>p.s!==-2);raster();
                const plain=capture();let changed=0;
                for(let i=0;i<plain.length;++i)if(plain[i]!==withSeals[i])++changed;
                return changed;
            } finally {scene=original;raster();}
        }""")
    def drag(selector):
        canvas=page.locator(selector)
        canvas.scroll_into_view_if_needed()
        box=canvas.bounding_box()
        x,y=box['x']+.4*box['width'],box['y']+.5*box['height']
        page.mouse.move(x,y)
        page.mouse.down()
        page.mouse.move(x+96,y-42,steps=5)
        page.mouse.up()
        page.wait_for_function("()=>drag===null&&pendingFrame===0")
        assert page.evaluate("()=>yaw>4&&pitch<-.2"),selector
        canvas.press('Home')
        assert page.evaluate("()=>Math.abs(yaw-3.33)<.001&&Math.abs(pitch-.17)<.001")
    shot('Planner')
    print(page.evaluate('()=>presets.map(([n,p])=>[n,Fittings.cost(p.split("").map(Number)),Fittings.encode(p.split("").map(Number))])'))
    print('Rendered',page.evaluate('()=>scene.map(o=>o.verts.length/12)'))
    if not args.quick:
        guide=(ROOT/'Gunsmith.md').read_text(encoding='utf8')
        recipes=re.findall(r'\x60(FF2-[0-9-]+)\x60',guide)
        assert len(recipes)>=9 and page.evaluate("""codes=>{
          const seen=presets.map(([n,p])=>Fittings.encode(p.split('').map(Number)));
          return codes.every(code=>seen.includes(code)&&Fittings.parse(code));
        }""",recipes)
        drag('#model')
        page.locator('#starter').select_option('2')
        shot('Hunt')
        result=page.evaluate("""async()=>{
            const verify=(condition,note)=>{if(!condition)throw Error(note)};
            const base=blank();
            verify(data.slots.length===18&&data.guns.length===1400&&data.swatches.length===24,'content');
            verify(data.registration.length===168&&data.registration.every(v=>v.length===4&&v.every(Number.isFinite)&&v[0]>.95&&v[0]<1.05&&Math.abs(v[1])<.052),'registration');
            verify(data.registration[0][1]===.02184&&data.registration[4][1]===-.01456,'signed fractional cuts');
            const releases=data.swatches.slice(20);
            verify(releases.map(s=>s.name).join('|')==='Crownstone|Kiln Bloom|Tempest Tail|North Rose','plate names');
            verify(releases.map(s=>s.need).join('|')==='1|5|10|16','plate victories');
            verify(new Set(releases.map(s=>s.ink)).size===4&&releases.every(s=>atob(s.ink).length===data.inkSize**2&&s.wire.length===3),'engraving');
            for(let m=61;m<=167;++m){
              let family=data.guns.filter(g=>g.m===m);
              verify(family.length===((m>=67&&m<91)||(m>=134&&m<142)?9:8)&&family.every(g=>g.art===m&&g.behavior.length>8),'family '+m);
              verify(data.seats[m].length===30&&data.moving[m].length===20&&data.hooks[m].length===4&&data.rail[m].length===9,'fit '+m);
            }
            verify(Fittings.encode(current().parts)==='FF2-04320-08800-00000-007-39','fixed code');
            verify(Fittings.parse('FF1-04320-08800-007-29').join('')===current().parts.join(''),'FF1 mapping');
            const fresh=Fittings.parse('FF2-00000-00000-11888-000-52');
            verify(fresh&&Fittings.cost(fresh)===11&&fresh[14]===8&&fresh[17]===0,'engine-authored FF2');
            for(const [mark,quality,value] of [[1,0,2],[1,4,3],[1,8,4],[7,8,10],[9,0,10],[11,11,10],[12,0,11],[17,8,11],[18,0,12],[21,11,12]])
              verify(Fittings.capacity(mark,quality)===value,'budget '+mark);
            verify(Fittings.unlock(12,0).xp===4080&&Fittings.unlock(11,11).xp===1980&&!Fittings.unlock(13,8),'milestones');
            const starter=blank();
            starter.parts=expand('0002002000001'.split('').map(Number));
            verify(Fittings.springs(starter)===0,'starter');
            starter.grades[CHARM][1]=3;
            verify(Fittings.springs(starter)===2*(14+26),'charm multiplier');
            starter.parts[10]=1;
            verify(Fittings.springs(starter)===2*(14+26)+12,'new trigger is a discovery');
            starter.parts[12]=8;starter.grades[12][8]=6;
            verify(Fittings.springs(starter)===2*(14+26)+12+33+74+110,'craft starts at the grade floor');
            const cond={open:true,aim:true,mark:false,roll:false,tell:true,distance:12,height:'floor'};
            const when=(...trigger)=>Fittings.timing(new Set(trigger.map(k=>data.events.indexOf(k))),cond);
            verify(when('FirstRound','Measured')===9&&when('Overwatch','FirstRound')===18,'opening at threshold and cap');
            cond.aim=false;cond.distance=9;
            verify(when('Measured','SideSight')===0,'range');
            cond.distance=8;cond.height='land';
            verify(when('SideSight')===9&&when('AirTime','Grounded')===10&&when('Grounded','SideSight')===18,'landing');
            for(let [i,raw] of presets){
              const p=raw.split('').map(Number),s=Fittings.encode(p);
              verify(s&&Fittings.cost(p)<=12&&Fittings.parse(s).join('')===raw,'recipe '+i);
              const events=p.map((v,j)=>choice(j,v).perk).filter(Boolean);
              verify(events.length===new Set(events).size,'duplicate effect in '+i);
              const slots=p.slice(0,RETICLE).map((v,i)=>v?i:-1).filter(i=>i>=0);
              for(let budget=2;budget<=12;budget++){
                const fit=Fittings.match(p,budget);
                let top=-1,mask=0;
                for(let m=0;m<1<<slots.length;m++){
                  const chosen=slots.filter((v,i)=>m&(1<<i));
                  const cost=chosen.reduce((n,k)=>n+data.parts[k][p[k]].cost,0);
                  if(cost>budget)continue;
                  const score=chosen.length*32+cost;
                  if(score>top){top=score;mask=m;}
                }
                verify(fit.every((v,k)=>v===(k>=RETICLE||mask&(1<<slots.indexOf(k))?p[k]:0)),'nearest fit '+i+' '+budget);
              }
              for(let k=0;k<s.length;k++){
                const text=s.slice(0,k)+(s[k]==='0'?'2':'0')+s.slice(k+1);
                verify(!Fittings.parse(text),'invalid change');
              }
            }
            const keys=Object.keys(data.meshes);
            let faces=0;
            for(const key of keys){
              const mesh=await geometry(key);
              verify(mesh.length>0&&mesh.length%12===0,'mesh '+key);faces+=mesh.length/12;
            }
            let shapes=new Set(),displays=0,computations=0;
            for(const g of data.guns){
              verify(components(g,base.parts,19).every(v=>v[1]!==-2),'extra seal '+g.name);
              for(let id=20;id<24;id++){
                const parts=components(g,base.parts,id).filter(v=>v[1]===-2);
                verify(parts.length===2&&parts[0][3]<0&&parts[1][3]>0&&parts.every(a=>a[0]==='seal'+id&&a[10]>0&&a[5]>0&&a[6]*a[3]>0&&a[7]>0&&a.slice(2).every(Number.isFinite)),'seal '+g.name);
                for(const [key] of parts)shapes.add(key);
              }
            }
            for(const gun of data.guns){
              for(let k=0;k<=8;k++){
                let list=components(gun,Array(18).fill(k));
                for(const [key,slot,...values]of list){
                  verify(key in data.meshes&&values.every(Number.isFinite)&&Math.min(...values.slice(3,6))>0,'fit '+gun.name+' '+key);
                  shapes.add(key);
                }
                displays++;
              }
              for(const [s,parts]of data.parts.entries())for(let k=1;k<parts.length;k++){
                const part=parts[k];base.parts[s]=k;
                for(let t=1;t<=6;t++){
                  base.grades[s][k]=t;
                  const res=Fittings.evaluate(base,gun);
                  verify(res.cost===part.cost&&res.dps>0&&res.mag>=1&&res.stats.every(n=>Number.isFinite(n)&&n>=0),'stats '+s+' '+k);
                  if(s<15){
                    const score=Math.floor((part.bonus*(100+8*(Math.max(t,Fittings.min(s,k))-1))+50)/100);
                    verify(res.points[part.gain]===score&&res.points[part.loss]===-part.penalty,'tier effect');
                  }
                  computations++;
                }
                base.parts[s]=0;
              }
            }
            verify(shapes.size===keys.length,'unused '+keys.filter(k=>!shapes.has(k)));
            const d=blank();d.parts[5]=2;d.parts[6]=5;
            verify(Fittings.evaluate(d,data.guns[0]).events.size===1,'duplicate effect');
            return {meshes:shapes.size,faces,displays,computations,plateFits:data.guns.length*releases.length};
        }""")
        print('Data checks',result)
        # Select at least one real receiver for every unique shape, including
        # named dungeon variants and each of the new high-water releases.
        targets=page.evaluate("()=>Array.from(new Map(data.guns.map((g,i)=>[g.art,i])).values())")
        for idx in targets:
            page.locator('#gun').select_option(str(idx))
            settled()
            ink=page.evaluate("""()=>{
                const m=$('model'),ctx=m.getContext('2d');
                const a=ctx.getImageData(0,0,m.width,m.height).data;
                let area=0,cut=0;for(let i=3;i<a.length;i+=4)if(a[i]){
                 area++;const x=((i-3)/4)%m.width,y=Math.floor(i/4/m.width);
                 if(x===0||x===m.width-1||y===0||y===m.height-1)cut++;
                }
                return [area,cut];
            }""")
            assert ink[0]>5200 and ink[1]==0,(idx,ink)
        print('Rendered',len(targets),'receivers with no clipped edges')
        visibility=[]
        for i,idx in enumerate(targets):
            if i%18==0:page.locator('#skin').select_option(str(20+(i//18)%4))
            page.locator('#gun').select_option(str(idx))
            settled()
            for side in range(2):
                page.evaluate('(side)=>{yaw=side*Math.PI;pitch=0;drawSoon();}',side)
                pixels=seal_pixels()
                assert pixels>20,(idx,side,pixels)
                visibility.append(pixels)
        print('Visible mounted seals across',len(visibility),'receiver sides, minimum',min(visibility),'pixels')
        page.locator('#orient').click()
        page.locator('#skin').select_option('0')
        settled()
        page.locator('#query').fill('Kestrel AR')
        assert page.locator('#gun').input_value()=='0'
        page.locator('#query').fill('NoSuchName-123')
        assert page.locator('#gun').is_disabled()
        page.locator('#query').fill('')
        page.locator('#duplicate').click()
        assert page.evaluate("()=>state.builds[0]!==state.builds[1]&&Fittings.encode(state.builds[0].parts)===Fittings.encode(state.builds[1].parts)")
        page.locator('#grade').select_option('6')
        page.locator('#slots button').nth(6).click()
        page.locator('#cards button').nth(7).click()
        page.locator('#specific').select_option('4')
        page.locator('#budget').select_option('2')
        assert 'Over budget' in page.locator('#message').inner_text()
        assert page.locator('#grade').input_value()=='0'
        overspend=page.locator('#code').input_value()
        assert 'This would remove' in page.locator('#without').inner_text()
        page.locator('#trim').click()
        assert page.locator('#fewer').is_hidden()
        assert page.evaluate("()=>Fittings.cost(current().parts)<=2&&current().parts[17]===7")
        page.locator('#undo').click()
        assert page.locator('#code').input_value()==overspend
        page.locator('#copy').click()
        text=page.evaluate("()=>window.clip")
        assert text==page.locator('#code').input_value()
        page.evaluate('()=>window.deny=true')
        page.locator('#copy').click()
        assert 'Ctrl' in page.locator('#message').inner_text()
        page.locator('#useB').click()
        previous=page.locator('#code').input_value()
        assert previous!=text
        page.locator('#code').fill('FF1-00000-00000-000-99')
        page.locator('#import').click()
        assert page.evaluate("()=>Fittings.encode(current().parts)") == previous
        page.locator('#code').fill(text.lower())
        page.locator('#code').press('Enter')
        assert page.evaluate("()=>Fittings.encode(current().parts)") == text
        page.locator('#undo').click()
        assert page.locator('#code').input_value()==previous
        page.locator('#slots button').nth(17).click()
        page.locator('#cards button').nth(8).click()
        assert 'Stagger' in page.locator('#effects').inner_text()
        settled()
        drag('#macro')
        page.locator('#model').press('ArrowUp')
        assert page.evaluate("()=>Math.abs(pitch-.03)<.001")
        page.locator('#orient').click()
        assert page.evaluate('()=>Math.abs(pitch-.17)<.001')
        page.locator('#isolate').click()
        page.locator('#help').click()
        assert page.locator('#guide').is_visible()
        page.keyboard.press('Escape')
        page.locator('#budget').select_option('12')
        page.locator('#starter').select_option('8')
        page.locator('#skin').select_option('12')
        assert 'Vermilion Fair' in page.locator('#unlock').inner_text()
        page.locator('#skin').select_option('19')
        assert 'Heroic' in page.locator('#unlock').inner_text()
        assert page.locator('#plateTools').is_hidden()
        assert page.locator('#skin optgroup[label="Tideplates"] option').count()==4
        build_state="()=>[$('code').value,$('stats').innerText,$('dps').innerText,$('points').innerText,$('cost').innerText]"
        unchanged=page.evaluate(build_state)
        zoomed=[]
        for skin,key in enumerate(('Glass Hart','Cinder Crab','Monsoon Dragon','all three Brass Isles guardians'),20):
            page.locator('#skin').select_option(str(skin))
            settled()
            assert key in page.locator('#unlock').inner_text()
            assert page.evaluate('(faces)=>scene.filter(m=>m.s===-2&&m.verts.length===faces*12&&m.verts.every(Number.isFinite)).length===2',[1046,1452,798,1372][skin-20])
            assert page.evaluate(build_state)==unchanged
            if skin==20:shot('Tideplates')
            normal=seal_pixels()
            page.locator('#sealZoom').click()
            for side in range(2):
                visible=seal_pixels()
                assert visible>max(normal*5,15000),(skin,side,normal,visible)
                zoomed.append(visible)
                assert page.locator('.lens').is_hidden()
                if args.views:page.locator('.stage').screenshot(path=args.views/(f'Seal{skin}-{side}.png'))
                page.locator('#flipPlate').click()
            page.locator('#model').press('Home')
            settled()
            assert page.locator('#sealZoom').get_attribute('aria-pressed')=='false' and page.locator('.lens').is_visible()
        print('Visible zoomed relief per side',zoomed)
        page.locator('#sealZoom').click()
        page.locator('#useA').click()
        settled()
        assert page.locator('#plateTools').is_hidden() and page.locator('.lens').is_visible()
        page.locator('#useB').click()
        settled()
        assert page.locator('#skin').input_value()=='23' and page.evaluate(build_state)==unchanged
        page.locator('#undo').click()
        settled()
        assert page.locator('#skin').input_value()=='22' and page.evaluate(build_state)==unchanged
        page.locator('#skin').select_option('19')
        settled()
        assert page.evaluate('()=>scene.every(m=>m.s!==-2)')
        assert page.locator('#plateTools').is_hidden() and page.locator('.lens').is_visible()
        for target in page.locator('.readout summary').all():target.click()
        assert '+18%' in page.locator('#timingB').inner_text()
        assert '4,080' in page.locator('#budgetGate').inner_text()
        for k in range(10,15):
            page.locator('#slots button').nth(k).click()
            assert page.locator('#macro').is_visible()
            page.locator('#travel').press('Home')
            settled()
            baseline=page.evaluate("()=>$('macro').toDataURL()")
            page.locator('#travel').press('End')
            settled()
            assert baseline!=page.evaluate("()=>$('macro').toDataURL()"),k
            if k==13:shot('Mechanism')
        page.locator('#quality').select_option('8')
        page.locator('#code').fill('FF1-04320-08800-007-29')
        page.locator('#import').click()
        assert page.locator('#code').input_value()=='FF2-04320-08800-00000-007-39'
        page.locator('#starter').select_option('11')
        page.locator('#slots button').nth(10).click()
        page.locator('#slots button').nth(13).click()
        page.locator('#cards button').nth(3).click()
        assert 'applies once' in page.locator('#description').inner_text()
        page.locator('#undo').click()
        page.locator('#slots button').nth(10).click()
        page.locator('#skin').select_option('23')
        widths=[1920,1440,1280,1231,1060,1024,800,721,680,420,401,380,360,320]
        for width in widths:
            page.set_viewport_size({'width':width,'height':850})
            settled()
            overflow=page.evaluate("""()=>Array.from(document.querySelectorAll('body,.layout,.stage,.paint,#plateTools,#unlock,aside,.filters,.parts,#cards,section,#slots,button,table,h1,nav,.tools,#code')).filter(e=>e.offsetWidth&&e.scrollWidth>e.clientWidth+2).map(e=>[e.tagName,e.id,e.scrollWidth-e.clientWidth])""")
            assert not overflow,(width,overflow[:10])
            if width in (380,1280):shot('Kit'+str(width))
        page.set_viewport_size({'width':1920,'height':1080})
        for scale in [.5,1.25,1.5]:
            page.evaluate('(scale)=>document.body.style.zoom=scale',scale)
            settled()
            assert page.evaluate("()=>document.documentElement.scrollWidth<=innerWidth+1"),scale
            if scale==.5:shot('HalfZoom')
        print('Fit, craft, nearest build, undo, mouse, keyboard, skin, moving attachments, clipboard fallback, three zooms and',len(widths),'viewport widths passed')
    page.goto(args.page.resolve().as_uri()+'#tideplates')
    page.reload()
    settled()
    assert page.locator('#skin').input_value()=='20' and 'Glass Hart' in page.locator('#unlock').inner_text()
    page.locator('#sealZoom').click()
    shot('LinkedTideplate')
    assert seal_pixels()>15000
    assert not errors,errors
    browser.close()

