/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <memory>

#include <QApplication>
#include <QMap>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <KLocalizedString>

#include "Common/MetaTypes.h"
#include "Common/SettingsNames.h"
#include "Composer/SenderIdentitiesModel.h"
#include "Gui/ComposeIdentityMediator.h"
#include "Imap/Model/ImapAccess.h"
#include "MSA/AbstractMSA.h"
#include "Plugins/PluginManager.h"

using Gui::ComposeAccountDirectory;
using Gui::ComposeIdentityMediator;

namespace {

/** @short An outgoing server which counts how many of its kind are alive */
class CountedFactory : public MSA::MSAFactory
{
public:
    explicit CountedFactory(int *alive)
        : m_alive(alive)
    {
        ++*m_alive;
    }
    ~CountedFactory() override { --*m_alive; }
    MSA::AbstractMSA *create(QObject *) const override { return nullptr; }

private:
    int *m_alive;
};

/** @short One account of the stub directory */
struct StubAccount {
    QString name;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<Imap::ImapAccess> access;
    std::unique_ptr<Composer::SenderIdentitiesModel> identities;
    bool hasOutgoingServer = true;
};

class StubDirectory : public ComposeAccountDirectory
{
public:
    StubDirectory(QMap<QString, StubAccount *> accounts, int *factories)
        : m_accounts(std::move(accounts))
        , m_factories(factories)
    {
    }

    QStringList accountIds() const override { return m_accounts.keys(); }

    QString accountName(const QString &accountId) const override
    {
        const StubAccount *account = m_accounts.value(accountId);
        return account ? account->name : QString();
    }

    bool resolve(const QString &accountId, Account *account) override
    {
        const StubAccount *stub = m_accounts.value(accountId);
        if (!stub)
            return false;
        account->settings = stub->settings.get();
        account->imapAccess = stub->access.get();
        account->identities = stub->identities.get();
        account->msaFactory = stub->hasOutgoingServer ? new CountedFactory(m_factories) : nullptr;
        return true;
    }

    bool withIdentities(const QString &accountId,
                        const std::function<void(const Composer::SenderIdentitiesModel *)> &fn) override
    {
        const StubAccount *stub = m_accounts.value(accountId);
        if (!stub)
            return false;
        fn(stub->identities.get());
        return true;
    }

private:
    QMap<QString, StubAccount *> m_accounts;
    int *m_factories;
};

}

class ComposeIdentityMediatorTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void cleanup();
    void startsWithTheGivenAccount();
    void switchesAccountsAndOwnsTheirOutgoingServer();
    void unavailableAccountKeepsTheCurrentOne();
    void sendingProblemNamesTheMissingPiece();
    void senderProblem_data();
    void senderProblem();
    void warningsComeInOrder();
    void switchingForgetsTheMissingDraftAccount();
    void loginAddressCountsAsOwn_data();
    void loginAddressCountsAsOwn();
    void noReplyModesWithoutAMessage();

private:
    void addAccount(const QString &id, const QString &name, const QStringList &addresses);
    std::unique_ptr<ComposeIdentityMediator> mediatorFor(const QString &accountId);

    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<QSettings> m_profile;
    std::unique_ptr<Plugins::PluginManager> m_plugins;
    QMap<QString, std::shared_ptr<StubAccount>> m_accounts;
    int m_factories = 0;
};

void ComposeIdentityMediatorTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    KLocalizedString::setApplicationDomain("plasma-impresario");
    Common::registerMetaTypes();
}

void ComposeIdentityMediatorTest::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    m_profile = std::make_unique<QSettings>(m_dir->filePath(QStringLiteral("profile.ini")), QSettings::IniFormat);
    m_plugins = std::make_unique<Plugins::PluginManager>(nullptr, m_profile.get(), Common::SettingsNames::addressbookPlugin,
                                                         Common::SettingsNames::passwordPlugin,
                                                         Common::SettingsNames::spellcheckerPlugin);
    m_factories = 0;
    addAccount(QStringLiteral("work"), QStringLiteral("Work"), {QStringLiteral("me@work.example")});
    addAccount(QStringLiteral("home"), QStringLiteral("Home"), {QStringLiteral("me@home.example")});
}

void ComposeIdentityMediatorTest::cleanup()
{
    m_accounts.clear();
    m_plugins.reset();
    m_profile.reset();
    m_dir.reset();
}

