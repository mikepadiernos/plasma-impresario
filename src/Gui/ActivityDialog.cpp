/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "ActivityDialog.h"

#include <QClipboard>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <KLocalizedString>

#include "StateColors.h"
#include "UiUtils/IconLoader.h"

namespace Gui {

using UiUtils::ActivityLog;

namespace {

QIcon stateIcon(ActivityLog::State state)
{
    switch (state) {
    case ActivityLog::State::Running:
        return UiUtils::SymbolicIcon::fromTheme(QStringLiteral("view-refresh"));
    case ActivityLog::State::Waiting:
        return UiUtils::SymbolicIcon::fromTheme(QStringLiteral("dialog-information"));
    case ActivityLog::State::Done:
        return UiUtils::SymbolicIcon::fromTheme(QStringLiteral("dialog-ok"));
    case ActivityLog::State::Failed:
        return UiUtils::SymbolicIcon::fromTheme(QStringLiteral("dialog-error"));
    }
    return {};
}

enum Column {
    StateColumn,
    ActivityColumn,
    AccountColumn,
    DetailsColumn,
    TimeColumn,
};

QString when(const QDateTime &time)
{
    if (!time.isValid())
        return {};
    const QDateTime local = time.toLocalTime();
    if (local.date() == QDate::currentDate())
        return QLocale().toString(local.time(), QLocale::ShortFormat);
    return QLocale().toString(local, QLocale::ShortFormat);
}

}

ActivityDialog::ActivityDialog(ActivityLog *log, QWidget *parent)
    : QDialog(parent)
    , m_log(log)
    , m_accountFilter(new QComboBox(this))
    , m_tree(new QTreeWidget(this))
    , m_details(new QPlainTextEdit(this))
    , m_note(new QLabel(this))
    , m_action(new QPushButton(this))
    , m_retryAll(new QPushButton(
          UiUtils::loadIcon(QStringLiteral("view-refresh")), i18nc("@action:button", "Retry All Failed"), this))
    , m_copy(new QPushButton(
          UiUtils::loadIcon(QStringLiteral("edit-copy")), i18nc("@action:button", "Copy Details"), this))
    , m_clear(new QPushButton(
          UiUtils::loadIcon(QStringLiteral("edit-clear-history")), i18nc("@action:button", "Clear Finished"), this))
{
    setObjectName(QStringLiteral("activityDialog"));
    setWindowTitle(i18nc("@title:window", "Activity"));
    m_accountFilter->setObjectName(QStringLiteral("activityAccountFilter"));
    m_accountFilter->setAccessibleName(i18nc("@label:listbox", "Show the activity of"));
    m_accountFilter->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_tree->setObjectName(QStringLiteral("activityTree"));
    m_tree->setRootIsDecorated(false);
    m_tree->setAlternatingRowColors(true);
    m_tree->setWordWrap(true);
    m_tree->setHeaderLabels({i18nc("@title:column", "State"), i18nc("@title:column", "Activity"),
        i18nc("@title:column", "Account"), i18nc("@title:column", "Details"), i18nc("@title:column", "Time")});
    m_tree->header()->setSectionResizeMode(DetailsColumn, QHeaderView::Stretch);
    m_tree->setAccessibleName(i18nc("@label", "Background activity, newest first"));
    m_tree->installEventFilter(this);
    m_details->setObjectName(QStringLiteral("activityDetails"));
    m_details->setReadOnly(true);
    m_details->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_details->setAccessibleName(i18nc("@label", "Details of the selected activity"));
    m_details->setPlaceholderText(i18nc("@info:placeholder", "Select an entry to see everything known about it."));
    m_note->setObjectName(QStringLiteral("activitySessionNote"));
    m_note->setWordWrap(true);
    m_note->setText(i18ncp("@info",
        "This history is kept for this session only and is cleared when Plasma Impresario quits. "
        "Only the newest entry is kept.",
        "This history is kept for this session only and is cleared when Plasma Impresario quits. "
        "Only the newest %1 entries are kept; failures are dropped last.",
        ActivityLog::capacity));
    m_action->setObjectName(QStringLiteral("activityAction"));
    m_retryAll->setObjectName(QStringLiteral("activityRetryAll"));
    m_copy->setObjectName(QStringLiteral("activityCopy"));
    m_copy->setToolTip(i18nc("@info:tooltip", "Copy the details of the selected entry as plain text (Ctrl+C)"));
    m_clear->setObjectName(QStringLiteral("activityClear"));

    auto *layout = new QVBoxLayout(this);
    auto *filterRow = new QHBoxLayout;
    auto *filterLabel = new QLabel(i18nc("@label:listbox", "&Account:"), this);
    filterLabel->setBuddy(m_accountFilter);
    filterRow->addWidget(filterLabel);
    filterRow->addWidget(m_accountFilter);
    filterRow->addStretch();
    layout->addLayout(filterRow);
    auto *splitter = new QSplitter(Qt::Vertical, this);
    splitter->setObjectName(QStringLiteral("activitySplitter"));
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(m_tree);
    splitter->addWidget(m_details);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    layout->addWidget(splitter, 1);
    layout->addWidget(m_note);
    auto *row = new QHBoxLayout;
    row->addWidget(m_action);
    row->addWidget(m_retryAll);
    row->addWidget(m_copy);
    row->addStretch();
    row->addWidget(m_clear);
    auto *box = new QDialogButtonBox(QDialogButtonBox::Close, this);
    row->addWidget(box);
    layout->addLayout(row);
    resize(780, 520);

    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_clear, &QPushButton::clicked, m_log, &ActivityLog::clearFinished);
    connect(m_retryAll, &QPushButton::clicked, m_log, &ActivityLog::retryAll);
    connect(m_action, &QPushButton::clicked, this, &ActivityDialog::triggerSelected);
    connect(m_copy, &QPushButton::clicked, this, &ActivityDialog::copySelected);
    connect(m_accountFilter, &QComboBox::currentIndexChanged, this, &ActivityDialog::rebuildTree);
    connect(m_tree, &QTreeWidget::currentItemChanged, this, &ActivityDialog::updateButtons);
    connect(m_tree, &QTreeWidget::itemActivated, this, &ActivityDialog::triggerSelected);
    connect(m_log, &QAbstractItemModel::modelReset, this, &ActivityDialog::rebuild);
    connect(m_log, &QAbstractItemModel::layoutChanged, this, &ActivityDialog::rebuild);
    connect(m_log, &QAbstractItemModel::rowsInserted, this, &ActivityDialog::rebuild);
    connect(m_log, &QAbstractItemModel::rowsRemoved, this, &ActivityDialog::rebuild);
    connect(m_log, &QAbstractItemModel::rowsMoved, this, &ActivityDialog::rebuild);
    connect(m_log, &QAbstractItemModel::dataChanged, this, &ActivityDialog::rebuild);
    rebuild();
}

