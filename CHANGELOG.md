v2025.12.01-alpha.1
- I can drop files/directories/text

v2025.12.02
- It looks pretty

v2025.12.03
- It looks even prettier and you can drop images now

v2025.12.04
- Handle image drops

v2025.12.04
- It works on Michaelsoft Binbows

v2025.12.07
- Official release

v2026.11.12
- New "Start Minimized" option (Options menu / tray menu) and `--minimized` flag to start hidden in the tray

v2026.12.05
- Windows: dragging or copying files out of Tokri now behaves like Explorer, so the new Outlook (and other WebView2 apps) attach the file instead of inserting `about:blank#blocked`
- New "Copy content" action (right-click / Ctrl+Shift+C) copies a file's text or image to the clipboard
- Shift + drag drags a file's content (text or image) instead of the file, for text fields and chat apps
- New (i) button opens a Shortcuts & Settings window
- Windows: ignore list for apps whose shake-drags should not summon Tokri (games, drawing apps, IDEs), with the last shake source shown in Settings
- Basket size settings

v2026.12.20
- Linux: shaking while dragging with touchpad tap-and-drag now opens Tokri (previously only a physical button press counted as a drag)
- Linux (KDE Plasma): ignore list for apps whose shake-drags should not open Tokri, with the last shake source shown in Settings; apps are matched by their .desktop id and can be added from their .desktop file
- Linux (KDE Plasma): fullscreen apps now block the shake on Wayland too, using KWin's window state
- Flatpak: new permissions to talk to KWin (`org.kde.KWin`) and own `com.ysuraj.Tokri` on the session bus