void ComposeIdentityMediatorTest::addAccount(const QString &id, const QString &name, const QStringList &addresses)
{
    auto account = std::make_shared<StubAccount>();
    account->name = name;
    account->settings = std::make_unique<QSettings>(m_dir->filePath(id + QLatin1String(".ini")), QSettings::IniFormat);
    account->access = std::make_unique<Imap::ImapAccess>(nullptr, account->settings.get(), m_plugins.get(), id);
    account->identities = std::make_unique<Composer::SenderIdentitiesModel>();
    for (const QString &address : addresses)
        account->identities->appendIdentity(Composer::ItemSenderIdentity(name, address, QString(), QString()));
    m_accounts.insert(id, account);
}

std::unique_ptr<ComposeIdentityMediator> ComposeIdentityMediatorTest::mediatorFor(const QString &accountId)
{
    QMap<QString, StubAccount *> accounts;
    for (auto it = m_accounts.cbegin(); it != m_accounts.cend(); ++it)
        accounts.insert(it.key(), it.value().get());
    auto directory = std::make_unique<StubDirectory>(accounts, &m_factories);
    ComposeAccountDirectory::Account initial;
    if (!directory->resolve(accountId, &initial))
        return {};
    return std::make_unique<ComposeIdentityMediator>(std::move(directory), accountId, initial);
}

void ComposeIdentityMediatorTest::startsWithTheGivenAccount()
{
    auto mediator = mediatorFor(QStringLiteral("work"));
    QVERIFY(mediator);
    QCOMPARE(mediator->accountId(), QStringLiteral("work"));
    QCOMPARE(mediator->accountSettings(), m_accounts[QStringLiteral("work")]->settings.get());
    QCOMPARE(mediator->imapAccess(), m_accounts[QStringLiteral("work")]->access.get());
    QCOMPARE(mediator->identities(), m_accounts[QStringLiteral("work")]->identities.get());
    QVERIFY(mediator->msaFactory());
    QVERIFY(mediator->sendsFrom(QStringLiteral("work")));
    QVERIFY(!mediator->sendsFrom(QStringLiteral("home")));
    QCOMPARE(mediator->accountName(QStringLiteral("home")), QStringLiteral("Home"));
    QVERIFY(mediator->sendingProblem().isEmpty());
}

void ComposeIdentityMediatorTest::switchesAccountsAndOwnsTheirOutgoingServer()
{
    auto mediator = mediatorFor(QStringLiteral("work"));
    QCOMPARE(m_factories, 1);

    Imap::Mailbox::Model *model = reinterpret_cast<Imap::Mailbox::Model *>(0x1);
    QVERIFY(mediator->switchTo(QStringLiteral("home"), &model));
    QVERIFY(!model);
    QCOMPARE(mediator->accountId(), QStringLiteral("home"));
    QCOMPARE(mediator->identities(), m_accounts[QStringLiteral("home")]->identities.get());
    QVERIFY(mediator->sendsFrom(QStringLiteral("home")));
    // The previous account's outgoing server is released
    QCOMPARE(m_factories, 1);

    mediator.reset();
    QCOMPARE(m_factories, 0);
}

void ComposeIdentityMediatorTest::unavailableAccountKeepsTheCurrentOne()
{
    auto mediator = mediatorFor(QStringLiteral("work"));
    MSA::MSAFactory *factory = mediator->msaFactory();

    QVERIFY(!mediator->switchTo(QStringLiteral("gone"), nullptr));
    QCOMPARE(mediator->accountId(), QStringLiteral("work"));
    QCOMPARE(mediator->msaFactory(), factory);
    QCOMPARE(m_factories, 1);
}

void ComposeIdentityMediatorTest::sendingProblemNamesTheMissingPiece()
{
    m_accounts[QStringLiteral("home")]->hasOutgoingServer = false;
    auto mediator = mediatorFor(QStringLiteral("home"));
    QVERIFY(!mediator->msaFactory());
    QVERIFY2(mediator->sendingProblem().startsWith(QLatin1String("Home has no outgoing mail server set up")),
             qPrintable(mediator->sendingProblem()));

    // A removed account takes its connection along
    m_accounts[QStringLiteral("home")]->access.reset();
    QVERIFY(!mediator->sendsFrom(QStringLiteral("home")));
    QVERIFY2(mediator->sendingProblem().startsWith(QLatin1String("The account this message was written from has been removed")),
             qPrintable(mediator->sendingProblem()));
}

