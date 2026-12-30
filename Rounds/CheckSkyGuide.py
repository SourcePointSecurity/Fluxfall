"""Exercise the two Skystep jump lessons offline, including relocated Windows copies.

Run python -B Rounds/CheckSkyGuide.py [path/to/Skystep.html]. The browser uses
an isolated profile with software decoding. No Unreal process is started.
"""
import argparse
import os
from pathlib import Path
import re

from bs4 import BeautifulSoup
from playwright.sync_api import sync_playwright

from SkyGuide import DEFAULT, LESSONS, render

FILES = {
    "field": ("SkystepRun121.mp4", "SkystepApproach121.png"),
    "range": ("SkyRange121.mp4", "SkyRangeLaunch121.png"),
}
WIDTHS = (1440, 1280, 1121, 1120, 1024, 936, 935, 768, 736, 735, 596, 595, 390, 385, 320)


def static_checks(path):
    html = path.read_text(encoding="utf-8")
    assert html == render(), f"Outdated Skystep.html at {path}. Rebuild with Rounds/SkyGuide.py."
    assert not re.search(r"(?i)(?:https?:|file:|[a-z]:[/\\]|@import\b|url\s*\(|\b(?:fetch|import)\s*\()", html)
    doc = BeautifulSoup(html, "html.parser")
    ids = [el["id"] for el in doc.select("[id]")]
    assert len(ids) == len(set(ids)) and len(doc.select("h1")) == 1
    for label in ("aria-controls", "aria-describedby", "aria-labelledby"):
        for el in doc.select("[" + label + "]"):
            assert all(key in ids for key in el[label].split()), el[label]
    assert not doc.select("[href],[srcset],:not(video)[src]")
    assert len(doc.select("video")) == len(doc.select('[role="tab"]')) == len(FILES)
    for spec in LESSONS:
        tag = spec["id"]
        movies = doc.select(f"#{tag} video")
        assert len(movies) == 1
        movie = movies[0]
        assert (movie["src"], movie["poster"]) == FILES[tag]
        assert movie["preload"] == "none" and not movie.has_attr("autoplay")
        assert all(a in movie.attrs for a in ("controls", "muted", "playsinline"))
        for name in FILES[tag]:
            asset = path.parent / name
            assert asset.resolve().parent == path.parent and asset.is_file() and asset.stat().st_size > 2000, name
        steps = doc.select(f"#{tag} .step")
        assert [b["aria-keyshortcuts"] for b in steps] == ["1", "2", "3"]
        assert [float(b["data-time"]) for b in steps] == list(spec["cues"])
        assert all(b["aria-controls"] == movie["id"] for b in steps)


def check_layout(page, screens):
    for width in WIDTHS:
        page.set_viewport_size({"width": width, "height": 844 if width < 950 else 900})
        for tag in FILES:
            page.locator("#tab-" + tag).click()
            for device in ("pad", "keys"):
                page.locator(f"[data-mode={device}]").click()
                info = page.evaluate("""([tag,device])=>{
                    const panel = document.getElementById(tag);
                    const visible = e => e.getClientRects().length > 0;
                    const rect = e => e.getBoundingClientRect();
                    const bad = [...document.querySelectorAll('button,select,video,.line,.explain,.notes p')]
                      .filter(visible).filter(el=> {
                        const box=rect(el);
                        return box.left<-.6 || box.right>innerWidth+.6 || el.scrollWidth>el.clientWidth+1 ||
                          (el.matches('button,select') && box.height < 43.5);
                      }).map(e=>e.innerText.slice(0,25));
                    const prompts = [...panel.querySelectorAll('kbd')];
                    const view = rect(panel.querySelector('video'));
                    return [document.documentElement.scrollWidth-innerWidth, bad,
                      prompts.every(k=>visible(k)===k.classList.contains(device)),
                      document.querySelector('[data-mode][aria-pressed="true"]').dataset.mode,
                      Math.abs(view.height*16/9 - view.width),
                      [...panel.querySelectorAll('.step')].every(visible)];
                }""", [tag, device])
                assert info[0] <= 1 and info[1] == [] and info[2] and info[3] == device and info[4] < 1 and info[5], (width, tag, device, info)
                if screens and (width, device) in {(1440, "pad"), (320, "keys")}:
                    page.evaluate("window.scrollTo(0,0)")
                    page.screenshot(path=str(screens / f"{tag}-{width}.png"), full_page=True)
    page.set_viewport_size({"width": 1440, "height": 960})


