#include "SettingsDialog.h"

#include "AppSettings.h"
#include "Documents.h"
#include "Replace.h"
#include "ShortcutMap.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

using namespace garimpo;

namespace {

QLabel *note(const QString &text)
{
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    label->setForegroundRole(QPalette::PlaceholderText);
    return label;
}

/// Stacks a field with what belongs to it (buttons, a note) close below it, so they read as one setting.
QWidget *stacked(const QList<QWidget *> &parts)
{
    auto *box = new QWidget;
    auto *layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    for (QWidget *part : parts) {
        const bool grows = part->sizePolicy().horizontalPolicy() & QSizePolicy::ExpandFlag;
        layout->addWidget(part, 0, grows ? Qt::Alignment() : Qt::AlignLeft);
    }
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    return box;
}

QWidget *wrapped(QLayout *layout)
{
    auto *widget = new QWidget;
    layout->setContentsMargins(0, 0, 0, 0);
    widget->setLayout(layout);
    return widget;
}

/// Adds a row of stacked parts with the label centered on the first part alone:
/// QFormLayout would center it on the whole stack.
void addStackedRow(QFormLayout *form, const QString &label, const QList<QWidget *> &parts)
{
    auto *title = new QLabel(label);
    title->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    title->setFixedHeight(parts.first()->sizeHint().height());
    form->addRow(title, stacked(parts));
}

} // namespace

SettingsDialog::SettingsDialog(History *history, ShortcutMap *shortcuts, QWidget *parent)
    : QDialog(parent), m_history(history), m_shortcuts(shortcuts)
{
    setWindowTitle(QStringLiteral("Settings"));
    auto *tabs = new QTabWidget;
    tabs->addTab(generalPage(), QStringLiteral("General"));
    tabs->addTab(shortcutsPage(), QStringLiteral("Shortcuts"));
    tabs->addTab(historyPage(), QStringLiteral("History"));
    tabs->addTab(storagePage(), QStringLiteral("Storage"));
    auto *close = new QPushButton(QStringLiteral("Close"));
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(tabs);
    layout->addWidget(close, 0, Qt::AlignRight);
    // Opens tall enough to show the wrapped notes in full.
    constexpr int kWidth = 720;
    const int height = layout->hasHeightForWidth() ? layout->totalHeightForWidth(kWidth) : sizeHint().height();
    resize(kWidth, qMax(480, height));
}

QWidget *SettingsDialog::generalPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    // The editor command and the notes take the whole width; number boxes keep their size.
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    auto *editor = new QLineEdit(AppSettings::editorCommand());
    editor->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    editor->setPlaceholderText(QStringLiteral("Empty opens files with their default app"));
    connect(editor, &QLineEdit::textChanged, this, [](const QString &text) { AppSettings::setEditorCommand(text); });
    addStackedRow(form, QStringLiteral("Editor command"),
                  {editor, note(QStringLiteral("Runs in your login shell; {file}, {line} and {column} are replaced. "
                                               "Examples: code -g {file}:{line}:{column} · subl {file}:{line} · gedit +{line} {file}"))});

    auto *newTab = new QCheckBox(QStringLiteral("Open each search in a new tab"));
    newTab->setChecked(AppSettings::openInNewTab());
    connect(newTab, &QCheckBox::toggled, this, [](bool on) { AppSettings::setOpenInNewTab(on); });
    form->addRow(QString(), newTab);

    auto *restore = new QCheckBox(QStringLiteral("Reopen tabs from the last session"));
    restore->setChecked(AppSettings::restoreSession());
    connect(restore, &QCheckBox::toggled, this, [](bool on) { AppSettings::setRestoreSession(on); });
    form->addRow(QString(), restore);

    auto *syntax = new QCheckBox(QStringLiteral("Highlight syntax in the preview"));
    syntax->setChecked(AppSettings::syntaxHighlighting());
    auto *syntaxLimit = new QSpinBox;
    syntaxLimit->setRange(1, 4096);
    syntaxLimit->setSuffix(QStringLiteral(" MB"));
    syntaxLimit->setValue(AppSettings::syntaxLimitMB());
    syntaxLimit->setEnabled(syntax->isChecked());
    connect(syntax, &QCheckBox::toggled, this, [syntaxLimit](bool on) {
        AppSettings::setSyntaxHighlighting(on);
        syntaxLimit->setEnabled(on);
    });
    connect(syntaxLimit, &QSpinBox::valueChanged, this, [](int value) { AppSettings::setSyntaxLimitMB(value); });
    form->addRow(QString(), syntax);
    addStackedRow(form, QStringLiteral("Highlight automatically up to"),
                  {syntaxLimit, note(QStringLiteral("Bigger files show a Highlight Syntax button in the preview. "
                                                    "The default is %1 MB; Garimpo tells you when a higher limit "
                                                    "makes the preview slow.")
                                         .arg(AppSettings::kDefaultSyntaxLimitMB))});

    auto *historySize = new QSpinBox;
    historySize->setRange(5, 200);
    historySize->setSingleStep(5);
    historySize->setValue(AppSettings::historyLimit());
    historySize->setSuffix(QStringLiteral(" values per field"));
    connect(historySize, &QSpinBox::valueChanged, this, [this](int value) {
        AppSettings::setHistoryLimit(value);
        m_history->setLimit(value);
        Q_EMIT historyChanged();
    });
    form->addRow(QStringLiteral("Remember"), historySize);

    const SearchLimits limits = AppSettings::limits();
    auto *maxSize = new QSpinBox;
    maxSize->setRange(1, 4096);
    maxSize->setSuffix(QStringLiteral(" MB"));
    maxSize->setValue(int(limits.maxFileSizeMB));
    auto *maxLines = new QSpinBox;
    maxLines->setRange(10, 1000000);
    maxLines->setSingleStep(100);
    maxLines->setValue(limits.maxLinesPerFile);
    auto *maxTotal = new QSpinBox;
    maxTotal->setRange(100, 10000000);
    maxTotal->setSingleStep(10000);
    maxTotal->setValue(int(limits.maxTotalMatches));
    auto saveLimits = [maxSize, maxLines, maxTotal] {
        SearchLimits updated;
        updated.maxFileSizeMB = maxSize->value();
        updated.maxLinesPerFile = maxLines->value();
        updated.maxTotalMatches = maxTotal->value();
        AppSettings::setLimits(updated);
    };
    for (QSpinBox *box : {maxSize, maxLines, maxTotal}) connect(box, &QSpinBox::valueChanged, this, saveLimits);
    form->addRow(QStringLiteral("Skip text files over"), maxSize);
    form->addRow(QStringLiteral("Lines per file"), maxLines);
    addStackedRow(form, QStringLiteral("Matches per search"),
                  {maxTotal, note(QStringLiteral("Limits keep memory low on huge folders; the status bar tells when one is reached."))});
    return page;
}

