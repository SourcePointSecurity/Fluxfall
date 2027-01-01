"""Compare the packaged offline armory and workshop in a disposable CPU browser."""
from pathlib import Path
import argparse
import os
from playwright.sync_api import sync_playwright

PREVIEWS = Path(__file__).resolve().parents[1] / "Previews"


def layout(page):
    for width in (360, 412, 720, 960, 1280, 1440):
        page.set_viewport_size({"width": width, "height": 960})
        excess = page.evaluate("document.documentElement.scrollWidth-innerWidth")
        assert excess <= 1, (Path(page.url).name, width, excess)
        bounds = page.locator("#stage").bounding_box()
        assert bounds and 0 <= bounds["x"] and bounds["x"] + bounds["width"] <= width + 1


def catalog(page):
    return page.evaluate("guns.map(g=>[g.id,g.name,g.m,g.level])")


def arsenal(page):
    actual = catalog(page)
    assert len(actual) == 1400 and [row[0] for row in actual] == list(range(1400))
    assert page.locator("#rows button").count() == len(actual)
    for house, size in (("Ropewalk", 144), ("Icehouse", 136)):
        page.locator("#house").select_option(label=house)
        assert page.locator("#rows button").count() == size
        assert page.locator("#atelierOnly").is_checked()
        page.locator("#rows button").last.click()
        assert page.locator("#name").inner_text() == page.locator("#rows button b").last.inner_text()
    page.locator("#reset").click()
    page.locator("#q").fill(actual[-1][1])
    page.locator('#rows button[value="1399"]').click()
    assert page.locator("#name").inner_text() == actual[-1][1]
    layout(page)
    page.locator("#reset").click()
    results = page.evaluate("""() => {
        const selected = new Set();
        const buttons = new Map([...document.querySelectorAll('#rows button')].map(b=>[+b.value,b]));
        for(const g of guns){
            if(selected.has(g.m))continue;
            buttons.get(g.id).click();
            if(chosen!==g.id || el('name').textContent!==g.name ||
               /NaN|undefined/.test(el('stats').textContent) || el('stats').children.length!==5)
                throw Error('receiver '+g.id);
            selected.add(g.m);
        }
        return [selected.size,parts.length]
    }""")
    assert results == [168, 171], results
    return actual


def workshop(page, expected):
    assert catalog(page) == expected, "Inventory drift between the two planners"
    page.locator('#trial').select_option(index=4)
    assert page.locator('#frame option').count() == 169
    page.locator('#frame').select_option('167')
    page.locator('#gun').select_option('1399')
    assert page.evaluate('state.gun') == 1399
    layout(page)
    count = page.evaluate("""() => {
        let seen = new Set();
        for(let m=0;m<168;m++){
            const frame=el('frame');frame.value=m;frame.dispatchEvent(new Event('change'));
            const rows=[...el('gun').options];
            if(!rows.length||el('options').children.length!==6)throw Error('empty family '+m);
            for(const row of rows){
                const g=guns[+row.value];
                if(g.m!==m||!row.textContent.startsWith(g.name))throw Error('wrong row '+g.id);
                seen.add(g.id);
            }
        }
        return seen.size;
    }""")
    assert count == len(expected)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--folder", type=Path, default=PREVIEWS, help="Directory with the two delivered HTML files")
    folder = parser.parse_args().folder.resolve()
    errors = []
    with sync_playwright() as pw:
        available = (Path(os.environ.get("BROWSER_BIN", "")),
                     Path("C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"),
                     Path("C:/Program Files/Google/Chrome/Application/chrome.exe"),
                     Path(pw.chromium.executable_path))
        local = next(str(file) for file in available if file.is_file())
        browser = pw.chromium.launch(headless=True, executable_path=local,
            args=["--disable-gpu", "--no-first-run", "--disable-background-networking", "--mute-audio"])
        try:
            page = browser.new_page(offline=True, viewport={"width": 1280, "height": 960}, reduced_motion="reduce")
            page.set_default_timeout(25000)
            page.on("pageerror", lambda err: errors.append(str(err)))
            page.on("request", lambda req: errors.append(req.url) if not req.url.startswith(("file:", "data:")) else None)
            page.goto((folder / "Arsenal.html").as_uri())
            inventory = arsenal(page)
            print("Arsenal PASS 1,400 rows, 168 selections, 171 previews, both new houses and six widths", flush=True)
            page.goto((folder / "Workshop.html").as_uri())
            workshop(page, inventory)
        finally:
            browser.close()
    assert not errors, errors[:4]
    print("Workshop PASS 168 family filters, 1,400 matching inventory records, six widths and zero remote requests")


if __name__ == "__main__":
    main()
