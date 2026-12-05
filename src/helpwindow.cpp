#include "helpwindow.h"

#include "ignoredapps.h"
#include "windowsizesettings.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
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
    layout->addSpacing(12);
    layout->addWidget(createWindowSizeGroup(page));
    layout->addSpacing(6);
    layout->addWidget(createIgnoredAppsGroup(page));
    layout->addStretch(1);
    return page;
}

QWidget *HelpWindow::createWindowSizeGroup(QWidget *parent)
{
    namespace WS = WindowSizeSettings;

    auto *group = new QGroupBox(tr("Default window size"), parent);
    auto *layout = new QFormLayout(group);
    layout->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);

    const auto makeCombo = [group](double current) {
        auto *combo = new QComboBox(group);
        for (double v = WS::Min; v <= WS::Max; v += WS::Step)
            combo->addItem(QString::number(v), v);
        combo->setCurrentIndex(combo->findData(current));
        return combo;
    };

    auto *columns = makeCombo(WS::columns());
    auto *rows = makeCombo(WS::rows());
    layout->addRow(tr("Width (items):"), columns);
    layout->addRow(tr("Height (items):"), rows);

    auto *hint = new QLabel(
        tr("Measured in items. Use halves (e.g. 2.5) to leave part of the next "
           "row or column peeking out."),
        group);
    hint->setWordWrap(true);
    hint->setEnabled(false); // dimmed secondary text
    layout->addRow(hint);

    const auto apply = [this, columns, rows] {
        const double c = columns->currentData().toDouble();
        const double r = rows->currentData().toDouble();
        WS::setColumns(c);
        WS::setRows(r);
        emit defaultSizeChanged(c, r);
    };
    connect(columns, &QComboBox::currentIndexChanged, group, apply);
    connect(rows, &QComboBox::currentIndexChanged, group, apply);

    return group;
}

QWidget *HelpWindow::createIgnoredAppsGroup(QWidget *parent)
{
    IgnoredApps &ignored = IgnoredApps::instance();

    auto *group = new QGroupBox(tr("Ignored apps"), parent);
    auto *layout = new QVBoxLayout(group);
    layout->setSpacing(8);

    auto *description = new QLabel(
        IgnoredApps::isSupported()
            ? tr("Shaking while dragging in these apps won't open Tokri. "
                 "Useful for games, drawing apps and IDEs.")
            : tr("Shaking while dragging in these apps won't open Tokri. "
                 "Only available on Windows for now."),
        group);
    description->setWordWrap(true);
    layout->addWidget(description);

    // Last app a shake-drag started in, with a one-click "Ignore".
    auto *lastRow = new QHBoxLayout;
    auto *lastIcon = new QLabel(group);
    lastIcon->setFixedSize(20, 20);
    auto *lastLabel = new QLabel(group);
    lastLabel->setTextFormat(Qt::RichText);
    auto *ignoreLast = new QPushButton(tr("Ignore"), group);
    lastRow->addWidget(lastIcon);
    lastRow->addWidget(lastLabel, 1);
    lastRow->addWidget(ignoreLast);
    layout->addLayout(lastRow);

    auto *list = new QListWidget(group);
    list->setMinimumHeight(110);
    list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    layout->addWidget(list);

    auto *buttons = new QHBoxLayout;
    auto *addButton = new QPushButton(tr("Add..."), group);
    auto *removeButton = new QPushButton(tr("Remove"), group);
    buttons->addWidget(addButton);
    buttons->addWidget(removeButton);
    buttons->addStretch(1);
    layout->addLayout(buttons);

    const auto iconFor = [](const QString &fileName) {
        static QFileIconProvider provider;
        const DragSourceApp last = IgnoredApps::instance().lastSource();
        if (last.fileName.compare(fileName, Qt::CaseInsensitive) == 0
            && QFileInfo::exists(last.path))
            return provider.icon(QFileInfo(last.path));
        return provider.icon(QFileIconProvider::File);
    };

    const auto refreshLast = [lastIcon, lastLabel, ignoreLast, iconFor] {
        const DragSourceApp last = IgnoredApps::instance().lastSource();
        if (!last.isValid()) {
            lastIcon->clear();
            lastLabel->setText(tr("Last shake came from: <i>none yet</i>"));
            ignoreLast->setEnabled(false);
            return;
        }
        lastIcon->setPixmap(iconFor(last.fileName).pixmap(16, 16));
        lastLabel->setText(tr("Last shake came from: <b>%1</b> (%2)")
                               .arg(last.displayName.toHtmlEscaped(),
                                    last.fileName.toHtmlEscaped()));
        lastLabel->setToolTip(last.path);
        const bool already = IgnoredApps::instance().contains(last.fileName);
        ignoreLast->setEnabled(!already);
        ignoreLast->setText(already ? tr("Ignored") : tr("Ignore"));
    };

    const auto refreshList = [list, removeButton, iconFor] {
        list->clear();
        for (const QString &app : IgnoredApps::instance().list())
            list->addItem(new QListWidgetItem(iconFor(app), app));
        removeButton->setEnabled(false);
    };

    // Ignoring Explorer would disable shakes for the most common drag source.
    const auto confirmAdd = [this](const QString &fileName) {
        if (fileName.compare(QStringLiteral("explorer.exe"), Qt::CaseInsensitive) == 0) {
            const auto answer = QMessageBox::warning(
                this, tr("Ignore File Explorer?"),
                tr("Most file drags start in File Explorer and on the desktop. "
                   "Ignoring explorer.exe will stop Tokri from opening for "
                   "them.\n\nIgnore it anyway?"),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer != QMessageBox::Yes)
                return;
        }
        IgnoredApps::instance().add(fileName);
    };

    connect(ignoreLast, &QPushButton::clicked, group, [confirmAdd] {
        confirmAdd(IgnoredApps::instance().lastSource().fileName);
    });

    connect(addButton, &QPushButton::clicked, group, [this, confirmAdd] {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Choose an app to ignore"), QString(),
            tr("Programs (*.exe);;All files (*)"));
        if (!path.isEmpty())
            confirmAdd(QFileInfo(path).fileName());
    });

    connect(removeButton, &QPushButton::clicked, group, [list] {
        const auto items = list->selectedItems();
        QStringList names;
        for (const QListWidgetItem *item : items)
            names << item->text();
        for (const QString &name : names)
            IgnoredApps::instance().remove(name);
    });

    connect(list, &QListWidget::itemSelectionChanged, group, [list, removeButton] {
        removeButton->setEnabled(!list->selectedItems().isEmpty());
    });

    connect(&ignored, &IgnoredApps::changed, group, [refreshList, refreshLast] {
        refreshList();
        refreshLast();
    });
    connect(&ignored, &IgnoredApps::lastSourceChanged, group, [refreshLast, refreshList] {
        refreshLast();
        refreshList(); // icons may now be resolvable
    });

    refreshList();
    refreshLast();

    if (!IgnoredApps::isSupported()) {
        // Grey out everything but keep the description readable.
        for (QWidget *w : group->findChildren<QWidget *>())
            if (w != description)
                w->setEnabled(false);
        group->setEnabled(false);
    }

    return group;
}