QWidget *SettingsDialog::shortcutsPage()
{
    auto *page = new QWidget;
    auto *filter = new QLineEdit;
    filter->setPlaceholderText(QStringLiteral("Filter commands or shortcuts"));
    filter->setClearButtonEnabled(true);

    m_commands = new QTreeWidget;
    m_commands->setColumnCount(2);
    m_commands->setHeaderLabels({QStringLiteral("Command"), QStringLiteral("Shortcut")});
    m_commands->setRootIsDecorated(false);
    m_commands->setUniformRowHeights(true);
    m_commands->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_commands->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    connect(m_commands, &QTreeWidget::currentItemChanged, this, [this] { showSelectedShortcut(); });

    m_keyEdit = new QKeySequenceEdit;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    m_keyEdit->setMaximumSequenceLength(1);
#endif
    m_keyEdit->setToolTip(QStringLiteral("Click and press the new shortcut"));
    connect(m_keyEdit, &QKeySequenceEdit::editingFinished, this, [this] {
        const QKeySequence sequence = m_keyEdit->keySequence();
        // A single key combination per command keeps the menus readable.
        assignShortcut(sequence.isEmpty() ? QKeySequence() : QKeySequence(sequence[0]));
    });
    m_clearKey = new QPushButton(QStringLiteral("Clear"));
    connect(m_clearKey, &QPushButton::clicked, this, [this] { assignShortcut(QKeySequence()); });
    m_resetKey = new QPushButton(QStringLiteral("Reset"));
    connect(m_resetKey, &QPushButton::clicked, this, [this] {
        m_shortcuts->reset(selectedCommand());
        reloadShortcuts();
    });
    auto *resetAll = new QPushButton(QStringLiteral("Reset All"));
    connect(resetAll, &QPushButton::clicked, this, [this] {
        if (QMessageBox::question(this, QStringLiteral("Reset all shortcuts"),
                                  QStringLiteral("Restore the default shortcut of every command?"))
            != QMessageBox::Yes)
            return;
        m_shortcuts->resetAll();
        reloadShortcuts();
    });

    connect(filter, &QLineEdit::textChanged, this, [this](const QString &text) {
        for (int i = 0; i < m_commands->topLevelItemCount(); ++i) {
            QTreeWidgetItem *item = m_commands->topLevelItem(i);
            const bool header = item->data(0, Qt::UserRole).toString().isEmpty();
            item->setHidden(!header && !text.isEmpty() && !item->text(0).contains(text, Qt::CaseInsensitive)
                            && !item->text(1).contains(text, Qt::CaseInsensitive));
        }
    });

    auto *editRow = new QHBoxLayout;
    editRow->addWidget(new QLabel(QStringLiteral("Shortcut")));
    editRow->addWidget(m_keyEdit, 1);
    editRow->addWidget(m_clearKey);
    editRow->addWidget(m_resetKey);
    editRow->addSpacing(12);
    editRow->addWidget(resetAll);

    auto *layout = new QVBoxLayout(page);
    layout->addWidget(filter);
    layout->addWidget(m_commands, 1);
    layout->addLayout(editRow);
    layout->addWidget(note(QStringLiteral("Select a command, click the shortcut field and press the keys. "
                                          "Changed shortcuts are shown in bold.")));
    reloadShortcuts();
    return page;
}

