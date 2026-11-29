/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <memory>

#include <QAbstractButton>
#include <QApplication>
#include <QMessageBox>
#include <QPointer>
#include <QSettings>
#include <QSignalSpy>
#include <QSslCertificate>
#include <QSslKey>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <KLocalizedString>

#include "Common/MetaTypes.h"
#include "Common/SettingsNames.h"
#include "Common/TrustedCertificates.h"
#include "Composer/MessageComposer.h"
#include "Composer/Submission.h"
#include "Gui/ComposeSubmissionBridge.h"
#include "Gui/PasswordDialog.h"
#include "Imap/Model/ImapAccess.h"
#include "Plugins/PluginManager.h"

using Gui::ComposeSubmissionBridge;

namespace {

/** @short A self-signed certificate for fake.example.test, as in test_TrustedCertificates */
const QByteArray serverPem = QByteArrayLiteral(
    "-----BEGIN CERTIFICATE-----\n"
    "MIIBjzCCATWgAwIBAgIUHXfIolb9MD+LIRAPE6YYNqam5sUwCgYIKoZIzj0EAwIw\n"
    "HDEaMBgGA1UEAwwRZmFrZS5leGFtcGxlLnRlc3QwIBcNMjYxMTI1MTUyNjU3WhgP\n"
    "MjEyNjExMDExNTI2NTdaMBwxGjAYBgNVBAMMEWZha2UuZXhhbXBsZS50ZXN0MFkw\n"
    "EwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE9I9ZgooTMc2guwHUUfvH0z+J1jt1jCow\n"
    "zLhYaisWdQZQJwqVerPFxc52doJ80amEJBR0DhpR3fS5WOxpdVbYbKNTMFEwHQYD\n"
    "VR0OBBYEFNafphxjnPL/GloSBDWLKmeuCVUKMB8GA1UdIwQYMBaAFNafphxjnPL/\n"
    "GloSBDWLKmeuCVUKMA8GA1UdEwEB/wQFMAMBAf8wCgYIKoZIzj0EAwIDSAAwRQIg\n"
    "WK80Z+14xvDKXdnhC+PLr3bj4vhz2PSk9a1Sr+noQi8CIQCVERIG3ekwZ/sjh0ok\n"
    "7aymUG+iqeSvUXNV3HW27qtx5A==\n"
    "-----END CERTIFICATE-----\n");

const QString smtpHost = QStringLiteral("smtp.example.org");

}

class ComposeSubmissionBridgeTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void cleanup();
    void replacesTheSubmissionForAnotherAccount();
    void removedAccountCancelsThePasswordRequest();
    void asksForThePasswordWithoutAPlugin();
    void trustedCertificateIsAcceptedWithoutAsking();
    void newCertificateIsTrustedOnlyWhenAccepted_data();
    void newCertificateIsTrustedOnlyWhenAccepted();

private:
    ComposeSubmissionBridge::SendingAccount account(const QString &credentialAccountId) const;

    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<QSettings> m_profile;
    std::unique_ptr<QSettings> m_accountSettings;
    std::unique_ptr<Plugins::PluginManager> m_plugins;
    std::unique_ptr<Imap::ImapAccess> m_access;
    std::unique_ptr<QWidget> m_window;
    std::shared_ptr<Composer::MessageComposer> m_composer;
    ComposeSubmissionBridge *m_bridge = nullptr;
};

void ComposeSubmissionBridgeTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    KLocalizedString::setApplicationDomain("plasma-impresario");
    Common::registerMetaTypes();
}

void ComposeSubmissionBridgeTest::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    m_profile = std::make_unique<QSettings>(m_dir->filePath(QStringLiteral("profile.ini")), QSettings::IniFormat);
    m_accountSettings = std::make_unique<QSettings>(m_dir->filePath(QStringLiteral("account.ini")), QSettings::IniFormat);
    m_accountSettings->setValue(Common::SettingsNames::smtpHostKey, smtpHost);
    m_plugins = std::make_unique<Plugins::PluginManager>(nullptr, m_profile.get(), Common::SettingsNames::addressbookPlugin,
                                                         Common::SettingsNames::passwordPlugin,
                                                         Common::SettingsNames::spellcheckerPlugin);
    m_access = std::make_unique<Imap::ImapAccess>(nullptr, m_accountSettings.get(), m_plugins.get(), QStringLiteral("work"));
    m_window = std::make_unique<QWidget>();
    m_composer = std::make_shared<Composer::MessageComposer>(nullptr);
    // Without a password plugin, the user is asked
    m_bridge = new ComposeSubmissionBridge(m_window.get(), m_composer, m_profile.get(), []() {
        return static_cast<Plugins::PasswordPlugin *>(nullptr);
    });
}

void ComposeSubmissionBridgeTest::cleanup()
{
    m_window.reset();
    m_bridge = nullptr;
    m_composer.reset();
    m_access.reset();
    m_plugins.reset();
    m_accountSettings.reset();
    m_profile.reset();
    m_dir.reset();
}

ComposeSubmissionBridge::SendingAccount ComposeSubmissionBridgeTest::account(const QString &credentialAccountId) const
{
    ComposeSubmissionBridge::SendingAccount sending;
    sending.settings = m_accountSettings.get();
    sending.imapAccess = m_access.get();
    sending.credentialAccountId = credentialAccountId;
    return sending;
}

