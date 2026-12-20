#ifndef LINUXACTIVEWINDOW_H
#define LINUXACTIVEWINDOW_H

#include "ignoredapps.h"

#include <QObject>
#include <QString>

// Tracks the active window on KDE Plasma (Wayland and X11) through a small
// KWin script that reports every activation back to Tokri over D-Bus.
// Wayland gives clients no way to ask which window is focused, so the
// compositor has to tell us. Other desktops are not supported (isAvailable()
// stays false). GUI thread only.
class LinuxActiveWindow : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.ysuraj.Tokri.ActiveWindow")

public:
    struct Info
    {
        QString resourceClass;   // e.g. "org.kde.dolphin" or "firefox"
        QString desktopFileName; // e.g. "org.kde.dolphin" (may be empty)
        qint64 pid = 0;
        bool fullScreen = false;
        bool valid = false;
    };

    static LinuxActiveWindow &instance();

    // Loads the KWin script. Safe to call when not on KDE (does nothing).
    bool start();
    // Unloads the KWin script.
    void stop();

    bool isAvailable() const { return mAvailable; }
    Info current() const { return mCurrent; }

    // True when the active window belongs to Tokri itself.
    bool isSelf() const;

    // The active window's app, resolved through its .desktop file.
    DragSourceApp currentSourceApp() const;

public slots:
    // Called by the KWin script over D-Bus.
    Q_SCRIPTABLE void update(const QString &resourceClass, int pid,
                             const QString &desktopFileName, bool fullScreen);

private:
    LinuxActiveWindow() = default;

    bool mAvailable = false;
    Info mCurrent;
};

#endif // LINUXACTIVEWINDOW_H
