#ifndef HELPWINDOW_H
#define HELPWINDOW_H

#include <QDialog>

class QAction;
class QCheckBox;
class QTabWidget;

// "Info" window opened from the (i) button or F1: keyboard shortcuts and
// mouse gestures on one tab, user settings on the other.
class HelpWindow : public QDialog
{
    Q_OBJECT
public:
    enum Tab { ShortcutsTab = 0, SettingsTab = 1 };

    // startMinimizedAction is the checkable action shared with the window
    // and tray menus; the settings checkbox mirrors it both ways.
    explicit HelpWindow(QAction *startMinimizedAction, QWidget *parent = nullptr);

    void setCurrentTab(Tab tab);

signals:
    // Emitted when the user picks a new default basket size (in tiles).
    void defaultSizeChanged(double columns, double rows);

private:
    QWidget *createShortcutsTab();
    QWidget *createSettingsTab(QAction *startMinimizedAction);
    QWidget *createIgnoredAppsGroup(QWidget *parent);
    QWidget *createWindowSizeGroup(QWidget *parent);

    QTabWidget *mTabs = nullptr;
};

#endif // HELPWINDOW_H
