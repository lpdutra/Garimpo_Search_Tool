#pragma once

#include "Storage.h"

#include <QDialog>

class QComboBox;
class QKeySequenceEdit;
class QPushButton;
class QTreeWidget;
class ShortcutMap;

/// Preferences: editor command, behavior, limits, shortcuts, history and stored data.
class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    SettingsDialog(garimpo::History *history, ShortcutMap *shortcuts, QWidget *parent = nullptr);

Q_SIGNALS:
    void historyChanged();

private:
    QWidget *generalPage();
    QWidget *historyPage();
    QWidget *storagePage();
    QWidget *shortcutsPage();
    void reloadShortcuts();
    void showSelectedShortcut();
    void assignShortcut(const QKeySequence &sequence);
    QString selectedCommand() const;
    void reloadHistory();
    garimpo::HistoryField currentField() const;

    garimpo::History *m_history;
    QComboBox *m_field = nullptr;
    QTreeWidget *m_entries = nullptr;
    ShortcutMap *m_shortcuts;
    QTreeWidget *m_commands = nullptr;
    QKeySequenceEdit *m_keyEdit = nullptr;
    QPushButton *m_clearKey = nullptr;
    QPushButton *m_resetKey = nullptr;
};
