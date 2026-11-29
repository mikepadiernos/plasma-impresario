/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <functional>
#include <memory>

#include <QList>
#include <QObject>
#include <QPointer>
#include <QSslCertificate>
#include <QSslError>
#include <QString>

#include "Common/Logging.h"

class QSettings;
class QWidget;

namespace Composer {
class AbstractComposer;
class Submission;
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

namespace Plugins {
class PasswordPlugin;
}

namespace Gui
{

/** @short Sends a composer's message from its account and answers the submission's questions

The bridge keeps one Composer::Submission for the account the message is sent from and replaces it when the user
picks another account. It configures the submission from that account's settings, shows its progress over the
composer, and answers its requests: a password from the reused IMAP login, the password plugin or the user, and a
certificate the profile already trusts before asking about a new one.
*/
class ComposeSubmissionBridge : public QObject
{
    Q_OBJECT
public:
    /** @short The account a message is sent from */
    struct SendingAccount {
        QSettings *settings = nullptr;
        Imap::ImapAccess *imapAccess = nullptr;
        /** The model the submission files the Sent copy with */
        Imap::Mailbox::Model *model = nullptr;
        MSA::MSAFactory *msaFactory = nullptr;
        /** The account whose stored credentials the submission uses */
        QString credentialAccountId;
        /** Whether replies, forwards and attachments refer to messages of another account */
        bool foreignSource = false;
    };

    using PasswordPluginProvider = std::function<Plugins::PasswordPlugin *()>;

    /** @short Send @p composer's message; dialogs and progress open over @p window, which owns the bridge

    @p profile keeps the certificates the user trusted for every account. @p passwordPlugin returns the plugin that
    stores passwords, or nullptr to ask the user.
    */
    ComposeSubmissionBridge(QWidget *window, std::shared_ptr<Composer::AbstractComposer> composer, QSettings *profile,
                            PasswordPluginProvider passwordPlugin);
    ~ComposeSubmissionBridge() override;

    /** @short Send from @p account with a new submission, discarding the previous one */
    void setAccount(const SendingAccount &account);
    /** @short The current submission */
    Composer::Submission *submission() const;
    /** @short Send with the account's options, filing a copy in its Sent folder when @p fileSentCopy

    The account must still be available.
    */
    void send(bool fileSentCopy);

signals:
    void succeeded();
    void failed(const QString &error);
    void logged(const Common::LogKind kind, const QString &source, const QString &message);

private:
    void passwordRequested(const QString &user, const QString &host);
    void certificateCheckRequested(const QList<QSslCertificate> &chain, const QList<QSslError> &errors);
    void askPassword(const QString &user, const QString &host);

    QWidget *m_window;
    std::shared_ptr<Composer::AbstractComposer> m_composer;
    QPointer<QSettings> m_profile;
    PasswordPluginProvider m_passwordPlugin;
    QPointer<QSettings> m_accountSettings;
    QPointer<Imap::ImapAccess> m_imapAccess;
    Composer::Submission *m_submission = nullptr;
};

}
