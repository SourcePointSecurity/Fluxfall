"""Headless, offline operator workshop checks.

Use --require-hd for a full check of every 1280x720 source JPEG. With
--compare PATH_TO_FFMPEG also verify the timing and visual match of all
5,040 encoded frames. The comparison needs NumPy and a local FFmpeg.
"""
import argparse,base64,json,os,re,shutil,struct,subprocess,sys,tempfile
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Rounds'))
from PilotFilms import operator_files
from Editions import OPERATORS

LAST=OPERATORS-1
CETO=50
CETO_CUE=41
WIDTHS=(1920,1601,1600,1599,1451,1450,1440,1280,1221,1220,1190,
        1060,1059,1058,1031,1030,1020,961,960,935,768,671,670,
        620,570,470,391,390,371,370,360,320)

def portraits(page):
    # Match the native filenames, including the portraits for the first 12.
    view=(ROOT/'Source/Flux/CrewPanel.cpp').read_text('utf-8-sig')
    table=view.split('const TCHAR* Files[]={',1)[1].split('};',1)[0]
    names=re.findall(r'TEXT\("([A-Za-z0-9]+\.png)"\)',table)
    assert len(names)==len(set(names))==OPERATORS
    assert all(name.startswith('Keel') for name in names[:12])
    source=page.read_text('utf8')
    start=source.index('id="portraits">')+len('id="portraits">')
    images,stop=json.JSONDecoder().raw_decode(source,start)
    assert source.startswith('</script>',stop) and len(images)==OPERATORS
    for name,image in zip(names,images):
        header,payload=image.split(',',1)
        assert header=='data:image/png;base64'
        assert base64.b64decode(payload,validate=True)==(ROOT/'Content/Portraits'/name).read_bytes(),name
    print(f'PASS {OPERATORS} workshop portraits match the game files')

def high_definition(files):
    from StageReels import check
    for file in files:
        source=ROOT/'Content/Reels'/(file.stem+'.ffr')
        with source.open('rb') as reel:
            tag,w,h,hz,n=struct.unpack('<5I',reel.read(20))
        assert (w,h,hz,n)==(1280,720,18,84),(file.stem,w,h,hz,n)
        # Verify JPEG dimensions and frame coverage independently of the header.
        check(source,thorough=True)
    print(f'PASS {84*len(files):,} source frames at 1280x720 and 18 fps')

def compare(files,exe):
    import numpy as np
    from CrewFilms import unpack
    command=[exe,'-nostdin','-hide_banner','-threads','1','-filter_threads','1','-loglevel','info','-nostats']
    output=['-map','0:v:0','-vf','scale=160:90:flags=area,format=gray','-threads','1','-f','rawvideo','pipe:1']
    def frames(file,raw=None):
        feed=['-f','mjpeg','-framerate','18','-i','pipe:0'] if raw is not None else ['-i',str(file)]
        result=subprocess.run(command+feed+output,input=raw,check=True,capture_output=True,timeout=60)
        stream=result.stderr.decode('utf8','replace').split('Stream mapping:',1)[0]
        assert 'Audio:' not in stream and len(result.stdout)==84*90*160,(file,stream)
        if raw is None:
            assert all(value in stream for value in ('960x540','18 fps','h264')),(file,stream)
        return np.frombuffer(result.stdout,dtype=np.uint8).astype(np.float32).reshape(84,-1)
    worst=0.
    lowest=1.
    for i,file in enumerate(files):
        raw,_,length,hz=unpack(i)
        assert (length,hz)==(84,18)
        native=frames(file,raw)
        encoded=frames(file)
        delta=np.abs(encoded-native).mean(axis=1)
        a=native-native.mean(axis=1,keepdims=True)
        b=encoded-encoded.mean(axis=1,keepdims=True)
        corr=(a*b).sum(axis=1)/np.sqrt((a*a).sum(axis=1)*(b*b).sum(axis=1))
        # Allow the normal JPEG to H.264 conversion. A wrong source, blank
        # frame, or mismatched cut should stand out at this reduced size.
        assert np.isfinite(corr).all() and corr.min()>.99 and delta.max()<3,(
            file,int(np.argmin(corr)),float(corr.min()),int(np.argmax(delta)),float(delta.max()))
        worst=max(worst,float(delta.max()))
        lowest=min(lowest,float(corr.min()))
    print(f'PASS {84*len(files):,} frame pairs at 160x90 luma, max mean error {worst:.3f}/255, '
          f'min correlation {lowest:.5f}, silent H.264 at 960x540 and 18 fps')

