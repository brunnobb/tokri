#include "linuxactivewindow.h"

#include "loghelpers.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

#ifdef TOKRI_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#endif

namespace {

const QString kKWinService = QStringLiteral("org.kde.KWin");
const QString kScriptingPath = QStringLiteral("/Scripting");
const QString kScriptingInterface = QStringLiteral("org.kde.kwin.Scripting");
const QString kPluginName = QStringLiteral("tokri-activewindow");
const QString kObjectPath = QStringLiteral("/ActiveWindow");
const QString kTokriService = QStringLiteral("com.ysuraj.Tokri");

// %1 = D-Bus service to report to, %2 = object path.
// Supports Plasma 6 (windowActivated/activeWindow) and Plasma 5
// (clientActivated/activeClient).
const char kScriptTemplate[] = R"JS(
var tokriTracked = null;

function tokriReport(w) {
    callDBus("%1", "%2", "com.ysuraj.Tokri.ActiveWindow", "update",
             w ? String(w.resourceClass || "") : "",
             w ? (w.pid | 0) : 0,
             w ? String(w.desktopFileName || "") : "",
             w ? !!w.fullScreen : false);
}

function tokriFullScreenChanged() {
    tokriReport(tokriTracked);
}

function tokriActivated(w) {
    if (tokriTracked) {
        try { tokriTracked.fullScreenChanged.disconnect(tokriFullScreenChanged); } catch (e) {}
    }
    tokriTracked = w || null;
    if (tokriTracked) {
        try { tokriTracked.fullScreenChanged.connect(tokriFullScreenChanged); } catch (e) {}
    }
    tokriReport(tokriTracked);
}

if (workspace.windowActivated) {
    workspace.windowActivated.connect(tokriActivated);
    tokriActivated(workspace.activeWindow);
} else {
    workspace.clientActivated.connect(tokriActivated);
    tokriActivated(workspace.activeClient);
}
)JS";

bool isKde()
{
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    return desktop.contains(QLatin1String("KDE"), Qt::CaseInsensitive);
}

QStringList applicationDirs()
{
    QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QString home = QDir::homePath();
    // Flatpak exports are not always on XDG_DATA_DIRS (e.g. inside a container).
    for (const QString &dir : {home + QStringLiteral("/.local/share/flatpak/exports/share/applications"),
                               QStringLiteral("/var/lib/flatpak/exports/share/applications"),
                               QStringLiteral("/usr/local/share/applications"),
                               QStringLiteral("/usr/share/applications"),
                               QStringLiteral("/run/host/usr/share/applications")}) {
        if (!dirs.contains(dir))
            dirs << dir;
    }
    return dirs;
}

QString findDesktopFile(const QString &id)
{
    if (id.isEmpty())
        return {};
    const QString fileName = id.endsWith(QLatin1String(".desktop")) ? id : id + QStringLiteral(".desktop");
    for (const QString &dir : applicationDirs()) {
        const QString path = dir + QLatin1Char('/') + fileName;
        if (QFileInfo::exists(path))
            return path;
    }
    return {};
}

// Reads Name= and Icon= from the [Desktop Entry] group.
void readDesktopFile(const QString &path, QString *name, QString *icon)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    QTextStream in(&file);
    bool inEntry = false;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inEntry = (line == QLatin1String("[Desktop Entry]"));
            continue;
        }
        if (!inEntry)
            continue;
        if (name->isEmpty() && line.startsWith(QLatin1String("Name=")))
            *name = line.mid(5).trimmed();
        else if (icon->isEmpty() && line.startsWith(QLatin1String("Icon=")))
            *icon = line.mid(5).trimmed();
    }
}

} // namespace

LinuxActiveWindow &LinuxActiveWindow::instance()
{
    static LinuxActiveWindow tracker;
    return tracker;
}

