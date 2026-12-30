"""Smoke-test the twelve offline planning tools from source or a Windows installation."""
import argparse
import os
from pathlib import Path
from urllib.parse import unquote,urlsplit
from playwright.sync_api import sync_playwright
from StartBook import PLANNERS

def check(ok,msg):
    if not ok:raise ValueError(msg)

def verify(browser,root):
    folder=root/'Handbook' if (root/'Handbook').is_dir() else root/'Previews'
    problems=[]
    seen=set()
    def examine(name,page):
        page.on('pageerror',lambda e:problems.append((name,str(e)[:200])))
        def local_only(route):
            url=route.request.url
            if url.startswith(('file:','data:','blob:')):
                route.continue_()
            else:
                problems.append((name,'unexpected network request',url[:64]))
                route.abort()
        page.route('**/*',local_only)
        page.set_default_timeout(25000)
        source=folder/(name+'.html')
        response=page.goto(source.as_uri(),wait_until='load',timeout=60000)
        check(response is None or response.ok,name+' navigation')
        page.wait_for_function('document.body && document.body.innerText.trim().length>40')
        for w,h in ((1366,768),(1024,768),(390,844)):
            page.set_viewport_size(dict(width=w,height=h))
            page.evaluate("new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))")
            state=page.evaluate("""()=>({
              title:document.title,
              width:document.documentElement.scrollWidth,
              broken:[...document.images].filter(x=>x.currentSrc&&x.complete&&!x.naturalWidth).length,
              links:[...document.links].map(e=>e.getAttribute('href')).filter(x=>x&&!x.startsWith('#')&&!x.startsWith('blob:')&&!x.startsWith('data:')),
              interactive:[...document.querySelectorAll('button,input,a[href],select,[tabindex],canvas')].filter(e=>e.getBoundingClientRect().width>0).length,
            })""")
            check('fluxfall' in state['title'].lower() and state['interactive']>0,(name,w,'no controls'))
            if state['broken']:problems.append((name,w,'images',state['broken']))
            if state['width']>w+2:problems.append((name,w,'overflow',state['width']))
            for href in state['links']:
                url=urlsplit(href)
                target=(folder/unquote(url.path)).resolve()
                if url.scheme or url.netloc or not target.is_relative_to(root) or not target.is_file():
                    problems.append((name,w,'bad link',href[:140]))
                else:seen.add((name,href))
        return len([s for s in seen if s[0]==name])
    for name in PLANNERS:
        pg=browser.new_page(viewport={'width':1366,'height':768},reduced_motion='reduce')
        try: print(name,examine(name,pg),'local destinations',flush=True)
        finally:pg.close()
    check(not problems,problems[:20])
    print('PASS',len(PLANNERS),'offline planners at three widths,',len(seen),'relative links')

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('root',nargs='?',type=Path,default=Path(__file__).resolve().parents[1])
    args=ap.parse_args()
    with sync_playwright() as pw:
        options=[Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',
                 Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
        app=next((str(p) for p in options if p.is_file()),None)
        browser=pw.chromium.launch(headless=True,executable_path=app,args=['--disable-gpu','--disable-background-networking'])
        try:verify(browser,args.root.resolve())
        finally:browser.close()

if __name__=='__main__':main()