QString SettingsDialog::selectedCommand() const
{
    const QTreeWidgetItem *item = m_commands->currentItem();
    return item ? item->data(0, Qt::UserRole).toString() : QString();
}

void SettingsDialog::reloadShortcuts()
{
    const QString selected = selectedCommand();
    m_commands->clear();
    QString group;
    QTreeWidgetItem *current = nullptr;
    for (const ShortcutMap::Command &command : m_shortcuts->commands()) {
        if (command.group != group) {
            group = command.group;
            auto *header = new QTreeWidgetItem(m_commands, {group});
            QFont font = header->font(0);
            font.setBold(true);
            header->setFont(0, font);
            header->setFlags(Qt::ItemIsEnabled);
            header->setForeground(0, palette().color(QPalette::PlaceholderText));
        }
        auto *item = new QTreeWidgetItem(m_commands, {QStringLiteral("    ") + ShortcutMap::title(command),
                                                      ShortcutMap::text(command.action->shortcuts())});
        item->setData(0, Qt::UserRole, command.id);
        if (!m_shortcuts->isDefault(command.id)) {
            QFont font = item->font(1);
            font.setBold(true);
            item->setFont(1, font);
            item->setToolTip(1, QStringLiteral("Default: %1").arg(command.defaults.isEmpty()
                                                                       ? QStringLiteral("none")
                                                                       : ShortcutMap::text(command.defaults)));
        }
        if (command.id == selected) current = item;
    }
    if (current) m_commands->setCurrentItem(current);
    showSelectedShortcut();
}

void SettingsDialog::showSelectedShortcut()
{
    const QString id = selectedCommand();
    const bool hasCommand = !id.isEmpty();
    m_keyEdit->setEnabled(hasCommand);
    m_clearKey->setEnabled(hasCommand && !m_shortcuts->keys(id).isEmpty());
    m_resetKey->setEnabled(hasCommand && !m_shortcuts->isDefault(id));
    const QList<QKeySequence> keys = m_shortcuts->keys(id);
    m_keyEdit->setKeySequence(keys.isEmpty() ? QKeySequence() : keys.first());
}

void SettingsDialog::assignShortcut(const QKeySequence &sequence)
{
    const QString id = selectedCommand();
    if (id.isEmpty()) return;
    if (const ShortcutMap::Command *other = m_shortcuts->owner(sequence, id)) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Shortcut in use"),
            QStringLiteral("%1 is already used by \"%2\". Move it to \"%3\"?")
                .arg(sequence.toString(QKeySequence::NativeText), ShortcutMap::title(*other),
                     ShortcutMap::title(*m_shortcuts->find(id))));
        if (answer != QMessageBox::Yes) {
            showSelectedShortcut();
            return;
        }
        QList<QKeySequence> remaining = other->action->shortcuts();
        remaining.removeAll(sequence);
        m_shortcuts->setKeys(other->id, remaining);
    }
    m_shortcuts->setKeys(id, sequence.isEmpty() ? QList<QKeySequence>() : QList<QKeySequence>{sequence});
    reloadShortcuts();
}

