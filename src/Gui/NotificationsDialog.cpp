/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "NotificationsDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <KLocalizedString>

namespace Gui {

using UiUtils::NewMail::Content;
using UiUtils::NewMail::Mode;

namespace {

const QString inbox = QStringLiteral("INBOX");

bool isInbox(const QString &folder)
{
    return folder.compare(inbox, Qt::CaseInsensitive) == 0;
}
}

NotificationsDialog::NotificationsDialog(
    const Accounts &accounts, const UiUtils::NewMail::Settings &settings, QWidget *parent)
    : QDialog(parent)
    , m_accounts(accounts)
    , m_settings(settings)
    , m_accountForm(nullptr)
    , m_account(new QComboBox(this))
    , m_mode(new QComboBox(this))
    , m_content(new QComboBox(this))
    , m_inbox(new QCheckBox(i18nc("@option:check", "Announce new mail in the Inbox"), this))
    , m_folders(new QListWidget(this))
    , m_addFolderRow(new QWidget(this))
    , m_addFolder(new QLineEdit(m_addFolderRow))
    , m_addFolderButton(new QToolButton(m_addFolderRow))
    , m_foldersNote(new QLabel(this))
    , m_localStoreNote(new QLabel(this))
    , m_preview(new QLabel(this))
    , m_summaryMinutes(new QSpinBox(this))
    , m_quietWhileActive(new QCheckBox(i18nc("@option:check", "Wait while the window is in use"), this))
    , m_showContent(new QCheckBox(i18nc("@option:check", "Show senders and subjects"), this))
{
    setObjectName(QStringLiteral("notificationsDialog"));
    setWindowTitle(i18nc("@title:window", "Configure Notifications"));
    m_account->setObjectName(QStringLiteral("notifyAccount"));
    m_mode->setObjectName(QStringLiteral("notifyMode"));
    m_content->setObjectName(QStringLiteral("notifyAccountContent"));
    m_inbox->setObjectName(QStringLiteral("notifyInbox"));
    m_folders->setObjectName(QStringLiteral("notifyFolders"));
    m_addFolder->setObjectName(QStringLiteral("notifyAddFolder"));
    m_addFolder->setAccessibleName(i18nc("@label accessible", "Folder to announce"));
    m_addFolderButton->setObjectName(QStringLiteral("notifyAddFolderButton"));
    m_foldersNote->setObjectName(QStringLiteral("notifyFoldersNote"));
    m_localStoreNote->setObjectName(QStringLiteral("notifyLocalStoreNote"));
    m_preview->setObjectName(QStringLiteral("notifyPreview"));
    m_summaryMinutes->setObjectName(QStringLiteral("notifySummaryMinutes"));
    m_quietWhileActive->setObjectName(QStringLiteral("notifyQuietWhileActive"));
    m_showContent->setObjectName(QStringLiteral("notifyShowContent"));

    for (const auto &account : std::as_const(m_accounts))
        m_account->addItem(account.second, account.first);
    m_mode->addItem(i18nc("@item:inlistbox notification mode", "Each message, in one updated notification"),
                    static_cast<int>(Mode::Each));
    m_mode->addItem(i18nc("@item:inlistbox notification mode", "A summary"), static_cast<int>(Mode::Summary));
    m_mode->addItem(i18nc("@item:inlistbox notification mode", "Nothing"), static_cast<int>(Mode::Off));
    m_content->addItem(QString(), static_cast<int>(Content::Inherit));
    m_content->addItem(
        i18nc("@item:inlistbox notification content", "Show senders and subjects"), static_cast<int>(Content::Show));
    m_content->addItem(i18nc("@item:inlistbox notification content", "Hide them, show only counts and folders"),
        static_cast<int>(Content::Hide));
    m_content->setToolTip(i18nc("@info:tooltip",
        "Whether this account's notifications reveal who wrote and what "
        "about, or only how many messages came to which folder"));
    m_folders->setAccessibleName(i18nc("@label accessible", "Other folders announced"));
    m_addFolder->setPlaceholderText(i18nc("@info:placeholder", "Folder name, such as Lists/KDE"));
    m_addFolder->setClearButtonEnabled(true);
    m_addFolder->installEventFilter(this);
    m_addFolderButton->setIcon(
        QIcon::fromTheme(QStringLiteral("list-add-symbolic"), QIcon::fromTheme(QStringLiteral("list-add"))));
    m_addFolderButton->setText(i18nc("@action:button", "Add Folder"));
    m_addFolderButton->setToolTip(i18nc("@info:tooltip", "Announce new mail in the folder named here"));
    m_addFolderButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto *addLayout = new QHBoxLayout(m_addFolderRow);
    addLayout->setContentsMargins(0, 0, 0, 0);
    addLayout->addWidget(m_addFolder, 1);
    addLayout->addWidget(m_addFolderButton);
    m_foldersNote->setText(i18nc("@info",
        "This account's folders are not known yet, as it has not connected. The "
        "folders announced so far are listed; add others by name."));
    m_foldersNote->setWordWrap(true);
    m_localStoreNote->setText(i18nc("@info",
        "This account keeps its mail on this computer, as POP3 and JMAP "
        "accounts do. New mail there is not watched, so it is not announced and "
        "these choices do not apply."));
    m_localStoreNote->setWordWrap(true);
    m_preview->setWordWrap(true);
    m_preview->setTextFormat(Qt::PlainText);
    m_preview->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_preview->setToolTip(i18nc("@info:tooltip",
        "What a notification of one new message in the folder selected in "
        "the list, or else the Inbox, would show; the sender and subject "
        "are examples"));
    m_summaryMinutes->setRange(
        UiUtils::NewMail::Settings::minSummaryMinutes, UiUtils::NewMail::Settings::maxSummaryMinutes);
    m_summaryMinutes->setSuffix(i18nc("@item:valuesuffix minutes", " min"));
    m_summaryMinutes->setValue(m_settings.summaryMinutes);
    m_quietWhileActive->setChecked(m_settings.quietWhileActive);
    m_quietWhileActive->setToolTip(i18nc("@info:tooltip", "Mail which arrives in the account shown while you use the "
                                                          "window appears in the list and the status bar only"));
    m_showContent->setChecked(m_settings.showContent);
    m_showContent->setToolTip(i18nc("@info:tooltip",
        "Otherwise notifications show only counts and folders; each "
        "account can choose otherwise"));

    auto *layout = new QVBoxLayout(this);
    auto *accountBox = new QGroupBox(i18nc("@title:group", "Account"), this);
    m_accountForm = new QFormLayout(accountBox);
    m_accountForm->addRow(i18nc("@label:listbox", "Account:"), m_account);
    m_accountForm->addRow(QString(), m_localStoreNote);
    m_accountForm->addRow(i18nc("@label:listbox", "Announce:"), m_mode);
    m_accountForm->addRow(i18nc("@label:listbox", "Senders and subjects:"), m_content);
    m_accountForm->addRow(QString(), m_inbox);
    m_accountForm->addRow(i18nc("@label:listbox", "Other folders:"), m_folders);
    m_accountForm->addRow(QString(), m_addFolderRow);
    m_accountForm->addRow(QString(), m_foldersNote);
    layout->addWidget(accountBox);
    auto *generalBox = new QGroupBox(i18nc("@title:group", "Every Account"), this);
    auto *generalForm = new QFormLayout(generalBox);
    generalForm->addRow(i18nc("@label:spinbox", "Summary at most every:"), m_summaryMinutes);
    generalForm->addRow(QString(), m_quietWhileActive);
    generalForm->addRow(QString(), m_showContent);
    layout->addWidget(generalBox);
    layout->addWidget(m_preview);
    auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(box);

    if (m_accounts.isEmpty()) {
        accountBox->setEnabled(false);
        m_account->addItem(i18nc("@item:inlistbox", "No accounts"));
    }

    connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_account, &QComboBox::currentIndexChanged, this, [this]() {
        storeAccount();
        loadAccount();
    });
    connect(m_mode, &QComboBox::currentIndexChanged, this, &NotificationsDialog::updateEnabled);
    connect(m_content, &QComboBox::currentIndexChanged, this, &NotificationsDialog::updatePreview);
    connect(m_inbox, &QCheckBox::toggled, this, &NotificationsDialog::updatePreview);
    connect(m_folders, &QListWidget::itemChanged, this, &NotificationsDialog::updatePreview);
    connect(m_folders, &QListWidget::currentItemChanged, this, &NotificationsDialog::updatePreview);
    connect(m_addFolderButton, &QToolButton::clicked, this, &NotificationsDialog::addTypedFolder);
    connect(m_showContent, &QCheckBox::toggled, this, [this]() {
        updateInheritedContent();
        updatePreview();
    });
    updateInheritedContent();
    loadAccount();
}

