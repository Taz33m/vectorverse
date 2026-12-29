"""Compare the actual browser download with the native recorder and exercise replay."""

import argparse
import csv
import math
import subprocess
import tempfile
from pathlib import Path
from urllib.parse import urlsplit, parse_qs

from playwright.sync_api import expect, sync_playwright

ROOT = Path(__file__).resolve().parents[1]


def compare_csv(page, trace):
    with tempfile.TemporaryDirectory() as temp:
        with page.expect_download() as download:
            page.locator("#export").click()
        path = Path(temp) / "trial.csv"
        download.value.save_as(path)
        with path.open(newline="") as stream:
            rows = list(csv.DictReader(stream))
    options = []
    for key in ("hz", "speed", "offset", "mass", "restitution"):
        value = page.locator(
            "#hz input:checked" if key == "hz" else "#" + key
        ).input_value()
        options.extend(["--" + key, value])
    native_rows = []
    for mode in ("discrete", "continuous"):
        native = subprocess.check_output([trace, "impact", mode, *options], text=True)
        native_rows.extend(csv.DictReader(native.splitlines()))
    for web, native in zip(rows, native_rows, strict=True):
        assert web.keys() == native.keys(), web.keys()
        for key, value in native.items():
            if key == "mode" or value == "":
                assert web[key] == value, (web, native)
            else:
                assert math.isclose(
                    float(web[key]), float(value), abs_tol=2e-5, rel_tol=2e-6
                ), (key, web, native)
    return len(rows)


def controls(page, url, trace):
    page.goto(url)
    el = page.locator
    expect(el("#lab")).to_be_visible()
    expect(el("#discrete .outcome")).to_contain_text("Missed")
    expect(el("#continuous .outcome")).to_contain_text("91.67")
    for lane in ("#discrete", "#continuous"):
        expect(el(lane + " .energy")).to_have_text("576 J")
        expect(el(lane + " .momentum")).to_contain_text("0 kg")
    el("#continuous .outcome button").click()
    expect(el("#time")).to_contain_text("91.67")
    el("#next").click()
    expect(el("#time")).to_contain_text("133.33")
    el("#previous").click()
    expect(el("#time")).to_contain_text("66.67")
    if el("#rewind").is_visible():
        el("#rewind").click()
    else:
        el("#previous").click()
    expect(el("#time")).to_have_text("0.00 ms")
    el("#play").click()
    page.wait_for_function("document.querySelector('#timeline').valueAsNumber > 0")
    el("#play").click()
    expect(el("#play")).to_have_attribute("aria-label", "Play")
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    count = 0
    for preset in ("head", "fine", "heavy", "glance", "miss", "inelastic"):
        el("#preset").select_option(preset)
        if preset == "miss":
            expect(el("#continuous .outcome")).to_contain_text("No collision")
        if preset == "inelastic":
            assert (
                el("#continuous .energy").inner_text()
                != el("#discrete .energy").inner_text()
            )
        if trace:
            count += compare_csv(page, trace)
    el("#hz label").last.click()
    el("#offset").press("ArrowRight")
    el("#mass").press("End")
    el("#speed").press("Home")
    el("#restitution").press("Home")
    if trace:
        count += compare_csv(page, trace)
    el("#reset").click()
    expect(el("#preset")).to_have_value("head")
    return count


def check_share(page):
    page.locator("#preset").select_option("glance")
    page.locator("#continuous .outcome button").click()
    time = page.locator("#time").inner_text()
    page.locator("#share").click()
    link = page.evaluate("navigator.clipboard.readText()")
    query = parse_qs(urlsplit(link).query)
    assert float(query["offset"][0]) == 0.22
    page.goto(link)
    expect(page.locator("#time")).to_have_text(time)
    expect(page.locator("#preset")).to_have_value("glance")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("url", nargs="?", default="http://127.0.0.1:4594/")
    parser.add_argument("--trace", type=Path, default=ROOT / "build/bin/trace")
    args = parser.parse_args()
    with sync_playwright() as p:
        browser = p.chromium.launch()
        page = browser.new_page(permissions=["clipboard-read", "clipboard-write"])
        errors = []
        page.on("pageerror", lambda exc: errors.append(str(exc)))
        total = controls(page, args.url, args.trace)
        check_share(page)
        page.set_viewport_size({"width": 375, "height": 820})
        controls(page, args.url, None)
        page.context.set_offline(True)
        controls(page, (ROOT / "build/site/vectorverse.html").as_uri(), None)
        browser.close()
        assert not errors, errors
        print(
            f"Compared {total} browser CSV rows to native C++. Replay, sharing, mobile and offline checks passed."
        )


if __name__ == "__main__":
    main()
