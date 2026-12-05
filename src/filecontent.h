#ifndef FILECONTENT_H
#define FILECONTENT_H

#include <QImage>
#include <QMimeData>
#include <QString>
#include <QStringList>

// Reads the *content* of basket files (text or image) so it can be put on the
// clipboard or dragged into targets that don't accept files, such as text
// fields and chat apps.
struct FileContent
{
    QString text;
    QImage image;

    bool isEmpty() const { return text.isEmpty() && image.isNull(); }

    // Text files are concatenated (blank line between them). If no text file
    // is selected, the first readable image is used. Safe to call off the GUI
    // thread.
    static FileContent load(const QStringList &paths);

    // True if the file is a text file or an image Tokri can read.
    static bool hasReadableContent(const QString &path);

    // Builds mime data for the content. Must be called on the GUI thread.
    // Returns nullptr when the content is empty.
    QMimeData *toMimeData() const;
};

#endif // FILECONTENT_H
