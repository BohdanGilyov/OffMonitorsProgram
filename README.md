# OffMonitors

OffMonitors is a small C utility for Windows that lets you black out one monitor while you use another. Press a shortcut to cover a display with a solid black window, then press it again to reveal your apps where you left them. The display stays connected and powered. Applications underneath can keep rendering and playing audio. The overlay covers the normal Windows desktop. Exclusive fullscreen games and secure desktops can appear above it.

The program lives in the notification area (system tray). It uses Windows global hotkeys and waits for messages between actions. It runs without a console, JVM, keyboard hook, mouse hook, or polling timer.

## Quick start

If you downloaded the project ZIP, extract it and run `bin/OffMonitors.exe` on 64-bit Windows. If you cloned the source, build the executable using the steps below. Run one copy per desktop session. You can find the tray icon under the up arrow next to the clock.

| Connected displays | Shortcut | Action |
| --- | --- | --- |
| 1 or 2 | `Ctrl + [` | Toggle monitor 1 (the primary display) |
| 2 | `Ctrl + ]` | Toggle monitor 2 |
| 3 or more | `Ctrl + Alt + 1` through `Ctrl + Alt + 9` | Toggle the corresponding monitor, using the top number row |
| Any | `Ctrl + \` | Restore every display |
| Any | `Ctrl + Alt + F8` | Orangutan-Keybind |