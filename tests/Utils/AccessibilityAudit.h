/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#ifndef TEST_UTILS_ACCESSIBILITY_AUDIT_H
#define TEST_UTILS_ACCESSIBILITY_AUDIT_H

#include <KPageWidget>
#include <KPageWidgetModel>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QScrollBar>
#include <QTabWidget>
#include <QTest>
#include <QTextEdit>
#include <QTimer>
#include <functional>

/** @short Accessible-name checks shared by the offscreen audit and the live IMAP tests

Each function walks widgets through their QAccessibleInterface, as Orca would see them through AT-SPI.
*/
namespace AccessibilityAudit {

inline QString describe(const QWidget *widget)
{
    QStringList path;
    for (const QWidget *w = widget; w; w = w->parentWidget()) {
        path.prepend(w->objectName().isEmpty()
                ? QString::fromLatin1(w->metaObject()->className())
                : QStringLiteral("%1#%2").arg(QString::fromLatin1(w->metaObject()->className()), w->objectName()));
        if (w->isWindow())
            break;
    }
    return path.join(QLatin1String(" > "));
}

inline bool isControl(const QWidget *widget)
{
    return qobject_cast<const QAbstractButton *>(widget) || qobject_cast<const QLineEdit *>(widget)
        || qobject_cast<const QComboBox *>(widget) || qobject_cast<const QAbstractItemView *>(widget)
        || qobject_cast<const QAbstractSpinBox *>(widget) || qobject_cast<const QAbstractSlider *>(widget)
        || qobject_cast<const QTextEdit *>(widget);
}

/** @short Visible controls of @p root which a screen reader would announce without a name */
inline QStringList unnamedControls(QWidget *root)
{
    QStringList found;
    QList<QWidget *> widgets = root->findChildren<QWidget *>();
    widgets.prepend(root);
    for (QWidget *widget : std::as_const(widgets)) {
        if (!widget->isVisible() || !isControl(widget) || widget->window() != root)
            continue;
        // Parts of a composite control, which Orca announces through the control itself
        if (qobject_cast<QScrollBar *>(widget) || qobject_cast<QHeaderView *>(widget)
            || widget->objectName() == QLatin1String("qt_tableview_cornerbutton"))
            continue;
        QWidget *parent = widget->parentWidget();
        if (qobject_cast<QAbstractSpinBox *>(parent) || qobject_cast<QLineEdit *>(parent)
            || qobject_cast<QComboBox *>(parent))
            continue;
        QAccessibleInterface *accessible = QAccessible::queryAccessibleInterface(widget);
        if (!accessible || accessible->text(QAccessible::Name).trimmed().isEmpty())
            found.append(describe(widget) + QStringLiteral(" [tooltip: %1]").arg(widget->toolTip()));
    }
    return found;
}

/** @short Unnamed controls of the window @p root on each of its settings pages and tabs */
inline QStringList auditWindow(QWidget *root)
{
    QStringList found = unnamedControls(root);
    const auto pageWidgets = root->findChildren<KPageWidget *>();
    for (KPageWidget *pages : pageWidgets) {
        auto *model = qobject_cast<KPageWidgetModel *>(pages->model());
        if (!model)
            continue;
        QList<QModelIndex> pending{QModelIndex()};
        while (!pending.isEmpty()) {
            const QModelIndex parent = pending.takeFirst();
            for (int row = 0; row < model->rowCount(parent); ++row) {
                const QModelIndex index = model->index(row, 0, parent);
                pending.append(index);
                if (KPageWidgetItem *item = model->item(index)) {
                    pages->setCurrentPage(item);
                    QCoreApplication::processEvents();
                    found += unnamedControls(root);
                }
            }
        }
    }
    const auto tabWidgets = root->findChildren<QTabWidget *>();
    for (QTabWidget *tabs : tabWidgets) {
        for (int i = 0; i < tabs->count(); ++i) {
            if (!tabs->isTabEnabled(i))
                continue;
            tabs->setCurrentIndex(i);
            QCoreApplication::processEvents();
            if (tabs->isVisible())
                found += unnamedControls(root);
        }
    }
    found.removeDuplicates();
    return found;
}

/** @short Run @p open, audit the window which it opens and close that window again

@p inspect, when given, sees the window before it closes. @p wanted, when given, picks the window among those
which appear meanwhile, such as a password prompt of an account which synchronizes as soon as it starts. */
inline QStringList auditOpenedWindow(const std::function<void()> &open, QString *title,
    const std::function<void(QWidget *)> &inspect = {}, const std::function<bool(QWidget *)> &wanted = {})
{
    // Guarded, because a window closed earlier may be deleted and its address reused by the new one
    QList<QPointer<QWidget>> before;
    const QWidgetList existing = QApplication::topLevelWidgets();
    for (QWidget *window : existing)
        before.append(window);
    QStringList found;
    bool seen = false;
    QTimer poll;
    poll.setInterval(50);
    QObject::connect(&poll, &QTimer::timeout, [&] {
        const QWidgetList now = QApplication::topLevelWidgets();
        for (QWidget *window : now) {
            if (seen || before.contains(window) || !window->isVisible() || qobject_cast<QMenu *>(window)
                || (wanted && !wanted(window)))
                continue;
            seen = true;
            *title = window->windowTitle();
            found = auditWindow(window);
            if (inspect)
                inspect(window);
            if (auto *dialog = qobject_cast<QDialog *>(window))
                dialog->reject();
            else
                window->close();
        }
    });
    poll.start();
    open();
    (void)QTest::qWaitFor([&] { return seen; }, 5000);
    poll.stop();
    if (!seen)
        found.append(QStringLiteral("no window opened"));
    return found;
}

}

#endif
