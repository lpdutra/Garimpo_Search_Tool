#pragma once

#include <QKeySequence>
#include <QList>
#include <QString>

#include <vector>

class QAction;

/// The app's commands with their keyboard shortcuts. Changes are applied to the actions at once and
/// stored in QSettings; only shortcuts that differ from the defaults are stored.
class ShortcutMap {
public:
    struct Command {
        QString id;
        QString group;
        QAction *action;
        QList<QKeySequence> defaults;
        /// Name in Settings when the menu text alone is not clear; empty uses the menu text.
        QString name;
    };

    /// Registers `action` under a stable `id` and applies the stored or default shortcuts.
    void add(QAction *action, const QString &id, const QString &group, const QList<QKeySequence> &defaults = {},
             const QString &name = {});

    const std::vector<Command> &commands() const { return m_commands; }
    const Command *find(const QString &id) const;
    static QString title(const Command &command);
    static QString text(const QList<QKeySequence> &keys);

    QList<QKeySequence> keys(const QString &id) const;
    bool isDefault(const QString &id) const;
    void setKeys(const QString &id, const QList<QKeySequence> &keys);
    void reset(const QString &id);
    void resetAll();
    /// The command already using `sequence`, other than `exceptId`.
    const Command *owner(const QKeySequence &sequence, const QString &exceptId = {}) const;

private:
    Command *findMutable(const QString &id);

    std::vector<Command> m_commands;
};
