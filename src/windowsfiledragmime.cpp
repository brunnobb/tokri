#include "windowsfiledragmime.h"

#include <QDir>
#include <QStringList>
#include <QWindowsMimeConverter>

#include <windows.h>
#include <shlobj.h>

#include <cstring>

namespace {

const QString kLocalFilesMime = QStringLiteral("application/x-tokri-local-files");

FORMATETC hdropFormat()
{
    FORMATETC fmt;
    fmt.cfFormat = CF_HDROP;
    fmt.ptd = nullptr;
    fmt.dwAspect = DVASPECT_CONTENT;
    fmt.lindex = -1;
    fmt.tymed = TYMED_HGLOBAL;
    return fmt;
}

QStringList pathsFrom(const QMimeData *mimeData)
{
    if (!mimeData || !mimeData->hasFormat(kLocalFilesMime))
        return {};
    return QString::fromUtf8(mimeData->data(kLocalFilesMime))
        .split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

// Converts Tokri's private local-files format into CF_HDROP only, so the
// drag source looks like a plain Explorer file drag.
class LocalFilesToHDropConverter : public QWindowsMimeConverter
{
public:
    bool canConvertFromMime(const FORMATETC &formatetc,
                            const QMimeData *mimeData) const override
    {
        return formatetc.cfFormat == CF_HDROP
               && (formatetc.tymed & TYMED_HGLOBAL)
               && !pathsFrom(mimeData).isEmpty();
    }

    bool convertFromMime(const FORMATETC &formatetc, const QMimeData *mimeData,
                         STGMEDIUM *pmedium) const override
    {
        if (!canConvertFromMime(formatetc, mimeData))
            return false;

        // DROPFILES header followed by a double-null-terminated list of
        // null-terminated wide-char paths.
        std::wstring files;
        for (const QString &path : pathsFrom(mimeData)) {
            files += QDir::toNativeSeparators(path).toStdWString();
            files.push_back(L'\0');
        }
        files.push_back(L'\0');

        const SIZE_T bytes = sizeof(DROPFILES) + files.size() * sizeof(wchar_t);
        HGLOBAL hGlobal = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, bytes);
        if (!hGlobal)
            return false;

        auto *dropFiles = static_cast<DROPFILES *>(GlobalLock(hGlobal));
        if (!dropFiles) {
            GlobalFree(hGlobal);
            return false;
        }
        dropFiles->pFiles = sizeof(DROPFILES);
        dropFiles->fWide = TRUE;
        std::memcpy(reinterpret_cast<char *>(dropFiles) + sizeof(DROPFILES),
                    files.data(), files.size() * sizeof(wchar_t));
        GlobalUnlock(hGlobal);

        pmedium->tymed = TYMED_HGLOBAL;
        pmedium->hGlobal = hGlobal;
        pmedium->pUnkForRelease = nullptr;
        return true;
    }

    QList<FORMATETC> formatsForMime(const QString &mimeType,
                                    const QMimeData *mimeData) const override
    {
        if (mimeType == kLocalFilesMime && !pathsFrom(mimeData).isEmpty())
            return {hdropFormat()};
        return {};
    }

    // Outgoing only: incoming drops keep using Qt's built-in converters.
    bool canConvertToMime(const QString &, IDataObject *) const override
    {
        return false;
    }

    QVariant convertToMime(const QString &, IDataObject *, QMetaType) const override
    {
        return {};
    }

    QString mimeForFormat(const FORMATETC &) const override
    {
        return {};
    }
};

void ensureConverterRegistered()
{
    // Constructing a QWindowsMimeConverter registers it globally. It must be
    // created after QGuiApplication exists, and is intentionally never deleted
    // so it outlives the platform integration.
    static LocalFilesToHDropConverter *converter = new LocalFilesToHDropConverter;
    Q_UNUSED(converter);
}

}

namespace WindowsFileDragMime {

QMimeData *createFileDragMimeData(const QList<QUrl> &urls)
{
    QStringList paths;
    paths.reserve(urls.size());
    for (const QUrl &u : urls) {
        if (u.isLocalFile())
            paths.append(u.toLocalFile());
    }
    if (paths.isEmpty())
        return nullptr;

    ensureConverterRegistered();

    auto *mime = new QMimeData;
    mime->setData(kLocalFilesMime, paths.join(QLatin1Char('\n')).toUtf8());
    return mime;
}

QList<QUrl> localFileUrls(const QMimeData *mimeData)
{
    QList<QUrl> urls;
    for (const QString &path : pathsFrom(mimeData))
        urls.append(QUrl::fromLocalFile(path));
    return urls;
}

}
