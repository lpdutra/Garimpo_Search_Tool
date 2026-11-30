#include "ShortcutMap.h"

#include <QAction>
#include <QSettings>

namespace {

QString settingsKey(const QString &id) { return QStringLiteral("shortcuts/") + id; }

QStringList toStrings(const QList<QKeySequence> &keys)
{
    QStringList list;
    for (const QKeySequence &key : keys) list.append(key.toString(QKeySequence::PortableText));
    return list;
}

QList<QKeySequence> fromStrings(const QStringList &list)
{
    QList<QKeySequence> keys;
    for (const QString &text : list) {
        const QKeySequence key = QKeySequence::fromString(text, QKeySequence::PortableText);
        if (!key.isEmpty()) keys.append(key);
    }
    return keys;
}

} // namespace

void ShortcutMap::add(QAction *action, const QString &id, const QString &group, const QList<QKeySequence> &defaults,
                      const QString &name)
{
    m_commands.push_back({id, group, action, defaults, name});
    QSettings settings;
    // An empty stored list means the user removed the shortcut.
    action->setShortcuts(settings.contains(settingsKey(id)) ? fromStrings(settings.value(settingsKey(id)).toStringList())
                                                            : defaults);
}

const ShortcutMap::Command *ShortcutMap::find(const QString &id) const
{
    for (const Command &command : m_commands)
        if (command.id == id) return &command;
    return nullptr;
}

ShortcutMap::Command *ShortcutMap::findMutable(const QString &id)
{
    for (Command &command : m_commands)
        if (command.id == id) return &command;
    return nullptr;
}

QString ShortcutMap::title(const Command &command)
{
    QString text = command.name.isEmpty() ? command.action->text() : command.name;
    text.remove(QLatin1Char('&'));
    if (text.endsWith(QStringLiteral("…"))) text.chop(1);
    return text;
}

QString ShortcutMap::text(const QList<QKeySequence> &keys)
{
    QStringList list;
    for (const QKeySequence &key : keys) list.append(key.toString(QKeySequence::NativeText));
    return list.join(QStringLiteral(", "));
}

QList<QKeySequence> ShortcutMap::keys(const QString &id) const
{
    const Command *command = find(id);
    return command ? command->action->shortcuts() : QList<QKeySequence>();
}

bool ShortcutMap::isDefault(const QString &id) const
{
    const Command *command = find(id);
    return !command || command->action->shortcuts() == command->defaults;
}

void ShortcutMap::setKeys(const QString &id, const QList<QKeySequence> &keys)
{
    Command *command = findMutable(id);
    if (!command) return;
    command->action->setShortcuts(keys);
    QSettings settings;
    if (keys == command->defaults) settings.remove(settingsKey(id));
    else settings.setValue(settingsKey(id), toStrings(keys));
}

void ShortcutMap::reset(const QString &id)
{
    if (const Command *command = find(id)) setKeys(id, command->defaults);
}

void ShortcutMap::resetAll()
{
    for (const Command &command : m_commands) reset(command.id);
}

const ShortcutMap::Command *ShortcutMap::owner(const QKeySequence &sequence, const QString &exceptId) const
{
    if (sequence.isEmpty()) return nullptr;
    for (const Command &command : m_commands) {
        if (command.id == exceptId) continue;
        if (command.action->shortcuts().contains(sequence)) return &command;
    }
    return nullptr;
}