void NotificationsDialog::selectAccount(const QString &accountId)
{
    const int index = m_account->findData(accountId);
    if (index >= 0)
        m_account->setCurrentIndex(index);
}

void NotificationsDialog::setFolders(const QString &accountId, const QStringList &folders)
{
    storeAccount();
    m_knownFolders.insert(accountId, folders);
    loadAccount();
}

void NotificationsDialog::setLocalStoreAccounts(const QStringList &accountIds)
{
    storeAccount();
    m_localStoreAccounts = accountIds;
    loadAccount();
}

bool NotificationsDialog::eventFilter(QObject *watched, QEvent *event)
{
    // Enter adds the typed folder instead of closing the dialog
    if (watched == m_addFolder && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if ((key == Qt::Key_Return || key == Qt::Key_Enter) && !m_addFolder->text().trimmed().isEmpty()) {
            addTypedFolder();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

bool NotificationsDialog::isLocalStore() const
{
    return m_localStoreAccounts.contains(m_shownAccount);
}

void NotificationsDialog::storeAccount() const
{
    const QString id = m_shownAccount;
    if (id.isEmpty() || isLocalStore())
        return;
    const auto mode = static_cast<Mode>(m_mode->currentData().toInt());
    if (mode == Mode::Each)
        m_settings.accountModes.remove(id);
    else
        m_settings.accountModes.insert(id, mode);
    m_settings.setContent(id, static_cast<Content>(m_content->currentData().toInt()));
    m_settings.setAnnounces(id, inbox, m_inbox->isChecked());
    QStringList wanted;
    for (int row = 0; row < m_folders->count(); ++row) {
        const QListWidgetItem *item = m_folders->item(row);
        const QString folder = item->data(Qt::UserRole).toString();
        if (item->checkState() == Qt::Checked && !wanted.contains(folder))
            wanted << folder;
    }
    for (const QString &folder : m_settings.extraFolders(id)) {
        if (!wanted.contains(folder))
            m_settings.setAnnounces(id, folder, false);
    }
    for (const QString &folder : std::as_const(wanted))
        m_settings.setAnnounces(id, folder, true);
}

void NotificationsDialog::addFolderItem(const QString &folder, bool checked, const QString &toolTip)
{
    auto *item = new QListWidgetItem(folder, m_folders);
    item->setData(Qt::UserRole, folder);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    item->setToolTip(toolTip);
}

void NotificationsDialog::loadAccount()
{
    m_shownAccount = m_account->currentData().toString();
    const QString id = m_shownAccount;
    {
        const QSignalBlocker modeBlocker(m_mode);
        const QSignalBlocker contentBlocker(m_content);
        const QSignalBlocker inboxBlocker(m_inbox);
        const QSignalBlocker foldersBlocker(m_folders);
        m_mode->setCurrentIndex(m_mode->findData(static_cast<int>(m_settings.mode(id))));
        m_content->setCurrentIndex(m_content->findData(static_cast<int>(m_settings.content(id))));
        m_inbox->setChecked(m_settings.announces(id, inbox));
        m_folders->clear();
        const QStringList known = m_knownFolders.value(id);
        const QStringList saved = m_settings.extraFolders(id);
        QStringList listed;
        for (const QString &folder : known) {
            if (isInbox(folder) || listed.contains(folder))
                continue;
            listed << folder;
            addFolderItem(folder, saved.contains(folder));
        }
        // Folders announced so far stay listed and checked, also when the account does not have them now
        for (const QString &folder : saved) {
            if (listed.contains(folder))
                continue;
            listed << folder;
            addFolderItem(folder, true,
                known.isEmpty() ? QString()
                                : i18nc("@info:tooltip",
                                      "Not among the account's folders now; it is "
                                      "announced once it exists again"));
        }
    }
    const bool local = isLocalStore();
    const bool foldersKnown = m_knownFolders.contains(id) && !m_knownFolders.value(id).isEmpty();
    m_accountForm->setRowVisible(m_localStoreNote, local);
    m_accountForm->setRowVisible(m_addFolderRow, !local && !foldersKnown && !id.isEmpty());
    m_accountForm->setRowVisible(m_foldersNote, !local && !foldersKnown && !id.isEmpty());
    updateEnabled();
}

void NotificationsDialog::addTypedFolder()
{
    const QString folder = m_addFolder->text().trimmed();
    if (folder.isEmpty())
        return;
    m_addFolder->clear();
    if (isInbox(folder)) {
        m_inbox->setChecked(true);
        return;
    }
    for (int row = 0; row < m_folders->count(); ++row) {
        QListWidgetItem *item = m_folders->item(row);
        if (item->data(Qt::UserRole).toString() == folder) {
            item->setCheckState(Qt::Checked);
            m_folders->setCurrentItem(item);
            return;
        }
    }
    {
        const QSignalBlocker blocker(m_folders);
        addFolderItem(folder, true);
    }
    m_folders->setCurrentRow(m_folders->count() - 1);
    updatePreview();
}

void NotificationsDialog::updateEnabled()
{
    const bool local = isLocalStore();
    const bool on = !local && static_cast<Mode>(m_mode->currentData().toInt()) != Mode::Off;
    m_mode->setEnabled(!local);
    m_content->setEnabled(on);
    m_inbox->setEnabled(on);
    m_folders->setEnabled(on);
    m_addFolderRow->setEnabled(on);
    updatePreview();
}

void NotificationsDialog::updateInheritedContent()
{
    m_content->setItemText(m_content->findData(static_cast<int>(Content::Inherit)),
        m_showContent->isChecked() ? i18nc("@item:inlistbox notification content", "As for every account: shown")
                                   : i18nc("@item:inlistbox notification content", "As for every account: hidden"));
}

void NotificationsDialog::updatePreview()
{
    const QString id = m_shownAccount;
    if (id.isEmpty()) {
        m_preview->clear();
        m_preview->hide();
        return;
    }
    m_preview->show();
    if (isLocalStore()) {
        m_preview->setText(i18nc("@info", "Preview: none, new mail of this account is not announced"));
        return;
    }
    const UiUtils::NewMail::Settings current = settings();
    if (current.mode(id) == Mode::Off) {
        m_preview->setText(i18nc("@info", "Preview: none, this account announces nothing"));
        return;
    }
    const QListWidgetItem *selected = m_folders->currentItem();
    const QString folder = selected ? selected->data(Qt::UserRole).toString() : inbox;
    const UiUtils::NewMail::Text text = UiUtils::NewMail::preview(current, id, m_account->currentText(), folder);
    if (text.count == 0) {
        m_preview->setText(i18nc("@info %1 is a folder", "Preview: none, new mail in %1 is not announced",
            isInbox(folder) ? i18nc("@item the INBOX folder", "the Inbox") : folder));
        return;
    }
    m_preview->setText(i18nc("@info %1 is the title of a notification, %2 its text", "Preview: %1 — %2", text.title,
        QString(text.body).replace(QLatin1Char('\n'), QLatin1String(", "))));
}

UiUtils::NewMail::Settings NotificationsDialog::settings() const
{
    storeAccount();
    m_settings.summaryMinutes = m_summaryMinutes->value();
    m_settings.quietWhileActive = m_quietWhileActive->isChecked();
    m_settings.showContent = m_showContent->isChecked();
    return m_settings;
}

}
