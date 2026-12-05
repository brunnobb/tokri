#include "helpwindow.h"

#include <QAction>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QTabWidget>
#include <QVBoxLayout>

#include <iterator>

namespace {

struct Shortcut {
    const char *action;
    const char *keys;
};

#if defined(Q_OS_WIN)
constexpr const char *TrashLabel = "Delete";
#else
constexpr const char *TrashLabel = "Move to Trash";
#endif

const Shortcut kShortcuts[] = {
#ifdef Q_OS_MACOS
    { "Open item",      "⌘O" },
    { "Copy",           "⌘C" },
    { "Copy content",   "⇧⌘C" },
    { "Paste",          "⌘V" },
    { "Rename",         "↩" },
    { TrashLabel,       "⌘⌫" },
    { "Select all",     "⌘A" },
    { "Hide basket",    "Esc" },
    { "Shortcuts & settings", "F1" },
#else
    { "Open item",      "Enter" },
    { "Copy",           "Ctrl+C" },
    { "Copy content",   "Ctrl+Shift+C" },
    { "Paste",          "Ctrl+V" },
    { "Rename",         "F2" },
    { TrashLabel,       "Delete" },
    { "Select all",     "Ctrl+A" },
    { "Hide basket",    "Esc" },
    { "Shortcuts & settings", "F1" },
#endif
};

const Shortcut kMouseGestures[] = {
    { "Summon basket",        "Shake while dragging" },
    { "Move file out",        "Drag" },
#ifdef Q_OS_MACOS
    { "Copy file out",        "⌥ Option + drag" },
#else
    { "Copy file out",        "Ctrl + drag" },
#endif
    { "Drag file content (text / image)", "Shift + drag" },
};

void addRows(QFormLayout *layout, const Shortcut *items, int count, QWidget *parent)
{
    for (int i = 0; i < count; ++i) {
        auto *action = new QLabel(QObject::tr(items[i].action), parent);
        auto *keys = new QLabel(QObject::tr(items[i].keys), parent);
        keys->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        QFont font = keys->font();
        font.setBold(true);
        keys->setFont(font);

        layout->addRow(action, keys);
    }
}

QLabel *sectionLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    QFont font = label->font();
    font.setBold(true);
    font.setPointSize(font.pointSize() + 1);
    label->setFont(font);
    return label;
}

} // namespace

HelpWindow::HelpWindow(QAction *startMinimizedAction, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Tokri"));
    setModal(true);
    setMinimumWidth(420);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);

    mTabs = new QTabWidget(this);
    mTabs->addTab(createShortcutsTab(), tr("Shortcuts"));
    mTabs->addTab(createSettingsTab(startMinimizedAction), tr("Settings"));
    layout->addWidget(mTabs);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    layout->addWidget(buttons);
}

void HelpWindow::setCurrentTab(Tab tab)
{
    mTabs->setCurrentIndex(tab);
}

QWidget *HelpWindow::createShortcutsTab()
{
    auto *page = new QWidget(this);
    auto *layout = new QFormLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setHorizontalSpacing(48);
    layout->setVerticalSpacing(8);
    layout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    layout->addRow(sectionLabel(tr("Keyboard"), page));
    addRows(layout, kShortcuts, int(std::size(kShortcuts)), page);

    layout->addItem(new QSpacerItem(0, 8));
    layout->addRow(sectionLabel(tr("Mouse"), page));
    addRows(layout, kMouseGestures, int(std::size(kMouseGestures)), page);

    return page;
}

QWidget *HelpWindow::createSettingsTab(QAction *startMinimizedAction)
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(6);

    auto *startMinimized = new QCheckBox(tr("Start minimized"), page);
    auto *hint = new QLabel(
        tr("Start Tokri hidden in the system tray. Shake while dragging, or use "
           "the tray icon, to open the basket."),
        page);
    hint->setWordWrap(true);
    hint->setContentsMargins(22, 0, 0, 0);
    hint->setEnabled(false); // dimmed secondary text

    if (startMinimizedAction) {
        // The QAction persists the setting; keep checkbox and action in sync.
        startMinimized->setChecked(startMinimizedAction->isChecked());
        connect(startMinimized, &QCheckBox::toggled,
                startMinimizedAction, &QAction::setChecked);
        connect(startMinimizedAction, &QAction::toggled,
                startMinimized, &QCheckBox::setChecked);
    } else {
        startMinimized->setEnabled(false);
    }

    layout->addWidget(startMinimized);
    layout->addWidget(hint);
    layout->addStretch(1);
    return page;
}