void ComposeSubmissionBridgeTest::replacesTheSubmissionForAnotherAccount()
{
    m_bridge->setAccount(account(QStringLiteral("work")));
    QPointer<Composer::Submission> first = m_bridge->submission();
    QVERIFY(first);
    QCOMPARE(first->accountId(), QStringLiteral("work"));

    QSignalSpy succeeded(m_bridge, &ComposeSubmissionBridge::succeeded);
    QSignalSpy failed(m_bridge, &ComposeSubmissionBridge::failed);
    int logged = 0;
    connect(m_bridge, &ComposeSubmissionBridge::logged, this,
            [&logged](Common::LogKind kind, const QString &, const QString &) {
                if (kind == Common::LogKind::LOG_SUBMISSION)
                    ++logged;
            });

    m_bridge->setAccount(account(QStringLiteral("home")));
    QVERIFY(m_bridge->submission() != first);
    QCOMPARE(m_bridge->submission()->accountId(), QStringLiteral("home"));

    // The discarded submission no longer reports to the composer
    emit first->succeeded();
    QCOMPARE(succeeded.count(), 0);

    emit m_bridge->submission()->failed(QStringLiteral("refused"));
    QCOMPARE(failed.count(), 1);
    QCOMPARE(failed.first().first().toString(), QStringLiteral("refused"));
    QCOMPARE(logged, 1);
    emit m_bridge->submission()->succeeded();
    QCOMPARE(succeeded.count(), 1);

    // Only the current submission remains under the composer
    QTRY_VERIFY(!first);
    QCOMPARE(m_window->findChild<Composer::Submission *>(), m_bridge->submission());
}

void ComposeSubmissionBridgeTest::removedAccountCancelsThePasswordRequest()
{
    ComposeSubmissionBridge::SendingAccount removed = account(QStringLiteral("work"));
    removed.settings = nullptr;
    m_bridge->setAccount(removed);
    QSignalSpy canceled(m_bridge->submission(), &Composer::Submission::canceled);
    emit m_bridge->submission()->passwordRequested(QStringLiteral("me"), smtpHost);
    QCOMPARE(canceled.count(), 0);
    QTRY_COMPARE(canceled.count(), 1);
    QVERIFY(!m_window->findChild<Gui::PasswordDialog *>());
}

void ComposeSubmissionBridgeTest::asksForThePasswordWithoutAPlugin()
{
    m_bridge->setAccount(account(QStringLiteral("work")));
    Composer::Submission *submission = m_bridge->submission();
    QSignalSpy password(submission, &Composer::Submission::gotPassword);
    QSignalSpy canceled(submission, &Composer::Submission::canceled);
    emit submission->passwordRequested(QStringLiteral("me"), smtpHost);

    Gui::PasswordDialog *dialog = nullptr;
    QTRY_VERIFY((dialog = m_window->findChild<Gui::PasswordDialog *>()));
    QCOMPARE(dialog->windowTitle(), QStringLiteral("Authentication Required"));
    emit dialog->gotPassword(QStringLiteral("secret"));
    QCOMPARE(password.count(), 1);
    QCOMPARE(password.first().first().toString(), QStringLiteral("secret"));
    emit dialog->rejected();
    QCOMPARE(canceled.count(), 1);
}

void ComposeSubmissionBridgeTest::trustedCertificateIsAcceptedWithoutAsking()
{
    const QSslCertificate certificate(serverPem, QSsl::Pem);
    QVERIFY(!certificate.isNull());
    Common::TrustedCertificates::trust(*m_profile, smtpHost, certificate);
    m_bridge->setAccount(account(QStringLiteral("work")));
    QSignalSpy decision(m_bridge->submission(), &Composer::Submission::gotCertificateDecision);

    emit m_bridge->submission()->certificateCheckRequested({certificate}, {});
    QTRY_COMPARE(decision.count(), 1);
    QCOMPARE(decision.first().first().toBool(), true);
    // The account remembers the key, as when the user accepts it
    QCOMPARE(m_accountSettings->value(Common::SettingsNames::smtpSslPemPubKey).toByteArray(),
             certificate.publicKey().toPem());
    QVERIFY(!m_window->findChild<QMessageBox *>());
}

void ComposeSubmissionBridgeTest::newCertificateIsTrustedOnlyWhenAccepted_data()
{
    QTest::addColumn<bool>("accept");
    QTest::newRow("accepted") << true;
    QTest::newRow("rejected") << false;
}

void ComposeSubmissionBridgeTest::newCertificateIsTrustedOnlyWhenAccepted()
{
    QFETCH(bool, accept);
    const QSslCertificate certificate(serverPem, QSsl::Pem);
    m_bridge->setAccount(account(QStringLiteral("work")));
    QSignalSpy decision(m_bridge->submission(), &Composer::Submission::gotCertificateDecision);

    bool asked = false;
    QTimer answer;
    answer.setInterval(10);
    connect(&answer, &QTimer::timeout, this, [this, accept, &asked, &answer]() {
        auto *box = m_window->findChild<QMessageBox *>(QStringLiteral("submissionCertificateCheck"));
        if (!box || !box->isVisible())
            return;
        asked = true;
        answer.stop();
        box->button(accept ? QMessageBox::Yes : QMessageBox::No)->click();
    });
    answer.start();

    emit m_bridge->submission()->certificateCheckRequested({certificate}, {});
    QTRY_COMPARE(decision.count(), 1);
    QVERIFY(asked);
    QCOMPARE(decision.first().first().toBool(), accept);
    QCOMPARE(Common::TrustedCertificates::isTrusted(*m_profile, smtpHost, certificate), accept);
    QCOMPARE(m_accountSettings->contains(Common::SettingsNames::smtpSslPemPubKey), accept);
}

int main(int argc, char **argv)
{
    QTemporaryDir home;
    if (!home.isValid())
        return 1;
    qputenv("HOME", home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
    qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
    qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toUtf8());
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    ComposeSubmissionBridgeTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_ComposeSubmissionBridge.moc"
