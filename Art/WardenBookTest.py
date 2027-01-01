"""Verify an offline Warden book and its controller, videos and native hit footprints."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import argparse,os,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Rounds'))
from WardenFilms import warden_files
def check_coach(page):
    """Exercise the live prompts immediately on both sides of each boundary."""
    checks=page.evaluate("""()=>{
      const seen=new Set();
      let count=0;
      const expect=(cue,value='')=>{
        const a=$('liveAction').textContent,b=$('liveValue').textContent;
        if(a!==cue||b!==value)throw Error('cue boundary '+[face().name,p,a,b,'expected',cue,value]);
        count++;seen.add(face().answer);
      };
      const set=(answer,pass)=>{
        stop();
        const face=lib.forms.find(item=>item.answer===answer);
        f=all.findIndex(item=>item.host===face.host);v=all[f].faces.indexOf(face.id);
        step=0;p=pass;loadMap();begin();
      };
      if($('escapeRing').r.baseVal.value!==452)throw Error('reposition ring');
      for(let pass=0;pass<3;pass++){
        set(0,pass);
        player.spent=profile().cost*.125;guidePractice();expect('KEEP FIRING','12%');
        player.spent=profile().cost*.99999;guidePractice();expect('KEEP FIRING','99%');
        set(1,pass);expect('LAND A CRITICAL HIT');counter();expect('COUNTER','1 / 6');
        // A sideways move must not complete a forward counter or vice versa.
        for(const [kind,cue,x,y,dx,dy] of [[2,'MOVE OUT',451.99,0,452,0],
            [4,'STRAFE',480,344.99,480,345],[4,'STRAFE',480,-344.99,480,-345],
            [5,'CLOSE IN',-314.99,620,-315,620],[7,'BACK AWAY',384.99,620,385,620]]){
          set(kind,pass);
          player.x=x;player.y=y;advance(.01);expect(cue,'0.1 m');
          player.x=dx;player.y=dy;advance(.01);expect('COUNTER','1 / 6');
        }
        set(3,pass);
        player.remaining=.36;guidePractice();expect('WAIT FOR RT / SPACE');
        advance(.001);expect('DODGE NOW','RT / SPACE');counter();expect('COUNTER','1 / 6');
        set(3,pass);player.remaining=.5;counter();expect('DODGE ACTIVE');
        advance(.15);expect('COUNTER','1 / 6');
        set(3,pass);player.remaining=.64;counter();expect('MOVE CLEAR');
        if(!$('answer').disabled)throw Error('dodge already used');
        advance(.20);advance(.10);counter();expect('MOVE CLEAR');
        while(after===null)advance(.04);
        expect('HIT','1 / 6');
        set(6,pass);player.remaining=profile().tell*.5+.0001;counter();expect('WAIT FOR HALF');
        advance(.0001);expect('HIT AGAIN NOW');counter();expect('COUNTER','1 / 6');
        set(6,pass);player.remaining=profile().tell*.5;advance(.01);expect('MOVE CLEAR');
        counter();if(!round||round.medals||!$('answer').disabled)throw Error('late first hit');
        set(8,pass);player.x=150;guidePractice(true);expect('LEAVE THE MARK');
        guidePractice(false);expect('MOVE OUT','0.1 m');player.x=153;
        guidePractice(false);expect('STAND STILL','0.3 s');
        player.held=.19;guidePractice(false);expect('STAND STILL','0.2 s');
        player.held=.2;guidePractice(false);expect('STAND STILL','0.1 s');
        player.x=0;advance(.01);expect('LEAVE THE MARK');
        if(player.held!==0)throw Error('moved through hazard without losing hold');
        set(9,pass);player.x=272.99;advance(.01);expect('MOVE OUT','0.1 m');
        player.x=273;advance(.01);expect('RETURN','1.6 m');
        player.x=122.01;advance(.01);expect('RETURN','0.1 m');
        player.x=122;advance(.01);expect('COUNTER','1 / 6');
      }
      stop();return [seen.size,count]
    }""")
    assert checks[0]==10 and checks[1]>=100,checks
    return checks[1]

def check_practice_views(page):
    sizes=[(320,568),(390,720),(568,320),(726,650),(768,768),(931,620),(1280,720),(1366,768),(1920,1080)]
    tests=0
    for w,h in sizes:
        page.set_viewport_size({'width':w,'height':h})
        tests+=page.evaluate("""()=>{
          const watch=['call','map','liveReply','liveAction','liveValue','practiceKeys','coach','begin','answer','verdict'];
          const check=kind=>{
            if($('fieldCues').offsetHeight)throw Error('in-game instructions in practice');
            for(const id of watch){
              const el=$(id),box=el.getBoundingClientRect();
              if(box.height===0)continue;
              if(box.top<-.5||box.bottom>innerHeight+.5||box.left<-.5||box.right>innerWidth+.5||
                 el.scrollWidth>el.clientWidth+1||el.scrollHeight>el.clientHeight+1)
                throw Error('practice '+[innerWidth,innerHeight,kind,id,box.x,box.y,box.width,box.height,el.scrollWidth,el.scrollHeight]);
              if((id==='liveAction'||id==='liveValue')&&(parseFloat(getComputedStyle(el).fontSize)<16||box.height>24))
                throw Error('small or wrapped cue '+[innerWidth,id,el.innerText]);
            }
            if($('liveReply').innerText.includes('CTRL')||$('liveReply').innerText.includes('B /'))
              throw Error('game controls in browser cue');
          };
          let n=0;
          for(let k=0;k<10;k++){
            const card=lib.forms.find(item=>item.answer===k);
            f=all.findIndex(item=>item.host===card.host);v=all[f].faces.indexOf(card.id);p=k%3;step=0;
            window.scrollTo(0,0);loadMap();begin();check(k);n++;
            if(k===3){player.remaining=.22;guidePractice();check(k);n++}
            if(k===8){player.x=160;guidePractice(false);check(k);n++}
            if(k===9){player.x=280;player.primed=true;guidePractice();check(k);n++}
            stop();
          }
          return n;
        }""")
    assert tests==13*len(sizes),tests
    return tests

def check_live_inputs(page,path):
    """Time real keyboard, touch and gamepad events against a paused browser clock."""
    from datetime import datetime,timedelta,timezone
    start=datetime(2026,1,1,tzinfo=timezone.utc)
    page.clock.install(time=start)
    page.clock.pause_at(start+timedelta(seconds=1))
    page.goto(path.as_uri()+'#fight/2/0')
    page.reload()
    run=page.clock.run_for
    run(48)
    assert page.inner_text('#title')=='Bellows Rex'
    assert page.evaluate("""!$('fieldCues').hidden&&$('lateCue').textContent.includes('Wait for B / Ctrl')&&
                         $('lateCue').textContent.includes('Dodge now')""")
    def press(n):
        page.evaluate('n=>window.edge=[n]',n);run(32)
        page.evaluate('window.edge=[]');run(32)
    def tap(key,dx=0):
        box=page.locator('#'+key).bounding_box()
        assert box
        page.touchscreen.tap(box['x']+box['width']/2+dx*min(box['width'],box['height']),box['y']+box['height']/2)
    def wait_for_cue():
        assert page.inner_text('#liveAction')=='WAIT FOR RT / SPACE'
        assert page.evaluate("$('answer').classList.contains('pending')")
        assert not page.locator('#fieldCues').is_visible()
        to_go=page.evaluate('player.remaining')
        run(round(1000*(to_go-.22)))
        assert page.inner_text('#liveAction')=='DODGE NOW' and page.inner_text('#liveValue')=='RT / SPACE'
        assert not page.evaluate("$('answer').classList.contains('pending')")
    def broken():
        assert page.evaluate("round.medals===1 && round.hit===0 && $('liveAction').textContent==='COUNTER'")
    page.keyboard.press('Enter');wait_for_cue()
    page.keyboard.press('Control')
    assert page.evaluate('round.medals===0')
    page.keyboard.press('Space');broken()
    page.keyboard.press('Escape')
    assert page.locator('#fieldCues').is_visible()
    page.evaluate('window.gamepad=[0,0]');run(48)
    press(0);wait_for_cue();press(7);broken()
    press(1);assert not page.evaluate('Boolean(round)')
    page.evaluate('window.gamepad=null');run(48)
    page.set_viewport_size({'width':320,'height':568})
    page.evaluate("$('begin').scrollIntoView({block:'center'})")
    tap('begin');wait_for_cue();tap('answer');broken()
    tap('begin');assert not page.evaluate('Boolean(round)')
    page.evaluate("pick(2,1,0);$('begin').scrollIntoView({block:'center'})")
    tap('begin');tap('map',.34);run(820);broken()

def check(path,shots,partial=False):
    if shots:shots.mkdir(parents=True,exist_ok=True)
    if not partial:assert len(warden_files(path.parent/'WardenMedia',ROOT))==126
    sandbox=ROOT/'Saved'/'Release14'/'WardensTest'
    sandbox.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=sandbox) as scratch:
      os.environ['TEMP']=os.environ['TMP']=os.environ['TMPDIR']=str(Path(scratch).resolve())
      with sync_playwright() as api:
        target=next((str(p) for p in (Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),Path(api.chromium.executable_path)) if p.is_file()),None)
        b=api.chromium.launch(headless=True,executable_path=target,args=['--disable-gpu','--disable-accelerated-video-decode','--disable-background-networking'])
        page=b.new_page(viewport={'width':1440,'height':940},reduced_motion='reduce',offline=True,has_touch=True)
        issues=[]
        page.on('pageerror',lambda e:issues.append(str(e)))
        page.on('request',lambda r:issues.append(r.url) if r.url.startswith(('https://','http://')) else None)
        page.on('console',lambda m:issues.append(m.text[:128]) if m.type=='error' else None)
        page.set_default_timeout(10000)
        page.add_init_script("""window.gamepad=null;window.edge=[];
        Object.defineProperty(navigator,'getGamepads',{value:()=>window.gamepad?[{
          connected:true,id:'test',index:0,mapping:'standard',axes:gamepad,buttons:Array.from({length:18},(_,j)=>({pressed:edge.includes(j),value:Number(edge.includes(j))}))
        }]:[]});""")
        page.goto(path.as_uri())
        page.wait_for_function('vid.readyState>=2 && vid.paused && !vid.seeking')
        def capture(k):
            if shots:page.screenshot(path=shots/(k+'.png'),full_page=True,animations='disabled')
        capture('Broadside')
        counts=page.evaluate("""()=>{
            let land=0,samples=0;
            for(const s of lib.shapes){
              let n=0;
              for(let x=-1152;x<=1152;x+=24)for(let y=-1152;y<=1152;y+=24){
                ++samples;
                if(hits(s,x,y))++n;
              }
              if(n!==s.landed)throw new Error('native area '+n+' vs '+s.landed);
              land+=n;
            }
            return [lib.shapes.length,land,samples]
        }""")
        assert counts==[114,169854,1072626],counts
        moving=page.evaluate("""()=>{
          let charts=0,samples=0,keys=0;
          for(const i of ids)for(let h=0;h<3;h++)for(let j=0;j<6;j++){
            f=i;v=3;p=h;step=j;
            const move=profile().motion[step];
            for(const [n,t] of [0,.125,.25,.5,.6,1].entries()){
              const turn=sweep(t);
              if(turn.some((v,j)=>Math.abs(move.keys[n][j]-v)>1e-9))throw Error('turn mismatch '+[i,h,j,t]);
              keys++;
            }
            const settled=sweep(1),shape=lib.shapes[index()];
            let covered=0;
            for(let x=-1152;x<=1152;x+=48)for(let y=-1152;y<=1152;y+=48){
              samples++;if(mappedHit(shape,x,y,settled))covered++;
            }
            if(covered!==move.covered)throw Error('swept contact '+[i,h,j,covered,move.covered]);
            charts++;
          }
          return [charts,samples,keys];
        }""")
        assert moving==[324,777924,1944],moving
        loop=page.evaluate("""()=>{
          const actions=new Set();let n=0,phases=0,checks=0;
          const beginCue=[['KEEP FIRING','0%'],['LAND A CRITICAL HIT'],['MOVE OUT','4.6 m'],
             ['WAIT FOR RT / SPACE'],['STRAFE','3.5 m'],['CLOSE IN','3.2 m'],['HIT ONCE NOW'],
             ['BACK AWAY','3.9 m'],['LEAVE THE MARK'],['MOVE OUT','2.8 m']];
          const expect=(action,value='')=>{
            const text=$('liveAction').textContent,shown=$('liveValue').textContent;
            if($('liveReply').hidden||text!==action||shown!==value)
              throw Error('practice cue '+[f,v,p,step,text,shown,'expected',action,value]);
            checks++;
          };
          for(const i of ids)for(let j=1;j<4;j++)for(let h=0;h<3;h++){
            f=i;v=j;p=h;
            const d=face(),c=d.answer;
            actions.add(c);step=0;loadMap();begin();
            for(let k=0;k<6;k++){
              if(step!==k||$('timeline').children.length!==6||$('attack').textContent!==lib.labels[Math.floor(profile().turns[k]/6)])throw new Error('step');
              expect(...beginCue[c]);
              if($('answer').hidden===[0,1,3,6].includes(c)||$('answer').disabled)throw Error('wrong action button');
              if(c===0)physical=true;
              if(c===1)counter();
              if(c===2)stick=[1,0];
              if(c===3){
                while(player.remaining>.35)advance(1/120);
                expect('DODGE NOW','RT / SPACE');counter();
              }
              if(c===6){
                counter();counter();
                if(after!==null||!player.primed)throw Error('first half alone');
                expect('WAIT FOR HALF');
                while(player.remaining>profile().tell*.47)advance(1/120);
                expect('HIT AGAIN NOW');
                counter();
              }else if(c>=4)drag=profile().motion[step].target;
              let progress=false;
              for(let t=0;t<360&&round&&after===null;t++){
                if(c===9&&player.primed)drag=[0,0];
                advance(1/120);
                if(!round||after!==null||progress)continue;
                const value=$('liveValue').textContent;
                if(c===0&&player.spent>0){
                  expect('KEEP FIRING',Math.floor(100*player.spent/profile().cost)+'%');progress=true;
                }
                if([2,4,5,7].includes(c)&&parseFloat(value)<parseFloat(beginCue[c][1])){
                  expect(beginCue[c][0],value);progress=true;
                }
                if(c===8&&player.held>.11){expect('STAND STILL','0.2 s');progress=true}
                if(c===9&&player.primed){expect('RETURN',value);progress=true}
              }
              if(![1,3,6].includes(c)&&!progress)throw Error('missing progress cue '+[i,j,h,k,c]);
              if(k<5){
                if(!round||round.medals!==k+1)throw new Error('medal '+[i,j,h,k,c]);
                expect('COUNTER',(k+1)+' / 6');
                while(after!==null)advance(.05);
              }
              n++
            }
            if(round||!$('liveReply').hidden||!$('verdict').textContent.startsWith('6 counters'))throw new Error('not six');
            phases++;
          }
          f=0;v=1;p=0;step=0;loadMap();begin();
          while(after===null)advance(1/60);
          if(round.hit!==1)throw new Error('stationary');
          while(after!==null)advance(.05);
          drag=[1120,1120];
          while(after===null)advance(1/60);
          if(round.avoided!==1)throw new Error('escape');
          stop();return [actions.size,n,phases,checks]
        }""")
        assert loop[:3]==[10,972,162] and loop[3]>=2600,loop
        cue_edges=check_coach(page)
        page.evaluate('pick(0,2,0)')
        assert page.locator('#lateCue').is_visible() and page.locator('#lensCue').is_visible()
        layouts=check_practice_views(page)
        page.set_viewport_size({'width':1440,'height':940})
        paths=page.evaluate("films.map(x=>Boolean(x))")
        films=arts=0
        for i,exists in enumerate(paths[:72]):
            if not exists:
                assert partial
                continue
            page.evaluate('n=>pick(...address(n),n%3)',i)
            try:
                page.wait_for_function("""n=>vid.readyState>=2&&!vid.seeking&&vid.paused&&
                 vid.currentSrc.endsWith('warden'+padded(n)+'.mp4') && Math.abs(vid.duration-3)<.02 &&
                 vid.videoWidth===1280 && vid.videoHeight===720 && frame()===activeFilm()[3]+1""",arg=i)
            except Exception:
                print('Clip failure',i,page.evaluate('[vid.currentSrc,vid.readyState,vid.videoWidth,vid.currentTime,vid.duration,vid.paused,vid.seeking,frame(),activeFilm()[3]]'),issues[:2])
                raise
            assert bool(page.locator('#map').is_visible())==bool(i>=54 or i%3)
            assert page.evaluate('ticket(f,v)')==i
            assert page.evaluate('location.hash===route()')
            assert page.evaluate("""$('lensCue').hidden===(all[f].host!==5)&&
                $('lateCue').hidden===(face()?.answer!==3)&&
                $('fieldCues').hidden===($('lensCue').hidden&&$('lateCue').hidden)""")
            page.locator('#ahead').click()
            page.wait_for_function("!vid.seeking && frame()===activeFilm()[3]+2")
            page.locator('#back').click()
            page.wait_for_function("!vid.seeking && frame()===activeFilm()[3]+1")
            films+=1
            if (i>=54 or i%3) and page.evaluate("Boolean(poster())"):
                page.locator('#picture').click()
                page.wait_for_function("$('still').complete&&$('still').naturalWidth===(v===3?1280:1920)&&$('still').naturalHeight===(v===3?720:1920)")
                page.locator('#surface').click()
                page.wait_for_function("art.open&&$('large').complete&&$('large').naturalWidth===(v===3?1280:1920)")
                if i==1:capture('Model')
                if i==71:capture('Nautilus')
                page.keyboard.press('Escape')
                page.locator('#picture').click()
                arts+=1
        assert partial or (films==72 and arts==54)
        page.locator('#q').fill('Tide Monarch')
        assert page.evaluate('f===15&&v===3&&ticket(f,v)===69')
        page.locator('#coach').click()
        assert page.evaluate("coaching&&$('route').innerHTML.includes('WARDEN')")
        capture('MovingRoute')
        page.keyboard.press('r')
        assert page.evaluate("!coaching&&$('route').children.length===0")
        page.locator('#q').fill('cadence')
        assert page.locator('#roster>button').count()==3
        page.locator('#q').fill('Kilnjaw')
        assert page.locator('#roster>button').count()==1 and page.inner_text('#title')=='Kilnjaw'
        page.locator('#q').fill('NOT AN OPPONENT')
        assert page.locator('#empty').is_visible()
        page.locator('#q').fill('')
        page.locator('#groups>button').nth(2).click()
        assert page.locator('#roster>button').count()==3
        page.locator('#groups>button').first.click()
        page.evaluate("pick(0,1,0);document.activeElement.blur()")
        page.keyboard.press('ArrowRight')
        assert page.evaluate('v')==2
        page.keyboard.press('e')
        assert page.evaluate('p')==1
        page.keyboard.press('Enter')
        assert page.evaluate('Boolean(round)')
        page.keyboard.press('Escape')
        assert not page.evaluate('Boolean(round)')
        def heartbeat():
            page.evaluate("""()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve(true))))""")
        def press(n):
            page.evaluate("i=>window.edge=[i]",n);heartbeat()
            page.evaluate("window.edge=[]");heartbeat()
        page.evaluate("pick(0,1,0);window.gamepad=[0,0];window.edge=[15]")
        heartbeat()
        assert page.evaluate('v===1&&!armed')
        page.evaluate("window.edge=[]");heartbeat()
        press(15);assert page.evaluate('f===0&&v===2')
        press(15);assert page.evaluate('f===0&&v===3')
        press(8);assert page.evaluate('coaching')
        press(8);assert page.evaluate('!coaching')
        press(15);assert page.evaluate('f===0&&v===0')
        press(14);assert page.evaluate('f===0&&v===3')
        press(14);assert page.evaluate('f===0&&v===2')
        press(5);assert page.evaluate('p===1')
        press(0);assert page.evaluate('Boolean(round)')
        page.evaluate("window.gamepad=null");heartbeat()
        assert not page.evaluate('Boolean(round)')
        page.evaluate('window.gamepad=[0,0];window.edge=[0]');heartbeat()
        assert not page.evaluate('Boolean(round)')
        page.evaluate("window.edge=[]");heartbeat()
        press(0);press(1)
        assert not page.evaluate('Boolean(round)')
        page.evaluate("window.gamepad=null;pick(0,1,0)");heartbeat()
        page.locator('#controls').click()
        assert page.locator('#help').is_visible()
        page.keyboard.press('Escape')
        widths=[1920,1536,1440,1366,1280,1180,1121,1119,1024,931,916,768,726,720,560,390,360,320]
        for w in widths:
            page.set_viewport_size({'width':w,'height':920 if w<768 else 960})
            page.evaluate('pick(0,1,2);window.scrollTo(0,0)')
            heartbeat()
            if w in (390,768,1280):capture('Drill'+str(w))
            for i in [0,10,43,49,53,58,66,70,71]:
                page.evaluate('n=>pick(...address(n),2)',i)
                bad=page.evaluate("""()=>['html','main','#drill','#story','#forms','#groups','.track','#media'].filter(s=>{
                  const a=document.querySelector(s);return a.scrollWidth>a.clientWidth+2
                })""")
                assert not bad,(i,w,bad)
        page.set_viewport_size({'width':1520,'height':920})
        if not partial:
            page.goto(path.as_uri()+'#fight/71/1')
            page.reload()
            page.wait_for_function("f===17&&v===3&&p===1&&vid.readyState>=2&&!vid.seeking&&vid.paused")
            page.locator('#next').click()
            assert page.evaluate('f===0&&v===0&&ticket(f,v)===0')
        page.goto(path.as_uri()+'#fight/1/2')
        page.reload()
        page.wait_for_function("f===0&&v===1&&p===2&&vid.readyState>=2&&!vid.seeking&&vid.paused")
        page.locator('#player').click()
        page.wait_for_function("!vid.paused&&vid.currentTime>1")
        page.locator('#speed').click();assert page.evaluate('vid.playbackRate===.5')
        page.locator('#cue').click();page.wait_for_function("!vid.seeking&&frame()===activeFilm()[3]+1&&vid.paused")
        page.locator('#begin').click()
        page.mouse.move(60,60)
        page.keyboard.down('Space')
        page.wait_for_function("round.medals>=1")
        page.keyboard.up('Space')
        page.keyboard.press('Escape')
        check_live_inputs(page,path)
        assert not issues,issues[:5]
        b.close()
        print('PASS',films,'movies,',arts,'portraits, 72 routes, 972 cast counters, 162 phases, 1072626 static and 777924 swept native collision samples,',len(widths),'widths, controller reconnect, keyboard, mouse, seeks and offline mode')
        print('PASS',loop[3],'live prompts,',cue_edges,'counter boundaries,',layouts,'active layouts, keyboard / simulated Xbox / touch counters')
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--page',type=Path,default=ROOT/'Previews'/'Wardens.html')
    parser.add_argument('--draft',action='store_true')
    parser.add_argument('--out',type=Path)
    a=parser.parse_args()
    page=ROOT/'Saved'/'Release14'/'WardensTest'/'Wardens.html' if a.draft else a.page
    check(page.resolve(),a.out,a.draft)
