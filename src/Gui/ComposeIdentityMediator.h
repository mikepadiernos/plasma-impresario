/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <functional>
#include <memory>

#include <QList>
#include <QModelIndex>
#include <QPointer>
#include <QString>
#include <QStringList>

#include "Composer/Recipients.h"
#include "Imap/Parser/MailAddress.h"

class QSettings;

namespace Composer {
class SenderIdentitiesModel;
}

namespace Imap {
class ImapAccess;
namespace Mailbox {
class Model;
}
}

namespace MSA {
class MSAFactory;
}

namespace Gui
{

class MainWindow;

/** @short The accounts a composer can send from: the main window's in the application, a stub in tests */
class ComposeAccountDirectory
{
public:
    /** @short What a composer needs of the account it sends from */
    struct Account {
        QSettings *settings = nullptr;
        Imap::ImapAccess *imapAccess = nullptr;
        Composer::SenderIdentitiesModel *identities = nullptr;
        /** The model the Sent copy is filed with */
        Imap::Mailbox::Model *model = nullptr;
        /** How the account submits messages, owned by whoever resolved it; null without an outgoing server */
        MSA::MSAFactory *msaFactory = nullptr;
    };

    virtual ~ComposeAccountDirectory();

    /** @short The configured accounts in their order */
    virtual QStringList accountIds() const = 0;
    /** @short The name which the user gave @p accountId */
    virtual QString accountName(const QString &accountId) const = 0;
    /** @short Fill @p account for @p accountId; false when the account is gone or has no connection set up */
    virtual bool resolve(const QString &accountId, Account *account) = 0;
    /** @short Run @p fn with the identities of @p accountId; false without running it when the account is gone */
    virtual bool withIdentities(const QString &accountId,
                                const std::function<void(const Composer::SenderIdentitiesModel *)> &fn) = 0;

    /** @short The accounts of @p mainWindow */
    static std::unique_ptr<ComposeAccountDirectory> forMainWindow(MainWindow *mainWindow);
};

/** @short Which account and identity a composer sends from, and what stands in the way of sending

The mediator keeps the sending account, which a reply, forward or draft opens with and the user may change, together
with its settings, connection, identities and outgoing server. It explains what keeps the message from being sent as
written: a removed account, a missing outgoing server, a sender that belongs to another account or no longer exists,
a draft whose account is gone, or a refusal by the server. For replies, it works out the recipients of each reply mode
and the identity to answer from, treating the account's login address as the user's own.
*/
class ComposeIdentityMediator
{
public:
    /** @short Send from @p accountId, resolved as @p account, whose outgoing server the mediator takes over */
    ComposeIdentityMediator(std::unique_ptr<ComposeAccountDirectory> accounts, const QString &accountId,
                            const ComposeAccountDirectory::Account &account);
    ~ComposeIdentityMediator();

    QString accountId() const;
    QSettings *accountSettings() const;
    Imap::ImapAccess *imapAccess() const;
    Composer::SenderIdentitiesModel *identities() const;
    MSA::MSAFactory *msaFactory() const;

    /** @short The configured accounts in their order */
    QStringList accountIds() const;
    /** @short The name which the user gave @p accountId */
    QString accountName(const QString &accountId) const;

    /** @short Whether the message is already sent from @p accountId, which is still available */
    bool sendsFrom(const QString &accountId) const;
    /** @short Send from @p accountId instead; false, keeping the current account, when it is unavailable

    @p model receives the model the Sent copy is filed with.
    */
    bool switchTo(const QString &accountId, Imap::Mailbox::Model **model);

    /** @short Note that the account a draft was written from no longer exists, so it is sent from the current one */
    void reportMissingDraftAccount();
    /** @short Remember the sender a draft was saved with, to point out when it is no longer an identity */
    void setDraftSender(const QString &sender);
    /** @short Note that the server refused this message for @p reason when the outbox sent it */
    void setRefusal(const QString &reason);
    /** @short Forget a refusal, for a message the server has not refused */
    void clearRefusal();

    /** @short Why the message cannot be sent from the current account at all, or an empty string */
    QString sendingProblem() const;
    /** @short Why @p senderText does not suit the sending account, or an empty string */
    QString senderProblem(const QString &senderText) const;
    /** @short Everything to point out about the sending account and @p senderText, one problem per item */
    QStringList warnings(const QString &senderText) const;

    /** @short The login address of the sending account, which replies treat as the user's own */
    QList<Imap::Message::MailAddress> ownLoginAddresses() const;
    /** @short The recipients of a reply to @p message in @p mode; false when the mode does not apply */
    bool replyRecipients(Composer::ReplyMode mode, const QModelIndex &message, Composer::RecipientList &output) const;
    /** @short Whether @p mode can be offered for a reply to @p message */
    bool offersReplyMode(Composer::ReplyMode mode, const QModelIndex &message) const;
    /** @short The row of the identity to answer @p message from, or -1 when none matches */
    int replyIdentityRow(const QModelIndex &message) const;

private:
    QString noOutgoingServerText() const;
    QString removedAccountText() const;

    std::unique_ptr<ComposeAccountDirectory> m_accounts;
    /** The account which sends the message: the one this composer opened for, or the one the user chose */
    QString m_accountId;
    /** Settings of the sending account */
    QPointer<QSettings> m_accountSettings;
    /** Connection of the sending account */
    QPointer<Imap::ImapAccess> m_imapAccess;
    /** Identities of the sending account */
    Composer::SenderIdentitiesModel *m_identities = nullptr;
    /** How the sending account submits messages; empty when it has no outgoing server set up */
    std::unique_ptr<MSA::MSAFactory> m_msaFactory;
    /** The sender saved with a loaded draft */
    QString m_draftSender;
    /** Why the message is not sent from the account it was written from */
    QString m_accountProblem;
    /** Why the server refused this draft when it was sent from the outbox */
    QString m_refusalProblem;
};

}
