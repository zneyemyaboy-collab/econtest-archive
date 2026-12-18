# -*- coding: utf-8 -*-
"""Capture ONLY the PLECS model window (by title substring) to a PNG."""
import ctypes
import ctypes.wintypes as wt
import sys
import time

from PIL import ImageGrab

user32 = ctypes.windll.user32
user32.SetProcessDPIAware()

TITLE_SUB = sys.argv[1] if len(sys.argv) > 1 else "PWM_Rect_CC"
OUT = sys.argv[2] if len(sys.argv) > 2 else "plecs_window.png"

matches = []

@ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
def enum_cb(hwnd, lparam):
    if user32.IsWindowVisible(hwnd):
        n = user32.GetWindowTextLengthW(hwnd)
        if n:
            buf = ctypes.create_unicode_buffer(n + 1)
            user32.GetWindowTextW(hwnd, buf, n + 1)
            if TITLE_SUB.lower() in buf.value.lower():
                matches.append((hwnd, buf.value))
    return True

user32.EnumWindows(enum_cb, 0)
if not matches:
    print("NO WINDOW matching:", TITLE_SUB)
    sys.exit(1)

hwnd, title = matches[0]
user32.ShowWindow(hwnd, 9)          # SW_RESTORE
user32.SetForegroundWindow(hwnd)
time.sleep(0.8)
rect = wt.RECT()
user32.GetWindowRect(hwnd, ctypes.byref(rect))
img = ImageGrab.grab(bbox=(rect.left, rect.top, rect.right, rect.bottom))
img.save(OUT)
print("captured '%s' %dx%d -> %s" % (title, rect.right - rect.left,
                                     rect.bottom - rect.top, OUT))
