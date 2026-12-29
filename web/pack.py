"""Bundle a local copy of the collision lab. No server or remote assets needed."""

from base64 import b64encode
from pathlib import Path

site = Path(__file__).resolve().parents[1] / "build" / "site"


def inline(source, marker, replacement):
    if source.count(marker) != 1:
        raise ValueError(f"Expected one occurrence of {marker}")
    return source.replace(marker, replacement)


def module(script):
    return "data:text/javascript;base64," + b64encode(script.encode()).decode()


def read(name):
    return (site / name).read_text(encoding="utf-8")


engine = inline(read("engine.js"), "./physics.mjs", module(read("physics.mjs")))
lab = inline(read("lab.js"), "./engine.js", module(engine))
html = inline(
    read("index.html"),
    '<link rel="stylesheet" href="./style.css">',
    "<style>" + read("style.css") + "</style>",
)
html = inline(
    html,
    '<script type="module" src="./lab.js"></script>',
    '<script type="module">' + lab + "</script>",
)
(site / "vectorverse.html").write_text(html, encoding="utf-8")
