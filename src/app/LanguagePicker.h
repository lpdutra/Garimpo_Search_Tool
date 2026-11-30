#pragma once

#include <QFrame>

#include <functional>

class QLineEdit;
class QListWidget;

/// Popup list of syntax languages with a filter field: typing narrows the list by name or file
/// extension, the arrow keys move through it and Return picks.
class LanguagePicker : public QFrame {
    Q_OBJECT

public:
    /// Picked item: `automatic` true goes back to the language of the file's extension, otherwise
    /// `language` is a language name, or empty for plain text.
    using Picked = std::function<void(bool automatic, const QString &language)>;

    /// Opens the picker below `anchor`. `detected` names the extension's language (empty for none),
    /// `current` is the chosen language, empty for plain text, or null for automatic.
    static void open(QWidget *anchor, const QString &detected, const QString *current, Picked picked);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    LanguagePicker(QWidget *anchor, const QString &detected, const QString *current, Picked picked);
    void filter(const QString &text);
    void pick();

    QLineEdit *m_filter;
    QListWidget *m_list;
    Picked m_picked;
};
