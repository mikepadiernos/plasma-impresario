/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Gui/ComposeIdentityMediator.h"

#include <KLocalizedString>
#include <QSettings>

#include "Composer/AccountIdentities.h"
#include "Composer/SenderIdentitiesModel.h"
#include "Gui/Window.h"
#include "Imap/Model/ImapAccess.h"
#include "MSA/AbstractMSA.h"

namespace Gui
{

namespace
{

class MainWindowAccounts : public ComposeAccountDirectory
{
public:
    explicit MainWindowAccounts(MainWindow *mainWindow)
        : m_mainWindow(mainWindow)
    {
    }

    QStringList accountIds() const override
    {
        return m_mainWindow ? m_mainWindow->accountIds() : QStringList();
    }

    QString accountName(const QString &accountId) const override
    {
        return m_mainWindow ? m_mainWindow->accountName(accountId) : QString();
    }

    bool resolve(const QString &accountId, Account *account) override
    {
        if (!m_mainWindow)
            return false;
        MainWindow *window = m_mainWindow;
        return window->withAccount(accountId, [window, account]() {
            account->settings = window->accountSettings();
            account->imapAccess = window->imapAccess();
            account->identities = window->senderIdentitiesModel();
            account->model = window->imapModel();
            account->msaFactory = window->msaFactory();
        });
    }

