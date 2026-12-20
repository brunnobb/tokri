#include "ignoredapps.h"

#include "loghelpers.h"

#include <QFileInfo>
#include <QSettings>

#include <iterator>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#ifdef Q_OS_LINUX
#include "linuxactivewindow.h"
#endif

namespace {

const QString kIgnoredAppsKey = QStringLiteral("ignoredApps");
const QString kLastSourceFileKey = QStringLiteral("lastShakeSource/fileName");
const QString kLastSourceNameKey = QStringLiteral("lastShakeSource/displayName");
const QString kLastSourcePathKey = QStringLiteral("lastShakeSource/path");
const QString kLastSourceIconKey = QStringLiteral("lastShakeSource/iconName");

// Same store as the other Tokri settings (see main.cpp).
#define TOKRI_SETTINGS(var)     QSettings var(QSettings::NativeFormat, QSettings::UserScope,                   QStringLiteral("Tokri"), QStringLiteral("Tokri"))

QString normalized(const QString &fileName)
{
    return fileName.trimmed().toLower();
}

#ifdef Q_OS_WIN
// FileDescription from the executable's version resource, e.g. "Krita".
QString fileDescription(const QString &path)
{
    const std::wstring wpath = path.toStdWString();
    DWORD handle = 0;
    const DWORD size = GetFileVersionInfoSizeW(wpath.c_str(), &handle);
    if (!size)
        return {};

    QByteArray buffer(int(size), Qt::Uninitialized);
    if (!GetFileVersionInfoW(wpath.c_str(), 0, size, buffer.data()))
        return {};

    struct LangCodePage { WORD language; WORD codePage; } *translations = nullptr;
    UINT translationsBytes = 0;
    if (!VerQueryValueW(buffer.data(), L"\\VarFileInfo\\Translation",
                        reinterpret_cast<void **>(&translations), &translationsBytes)
        || translationsBytes < sizeof(LangCodePage))
        return {};

    const QString subBlock = QStringLiteral("\\StringFileInfo\\%1%2\\FileDescription")
                                 .arg(translations[0].language, 4, 16, QLatin1Char('0'))
                                 .arg(translations[0].codePage, 4, 16, QLatin1Char('0'));
    wchar_t *value = nullptr;
    UINT valueChars = 0;
    if (!VerQueryValueW(buffer.data(), subBlock.toStdWString().c_str(),
                        reinterpret_cast<void **>(&value), &valueChars)
        || !value || valueChars == 0)
        return {};

    return QString::fromWCharArray(value).trimmed();
}
#endif

}

#ifdef Q_OS_WIN
DragSourceApp DragSourceApp::fromProcessId(quint32 pid)
{
    DragSourceApp app;
    if (!pid)
        return app;

    // LIMITED_INFORMATION also works for elevated processes.
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return app;

    wchar_t buffer[MAX_PATH * 4];
    DWORD length = DWORD(std::size(buffer));
    if (QueryFullProcessImageNameW(process, 0, buffer, &length))
        app.path = QString::fromWCharArray(buffer, int(length));
    CloseHandle(process);

    if (app.path.isEmpty())
        return app;

    app.fileName = QFileInfo(app.path).fileName();
    app.displayName = fileDescription(app.path);
    if (app.displayName.isEmpty())
        app.displayName = QFileInfo(app.path).completeBaseName();
    return app;
}
#endif

IgnoredApps &IgnoredApps::instance()
{
    static IgnoredApps apps;
    return apps;
}

bool IgnoredApps::isSupported()
{
#ifdef Q_OS_WIN
    return true;
#elif defined(Q_OS_LINUX)
    return LinuxActiveWindow::instance().isAvailable();
#else
    return false;
#endif
}

IgnoredApps::IgnoredApps()
{
    TOKRI_SETTINGS(s);
    for (const QString &app : s.value(kIgnoredAppsKey).toStringList()) {
        const QString name = normalized(app);
        if (!name.isEmpty() && !mApps.contains(name))
            mApps.append(name);
    }
    mLastSource.fileName = s.value(kLastSourceFileKey).toString();
    mLastSource.displayName = s.value(kLastSourceNameKey).toString();
    mLastSource.path = s.value(kLastSourcePathKey).toString();
    mLastSource.iconName = s.value(kLastSourceIconKey).toString();
}

bool IgnoredApps::contains(const QString &fileName) const
{
    return mApps.contains(normalized(fileName));
}

bool IgnoredApps::matches(const DragSourceApp &app) const
{
    if (contains(app.fileName))
        return true;
    for (const QString &alias : app.aliases) {
        if (contains(alias))
            return true;
    }
    return false;
}

void IgnoredApps::add(const QString &fileName)
{
    const QString name = normalized(fileName);
    if (name.isEmpty() || mApps.contains(name))
        return;
    mApps.append(name);
    mApps.sort();
    save();
    Logger::instance().log() << "ignoredApps add=" << name;
    emit changed();
}

void IgnoredApps::remove(const QString &fileName)
{
    if (!mApps.removeAll(normalized(fileName)))
        return;
    save();
    Logger::instance().log() << "ignoredApps remove=" << normalized(fileName);
    emit changed();
}

void IgnoredApps::setLastSource(const DragSourceApp &app)
{
    if (!app.isValid())
        return;
    if (app.fileName == mLastSource.fileName && app.path == mLastSource.path
        && app.displayName == mLastSource.displayName && app.iconName == mLastSource.iconName)
        return;

    mLastSource = app;
    TOKRI_SETTINGS(s);
    s.setValue(kLastSourceFileKey, app.fileName);
    s.setValue(kLastSourceNameKey, app.displayName);
    s.setValue(kLastSourcePathKey, app.path);
    s.setValue(kLastSourceIconKey, app.iconName);
    emit lastSourceChanged();
}

void IgnoredApps::save() const
{
    TOKRI_SETTINGS(s);
    s.setValue(kIgnoredAppsKey, mApps);
}
