"""Headless operator workshop and film checks. No network, gamepad or profile access."""
import argparse,os,sys
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Rounds'))
from PilotFilms import operator_files
def main():
    arg=argparse.ArgumentParser()
    arg.add_argument('--page',type=Path,default=ROOT/'Previews'/'Crew.html')
    arg.add_argument('--out',type=Path)
    a=arg.parse_args()
    if a.out:a.out.mkdir(parents=True,exist_ok=True)
    assert len(operator_files(a.page.resolve().parent/'CrewMedia',ROOT))==48
    with sync_playwright() as pw:
        target=next((p for p in (Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),Path(pw.chromium.executable_path)) if p.is_file()),None)
        browser=pw.chromium.launch(headless=True,executable_path=target,args=['--disable-gpu','--disable-background-networking'])
        page=browser.new_page(viewport={'width':1600,'height':1010},offline=True,reduced_motion='reduce')
        problems=[]
        page.on('pageerror',lambda exc:problems.append(str(exc)))
        page.on('console',lambda msg:problems.append(msg.text[:160]) if msg.type=='error' else None)
        page.add_init_script("""
          window.plugged=false;window.buttons=[];
          Object.defineProperty(navigator,'getGamepads',{value:()=>window.plugged?[{
            index:0,id:'QA',mapping:'standard',connected:true,axes:[0,0,0,0],buttons:Array.from({length:17},(_,j)=>({pressed:window.buttons.includes(j)}))
          }]:[]});
        """)
        page.goto(a.page.resolve().as_uri(),wait_until='load',timeout=120000)
        def shot(name):
            if a.out:page.screenshot(path=str(a.out/(name+'.png')))
        def click(id):page.locator('#'+id).click()
        def active():return page.locator('#pilotMovie').evaluate('p=>p.open')
        def key(i):
            page.evaluate('(k)=>window.buttons=[k]',i)
            page.wait_for_timeout(135)
            page.evaluate('()=>window.buttons=[]')
            page.wait_for_timeout(85)
        def frame(i,paused=True):
            page.wait_for_function("""([i,paused])=>{const v=document.querySelector('#pilotVideo');
                return v.currentSrc.endsWith('/pilot'+('0'+i).slice(-2)+'.mp4')&&v.readyState>=2&&
                Math.abs(v.duration-84/18)<.08&&v.videoWidth===960&&v.videoHeight===540&&!v.seeking&&
                (paused?v.paused&&Math.abs(v.currentTime-1.68)<.03:!v.paused&&v.currentTime>.1)}""",arg=[i,paused],timeout=10000)
            assert page.locator('#filmTitle').text_content()==page.locator('#power').text_content()
        assert not problems,problems
        assert page.locator('#roster button').count()==48
        assert page.evaluate("()=>[...document.querySelectorAll('#roster img')].every(i=>i.complete&&i.naturalWidth>95)")
        page.locator('#roster button').first.click()
        click('watchPower')
        frame(0)
        for i in range(48):
            if i:click('pilotNext')
            frame(i)
            assert page.locator('#filmName').text_content().endswith(page.locator('#name').text_content())
            if i==24:shot('Healing')
            if i in (21,22,47):
                click('forwardFrame')
                assert abs(page.locator('#pilotVideo').evaluate('v=>v.currentTime')-1.68-1/18)<.01
                page.keyboard.press('ArrowLeft')
                frame(i)
            if i==47:shot('Bloom')
        print('PASS all 48 clips loaded and paused, matching name, power and source')
        page.keyboard.press(']');frame(0)
        page.keyboard.press('[');frame(47)
        page.locator('#pilotSpeed').select_option('.5')
        assert page.locator('#pilotVideo').evaluate("v=>v.playbackRate")==.5
        page.keyboard.press('Escape')
        page.wait_for_timeout(170)
        assert not active() and not page.locator('#pilotVideo').get_attribute('src')
        assert page.evaluate("document.activeElement.id==='watchPower'")
        page.evaluate('window.buttons=[3];window.plugged=true')
        page.wait_for_timeout(160)
        assert not active()
        page.evaluate('window.buttons=[]')
        page.wait_for_timeout(180)
        key(3);frame(47)
        key(5);frame(0)
        key(4);frame(47)
        key(15)
        assert page.locator('#pilotVideo').evaluate("v=>v.currentTime>1.72")
        key(14);frame(47)
        key(0)
        assert page.locator('#pilotVideo').evaluate("v=>!v.paused&&v.currentTime>1.71")
        page.evaluate('window.plugged=false')
        page.wait_for_timeout(150)
        page.evaluate('window.buttons=[1];window.plugged=true')
        page.wait_for_timeout(150)
        assert active()
        page.evaluate('window.buttons=[]')
        page.wait_for_timeout(150);key(1)
        assert not active()
        print('PASS keyboard, film seeking, half speed, gamepad simulation, held reconnect, return focus')
        page.emulate_media(reduced_motion='no-preference')
        click('watchPower');frame(47,False);click('filmExit')
        page.wait_for_timeout(90);page.emulate_media(reduced_motion='reduce')
        for width in (1920,1600,1440,1280,1190,1060,1020,935,768,620,470,390,360,320):
            page.set_viewport_size({'width':width,'height':970})
            page.evaluate('window.scrollTo(0,0)')
            issue=page.evaluate("""()=>{
              const q=s=>document.querySelector(s).getBoundingClientRect(),a=q('#watchPower'),b=q('#name');
              const name=document.createRange();name.selectNodeContents(document.getElementById('name'));
              const over=Array.from(document.querySelectorAll('#roster button,.node,.pair,section,details,#stats')).filter(e=>e.offsetWidth&&e.scrollWidth>e.clientWidth+3).map(e=>e.innerText.substring(0,32));
              return [Math.max(0,document.documentElement.scrollWidth-innerWidth),Math.max(0,name.getBoundingClientRect().right-a.left),over.slice(0,3)];
            }""")
            assert issue[0]==0 and issue[1]==0 and not issue[2],(width,issue)
            if width in (1440,390):shot('Desk'+str(width))
            click('watchPower');frame(47)
            assert page.locator('#pilotMovie').evaluate('d=>d.scrollWidth<=d.clientWidth+2'),width
            if width in (1440,390):shot('Film'+str(width))
            click('filmExit');page.wait_for_timeout(55)
        assert not problems,problems
        print('PASS autocast, offline controls, 14 desktop and phone widths')
        browser.close()
if __name__=='__main__':main()
