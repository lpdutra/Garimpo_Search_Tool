#include "LanguagePicker.h"

#include "Syntax.h"

#include <QApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QScreen>
#include <QVBoxLayout>

using namespace garimpo;

namespace {

enum Role { KindRole = Qt::UserRole, NameRole, SearchRole };
enum Kind { Automatic, PlainText, Language };

constexpr int kVisibleRows = 12;

} // namespace

void LanguagePicker::open(QWidget *anchor, const QString &detected, const QString *current, Picked picked)
{
    auto *picker = new LanguagePicker(anchor, detected, current, std::move(picked));
    const QSize size = picker->sizeHint();
    QPoint position = anchor->mapToGlobal(QPoint(anchor->width() - size.width(), anchor->height() + 2));
    if (const QScreen *screen = anchor->screen()) {
        const QRect area = screen->availableGeometry();
        position.setX(qBound(area.left(), position.x(), area.right() - size.width()));
        if (position.y() + size.height() > area.bottom())
            position.setY(anchor->mapToGlobal(QPoint(0, 0)).y() - size.height() - 2);
    }
    picker->move(position);
    picker->show();
    picker->m_filter->setFocus();
}

LanguagePicker::LanguagePicker(QWidget *anchor, const QString &detected, const QString *current, Picked picked)
    : QFrame(anchor, Qt::Popup)
    , m_filter(new QLineEdit)
    , m_list(new QListWidget)
    , m_picked(std::move(picked))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setFrameShape(QFrame::StyledPanel);
    m_filter->setPlaceholderText(QStringLiteral("Filter languages"));
    m_filter->setClearButtonEnabled(true);
    m_filter->installEventFilter(this);
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setUniformItemSizes(true);

    auto add = [this](const QString &text, Kind kind, const QString &name, const QString &search, bool checked) {
        auto *item = new QListWidgetItem((checked ? QStringLiteral("✓  ") : QStringLiteral("     ")) + text, m_list);
        item->setData(KindRole, kind);
        item->setData(NameRole, name);
        item->setData(SearchRole, search.toLower());
    };
    add(detected.isEmpty() ? QStringLiteral("Automatic") : QStringLiteral("Automatic (%1)").arg(detected), Automatic,
        {}, QStringLiteral("automatic auto"), !current);
    add(QStringLiteral("Plain Text"), PlainText, {}, QStringLiteral("plain text txt none"), current && current->isEmpty());
    QStringList names = Syntax::names();
    names.sort(Qt::CaseInsensitive);
    for (const QString &name : names) {
        const SyntaxLanguage *language = Syntax::named(name);
        const QStringList extensions = language ? Syntax::extensions(*language) : QStringList();
        add(name, Language, name, name + QLatin1Char(' ') + extensions.join(QLatin1Char(' ')),
            current && current->compare(name, Qt::CaseInsensitive) == 0);
    }

    for (int i = 0; i < m_list->count(); ++i)
        if (m_list->item(i)->text().startsWith(QStringLiteral("✓"))) m_list->setCurrentRow(i);
    m_list->setFixedHeight(m_list->sizeHintForRow(0) * kVisibleRows + 2 * m_list->frameWidth());
    m_list->setMinimumWidth(m_list->sizeHintForColumn(0) + 40);
    if (m_list->currentItem()) m_list->scrollToItem(m_list->currentItem(), QAbstractItemView::PositionAtCenter);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);
    layout->addWidget(m_filter);
    layout->addWidget(m_list);

    connect(m_filter, &QLineEdit::textChanged, this, &LanguagePicker::filter);
    connect(m_list, &QListWidget::itemClicked, this, [this] { pick(); });
}

void LanguagePicker::filter(const QString &text)
{
    const QString needle = text.trimmed().toLower();
    QListWidgetItem *first = nullptr;
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem *item = m_list->item(i);
        const bool visible = needle.isEmpty() || item->data(SearchRole).toString().contains(needle);
        item->setHidden(!visible);
        if (visible && !first) first = item;
    }
    // Languages whose name starts with the text come first in the choice made by Return.
    if (!needle.isEmpty()) {
        for (int i = 0; i < m_list->count(); ++i) {
            QListWidgetItem *item = m_list->item(i);
            if (!item->isHidden() && item->data(NameRole).toString().toLower().startsWith(needle)) {
                first = item;
                break;
            }
        }
    }
    m_list->setCurrentItem(first);
    if (first) m_list->scrollToItem(first);
}

bool LanguagePicker::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_filter && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        switch (key->key()) {
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
            QApplication::sendEvent(m_list, event);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            pick();
            return true;
        default:
            break;
        }
    }
    return QFrame::eventFilter(watched, event);
}

void LanguagePicker::pick()
{
    QListWidgetItem *item = m_list->currentItem();
    if (!item || item->isHidden()) return;
    const Kind kind = Kind(item->data(KindRole).toInt());
    const Picked picked = m_picked;
    const QString name = item->data(NameRole).toString();
    close();
    picked(kind == Automatic, name);
}