QWidget *SettingsDialog::historyPage()
{
    auto *page = new QWidget;
    m_field = new QComboBox;
    m_field->addItem(QStringLiteral("Folders"), int(HistoryField::Directories));
    m_field->addItem(QStringLiteral("Find"), int(HistoryField::Patterns));
    m_field->addItem(QStringLiteral("Replace"), int(HistoryField::Replacements));
    m_field->addItem(QStringLiteral("File masks"), int(HistoryField::IncludeMasks));
    m_field->addItem(QStringLiteral("Exclude masks"), int(HistoryField::ExcludeMasks));
    connect(m_field, &QComboBox::currentIndexChanged, this, &SettingsDialog::reloadHistory);

    m_entries = new QTreeWidget;
    m_entries->setHeaderLabels({QStringLiteral("Value"), QStringLiteral("Last used")});
    m_entries->setRootIsDecorated(false);
    m_entries->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_entries->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_entries->setSelectionMode(QAbstractItemView::ExtendedSelection);

    auto selected = [this] {
        QStringList values;
        for (QTreeWidgetItem *item : m_entries->selectedItems()) values.append(item->data(0, Qt::UserRole).toString());
        return values;
    };
    auto *pin = new QPushButton(QStringLiteral("Pin / Unpin"));
    connect(pin, &QPushButton::clicked, this, [this, selected] {
        for (const QString &value : selected()) m_history->setPinned(!m_history->isPinned(value, currentField()), value, currentField());
        reloadHistory();
        Q_EMIT historyChanged();
    });
    auto *remove = new QPushButton(QStringLiteral("Remove"));
    connect(remove, &QPushButton::clicked, this, [this, selected] {
        for (const QString &value : selected()) m_history->remove(value, currentField());
        reloadHistory();
        Q_EMIT historyChanged();
    });
    auto *clear = new QPushButton(QStringLiteral("Clear Unpinned"));
    connect(clear, &QPushButton::clicked, this, [this] {
        m_history->clear(currentField());
        reloadHistory();
        Q_EMIT historyChanged();
    });

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(note(QStringLiteral("★ pinned values stay on top and survive clearing.")), 1);
    buttons->addWidget(pin);
    buttons->addWidget(remove);
    buttons->addWidget(clear);

    auto *layout = new QVBoxLayout(page);
    layout->addWidget(m_field);
    layout->addWidget(m_entries, 1);
    layout->addLayout(buttons);
    reloadHistory();
    return page;
}

HistoryField SettingsDialog::currentField() const
{
    return HistoryField(m_field->currentData().toInt());
}

void SettingsDialog::reloadHistory()
{
    m_entries->clear();
    for (const HistoryEntry &entry : m_history->entries(currentField())) {
        auto *item = new QTreeWidgetItem(m_entries);
        item->setText(0, (entry.pinned ? QStringLiteral("★ ") : QString()) + entry.value);
        item->setData(0, Qt::UserRole, entry.value);
        item->setText(1, QLocale().toString(entry.lastUsed, QLocale::ShortFormat));
    }
}

QWidget *SettingsDialog::storagePage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    auto *cacheSize = new QLabel;
    auto *backups = new QLabel;
    auto refresh = [cacheSize, backups] {
        cacheSize->setText(QLocale().formattedDataSize(ExtractionCache::shared().sizeOnDisk()));
        const auto batches = Replacer::batches();
        backups->setText(QStringLiteral("%1 replaces, %2").arg(batches.size())
                             .arg(QLocale().formattedDataSize(AppPaths::folderSize(AppPaths::backupsDirectory()))));
    };
    refresh();

    auto *clean = new QPushButton(QStringLiteral("Remove Stale Entries"));
    connect(clean, &QPushButton::clicked, this, [this, refresh] {
        const auto report = ExtractionCache::shared().removeStale();
        refresh();
        QMessageBox::information(this, QStringLiteral("Cache"),
                                 QStringLiteral("Removed %1 stale entries, kept %2.").arg(report.removed).arg(report.kept));
    });
    auto *clearCache = new QPushButton(QStringLiteral("Clear Cache"));
    connect(clearCache, &QPushButton::clicked, this, [refresh] {
        ExtractionCache::shared().clear();
        refresh();
    });
    auto *cacheButtons = new QHBoxLayout;
    cacheButtons->addWidget(clean);
    cacheButtons->addWidget(clearCache);
    cacheButtons->addStretch();

    auto *openBackups = new QPushButton(QStringLiteral("Open Folder"));
    connect(openBackups, &QPushButton::clicked, this, [] {
        QDir().mkpath(AppPaths::backupsDirectory());
        QDesktopServices::openUrl(QUrl::fromLocalFile(AppPaths::backupsDirectory()));
    });
    auto *deleteBackups = new QPushButton(QStringLiteral("Delete All Backups"));
    connect(deleteBackups, &QPushButton::clicked, this, [this, refresh] {
        if (QMessageBox::question(this, QStringLiteral("Delete backups"),
                                  QStringLiteral("Delete every replace backup? Undo will no longer be possible.")) != QMessageBox::Yes)
            return;
        Replacer::clearBackups();
        refresh();
    });
    auto *backupButtons = new QHBoxLayout;
    backupButtons->addWidget(openBackups);
    backupButtons->addWidget(deleteBackups);
    backupButtons->addStretch();

    addStackedRow(form, QStringLiteral("Document text cache"),
                  {cacheSize, wrapped(cacheButtons),
                   note(QStringLiteral("Text extracted from PDF and office documents is cached so later searches are fast."))});
    addStackedRow(form, QStringLiteral("Replace backups"), {backups, wrapped(backupButtons)});
    const QString pdf = DocumentExtractor::pdfToTextPath();
    form->addRow(QStringLiteral("PDF support"),
                 new QLabel(pdf.isEmpty() ? QStringLiteral("pdftotext not found — install poppler to search PDF files") : pdf));
    form->addRow(QStringLiteral("Data folder"), new QLabel(AppPaths::base()));
    return page;
}
