/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "SettingsFieldProblem.h"

#include "UiUtils/IconLoader.h"

#include <QAction>
#include <QLineEdit>
#include <QToolTip>

namespace Gui {

namespace SettingsFieldProblem {

namespace {

const char markName[] = "settingsFieldProblem";
const char savedToolTip[] = "settingsFieldSavedToolTip";

QAction *markOf(const QLineEdit *field)
{
    return field->findChild<QAction *>(QLatin1StringView(markName), Qt::FindDirectChildrenOnly);
}

QAction *ensureMark(QLineEdit *field)
{
    if (QAction *mark = markOf(field))
        return mark;
    auto *mark = new QAction(UiUtils::loadIcon(QStringLiteral("dialog-warning-symbolic")), QString(), field);
    mark->setObjectName(QLatin1StringView(markName));
    mark->setVisible(false);
    field->addAction(mark, QLineEdit::TrailingPosition);
    // Typing again means the user is fixing the value, so the mark goes away
    QObject::connect(field, &QLineEdit::textChanged, field, [field]() { clear(field); });
    return mark;
}

} // namespace

void show(QLineEdit *field, const QString &message)
{
    QAction *mark = ensureMark(field);
    // Only the tooltip before the first mark is kept, so a repeated check does not keep its own message
    if (!mark->isVisible())
        field->setProperty(savedToolTip, field->toolTip());
    mark->setToolTip(message);
    mark->setVisible(true);
    field->setToolTip(message);
    field->setAccessibleDescription(message);
    QToolTip::showText(field->mapToGlobal(QPoint(10, field->height() / 2)), message, field);
}

void clear(QLineEdit *field)
{
    QAction *mark = markOf(field);
    if (!mark || !mark->isVisible())
        return;
    mark->setVisible(false);
    field->setToolTip(field->property(savedToolTip).toString());
    field->setProperty(savedToolTip, QVariant());
    field->setAccessibleDescription(QString());
}

QLineEdit *firstProblem(QWidget *root)
{
    for (QLineEdit *field : root->findChildren<QLineEdit *>()) {
        if (QAction *mark = markOf(field); mark && mark->isVisible())
            return field;
    }
    return nullptr;
}

}

}
