#!/usr/bin/env python3
"""Press controller buttons in a running xemu through its default keyboard
mapping. Posts CoreGraphics key events from JavaScript for Automation (the
terminal needs Accessibility access); each key is held long enough for xemu,
which samples the keyboard state once per frame, to see it.

  xemu_key.py a start down down a ...
  xemu_key.py --hold 2.0 up                 (hold a direction for 2 s)

Buttons: a b x y start back up down left right, shot (Cmd+P: xemu saves a PNG in
its screenshot_dir), or a macOS key code number.
"""
import argparse
import subprocess

KEY_CODES = {"a": 0, "b": 11, "x": 7, "y": 16, "start": 36, "back": 51,
             "up": 126, "down": 125, "left": 123, "right": 124,
             "shot": -35}                     # Cmd+P: xemu's screenshot (negative: with Cmd)

JXA = """
ObjC.import('CoreGraphics');
ObjC.import('AppKit');
function run(argv) {
  // Activate through the window server (not an AppleEvent, which times out while
  // a debugger keeps stopping the VM).
  var apps = $.NSRunningApplication.runningApplicationsWithBundleIdentifier('xemu.app.0');
  if (apps.count > 0) apps.objectAtIndex(0).activateWithOptions($.NSApplicationActivateIgnoringOtherApps);
  delay(0.4);
  var hold = parseFloat(argv[0]), pause = parseFloat(argv[1]);
  for (var i = 2; i < argv.length; i++) {
    var code = parseInt(argv[i]), cmd = code < 0;
    if (cmd) code = -code;
    var down = $.CGEventCreateKeyboardEvent(null, code, true);
    var up = $.CGEventCreateKeyboardEvent(null, code, false);
    if (cmd) {
      // SDL follows the modifier from the Command key's own events, not the flags alone
      var cd = $.CGEventCreateKeyboardEvent(null, 55, true);
      $.CGEventSetFlags(cd, $.kCGEventFlagMaskCommand);
      $.CGEventPost($.kCGHIDEventTap, cd);
      delay(0.1);
      $.CGEventSetFlags(down, $.kCGEventFlagMaskCommand);
      $.CGEventSetFlags(up, $.kCGEventFlagMaskCommand);
    }
    $.CGEventPost($.kCGHIDEventTap, down);
    delay(hold);
    $.CGEventPost($.kCGHIDEventTap, up);
    if (cmd) {
      delay(0.1);
      $.CGEventPost($.kCGHIDEventTap, $.CGEventCreateKeyboardEvent(null, 55, false));
    }
    delay(pause);
  }
}
"""


def press(names, hold=0.15, pause=0.6):
    codes = [str(KEY_CODES[n] if n in KEY_CODES else int(n)) for n in names]
    subprocess.run(["osascript", "-l", "JavaScript", "-e", JXA, str(hold), str(pause), *codes], check=True)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--hold", type=float, default=0.15)
    ap.add_argument("--pause", type=float, default=0.6)
    ap.add_argument("buttons", nargs="+")
    a = ap.parse_args()
    press(a.buttons, a.hold, a.pause)
