"""Verify an offline Warden book and its controller, videos and native hit footprints."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import argparse,os,sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Rounds'))
from WardenFilms import warden_files
def check(path,shots,partial=False):
    if shots:shots.mkdir(parents=True,exist_ok=True)
    if not partial:assert len(warden_files(path.parent/'WardenMedia',ROOT))==90
    with sync_playwright() as api:
        target=next((str(p) for p in (Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),Path(api.chromium.executable_path)) if p.is_file()),None)
        b=api.chromium.launch(headless=True,executable_path=target,args=['--disable-gpu','--disable-background-networking'])
        page=b.new_page(viewport={'width':1440,'height':940},reduced_motion='reduce',offline=True)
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
        assert counts==[78,117684,733902],counts
        loop=page.evaluate("""()=>{
          const actions=new Set();let n=0,phases=0;
          for(const i of ids)for(let j=1;j<3;j++)for(let h=0;h<3;h++){
            f=i;v=j;p=h;
            const d=face(),c=d.answer;
            actions.add(c);step=0;loadMap();begin();
            for(let k=0;k<6;k++){
              if(step!==k||$('timeline').children.length!==6||$('attack').textContent!==lib.labels[Math.floor(profile().turns[k]/6)])throw new Error('step');
              if(c===0)physical=true;
              if(c===1)counter();
              if(c===2)stick=[1,0];
              if(c===3){while(player.remaining>.35)advance(1/120);counter()}
              for(let t=0;t<360&&round&&after===null;t++)advance(1/120);
              if(k<5){
                if(!round||round.medals!==k+1)throw new Error('medal '+[i,j,h,k,c]);
                while(after!==null)advance(.05);
              }
              n++
            }
            if(round||!$('verdict').textContent.startsWith('6 counters'))throw new Error('not six');
            phases++;
          }
          f=0;v=1;p=0;step=0;loadMap();begin();
          while(after===null)advance(1/60);
          if(round.hit!==1)throw new Error('stationary');
          while(after!==null)advance(.05);
          drag=[1120,1120];
          while(after===null)advance(1/60);
          if(round.avoided!==1)throw new Error('escape');
          stop();return [actions.size,n,phases]
        }""")
        assert loop==[4,648,108],loop
        paths=page.evaluate("films.map(x=>Boolean(x))")
        films=arts=0
        for i,exists in enumerate(paths[:54]):
            if not exists:
                assert partial
                continue
            page.evaluate('n=>pick(Math.floor(n/3),n%3,n%3)',i)
            try:
                page.wait_for_function("""n=>vid.readyState>=2&&!vid.seeking&&vid.paused&&
                 vid.currentSrc.endsWith('warden'+padded(n)+'.mp4') && Math.abs(vid.duration-3)<.02 &&
                 vid.videoWidth===1280 && vid.videoHeight===720 && frame()===activeFilm()[3]+1""",arg=i)
            except Exception:
                print('Clip failure',i,page.evaluate('[vid.currentSrc,vid.readyState,vid.videoWidth,vid.currentTime,vid.duration,vid.paused,vid.seeking,frame(),activeFilm()[3]]'),issues[:2])
                raise
            assert bool(page.locator('#map').is_visible())==bool(i%3)
            page.locator('#ahead').click()
            page.wait_for_function("!vid.seeking && frame()===activeFilm()[3]+2")
            page.locator('#back').click()
            page.wait_for_function("!vid.seeking && frame()===activeFilm()[3]+1")
            films+=1
            if i%3 and page.evaluate("Boolean(poster())"):
                page.locator('#picture').click()
                page.wait_for_function("$('still').naturalWidth===1920&&$('still').naturalHeight===1920")
                page.locator('#surface').click()
                page.wait_for_function("art.open&&$('large').complete&&$('large').naturalWidth===1920")
                if i==1:capture('Model')
                page.keyboard.press('Escape')
                page.locator('#picture').click()
                arts+=1
        assert partial or (films==54 and arts==36)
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
            for i in [0,10,43,49,53]:
                page.evaluate('n=>pick(Math.floor(n/3),n%3,2)',i)
                bad=page.evaluate("""()=>['html','main','#drill','#story','#forms','#groups','.track','#media'].filter(s=>{
                  const a=document.querySelector(s);return a.scrollWidth>a.clientWidth+2
                })""")
                assert not bad,(i,w,bad)
        page.set_viewport_size({'width':1520,'height':920})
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
        assert not issues,issues[:5]
        b.close()
        print('PASS',films,'movies,',arts,'portraits, 54 routes, 648 cast counters, 108 phases, 733902 native collision samples,',len(widths),'widths, controller reconnect, keyboard, mouse, seeks and offline mode')
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--page',type=Path,default=ROOT/'Previews'/'Wardens.html')
    parser.add_argument('--draft',action='store_true')
    parser.add_argument('--out',type=Path)
    a=parser.parse_args()
    page=ROOT/'Saved'/'Release13'/'WardensTest'/'Wardens.html' if a.draft else a.page
    check(page.resolve(),a.out,a.draft)
