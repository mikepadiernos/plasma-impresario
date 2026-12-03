/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Gui/ComposeSubmissionBridge.h"

#include <QCoreApplication>
#include <QMessageBox>
#include <QSettings>
#include <QSslKey>

#include "Common/SettingsNames.h"
#include "Common/TrustedCertificates.h"
#include "Composer/Submission.h"
#include "Gui/JmapSyncer.h"
#include "Gui/OverlayWidget.h"
#include "Gui/PasswordDialog.h"
#include "Gui/ProgressPopUp.h"
#include "Imap/Model/ImapAccess.h"
#include "Imap/Model/Model.h"
#include "Jmap/Settings.h"
#include "Plugins/PasswordPlugin.h"
#include "UiUtils/Formatting.h"

namespace Gui
{

ComposeSubmissionBridge::ComposeSubmissionBridge(QWidget *window, std::shared_ptr<Composer::AbstractComposer> composer,
                                                 QSettings *profile, PasswordPluginProvider passwordPlugin)
    : QObject(window)
    , m_window(window)
    , m_composer(std::move(composer))
    , m_profile(profile)
    , m_passwordPlugin(std::move(passwordPlugin))
{
}

ComposeSubmissionBridge::~ComposeSubmissionBridge() = default;

void ComposeSubmissionBridge::setAccount(const SendingAccount &account)
{
    if (m_submission) {
        m_submission->disconnect(this);
        m_submission->deleteLater();
    }
    m_accountSettings = account.settings;
    m_imapAccess = account.imapAccess;
    m_submission = new Composer::Submission(this, m_composer, account.model, account.msaFactory,
                                            account.credentialAccountId);
    m_submission->setForeignSource(account.foreignSource);
    connect(m_submission, &Composer::Submission::succeeded, this, &ComposeSubmissionBridge::succeeded);
    connect(m_submission, &Composer::Submission::failed, this, &ComposeSubmissionBridge::failed);
    connect(m_submission, &Composer::Submission::failed, this, [this](const QString &message) {
        emit logged(Common::LogKind::LOG_SUBMISSION, QStringLiteral("ComposeWidget"), message);
    });
    connect(m_submission, &Composer::Submission::logged, this, &ComposeSubmissionBridge::logged);
    connect(m_submission, &Composer::Submission::passwordRequested, this, &ComposeSubmissionBridge::passwordRequested,
            Qt::QueuedConnection);
    connect(m_submission, &Composer::Submission::certificateCheckRequested, this,
            &ComposeSubmissionBridge::certificateCheckRequested, Qt::QueuedConnection);
}

Composer::Submission *ComposeSubmissionBridge::submission() const
{
    return m_submission;
}

void ComposeSubmissionBridge::send(bool fileSentCopy)
{
    Q_ASSERT(m_submission);
    Q_ASSERT(m_accountSettings && m_imapAccess);
    // Send with the account this composer was opened from, even if another account is active now.
    QSettings &account = *m_accountSettings;
    const bool reuseImapCreds = account.value(Common::SettingsNames::smtpAuthReuseImapCredsKey, false).toBool();
    m_submission->setImapOptions(fileSentCopy,
        account.value(Common::SettingsNames::composerImapSentKey, QStringLiteral("Sent")).toString(),
        account.value(Common::SettingsNames::imapHostKey).toString(),
        account.value(Common::SettingsNames::imapUserKey).toString(),
        account.value(Common::SettingsNames::msaMethodKey).toString() == Common::SettingsNames::methodImapSendmail);
    m_submission->setSmtpOptions(account.value(Common::SettingsNames::smtpUseBurlKey, false).toBool(),
                                 reuseImapCreds ?
                                     m_imapAccess->username() :
                                     account.value(Common::SettingsNames::smtpUserKey).toString());

    ProgressPopUp *progress = new ProgressPopUp();
    OverlayWidget *overlay = new OverlayWidget(progress, m_window);
    overlay->show();

    connect(m_submission, &Composer::Submission::progressMin, progress, &ProgressPopUp::setMinimum);
    connect(m_submission, &Composer::Submission::progressMax, progress, &ProgressPopUp::setMaximum);
    connect(m_submission, &Composer::Submission::progress, progress, &ProgressPopUp::setValue);
    connect(m_submission, &Composer::Submission::updateStatusMessage, progress, &ProgressPopUp::setLabelText);
    connect(m_submission, &Composer::Submission::succeeded, overlay, &QObject::deleteLater);
    connect(m_submission, &Composer::Submission::failed, overlay, &QObject::deleteLater);

    m_submission->send();
}

void ComposeSubmissionBridge::passwordRequested(const QString &user, const QString &host)
{
    if (!m_accountSettings || !m_imapAccess) {
        m_submission->cancelPassword();
        return;
    }
    const bool jmap = JmapSyncer::sendsThroughJmap(*m_accountSettings);
    if (!jmap && m_accountSettings->value(Common::SettingsNames::smtpAuthReuseImapCredsKey, false).toBool()) {
        auto password = qobject_cast<const Imap::Mailbox::Model*>(m_imapAccess->imapModel())->imapPassword();
        if (password.isNull()) {
            // This can happen for example when we've always been offline since the last profile change,
            // and the IMAP password is therefore not already cached in the IMAP model.

            // FIXME: it would be nice to "just" call out to MainWindow::authenticationRequested() in that case,
            // but there's no async callback when the password is available. Just some food for thought when
            // that part gets refactored :), eventually...
            askPassword(user, host);
        } else {
            m_submission->setPassword(password);
        }
        return;
    }

    Plugins::PasswordPlugin *password = m_passwordPlugin ? m_passwordPlugin() : nullptr;
    if (!password) {
        askPassword(user, host);
        return;
    }

    Plugins::PasswordJob *job = password->requestPassword(m_submission->accountId(),
                                                          jmap ? JmapSyncer::passwordType() : QStringLiteral("smtp"));
    if (!job) {
        askPassword(user, host);
        return;
    }

    connect(job, &Plugins::PasswordJob::passwordAvailable, m_submission, &Composer::Submission::setPassword);
    connect(job, &Plugins::PasswordJob::error, this, [this, user, host]() {
        askPassword(user, host);
    });

    job->setAutoDelete(true);
    job->start();
}

void ComposeSubmissionBridge::certificateCheckRequested(const QList<QSslCertificate> &chain,
                                                        const QList<QSslError> &errors)
{
    // A JMAP account sending through its server has no SMTP host; its key is kept with the trusted certificates only
    const bool jmap = m_accountSettings && JmapSyncer::sendsThroughJmap(*m_accountSettings);
    QSettings *pinned = jmap ? nullptr : m_accountSettings.data();
    const QString host = !m_accountSettings ? QString()
        : jmap ? Jmap::Settings::fromSettings(*m_accountSettings).host()
               : m_accountSettings->value(Common::SettingsNames::smtpHostKey).toString();
    if (m_profile && !chain.isEmpty() && Common::TrustedCertificates::isTrusted(*m_profile, host, chain.first())) {
        // Another account, or this host's IMAP service, already got the user's approval for this key
        if (pinned)
            pinned->setValue(Common::SettingsNames::smtpSslPemPubKey, chain.first().publicKey().toPem());
        m_submission->setCertificateAccepted(true);
        return;
    }
    const QByteArray oldPubKey = pinned ? pinned->value(Common::SettingsNames::smtpSslPemPubKey).toByteArray()
                                        : QByteArray();
    QString title, message;
    UiUtils::Formatting::IconType icon{};
    UiUtils::Formatting::formatSslState(chain, oldPubKey, errors, &title, &message, &icon,
                                        jmap ? UiUtils::Formatting::ServerKind::Jmap
                                             : UiUtils::Formatting::ServerKind::Smtp);
    QPointer<ComposeSubmissionBridge> guard(this);
    QMessageBox box(static_cast<QMessageBox::Icon>(icon), title, message, QMessageBox::Yes | QMessageBox::No, m_window);
    box.setObjectName(QStringLiteral("submissionCertificateCheck"));
    const bool accepted = box.exec() == QMessageBox::Yes;
    if (!guard)
        return;
    if (accepted && pinned && m_accountSettings && !chain.isEmpty())
        pinned->setValue(Common::SettingsNames::smtpSslPemPubKey, chain.first().publicKey().toPem());
    if (accepted && m_profile && !chain.isEmpty())
        Common::TrustedCertificates::trust(*m_profile, host, chain.first());
    m_submission->setCertificateAccepted(accepted);
}

void ComposeSubmissionBridge::askPassword(const QString &user, const QString &host)
{
    const bool jmap = m_accountSettings && JmapSyncer::sendsThroughJmap(*m_accountSettings);
    // These texts keep the composer's translation context, so that existing translations still apply
    const QString prompt = jmap
        ? QCoreApplication::translate("Gui::ComposeWidget",
                                      "<p>Please provide the JMAP password for user <b>%1</b> on <b>%2</b>:</p>")
        : QCoreApplication::translate("Gui::ComposeWidget",
                                      "<p>Please provide SMTP password for user <b>%1</b> on <b>%2</b>:</p>");
    auto w = Gui::PasswordDialog::getPassword(m_window,
                                              QCoreApplication::translate("Gui::ComposeWidget", "Authentication Required"),
                                              prompt.arg(user.toHtmlEscaped(), host.toHtmlEscaped()));
    connect(w, &Gui::PasswordDialog::gotPassword, m_submission, &Composer::Submission::setPassword);
    connect(w, &Gui::PasswordDialog::rejected, m_submission, &Composer::Submission::cancelPassword);
}

}