bool LinuxActiveWindow::start()
{
#ifdef TOKRI_HAVE_DBUS
    Logger &log = Logger::instance();
    log.push("activeWindow");

    if (mAvailable) {
        log.pop();
        return true;
    }

    if (!isKde()) {
        log.log() << "not a KDE session; per-app ignore list unavailable";
        log.pop();
        return false;
    }

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        log.log() << "no session bus";
        log.pop();
        return false;
    }

    if (!bus.registerObject(kObjectPath, this, QDBusConnection::ExportScriptableSlots)) {
        log.log() << "registerObject failed:" << bus.lastError().message();
        log.pop();
        return false;
    }

    // Prefer a well-known name; fall back to our unique name (e.g. when a
    // sandbox does not allow owning it).
    QString target = bus.baseService();
    if (bus.interface() && bus.interface()->registerService(kTokriService).isValid()
        && bus.interface()->isServiceRegistered(kTokriService).value()) {
        const QString owner = bus.interface()->serviceOwner(kTokriService).value();
        if (owner == bus.baseService())
            target = kTokriService;
    }

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    const QString scriptPath = dir + QStringLiteral("/kwin-activewindow.js");
    {
        QFile file(scriptPath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            log.log() << "cannot write KWin script" << scriptPath;
            log.pop();
            return false;
        }
        file.write(QString::fromUtf8(kScriptTemplate).arg(target, kObjectPath).toUtf8());
    }

    // A previous instance that crashed may have left its script loaded.
    bus.call(QDBusMessage::createMethodCall(kKWinService, kScriptingPath, kScriptingInterface,
                                            QStringLiteral("unloadScript"))
             << kPluginName);

    QDBusMessage load = QDBusMessage::createMethodCall(kKWinService, kScriptingPath, kScriptingInterface,
                                                       QStringLiteral("loadScript"));
    load << scriptPath << kPluginName;
    const QDBusReply<int> id = bus.call(load);
    if (!id.isValid() || id.value() < 0) {
        log.log() << "KWin loadScript failed:" << (id.isValid() ? QString::number(id.value())
                                                                : id.error().message());
        log.pop();
        return false;
    }

    // Plasma 6 exposes /Scripting/Script<N>, Plasma 5 exposes /<N>.
    bool started = false;
    for (const QString &path : {QStringLiteral("/Scripting/Script%1").arg(id.value()),
                                QStringLiteral("/%1").arg(id.value())}) {
        const QDBusMessage reply = bus.call(QDBusMessage::createMethodCall(
            kKWinService, path, QStringLiteral("org.kde.kwin.Script"), QStringLiteral("run")));
        if (reply.type() != QDBusMessage::ErrorMessage) {
            started = true;
            break;
        }
    }
    if (!started) {
        log.log() << "KWin script run failed";
        stop();
        log.pop();
        return false;
    }

    QObject::connect(qApp, &QCoreApplication::aboutToQuit, this, &LinuxActiveWindow::stop);

    mAvailable = true;
    log.log() << "KWin active-window script loaded, reporting to" << target;
    log.pop();
    return true;
#else
    return false;
#endif
}

void LinuxActiveWindow::stop()
{
#ifdef TOKRI_HAVE_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    bus.call(QDBusMessage::createMethodCall(kKWinService, kScriptingPath, kScriptingInterface,
                                            QStringLiteral("unloadScript"))
             << kPluginName);
    mAvailable = false;
#endif
}

void LinuxActiveWindow::update(const QString &resourceClass, int pid,
                               const QString &desktopFileName, bool fullScreen)
{
    mCurrent.resourceClass = resourceClass;
    mCurrent.desktopFileName = desktopFileName;
    mCurrent.pid = pid;
    mCurrent.fullScreen = fullScreen;
    mCurrent.valid = !resourceClass.isEmpty() || !desktopFileName.isEmpty();
}

bool LinuxActiveWindow::isSelf() const
{
    if (!mCurrent.valid)
        return false;
    if (mCurrent.pid && mCurrent.pid == QCoreApplication::applicationPid())
        return true;
    for (const QString &name : {mCurrent.desktopFileName, mCurrent.resourceClass}) {
        if (name.compare(QLatin1String("com.ysuraj.Tokri"), Qt::CaseInsensitive) == 0
            || name.compare(QLatin1String("tokri"), Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

DragSourceApp LinuxActiveWindow::currentSourceApp() const
{
    DragSourceApp app;
    if (!mCurrent.valid)
        return app;

    // The ignore list matches on the app id: the .desktop name when KWin
    // knows it, otherwise the window class.
    app.fileName = !mCurrent.desktopFileName.isEmpty() ? mCurrent.desktopFileName
                                                       : mCurrent.resourceClass;
    if (!mCurrent.resourceClass.isEmpty()
        && mCurrent.resourceClass.compare(app.fileName, Qt::CaseInsensitive) != 0)
        app.aliases << mCurrent.resourceClass;

    QString desktopFile = findDesktopFile(mCurrent.desktopFileName);
    if (desktopFile.isEmpty())
        desktopFile = findDesktopFile(mCurrent.resourceClass);
    if (desktopFile.isEmpty())
        desktopFile = findDesktopFile(mCurrent.resourceClass.toLower());

    if (!desktopFile.isEmpty()) {
        app.path = desktopFile;
        readDesktopFile(desktopFile, &app.displayName, &app.iconName);
    } else if (mCurrent.pid > 0) {
        app.path = QFileInfo(QStringLiteral("/proc/%1/exe").arg(mCurrent.pid)).symLinkTarget();
    }

    if (app.displayName.isEmpty())
        app.displayName = mCurrent.resourceClass.isEmpty() ? app.fileName : mCurrent.resourceClass;
    return app;
}
