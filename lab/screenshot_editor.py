"""Open the plugin editor, screenshot it, close it. Output: lab/out/editor*.png (+ editor_credits.png)
editor.png = CAPACITOR (default tab), editor_kick / _240 / _mod / _sanatorium = INNER WORKINGS sub-tabs.

Run (Windows Python): uv run --with pedalboard --with pillow python lab/screenshot_editor.py
"""
import ctypes
import os
import ctypes.wintypes as wt
import threading
import time
from pathlib import Path

import pedalboard
from PIL import Image

ctypes.windll.shcore.SetProcessDpiAwareness(2)
ROOT = Path(__file__).resolve().parents[1]
DLL = ROOT / "build/VST3/Release/UptempoKick.vst3/Contents/x86_64-win/UptempoKick.vst3"
OUT = ROOT / "lab/out/editor.png"
OUT_KICK = ROOT / "lab/out/editor_kick.png"
OUT_MOD = ROOT / "lab/out/editor_mod.png"
# Header tabs (y 28) + INNER WORKINGS sub-tabs (y 88), plugin coords.
CAP_TAB_XY = (416, 28)    # "CAPACITOR"
INNER_TAB_XY = (568, 28)  # "INNER WORKINGS"
KICK_TAB_XY = (376, 88)   # sub-tab "KICK"
MOD_TAB_XY = (456, 88)    # sub-tab "MOD"
SAN_TAB_XY = (584, 88)    # sub-tab "SANATORIUM SETTINGS"
OUT_240 = ROOT / "lab/out/editor_240.png"
BPM240_XY = (928, 223)  # "240 BPM" toggle in the PREVIEW card
SMASH_XY = (112, 800)  # SSSMASH! toggle (wide, bottom strip)
OUT_SAN = ROOT / "lab/out/editor_sanatorium.png"
HELP_XY = (884, 800)  # round "?" button (bottom strip, left of the version pill)
OUT_CREDITS = ROOT / "lab/out/editor_credits.png"
user32 = ctypes.windll.user32


def find_window():
    """Biggest visible top-level window of this Python process (= the editor)."""
    found = []

    @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def cb(hwnd, _):
        pid = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        if pid.value == os.getpid() and user32.IsWindowVisible(hwnd):
            r = wt.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(r))
            found.append(((r.right - r.left) * (r.bottom - r.top), hwnd))
        return True

    user32.EnumWindows(cb, 0)
    return max(found)[1] if found else None


def find_plugin_child(hwnd):
    """Deepest child window = the VSTGUI frame (receives mouse messages)."""
    found = []

    @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def cb(h, _):
        found.append(h)
        return True

    user32.EnumChildWindows(hwnd, cb, 0)
    return found[-1] if found else None


def click(hwnd, x, y):
    lp = (y << 16) | x
    user32.PostMessageW(hwnd, 0x0201, 1, lp)  # WM_LBUTTONDOWN
    time.sleep(0.05)
    user32.PostMessageW(hwnd, 0x0202, 0, lp)  # WM_LBUTTONUP


def goto(child, sub_xy=None):
    """Show CAPACITOR (sub_xy None) or an INNER WORKINGS sub-tab. Works from any start tab."""
    click(child, *(INNER_TAB_XY if sub_xy else CAP_TAB_XY))
    time.sleep(0.3)
    if sub_xy:
        click(child, *sub_xy)
        time.sleep(0.3)


def capture(hwnd):
    """Render only this window (works even if other windows cover it)."""
    gdi32 = ctypes.windll.gdi32
    r = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(r))
    w, h = r.right, r.bottom
    hdc = user32.GetDC(hwnd)
    mem = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, w, h)
    gdi32.SelectObject(mem, bmp)
    user32.PrintWindow(hwnd, mem, 1 | 2)  # PW_CLIENTONLY | PW_RENDERFULLCONTENT
    buf = ctypes.create_string_buffer(w * h * 4)
    bmi = (ctypes.c_uint32 * 10)(40, w, ctypes.c_uint32(-h).value, 1 | (32 << 16), 0, 0, 0, 0, 0, 0)
    gdi32.GetDIBits(mem, bmp, 0, h, buf, bmi, 0)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(mem)
    user32.ReleaseDC(hwnd, hdc)
    return Image.frombuffer("RGB", (w, h), buf, "raw", "BGRX", 0, 1)


plugin = pedalboard.load_plugin(str(DLL)) if __name__ == "__main__" else None
close = threading.Event()


def grab():
    time.sleep(2.5)
    hwnd = find_window()
    if hwnd:
        img = capture(hwnd)
        img.save(OUT)
        print("saved", OUT, img.size)
        child = find_plugin_child(hwnd)
        if child:
            goto(child, KICK_TAB_XY)
            time.sleep(0.5)
            capture(hwnd).save(OUT_KICK)
            print("saved", OUT_KICK)
            click(child, *BPM240_XY)
            time.sleep(0.8)
            capture(hwnd).save(OUT_240)
            print("saved", OUT_240)
            click(child, *MOD_TAB_XY)
            time.sleep(0.8)
            img = capture(hwnd)
            img.save(OUT_MOD)
            print("saved", OUT_MOD, img.size)
            click(child, *SAN_TAB_XY)  # SSSMASH! is on by default (CAPACITOR_SPEC §8.1) -> "on" look
            time.sleep(0.8)
            capture(hwnd).save(OUT_SAN)
            print("saved", OUT_SAN, "sssmash =", plugin.parameters["sssmash"].raw_value)
            click(child, *HELP_XY)  # opens the credits dialog
            time.sleep(0.8)
            capture(hwnd).save(OUT_CREDITS)
            print("saved", OUT_CREDITS)
    else:
        print("window not found")
    close.set()


if __name__ == "__main__":
    threading.Thread(target=grab, daemon=True).start()
    plugin.show_editor(close)
