"""UI check: change a switch, press RESET twice, verify the host sees the default again.
Also: the SSSMASH! toggle works and RESET does not turn it off (it is not a sound param).

Run (Windows Python): uv run --no-project --python 3.12 --with pedalboard --with pillow python lab/ui_reset_check.py
"""
import sys
import threading
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import screenshot_editor as se  # noqa: E402  (reuses window helpers)

DIST_XY = (300, 116)   # "DIST TYPE" selector (right part = next)
RESET_XY = (932, 28)   # RESET button in the header
SMASH_XY = (112, 720)  # SSSMASH! toggle (wide, bottom strip)
plugin = se.pedalboard.load_plugin(str(se.DLL))
close = threading.Event()
result = {}


def steps():
    time.sleep(2.5)
    child = se.find_plugin_child(se.find_window())
    result["start"] = plugin.dist_type
    se.click(child, *DIST_XY)
    time.sleep(0.5)
    result["changed"] = plugin.dist_type
    se.click(child, *SMASH_XY)
    time.sleep(0.4)
    se.click(child, *RESET_XY)
    time.sleep(0.4)
    se.capture(se.find_window()).save(se.ROOT / "lab/out/editor_reset_armed.png")
    se.click(child, *RESET_XY)
    time.sleep(0.5)
    result["after_reset"] = plugin.dist_type
    result["sssmash_after_reset"] = plugin.parameters["sssmash"].raw_value
    close.set()


threading.Thread(target=steps, daemon=True).start()
plugin.show_editor(close)
print(result)
ok = (result.get("changed") != result.get("start") and result.get("after_reset") == result.get("start")
      and result.get("sssmash_after_reset") == 1.0)
print("RESULT:", "PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
