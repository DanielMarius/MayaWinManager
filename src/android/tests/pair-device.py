"""Pair a focused Maya Mobile app on a test device. Secrets arrive on stdin.

Run only against the explicitly selected ADB serial and a visible pairing dialog.
"""
import re
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

serial, package = sys.argv[1:3]
if package not in ("org.danielmarius.maya", "org.danielmarius.maya.deviceproof"):
    raise SystemExit("Unexpected package")
stage = "input"

def adb(*args):
    p = subprocess.run(["adb", "-s", serial, *args], stdin=subprocess.DEVNULL,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30, check=True)
    return p.stdout.decode("utf-8", "replace")

def nodes():
    focus = adb("shell", "dumpsys", "window")
    if not any("mCurrentFocus" in line and package in line for line in focus.splitlines()):
        raise RuntimeError("Wrong foreground app")
    xml = adb("exec-out", "uiautomator", "dump", "/dev/tty")
    start, end = xml.find("<?xml"), xml.rfind("</hierarchy>")
    if start < 0 or end < 0:
        raise RuntimeError("UI unavailable")
    return list(ET.fromstring(xml[start:end + 12]).iter("node"))

def fields():
    items = nodes()
    if not any(n.get("text") == "Pair with Win-Manager" for n in items):
        raise RuntimeError("Pairing dialog is closed")
    result = [n for n in items if n.get("class") == "android.widget.EditText"]
    if len(result) != 4:
        raise RuntimeError("Unexpected fields")
    return result

def center(n):
    b = re.fullmatch(r"\[(\d+),(\d+)\]\[(\d+),(\d+)\]", n.get("bounds", ""))
    if not b:
        raise RuntimeError("Invalid bounds")
    x1, y1, x2, y2 = map(int, b.groups())
    return str((x1+x2)//2), str((y1+y2)//2)

try:
    host, port, pin, code = [sys.stdin.readline().strip() for _ in range(4)]
    if (not re.fullmatch(r"192\.168\.\d{1,3}\.\d{1,3}", host) or
            not re.fullmatch(r"\d{1,5}", port) or not re.fullmatch(r"[A-F0-9]{64}", pin) or
            not re.fullmatch(r"[A-F0-9]{32}", code)):
        raise RuntimeError("Invalid pairing data")
    for i, value in enumerate((host, port, pin, code)):
        stage = "field-" + str(i)
        f = fields()
        if f[i].get("text", "") == value:
            continue
        adb("shell", "input", "tap", *center(f[i]))
        time.sleep(0.5)
        f = fields()
        if f[i].get("focused") != "true":
            raise RuntimeError("Focus failed")
        old = f[i].get("text", "")
        adb("shell", "input", "keyevent", "123", *(["67"] * min(128, len(old) + 2)))
        adb("shell", "input", "text", value)
        time.sleep(0.5)
        if fields()[i].get("text") != value:
            raise RuntimeError("Value verification failed")
        adb("shell", "input", "keyevent", "4")
        time.sleep(0.5)
    stage = "submit"
    buttons = [n for n in nodes() if n.get("class") == "android.widget.Button" and n.get("text", "").upper() == "PAIR"]
    if len(buttons) != 1:
        raise RuntimeError("Pair button unavailable")
    adb("shell", "input", "tap", *center(buttons[0]))
    print("Pairing submitted")
except Exception as exc:
    print("Pairing failed at " + stage + " (" + type(exc).__name__ + ")", file=sys.stderr)
    sys.exit(1)
