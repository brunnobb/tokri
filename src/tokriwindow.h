#ifndef TOKRIWINDOW_H
#define TOKRIWINDOW_H

#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QFrame>
#include <QList>
#include <QListView>
#include <QMainWindow>
#include <QMimeData>
#include <QStringList>
#include <QTimer>
#include <QToolButton>
#include <QUrl>

QT_BEGIN_NAMESPACE
namespace Ui {
class TokriWindow;
}
QT_END_NAMESPACE

class TokriWindow : public QMainWindow
{
    Q_OBJECT

public:
    TokriWindow(QWidget *parent = nullptr);
    ~TokriWindow();
    Ui::TokriWindow* uiHandle();
    void sleep();
    void wakeUp();

    // Resize the basket to fit `columns` x `rows` thumbnail tiles
    // (halves allowed, e.g. 2.5 rows). Used as the default window size.
    void setDefaultSize(double columns, double rows);

public slots:
    void applyTheme();
    void setChromeVisible(bool visible);
    void toggleChrome();
    void resetInactivityTimer();
    void onShakeDetect();
    void deleteSelection();
    void renameSelection();
    void copySelection();
    void copySelectionContent();
    void openSelection();
    void selectAll();

signals:
    void pasteRequested();
    void infoRequested();
    void themeChanged(bool isDark);

protected:
    void showEvent(QShowEvent *e) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    void closeEvent(QCloseEvent *e) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    Ui::TokriWindow *ui;

    void init();
    void applyDefaultSize();
    void moveNearCursor();
    void openItem(QString filePath);
    QList<QUrl> selectedUrls() const;
    QStringList selectedPaths() const;
    bool selectionHasContent() const;
    void positionInfoButton();
    void setWindowButtonsVisible(bool visible);
    void onInactivityTimeout();

#ifdef Q_OS_WIN
    void updateWindowsTitleBarTheme(bool dark);
#endif

    bool mChromeVisible = false;
    double mDefaultColumns = 3.0;
    double mDefaultRows = 2.0;
    bool mAltKeyPressedAlone = false;
    QPoint mDragPosition;
    QTimer mInactivityTimer;

    QWidget *mHeaderBar = nullptr;
    QFrame *mDragHandle = nullptr;
    QToolButton *mCloseButton = nullptr;
    QToolButton *mInfoButton = nullptr;
};
#endif // TOKRIWINDOW_H
