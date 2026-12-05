#ifndef WINDOWSFILEDRAGMIME_H
#define WINDOWSFILEDRAGMIME_H

#include <QList>
#include <QMimeData>
#include <QUrl>

// Windows-only helper for dragging basket files out of Tokri.
//
// Qt exposes every QMimeData with URLs as CF_HDROP *and* as
// UniformResourceLocator(W) (a file:// URL). Chromium/WebView2-based targets
// such as the new Outlook prefer the URL flavour, treat the drop as a link and
// sanitise it to "about:blank#blocked" instead of attaching the file.
//
// To look exactly like an Explorer file drag, the drag mime data carries the
// paths only in a private format, and a QWindowsMimeConverter turns that
// format into CF_HDROP and nothing else.
namespace WindowsFileDragMime {

// Builds drag/clipboard mime data that Windows exposes as a pure CF_HDROP
// file list. Returns nullptr when none of the URLs are local files.
QMimeData *createFileDragMimeData(const QList<QUrl> &urls);

// Local file URLs stored by createFileDragMimeData(), or an empty list.
// Used when Tokri reads back its own clipboard (paste into the basket), where
// Qt hands back the original QMimeData with only the private format.
QList<QUrl> localFileUrls(const QMimeData *mimeData);

}

#endif // WINDOWSFILEDRAGMIME_H