    bool withIdentities(const QString &accountId,
                        const std::function<void(const Composer::SenderIdentitiesModel *)> &fn) override
    {
        if (!m_mainWindow)
            return false;
        MainWindow *window = m_mainWindow;
        return window->withAccount(accountId, [window, &fn]() { fn(window->senderIdentitiesModel()); });
    }

private:
    QPointer<MainWindow> m_mainWindow;
};

}

ComposeAccountDirectory::~ComposeAccountDirectory() = default;

std::unique_ptr<ComposeAccountDirectory> ComposeAccountDirectory::forMainWindow(MainWindow *mainWindow)
{
    return std::make_unique<MainWindowAccounts>(mainWindow);
}

ComposeIdentityMediator::ComposeIdentityMediator(std::unique_ptr<ComposeAccountDirectory> accounts,
                                                 const QString &accountId,
                                                 const ComposeAccountDirectory::Account &account)
    : m_accounts(std::move(accounts))
    , m_accountId(accountId)
    , m_accountSettings(account.settings)
    , m_imapAccess(account.imapAccess)
    , m_identities(account.identities)
    , m_msaFactory(account.msaFactory)
{
}

ComposeIdentityMediator::~ComposeIdentityMediator() = default;

QString ComposeIdentityMediator::accountId() const
{
    return m_accountId;
}

QSettings *ComposeIdentityMediator::accountSettings() const
{
    return m_accountSettings;
}

Imap::ImapAccess *ComposeIdentityMediator::imapAccess() const
{
    return m_imapAccess;
}

Composer::SenderIdentitiesModel *ComposeIdentityMediator::identities() const
{
    return m_identities;
}

MSA::MSAFactory *ComposeIdentityMediator::msaFactory() const
{
    return m_msaFactory.get();
}

QStringList ComposeIdentityMediator::accountIds() const
{
    return m_accounts->accountIds();
}

QString ComposeIdentityMediator::accountName(const QString &accountId) const
{
    return m_accounts->accountName(accountId);
}

bool ComposeIdentityMediator::sendsFrom(const QString &accountId) const
{
    return accountId == m_accountId && m_accountSettings && m_imapAccess;
}

bool ComposeIdentityMediator::switchTo(const QString &accountId, Imap::Mailbox::Model **model)
{
    ComposeAccountDirectory::Account account;
    if (!m_accounts->resolve(accountId, &account)) {
        // The factory is only created for an account that is available
        Q_ASSERT(!account.msaFactory);
        return false;
    }
    m_accountId = accountId;
    m_accountSettings = account.settings;
    m_imapAccess = account.imapAccess;
    m_identities = account.identities;
    m_msaFactory.reset(account.msaFactory);
    m_accountProblem.clear();
    if (model)
        *model = account.model;
    return true;
}

void ComposeIdentityMediator::reportMissingDraftAccount()
{
    m_accountProblem = i18nc("@info", "The account this draft was written from no longer exists, so it is sent from %1.",
                             accountName(m_accountId));
}

void ComposeIdentityMediator::setDraftSender(const QString &sender)
{
    m_draftSender = sender;
}

void ComposeIdentityMediator::setRefusal(const QString &reason)
{
    m_refusalProblem = i18nc("@info server's reason", "The server refused this message: %1", reason);
}

void ComposeIdentityMediator::clearRefusal()
{
    m_refusalProblem.clear();
}

QString ComposeIdentityMediator::noOutgoingServerText() const
{
    return i18nc("@info", "%1 has no outgoing mail server set up, so it cannot send this message. "
                 "Set one up in the account's settings, or choose another account.", accountName(m_accountId));
}

QString ComposeIdentityMediator::removedAccountText() const
{
    return i18nc("@info", "The account this message was written from has been removed, so it cannot be sent. "
                 "Choose another account to send it from.");
}

QString ComposeIdentityMediator::sendingProblem() const
{
    if (!m_accountSettings || !m_imapAccess)
        return removedAccountText();
    if (!m_msaFactory)
        return noOutgoingServerText();
    return QString();
}

QString ComposeIdentityMediator::senderProblem(const QString &senderText) const
{
    Imap::Message::MailAddress sender;
    if (!m_identities || !Imap::Message::MailAddress::fromPrettyString(sender, senderText))
        return QString();
    const QString address = sender.mailbox + QLatin1Char('@') + sender.host;
    auto hasAddress = [&address](const Composer::SenderIdentitiesModel *identities) {
        for (int row = 0; row < identities->rowCount(); ++row) {
            if (identities->index(row, Composer::SenderIdentitiesModel::COLUMN_EMAIL).data().toString()
                    .compare(address, Qt::CaseInsensitive) == 0)
                return true;
        }
        return false;
    };
    if (hasAddress(m_identities))
        return QString();
    const QString name = accountName(m_accountId);
    const QStringList accounts = accountIds();
    for (const QString &other : accounts) {
        if (other == m_accountId)
            continue;
        bool belongs = false;
        m_accounts->withIdentities(other, [&](const Composer::SenderIdentitiesModel *identities) {
            belongs = hasAddress(identities);
        });
        if (belongs) {
            return i18nc("@info", "%1 is an identity of %2, but this message is sent from %3.",
                         address, accountName(other), name);
        }
    }
    if (!m_draftSender.isEmpty() && senderText == m_draftSender && m_identities->rowCount() > 0)
        return i18nc("@info", "%1, which this draft was saved with, is no longer an identity of %2.", address, name);
    return QString();
}

QStringList ComposeIdentityMediator::warnings(const QString &senderText) const
{
    QStringList problems;
    if (!m_refusalProblem.isEmpty())
        problems << m_refusalProblem;
    if (!m_accountProblem.isEmpty())
        problems << m_accountProblem;
    const QString sending = sendingProblem();
    if (!sending.isEmpty())
        problems << sending;
    const QString sender = senderProblem(senderText);
    if (!sender.isEmpty())
        problems << sender;
    return problems;
}

QList<Imap::Message::MailAddress> ComposeIdentityMediator::ownLoginAddresses() const
{
    return m_accountSettings ? Composer::AccountIdentities::loginAddresses(*m_accountSettings)
                             : QList<Imap::Message::MailAddress>();
}

bool ComposeIdentityMediator::replyRecipients(Composer::ReplyMode mode, const QModelIndex &message,
                                              Composer::RecipientList &output) const
{
    return Composer::Util::replyRecipientList(mode, m_identities, message, output, ownLoginAddresses());
}

bool ComposeIdentityMediator::offersReplyMode(Composer::ReplyMode mode, const QModelIndex &message) const
{
    Composer::RecipientList dummy;
    // Only replying to all but the user needs to know every address of the user's
    const QList<Imap::Message::MailAddress> own
            = mode == Composer::REPLY_ALL_BUT_ME ? ownLoginAddresses() : QList<Imap::Message::MailAddress>();
    return Composer::Util::replyRecipientList(mode, m_identities, message, dummy, own);
}

int ComposeIdentityMediator::replyIdentityRow(const QModelIndex &message) const
{
    int row = -1;
    if (!Composer::Util::chooseSenderIdentityForReply(m_identities, message, row))
        return -1;
    return row;
}

}