def main():
    if not __debug__:raise SystemExit('Run without -O to keep verification enabled.')
    arg=argparse.ArgumentParser(description=__doc__)
    arg.add_argument('--page',type=Path,default=ROOT/'Previews'/'Crew.html')
    arg.add_argument('--out',type=Path)
    arg.add_argument('--compare',metavar='PATH_TO_FFMPEG')
    arg.add_argument('--require-hd',action='store_true')
    a=arg.parse_args()
    if a.compare and not shutil.which(a.compare):arg.error('Specify the path to a local FFmpeg.')
    if a.out:a.out.mkdir(parents=True,exist_ok=True)
    files=operator_files(a.page.resolve().parent/'CrewMedia',ROOT)
    assert len(files)==OPERATORS
    portraits(a.page)
    if a.require_hd:high_definition(files)
    if a.compare:compare(files,shutil.which(a.compare))
    # Give the browser an isolated, local profile like the class workshop.
    scratch=a.out or ROOT/'Saved'
    scratch.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='crew-qa-',dir=scratch) as temp:
        os.environ['TEMP']=os.environ['TMP']=os.environ['TMPDIR']=str(Path(temp).resolve())
        workshop(a)

def workshop(a):
    with sync_playwright() as pw:
        target=next((p for p in (Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),Path(pw.chromium.executable_path)) if p.is_file()),None)
        browser=pw.chromium.launch(headless=True,executable_path=target,args=['--disable-gpu','--disable-accelerated-video-decode','--disable-background-networking'])
        page=browser.new_page(viewport={'width':1600,'height':1010},offline=True,reduced_motion='reduce')
        problems=[]
        page.on('pageerror',lambda exc:problems.append(str(exc)))
        page.on('console',lambda msg:problems.append(msg.text[:160]) if msg.type=='error' else None)
        page.on('request',lambda req:problems.append(req.url[:100])
                if not req.url.startswith(('file:','data:','blob:')) else None)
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
        def frame(i,paused=True,stamp=1.68):
            page.wait_for_function("""([i,paused,stamp])=>{const v=document.querySelector('#pilotVideo');
                return v.currentSrc.endsWith('/pilot'+('0'+i).slice(-2)+'.mp4')&&v.readyState>=2&&
                Math.abs(v.duration-84/18)<.08&&v.videoWidth===960&&v.videoHeight===540&&!v.seeking&&
                (paused?v.paused&&Math.abs(v.currentTime-stamp)<.025:!v.paused&&v.currentTime>.1)}""",arg=[i,paused,stamp],timeout=10000)
            name=page.locator('#name').text_content()
            power=page.locator('#power').text_content()
            assert page.locator('#filmTitle').text_content()==power
            assert page.locator('#filmName').text_content()==f'{i+1:02d} / {OPERATORS}     {name}'
            assert page.locator('#pilotVideo').get_attribute('aria-label')==f'{name} demonstrating {power}'
            if i==CETO:assert (name.lower(),power.lower())==('ceto','wellspring')
            if i==59:assert (name.lower(),power.lower())==('yara','vortex')
        assert not problems,problems
        assert page.locator('#roster button').count()==OPERATORS
        assert page.locator('#roster img').count()==OPERATORS
        assert page.evaluate("()=>[...document.querySelectorAll('#roster img')].every(i=>i.complete&&i.naturalWidth>95)")
        page.locator('#roster button').first.click()
        click('watchPower')
        frame(0)
        for i in range(OPERATORS):
            if i:click('pilotNext')
            frame(i)
            if i==24:shot('Healing')
            if i in (11,12,21,22,47,48,CETO,LAST):
                click('forwardFrame')
                assert abs(page.locator('#pilotVideo').evaluate('v=>v.currentTime')-1.68-1/18)<.01
                page.keyboard.press('ArrowLeft')
                frame(i)
            if i==47:shot('Bloom')
            if i==CETO:
                # The retake has three simultaneous springs at frame 41.
                steps=CETO_CUE-int(1.68*18)
                for _ in range(steps):page.keyboard.press('ArrowRight')
                frame(i,stamp=1.68+steps/18)
                shot('Wellspring')
                for _ in range(steps):page.keyboard.press('ArrowLeft')
                frame(i)
            if i==LAST:shot('LastPilot')
        print(f'PASS all {OPERATORS} clips, matching source, power, accessible label, pause, Ceto seek and return')
        page.keyboard.press(']');frame(0)
        page.keyboard.press('[');frame(LAST)
        # Several swaps in one event loop must leave only the final source.
        page.evaluate("""()=>{for(let i=0;i<3;i++){
            document.querySelector('#pilotNext').click();
            document.querySelector('#pilotPrev').click()
        }}""")
        frame(LAST)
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
        key(3);frame(LAST)
        key(5);frame(0)
        key(4);frame(LAST)
        key(15)
        assert page.locator('#pilotVideo').evaluate("v=>v.currentTime>1.72")
        key(14);frame(LAST)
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
        click('watchPower');frame(LAST,False);click('filmExit')
        page.wait_for_timeout(90);page.emulate_media(reduced_motion='reduce')
        # Check the first and last size on both sides of every roster reflow.
        # A switch in a movie must reveal its button without scrolling the page.
        for width in WIDTHS:
            page.set_viewport_size({'width':width,'height':970})
            page.evaluate('window.scrollTo(0,0)')
            issue=page.evaluate("""async()=>{
              await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
              const rect=e=>e.getBoundingClientRect(),list=document.querySelector('#roster');
              const tiles=[...list.children],errors=[];
              const fits=tile=>rect(tile).top>=rect(list).top-1&&rect(tile).bottom<=rect(list).bottom+1;
              if(!fits(tiles.at(-1)))errors.push('lost selection after resize');
              for(const tile of tiles){
                const pilot=tile.innerText.trim();
                tile.click();
                if(!fits(tile)||tile.getAttribute('aria-pressed')!=='true')errors.push([pilot,'offscreen']);
                if(tile.scrollWidth>tile.clientWidth+3)errors.push([pilot,'tile overflow']);
                const button=rect(document.querySelector('#watchPower'));
                for(const id of ['name','role']){
                  const range=document.createRange();
                  range.selectNodeContents(document.getElementById(id));
                  for(const r of range.getClientRects())
                    if(Math.min(r.right-button.left,button.right-r.left,r.bottom-button.top,button.bottom-r.top)>0)
                      errors.push([pilot,id,'overlap']);
                }
                if(window.scrollY!==0)errors.push([pilot,'page scroll',window.scrollY]);
                if(errors.length>=3)break;
              }
              for(const el of document.querySelectorAll('.node,.pair,section,details,#stats'))
                if(el.offsetWidth&&el.scrollWidth>el.clientWidth+3)errors.push(['overflow',el.innerText.slice(0,32)]);
              if(document.documentElement.scrollWidth>innerWidth)errors.push('viewport overflow');
              return errors.slice(0,4);
            }""")
            assert not issue,(width,issue)
            if width in (1440,671,390):shot('Desk'+str(width))
            click('watchPower');frame(LAST)
            assert page.locator('#pilotMovie').evaluate('d=>d.scrollWidth<=d.clientWidth+2'),width
            if width in (1440,390):shot('Film'+str(width))
            if width in (1440,671,390):
                top=page.evaluate('window.scrollY')
                key(5);frame(0)
                assert page.locator('#roster').evaluate('p=>p.scrollTop<=1')
                key(4);frame(LAST)
                assert page.locator('#roster').evaluate('p=>p.scrollTop+p.clientHeight>=p.scrollHeight-1')
                assert abs(page.evaluate('window.scrollY')-top)<1
            click('filmExit');page.wait_for_timeout(55)
        assert not problems,problems
        print(f'PASS offline controls, {len(WIDTHS)} widths, {len(WIDTHS)*OPERATORS} roster and profile layouts')
        browser.close()
if __name__=='__main__':main()
