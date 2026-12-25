"""Erzeugt den 40C3-Flyer aus flyer_40c3.html: QR-Code zum GitHub-Repo, je dunkel und hell als
A5-PDF, A4-PDF mit zwei Flyern (beides Vektor) und A5-PNG mit 300 dpi.
Aufruf: uv run --no-project --with segno --with pymupdf python build_flyer.py"""
import re, subprocess, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import pymupdf, segno

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
URL = "https://github.com/BredPitch/flippermusic"
HERE = Path(__file__).resolve().parent
SRC, NAME, QUIET, MM = HERE / "flyer_40c3.html", "Music_Studio_Shield_Flyer_40C3", 4, 72 / 25.4   # QUIET: Ruhezone in Modulen

rows = [bytes(r) for r in segno.make(URL, error="m", micro=False).matrix]
n = len(rows) + 2 * QUIET
d = "".join(f"M{m.start() + QUIET} {y + QUIET}h{len(m.group())}v1h-{len(m.group())}z"
            for y, r in enumerate(rows) for m in re.finditer(rb"\x01+", r))
svg = (f'<svg class="qr" viewBox="0 0 {n} {n}" role="img" aria-label="QR code: {URL}"><rect width="{n}" height="{n}" fill="#dff0d4"/>'
       f'<path d="{d}" fill="#001300" shape-rendering="crispEdges"/></svg>')
html, k = re.subn(r"<!--QR-->(<svg.*?</svg>)?", lambda _: "<!--QR-->" + svg, SRC.read_text(encoding="utf-8"))
assert k == 1
SRC.write_text(html, encoding="utf-8", newline="\n")

# Platinenbild für die helle Version: Farben der dunklen Ansicht (make_board_svg.py) umkehren
LIGHT = {"#001300": "#dff0d4", "#dff0d4": "#001300", "#75b44b": "#3f7420", "#2d3f2a": "#a9c39c"}
board = (HERE / "img/overview_dark.svg").read_text(encoding="utf-8")
(HERE / "img/overview_light.svg").write_text(re.sub("|".join(LIGHT), lambda m: LIGHT[m[0]], board), encoding="utf-8", newline="\n")


def render(query, tmp):
    raw, prof = Path(tmp, re.sub(r"\W", "_", query) + ".pdf"), Path(tmp, "p_" + re.sub(r"\W", "_", query))
    # Edge beendet sich nicht immer selbst: auf die vollständige Datei warten, dann den eigenen Prozess schließen
    edge = subprocess.Popen([EDGE, "--headless=new", "--disable-gpu", "--no-first-run", f"--user-data-dir={prof}",
                             "--virtual-time-budget=10000", "--no-pdf-header-footer", f"--print-to-pdf={raw}", SRC.as_uri() + query],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(300):
        if raw.exists() and raw.read_bytes().rstrip().endswith(b"%%EOF"):
            break
        time.sleep(0.25)
    else:
        edge.kill()
        raise SystemExit(f"Edge hat kein PDF erzeugt: {query}")
    if edge.poll() is None:
        edge.terminate()
    return raw.read_bytes()


jobs = [(mode, theme) for mode in ("raw", "2x") for theme in ("dark", "light")]
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp, ThreadPoolExecutor(2) as pool:
    pdfs = list(pool.map(lambda j: render(f"?mode={j[0]}&theme={j[1]}", tmp), jobs))

for (mode, theme), data in zip(jobs, pdfs):
    doc = pymupdf.open(stream=data)
    assert len(doc) == 1, f"{len(doc)} Seiten statt 1"
    page, h = doc[0], doc[0].rect.height
    if mode == "raw":
        page.set_mediabox(pymupdf.Rect(2 * MM, h - 212 * MM, 150 * MM, h - 2 * MM))
    found = page.get_text("text", clip=page.rect + (0, 0, 0, -8)).count("trademark of its owner")
    assert found == (1 if mode == "raw" else 2), "Text unten abgeschnitten"
    out = f"{NAME}_{'A5' if mode == 'raw' else 'A4_2fach'}{'_light' if theme == 'light' else ''}"
    doc.save(HERE / f"{out}.pdf", garbage=3, deflate=True)
    print(out, [round(v / MM, 1) for v in page.rect[2:]], "mm")
    if mode == "raw":
        pix = page.get_pixmap(dpi=300)
        pix.set_dpi(300, 300)
        pix.save(HERE / f"{out}_300dpi.png")
        print("  ", pix.width, "x", pix.height, "px")
