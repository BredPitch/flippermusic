"""Erzeugt die Sticker-Bögen für Etiketten 105 x 57 mm (2 x 5 auf A4) aus sticker_40c3.html (Microsoft Edge headless).
Aufruf: uv run --no-project python build_sticker_105x57.py"""
import subprocess, tempfile, time
from pathlib import Path

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
HERE = Path(__file__).resolve().parent
NAME = "Music_Studio_Shield_Sticker_40C3_A4_105x57"

with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
    for suffix, query in (("", ""), ("_light", "&theme=light"), ("_Testdruck", "&theme=light&guides=1")):
        out = HERE / f"{NAME}{suffix}.pdf"
        out.unlink(missing_ok=True)
        subprocess.run([EDGE, "--headless=new", "--disable-gpu", f"--user-data-dir={tmp}/profil",
                        "--virtual-time-budget=10000", "--no-pdf-header-footer", f"--print-to-pdf={out}",
                        (HERE / "sticker_40c3.html").as_uri() + "?mode=sheet105" + query],
                       check=True, capture_output=True, timeout=60)
        # Edge kehrt zurück, bevor die Datei fertig geschrieben ist
        for _ in range(80):
            if out.exists() and out.read_bytes().rstrip().endswith(b"%%EOF"):
                break
            time.sleep(0.25)
        else:
            raise RuntimeError(f"Edge hat {out} nicht erzeugt")
        print(out.name)