QTreeWidget *ActivityDialog::tree() const
{
    return m_tree;
}

QPushButton *ActivityDialog::retryAllButton() const
{
    return m_retryAll;
}

QPushButton *ActivityDialog::copyButton() const
{
    return m_copy;
}

QComboBox *ActivityDialog::accountFilter() const
{
    return m_accountFilter;
}

QPlainTextEdit *ActivityDialog::details() const
{
    return m_details;
}

bool ActivityDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_tree && (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)) {
        auto *key = static_cast<QKeyEvent *>(event);
        // The list would copy only the title of the entry; copying its details is what helps a report
        if (key->matches(QKeySequence::Copy)) {
            event->accept();
            if (event->type() == QEvent::KeyPress)
                copySelected();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

std::optional<QString> ActivityDialog::filter() const
{
    const QVariant data = m_accountFilter->currentData();
    if (!data.isValid())
        return std::nullopt;
    return data.toString();
}

void ActivityDialog::rebuild()
{
    rebuildAccounts();
    rebuildTree();
}

void ActivityDialog::rebuildAccounts()
{
    const QStringList accounts = m_log->accounts();
    QStringList items;
    for (const QString &account : accounts)
        items << account << m_log->accountName(account);
    if (items == m_filterItems && m_accountFilter->count() > 0)
        return;
    m_filterItems = items;
    const std::optional<QString> current = m_accountFilter->count() > 0 ? filter() : std::nullopt;
    QSignalBlocker blocker(m_accountFilter);
    m_accountFilter->clear();
    m_accountFilter->addItem(i18nc("@item:inlistbox", "All accounts"));
    int selected = 0;
    for (const QString &account : accounts) {
        m_accountFilter->addItem(m_log->accountName(account), account);
        if (current && *current == account)
            selected = m_accountFilter->count() - 1;
    }
    // An account whose entries are all gone shows every account again
    m_accountFilter->setCurrentIndex(selected);
}

void ActivityDialog::rebuildTree()
{
    const QString selectedKey = m_tree->currentItem() ? m_tree->currentItem()->data(0, Qt::UserRole).toString()
                                                      : QString();
    const int selectedPosition = m_tree->currentItem() ? m_tree->indexOfTopLevelItem(m_tree->currentItem()) : -1;
    QSignalBlocker blocker(m_tree);
    m_tree->clear();
    QTreeWidgetItem *current = nullptr;
    const QList<int> rows = m_log->rows(filter());
    for (const int row : rows) {
        const ActivityLog::Entry entry = m_log->entry(row);
        auto *item = new QTreeWidgetItem(m_tree);
        item->setIcon(0, stateIcon(entry.state));
        QString state = ActivityLog::stateName(entry.state);
        if (entry.state == ActivityLog::State::Running && entry.progress >= 0)
            state = i18nc("@info %1 state, %2 percent", "%1 (%2%)", state, entry.progress);
        item->setText(StateColumn, state);
        item->setText(ActivityColumn, entry.title);
        item->setText(AccountColumn, m_log->accountName(entry.accountId));
        item->setText(DetailsColumn, entry.error.isEmpty() ? entry.detail : entry.error);
        item->setText(TimeColumn, when(entry.time));
        item->setToolTip(ActivityColumn, m_log->data(m_log->index(row), Qt::ToolTipRole).toString());
        item->setToolTip(DetailsColumn, item->text(DetailsColumn));
        item->setData(0, Qt::UserRole, entry.key);
        item->setData(0, Qt::UserRole + 1, row);
        if (entry.state == ActivityLog::State::Failed) {
            const QColor negative = StateColors::text(StateColors::State::Negative);
            item->setForeground(StateColumn, negative);
            item->setForeground(DetailsColumn, negative);
        }
        if (!selectedKey.isEmpty() && entry.key == selectedKey)
            current = item;
    }
    if (!current && selectedPosition >= 0 && m_tree->topLevelItemCount() > 0)
        current = m_tree->topLevelItem(std::min(selectedPosition, m_tree->topLevelItemCount() - 1));
    if (current)
        m_tree->setCurrentItem(current);
    blocker.unblock();
    m_clear->setEnabled(m_log->count() > m_log->runningCount() + m_log->failedCount());
    m_retryAll->setEnabled(m_log->retryableCount() > 0);
    updateButtons();
}

int ActivityDialog::selectedRow() const
{
    QTreeWidgetItem *item = m_tree->currentItem();
    if (!item)
        return -1;
    const int row = item->data(0, Qt::UserRole + 1).toInt();
    return row >= 0 && row < m_log->count() ? row : -1;
}

void ActivityDialog::updateButtons()
{
    const int row = selectedRow();
    ActivityLog::Action action = ActivityLog::Action::None;
    if (row >= 0) {
        action = m_log->entry(row).action;
        // A failure whose work cannot run again any more has nothing to retry
        if (action == ActivityLog::Action::Retry && !m_log->canRetry(m_log->entry(row).key))
            action = ActivityLog::Action::None;
    }
    const QString name = ActivityLog::actionName(action);
    m_action->setText(name.isEmpty() ? i18nc("@action:button", "No Action Needed") : name);
    m_action->setEnabled(action != ActivityLog::Action::None);
    m_copy->setEnabled(row >= 0);
    // Replaced only when it changes, so that progress elsewhere keeps a selection in the details
    const QString details = m_log->detailsText(row);
    if (m_details->toPlainText() != details)
        m_details->setPlainText(details);
}

void ActivityDialog::copySelected()
{
    const int row = selectedRow();
    if (row < 0)
        return;
    QGuiApplication::clipboard()->setText(m_log->detailsText(row));
}

void ActivityDialog::triggerSelected()
{
    const int row = selectedRow();
    if (row < 0)
        return;
    const ActivityLog::Entry entry = m_log->entry(row);
    if (entry.action == ActivityLog::Action::None)
        return;
    if (entry.action == ActivityLog::Action::Retry) {
        m_log->retry(entry.key);
        return;
    }
    emit actionRequested(entry);
}

ActivityButton::ActivityButton(ActivityLog *log, QWidget *parent)
    : QToolButton(parent)
    , m_log(log)
{
    setObjectName(QStringLiteral("activityButton"));
    setAutoRaise(true);
    setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    connect(m_log, &ActivityLog::countsChanged, this, &ActivityButton::refresh);
    refresh();
}

void ActivityButton::refresh()
{
    const int failed = m_log->failedCount();
    const int running = m_log->runningCount();
    QStringList parts;
    if (running > 0)
        parts << i18ncp("@info:status", "%1 running", "%1 running", running);
    if (failed > 0)
        parts << i18ncp("@info:status", "%1 failed", "%1 failed", failed);
    setText(parts.join(i18nc("@info list separator", ", ")));
    setIcon(UiUtils::SymbolicIcon::fromTheme(failed > 0 ? QStringLiteral("dialog-error")
                                                         : running > 0 ? QStringLiteral("view-refresh")
                                                                       : QStringLiteral("view-history")));
    setToolTip(parts.isEmpty() ? i18nc("@info:tooltip", "Show the background activity")
                               : i18nc("@info:tooltip %1 counts", "Background activity: %1", text()));
    setAccessibleName(toolTip());
}

}
