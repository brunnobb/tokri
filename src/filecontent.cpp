#include "filecontent.h"

#include "loghelpers.h"
#include "textfile.h"

#include <QFile>
#include <QFileInfo>
#include <QImageReader>

namespace {

// Large files are skipped so a stray multi-GB log can't freeze the clipboard.
constexpr qint64 kMaxContentBytes = 20 * 1024 * 1024;

bool isImageFile(const QString &path)
{
    return !QImageReader::imageFormat(path).isEmpty();
}

}

bool FileContent::hasReadableContent(const QString &path)
{
    const QFileInfo fi(path);
    if (!fi.isFile() || fi.size() > kMaxContentBytes)
        return false;
    return isImageFile(path) || TextFile::isTextFile(path);
}

FileContent FileContent::load(const QStringList &paths)
{
    FileContent content;
    QStringList texts;

    for (const QString &path : paths) {
        const QFileInfo fi(path);
        if (!fi.isFile() || fi.size() > kMaxContentBytes) {
            Logger::instance().log() << "content skipped path=" << path
                                     << "size=" << fi.size();
            continue;
        }

        if (isImageFile(path)) {
            if (content.image.isNull()) {
                QImageReader reader(path);
                reader.setAutoTransform(true);
                content.image = reader.read();
            }
            continue;
        }

        if (!TextFile::isTextFile(path))
            continue;

        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            Logger::instance().log() << "content open failed path=" << path;
            continue;
        }
        texts.append(QString::fromUtf8(file.readAll()));
    }

    if (!texts.isEmpty()) {
        content.text = texts.join(QStringLiteral("\n\n"));
        content.image = QImage(); // text wins when both are selected
    }

    return content;
}

QMimeData *FileContent::toMimeData() const
{
    if (isEmpty())
        return nullptr;

    auto *mime = new QMimeData;
    if (!text.isEmpty())
        mime->setText(text);
    else
        mime->setImageData(image);
    return mime;
}
