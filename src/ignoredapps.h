#ifndef IGNOREDAPPS_H
#define IGNOREDAPPS_H

#include <QObject>
#include <QString>
#include <QStringList>

// The application a shake-drag started in.
struct DragSourceApp
{
    QString fileName;    // e.g. "krita.exe" or "org.kde.krita" — what the ignore list matches on
    QString displayName; // e.g. "Krita" (file description, .desktop Name, or the file name)
    QString path;        // full executable or .desktop path, used for the icon
    QString iconName;    // Linux: theme icon name (or absolute path) from the .desktop file
    QStringList aliases; // other names that also match (e.g. the window class); not persisted

    bool isValid() const { return !fileName.isEmpty(); }

#ifdef Q_OS_WIN
    // Resolves the executable of a process. Returns an invalid app on failure.
    static DragSourceApp fromProcessId(quint32 pid);
#endif
};

// Apps whose shake-drags must not summon Tokri (games, drawing apps, IDEs…),
// plus the last app a shake came from so the user can ignore it in Settings.
// Matching is by executable file name, case-insensitive. Persisted in
// QSettings. GUI thread only.
class IgnoredApps : public QObject
{
    Q_OBJECT
public:
    static IgnoredApps &instance();

    // True when per-app ignoring works on this platform.
    static bool isSupported();

    QStringList list() const { return mApps; }
    bool contains(const QString &fileName) const;
    // True when the app or any of its aliases is on the list.
    bool matches(const DragSourceApp &app) const;
    void add(const QString &fileName);
    void remove(const QString &fileName);

    // Call when isSupported() may have changed (e.g. after the Linux
    // active-window tracker started).
    void refreshSupport() { emit supportChanged(); }

    DragSourceApp lastSource() const { return mLastSource; }
    void setLastSource(const DragSourceApp &app);

signals:
    void changed();
    void lastSourceChanged();
    void supportChanged();

private:
    IgnoredApps();
    void save() const;

    QStringList mApps;
    DragSourceApp mLastSource;
};

#endif // IGNOREDAPPS_H
