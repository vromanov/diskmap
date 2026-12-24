"""Opens both programs on a folder, does the same clicks in each, and compares the pictures pixel by pixel.

py tools/compare_windows.py [FOLDER]
"""

import ctypes
import subprocess
import sys
import time
from ctypes import wintypes
from pathlib import Path

from PIL import Image, ImageChops

OUT = Path(__file__).resolve().parent.parent / "out"
SIZE = (1280, 800)
READING_LIMIT = 90
WM_KEYDOWN, WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_CLOSE = 0x100, 0x200, 0x201, 0x204, 0x10
user32, gdi32 = ctypes.windll.user32, ctypes.windll.gdi32
for function in (user32.GetDC, gdi32.CreateCompatibleDC, gdi32.CreateCompatibleBitmap, gdi32.SelectObject):
    function.restype = ctypes.c_void_p
user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))


def window_of(pid: int) -> int:
    found: list[int] = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def visit(window: int, _: int) -> bool:
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(wintypes.HWND(window), ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(wintypes.HWND(window)):
            found.append(window)
        return True

    deadline = time.monotonic() + 10
    while not found and time.monotonic() < deadline:
        user32.EnumWindows(visit, 0)
        time.sleep(0.05)
    return found[0]


def picture(window: int) -> Image.Image:
    rect = wintypes.RECT()
    user32.GetClientRect(wintypes.HWND(window), ctypes.byref(rect))
    width, height = rect.right, rect.bottom
    screen = user32.GetDC(None)
    dc = ctypes.c_void_p(gdi32.CreateCompatibleDC(ctypes.c_void_p(screen)))
    bitmap = ctypes.c_void_p(gdi32.CreateCompatibleBitmap(ctypes.c_void_p(screen), width, height))
    gdi32.SelectObject(dc, bitmap)
    user32.PrintWindow(wintypes.HWND(window), dc, 3)  # The inside only, as it is on the screen.
    header = (ctypes.c_int32 * 10)(40, width, -height, 1 | 32 << 16, 0, 0, 0, 0, 0, 0)
    pixels = ctypes.create_string_buffer(width * height * 4)
    gdi32.GetDIBits(dc, bitmap, 0, height, pixels, header, 0)
    gdi32.DeleteDC(dc)
    gdi32.DeleteObject(bitmap)
    user32.ReleaseDC(None, ctypes.c_void_p(screen))
    return Image.frombuffer("RGB", (width, height), pixels, "raw", "BGRX", 0, 1).copy()


def send(window: int, message: int, x: int = 0, y: int = 0, key: int = 0) -> None:
    user32.PostMessageW(wintypes.HWND(window), message, wintypes.WPARAM(key), wintypes.LPARAM(y << 16 | x))
    time.sleep(0.4)


def settled(window: int) -> Image.Image:
    """The picture once it has stayed the same for a second. While the program reads the folder, its numbers change."""
    end = time.monotonic() + READING_LIMIT
    last, since = picture(window), time.monotonic()
    while time.monotonic() - since < 1:
        if time.monotonic() > end:
            raise TimeoutError(f"the window still changes after {READING_LIMIT} s")
        time.sleep(0.2)
        now = picture(window)
        if ImageChops.difference(last.convert("RGB"), now.convert("RGB")).getbbox():
            last, since = now, time.monotonic()
    return last


def session(version: str, folder: str) -> dict[str, Image.Image]:
    process = subprocess.Popen([OUT / f"diskmap-{version}.exe", folder])
    try:
        window = window_of(process.pid)
        user32.SetWindowPos(wintypes.HWND(window), None, 80, 80, *SIZE, 0x14)
        pictures = {"1-whole": settled(window)}
        send(window, WM_MOUSEMOVE, 300, 400)
        pictures["2-hover"] = picture(window)
        send(window, WM_LBUTTONDOWN, 300, 400)
        pictures["3-opened"] = picture(window)
        send(window, WM_LBUTTONDOWN, 300, 400)
        pictures["4-deeper"] = picture(window)
        send(window, WM_RBUTTONDOWN, 10, 300)
        pictures["5-back"] = picture(window)
        user32.SetWindowPos(wintypes.HWND(window), None, 80, 80, 900, 600, 0x14)
        time.sleep(0.5)
        pictures["6-smaller"] = picture(window)
        user32.PostMessageW(wintypes.HWND(window), WM_CLOSE, 0, 0)
        print(f"{version}: closed with status {process.wait(timeout=10)}")
        return pictures
    finally:
        if process.poll() is None:
            process.kill()


folder = sys.argv[1] if len(sys.argv) > 1 else "C:\\Program Files"
rust, rattle = (session(version, folder) for version in ("rust", "rattle"))
for name in rust:
    rust[name].save(OUT / f"{name}-rust.png")
    rattle[name].save(OUT / f"{name}-rattle.png")
    same_size = rust[name].size == rattle[name].size
    box = ImageChops.difference(rust[name], rattle[name]).getbbox() if same_size else "size"
    colours = len(rust[name].getcolors(1 << 24) or [])
    print(f"{name}: {rust[name].size}, {colours} colours, {'the same' if box is None else f'DIFFERENT in {box}'}")