def exercise(browser, path, screens=None):
    errors, requests = [], set()
    page = browser.new_page(viewport={"width": 1440, "height": 960}, offline=True, service_workers="block",
                            reduced_motion="reduce", device_scale_factor=1)
    page.set_default_timeout(12000)
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.on("console", lambda m: errors.append(m.text[:200]) if m.type == "error" else None)
    page.on("request", lambda r: requests.add(r.url))
    page.on("requestfailed", lambda r: errors.append((r.url, r.failure))
            if r.failure != "net::ERR_ABORTED" else None)
    page.goto(path.as_uri(), wait_until="load")
    assert page.locator("#tab-field[aria-selected=true]").count() == 1
    assert page.locator("[data-mode=pad][aria-pressed=true]").count() == 1
    assert page.evaluate("""async()=>{
        for(const video of document.querySelectorAll('video')){
            if (!video.paused || !video.muted || !video.controls) return false;
            const cover=new Image();
            cover.src=video.poster;
            await cover.decode();
            if (cover.naturalWidth<1200 || cover.naturalWidth*9!==cover.naturalHeight*16) return false;
        }
        return true;
    }"""), "Unusable poster, silent mode or initial playback"
    check_layout(page, screens)
    tabs = page.locator('[role=tab]')
    tabs.last.focus()
    for key, dest in (("Home", "field"), ("End", "range"), ("ArrowRight", "field"),
                      ("ArrowRight", "range"), ("ArrowLeft", "field")):
        page.keyboard.press(key)
        assert page.locator(f"#tab-{dest}[aria-selected=true]:focus").count() == 1
        assert page.locator("[role=tabpanel]:visible").get_attribute("id") == dest
    page.locator("[data-mode=pad]").click()
    page.evaluate("""()=>{
        for (const video of document.querySelectorAll('video')){
            video.seeks=[];
            video.addEventListener('seeking',()=>video.seeks.push(video.currentTime));
        }
    }""")

    timings = {}
    for i, spec in enumerate(LESSONS):
        tag = spec["id"]
        tab = page.locator("#tab-" + tag)
        tab.click()
        panel = page.locator("#" + tag)
        video = panel.locator("video")
        speed = panel.locator("select")
        steps = panel.locator(".step")
        assert panel.locator("kbd.pad:visible").count() > 1
        assert video.evaluate("v=>v.paused")
        for value in ("1.5", "0.75", "1", "0.5"):
            speed.select_option(value)
            assert video.evaluate("v=>[v.defaultPlaybackRate,v.playbackRate]") == [float(value)] * 2
        # Start in the middle before the clip has metadata. Confirm actual seeks,
        # advancing playback, decoded picture dimensions and active chapter text.
        for j, method in [(1, "key"), (2, "click"), (0, "key"), (1, "click"),
                          (2, "key"), (0, "click"), (1, "key"), (0, "replay")]:
            t = spec["cues"][j]
            video.evaluate("v=>{v.pause();v.seeks.length=0}")
            phone = j == 2 and method == "click"
            if phone:
                page.set_viewport_size({"width": 320, "height": 568})
                page.evaluate("window.scrollTo(0,document.body.scrollHeight)")
                assert video.evaluate("v=>v.getBoundingClientRect().top < 0")
            if method == "key":
                tab.focus()
                page.keyboard.press(str(j + 1))
            elif method == "click":
                steps.nth(j).click()
            else:
                panel.locator(".replay").click()
            page.wait_for_function("""([tag,t,n])=>{
                const panel=document.getElementById(tag), v=panel.querySelector("video");
                return v.readyState >= 2 && !v.error && !v.paused && !v.seeking && v.currentTime>t+.035 &&
                  v.seeks.some(at=>Math.abs(at-t)<.08) && v.getVideoPlaybackQuality().totalVideoFrames>0 &&
                  panel.querySelectorAll(".step")[n].getAttribute("aria-current")==="step";
            }""", arg=[tag, t, j])
            assert panel.locator(".step[aria-current]").count() == 1
            assert not panel.locator("[role=status]").is_visible()
            if phone:
                assert video.evaluate("v=>{const b=v.getBoundingClientRect();return b.top>=-1&&b.bottom<=innerHeight+1}")
                page.set_viewport_size({"width": 1440, "height": 960})
        w, h, duration, speed_now = video.evaluate("v=>[v.videoWidth,v.videoHeight,v.duration,v.playbackRate]")
        assert (w,h) == (1920,1080) and duration>spec["cues"][-1]+.1 and speed_now == .5
        timings[tag] = round(duration, 3)
        video.evaluate("v=>{v.pause();v.currentTime=v.duration-.25}")
        page.wait_for_function("tag=>!document.querySelector('#movie-'+tag).seeking", arg=tag)
        assert steps.last.get_attribute("aria-current") == "step"
        page.keyboard.press("Shift+1")
        assert video.evaluate("v=>v.paused && v.currentTime>v.duration-.3")
        video.evaluate("v=>v.play()")
        page.wait_for_function("tag=>document.querySelector('#movie-'+tag).ended", arg=tag)
        panel.locator(".replay").click()
        page.wait_for_function("tag=>{const v=document.querySelector('#movie-'+tag);return !v.paused&&v.currentTime>.03&&v.currentTime<1}",arg=tag)
        tabs.nth(1-i).click()
        assert video.evaluate("v=>v.paused"), "Inactive clip kept playing"
        assert not panel.is_visible()
    allowed = {path.as_uri()} | {(path.parent / name).as_uri() for names in FILES.values() for name in names}
    assert requests == allowed, requests ^ allowed
    assert not errors, errors
    page.close()
    return timings


def main():
    if not __debug__:
        raise RuntimeError("Run the Skystep guide checks with assertions enabled.")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path, nargs="?", default=DEFAULT)
    parser.add_argument("--screens", type=Path, help="Optional scratch folder for desktop and mobile layouts")
    args = parser.parse_args()
    path = args.file.resolve()
    static_checks(path)
    if args.screens:
        args.screens.mkdir(parents=True, exist_ok=True)
    candidates = [Path(os.environ.get("ProgramFiles", "")) / "Google/Chrome/Application/chrome.exe",
                  Path(os.environ.get("ProgramFiles(x86)", "")) / "Microsoft/Edge/Application/msedge.exe"]
    exe = next((str(p) for p in candidates if p.is_file()), None)
    with sync_playwright() as engine:
        browser = engine.chromium.launch(headless=True, executable_path=exe, args=[
            "--disable-gpu", "--disable-accelerated-video-decode", "--no-first-run", "--disable-background-networking"])
        try:
            timings = exercise(browser, path, args.screens)
        finally:
            browser.close()
    print(f"PASS {path.name} | {len(WIDTHS)} widths, both prompts, 6 cues, 4 rates, replay and offline playback {timings}")


if __name__ == "__main__":
    main()
