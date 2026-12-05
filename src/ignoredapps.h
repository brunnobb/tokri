#ifndef IGNOREDAPPS_H
#define IGNOREDAPPS_H

#include <QObject>
#include <QString>
#include <QStringList>

// The application a shake-drag started in.
struct DragSourceApp
{
    QString fileName;    // e.g. "krita.exe" — what the ignore list matches on
    QString displayName; // e.g. "Krita" (file description, or the file name)
    QString path;        // full executable path, used for the icon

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
    void add(const QString &fileName);
    void remove(const QString &fileName);

    DragSourceApp lastSource() const { return mLastSource; }
    void setLastSource(const DragSourceApp &app);

signals:
    void changed();
    void lastSourceChanged();

private:
    IgnoredApps();
    void save() const;

    QStringList mApps;
    DragSourceApp mLastSource;
};

#endif // IGNOREDAPPS_H
