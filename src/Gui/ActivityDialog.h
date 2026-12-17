/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QDialog>
#include <QToolButton>

#include "UiUtils/ActivityLog.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;

namespace Gui {

/** @short The activity log: what runs in the background, what waits and what failed, newest first

Each entry shows its state, what it is about, its account, its detail or error and when it last changed; the list can
be narrowed to one account, or to the application's own work. The selected entry's details pane shows everything the
log knows about it, including the underlying error or server reply, as selectable text, and **Copy Details** or Ctrl+C
on the list copies it. An entry which names a fix, such as signing in or reviewing a rule, offers it as a button; the
window carries it out through actionRequested(). Retrying runs the entry's work again through the log itself, and every
failure which can be retried can be retried at once. A note says that the history lasts for the session only.
*/
class ActivityDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ActivityDialog(UiUtils::ActivityLog *log, QWidget *parent = nullptr);

    QTreeWidget *tree() const;
    /** Carry out the action of the selected entry, as its button does */
    void triggerSelected();
    /** Copy the details of the selected entry to the clipboard as plain text, as Copy Details does */
    void copySelected();
    QPushButton *retryAllButton() const;
    QPushButton *copyButton() const;
    QComboBox *accountFilter() const;
    QPlainTextEdit *details() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void actionRequested(const UiUtils::ActivityLog::Entry &entry);

private:
    void rebuild();
    void rebuildAccounts();
    void rebuildTree();
    void updateButtons();
    /** The log row of the selected entry, or -1 */
    int selectedRow() const;
    /** The account chosen in the filter; std::nullopt for every account */
    std::optional<QString> filter() const;

    UiUtils::ActivityLog *m_log;
    QComboBox *m_accountFilter;
    QTreeWidget *m_tree;
    QPlainTextEdit *m_details;
    QLabel *m_note;
    QPushButton *m_action;
    QPushButton *m_retryAll;
    QPushButton *m_copy;
    QPushButton *m_clear;
    /** The accounts and their names the filter lists, to rebuild it only when they change */
    QStringList m_filterItems;
};

/** @short A status bar button which shows how much runs and how much failed, and opens the activity log */
class ActivityButton : public QToolButton
{
    Q_OBJECT
public:
    explicit ActivityButton(UiUtils::ActivityLog *log, QWidget *parent = nullptr);

private:
    void refresh();

    UiUtils::ActivityLog *m_log;
};

}