void ComposeIdentityMediatorTest::senderProblem_data()
{
    QTest::addColumn<QString>("sender");
    QTest::addColumn<QString>("draftSender");
    QTest::addColumn<QString>("expected");

    QTest::newRow("own identity") << QStringLiteral("Work <ME@work.example>") << QString() << QString();
    QTest::newRow("another account's identity") << QStringLiteral("Home <me@home.example>") << QString()
                                                << QStringLiteral("me@home.example is an identity of Home, but this "
                                                                  "message is sent from Work.");
    QTest::newRow("unknown address") << QStringLiteral("someone@else.example") << QString() << QString();
    QTest::newRow("draft sender no longer an identity")
        << QStringLiteral("old@work.example") << QStringLiteral("old@work.example")
        << QStringLiteral("old@work.example, which this draft was saved with, is no longer an identity of Work.");
    QTest::newRow("draft sender changed by the user") << QStringLiteral("new@work.example")
                                                      << QStringLiteral("old@work.example") << QString();
    QTest::newRow("not an address") << QStringLiteral("not an address") << QString() << QString();
}

void ComposeIdentityMediatorTest::senderProblem()
{
    QFETCH(QString, sender);
    QFETCH(QString, draftSender);
    QFETCH(QString, expected);

    auto mediator = mediatorFor(QStringLiteral("work"));
    mediator->setDraftSender(draftSender);
    QCOMPARE(mediator->senderProblem(sender), expected);
}

void ComposeIdentityMediatorTest::warningsComeInOrder()
{
    m_accounts[QStringLiteral("work")]->hasOutgoingServer = false;
    auto mediator = mediatorFor(QStringLiteral("work"));
    mediator->reportMissingDraftAccount();
    mediator->setRefusal(QStringLiteral("Message too large"));

    const QStringList warnings = mediator->warnings(QStringLiteral("me@home.example"));
    QCOMPARE(warnings.size(), 4);
    QCOMPARE(warnings.at(0), QStringLiteral("The server refused this message: Message too large"));
    QCOMPARE(warnings.at(1), QStringLiteral("The account this draft was written from no longer exists, so it is sent from Work."));
    QVERIFY(warnings.at(2).startsWith(QLatin1String("Work has no outgoing mail server set up")));
    QVERIFY(warnings.at(3).startsWith(QLatin1String("me@home.example is an identity of Home")));

    // A refusal without a reason is still pointed out
    mediator->setRefusal(QString());
    QCOMPARE(mediator->warnings(QString()).constFirst(), QStringLiteral("The server refused this message: "));
    mediator->clearRefusal();
    QCOMPARE(mediator->warnings(QString()).size(), 2);
}

void ComposeIdentityMediatorTest::switchingForgetsTheMissingDraftAccount()
{
    auto mediator = mediatorFor(QStringLiteral("work"));
    mediator->reportMissingDraftAccount();
    QCOMPARE(mediator->warnings(QString()).size(), 1);
    QVERIFY(mediator->switchTo(QStringLiteral("home"), nullptr));
    QVERIFY(mediator->warnings(QString()).isEmpty());
}

void ComposeIdentityMediatorTest::loginAddressCountsAsOwn_data()
{
    QTest::addColumn<QString>("user");
    QTest::addColumn<QString>("expected");

    QTest::newRow("address") << QStringLiteral("login@work.example") << QStringLiteral("login@work.example");
    QTest::newRow("plain user name") << QStringLiteral("login") << QString();
}

void ComposeIdentityMediatorTest::loginAddressCountsAsOwn()
{
    QFETCH(QString, user);
    QFETCH(QString, expected);

    m_accounts[QStringLiteral("work")]->settings->setValue(Common::SettingsNames::imapUserKey, user);
    auto mediator = mediatorFor(QStringLiteral("work"));
    const QList<Imap::Message::MailAddress> own = mediator->ownLoginAddresses();
    if (expected.isEmpty()) {
        QVERIFY(own.isEmpty());
    } else {
        QCOMPARE(own.size(), 1);
        QCOMPARE(own.constFirst().mailbox + QLatin1Char('@') + own.constFirst().host, expected);
    }
}

void ComposeIdentityMediatorTest::noReplyModesWithoutAMessage()
{
    auto mediator = mediatorFor(QStringLiteral("work"));
    for (const Composer::ReplyMode mode : {Composer::REPLY_PRIVATE, Composer::REPLY_ALL_BUT_ME, Composer::REPLY_ALL,
                                           Composer::REPLY_LIST}) {
        QVERIFY(!mediator->offersReplyMode(mode, QModelIndex()));
        Composer::RecipientList recipients;
        QVERIFY(!mediator->replyRecipients(mode, QModelIndex(), recipients));
        QVERIFY(recipients.isEmpty());
    }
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
    ComposeIdentityMediatorTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_ComposeIdentityMediator.moc"
