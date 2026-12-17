/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QCommandLineParser>
#include <QDir>
#include <QSet>
#include <QTest>

#include "UiUtils/CommandLine.h"

using UiUtils::CommandLine::Request;

/** @short What each command-line option asks the application to do */
class CommandLineTest : public QObject
{
    Q_OBJECT

private:
    static Request parse(const QStringList &arguments, const QDir &directory = QDir(QStringLiteral("/home/user/work")))
    {
        QCommandLineParser parser;
        UiUtils::CommandLine::setUp(parser);
        const bool parsed = parser.parse(QStringList{QStringLiteral("plasma-impresario")} + arguments);
        if (!parsed) {
            Request request;
            request.error = parser.errorText();
            return request;
        }
        return UiUtils::CommandLine::read(parser, directory);
    }

private slots:
    void everyOptionHasALongName()
    {
        QStringList names;
        const auto options = UiUtils::CommandLine::options();
        for (const QCommandLineOption &option : options) {
            const QStringList optionNames = option.names();
            QVERIFY2(std::any_of(
                         optionNames.cbegin(), optionNames.cend(), [](const QString &name) { return name.size() > 1; }),
                qPrintable(optionNames.join(u',')));
            QVERIFY2(!option.description().isEmpty(), qPrintable(optionNames.join(u',')));
            names << optionNames;
        }
        QCOMPARE(QSet<QString>(names.cbegin(), names.cend()).size(), names.size());
    }

    void noArgumentsShowTheMainWindow()
    {
        const Request request = parse({});
        QVERIFY(request.error.isEmpty());
        QVERIFY(request.showMainWindow);
        QVERIFY(!request.showComposeWindow);
        QVERIFY(!request.showAddressbookWindow);
        QVERIFY(!request.showVersion);
        QVERIFY(!request.startInBackground);
        QVERIFY(request.profileName.isEmpty());
    }

    void version()
    {
        QVERIFY(parse({QStringLiteral("--version")}).showVersion);
        QVERIFY(parse({QStringLiteral("-v")}).showVersion);
        // Asking for the version wins over a bad argument
        const Request request = parse({QStringLiteral("--version"), QStringLiteral("nonsense")});
        QVERIFY(request.showVersion);
    }

    void windowsOnly_data()
    {
        QTest::addColumn<QStringList>("arguments");
        QTest::addColumn<bool>("mainWindow");
        QTest::addColumn<bool>("compose");
        QTest::addColumn<bool>("addressbook");
        QTest::newRow("--mainwindow") << QStringList{QStringLiteral("--mainwindow")} << true << false << false;
        QTest::newRow("-m") << QStringList{QStringLiteral("-m")} << true << false << false;
        QTest::newRow("--compose") << QStringList{QStringLiteral("--compose")} << false << true << false;
        QTest::newRow("-c") << QStringList{QStringLiteral("-c")} << false << true << false;
        QTest::newRow("--addressbook") << QStringList{QStringLiteral("--addressbook")} << false << false << true;
        QTest::newRow("-a") << QStringList{QStringLiteral("-a")} << false << false << true;
        QTest::newRow("compose with window")
            << QStringList{QStringLiteral("-c"), QStringLiteral("-m")} << true << true << false;
    }

    void windowsOnly()
    {
        QFETCH(QStringList, arguments);
        QFETCH(bool, mainWindow);
        QFETCH(bool, compose);
        QFETCH(bool, addressbook);
        const Request request = parse(arguments);
        QVERIFY(request.error.isEmpty());
        QCOMPARE(request.showMainWindow, mainWindow);
        QCOMPARE(request.showComposeWindow, compose);
        QCOMPARE(request.showAddressbookWindow, addressbook);
    }

    void profile()
    {
        QCOMPARE(parse({QStringLiteral("--profile"), QStringLiteral("work")}).profileName, QStringLiteral("work"));
        QCOMPARE(parse({QStringLiteral("-p"), QStringLiteral("home")}).profileName, QStringLiteral("home"));
        QVERIFY(parse({QStringLiteral("--profile")}).error.contains(QLatin1String("profile")));
    }

    void mailtoComposes()
    {
        const QString url = QStringLiteral("mailto:someone@example.org?subject=Hi");
        const Request request = parse({url});
        QVERIFY(request.error.isEmpty());
        QCOMPARE(request.mailtoUrl, url);
        QVERIFY(request.showComposeWindow);
        QVERIFY(!request.showMainWindow);
    }

    void messageIds()
    {
        Request request = parse({QStringLiteral("--message-id"), QStringLiteral("<a@example.org>")});
        QCOMPARE(request.messageId, QStringLiteral("<a@example.org>"));
        QVERIFY(!request.showMainWindow);

        request = parse({QStringLiteral("MID:a@example.org")});
        QVERIFY(request.error.isEmpty());
        QCOMPARE(request.messageId, QStringLiteral("MID:a@example.org"));
        QVERIFY(!request.showMainWindow);

        // A mid: URL does not replace an explicit Message-ID
        request = parse(
            {QStringLiteral("--message-id"), QStringLiteral("<a@example.org>"), QStringLiteral("mid:b@example.org")});
        QVERIFY(!request.error.isEmpty());
    }

    void attachmentsAreAbsolute()
    {
        const QDir directory(QStringLiteral("/home/user/work"));
        const Request request = parse(
            {QStringLiteral("--attach"), QStringLiteral("report.pdf"), QStringLiteral("--attach"),
                QStringLiteral("/tmp/photo.jpg"), QStringLiteral("--attach"), QStringLiteral("file:///tmp/a%20b.txt"),
                QStringLiteral("--attach"), QStringLiteral("https://example.org/f.txt")},
            directory);
        QVERIFY(request.error.isEmpty());
        QCOMPARE(request.attachments,
            (QStringList{QStringLiteral("/home/user/work/report.pdf"), QStringLiteral("/tmp/photo.jpg"),
                QStringLiteral("file:///tmp/a%20b.txt"), QStringLiteral("https://example.org/f.txt")}));
        QVERIFY(request.showComposeWindow);
        QVERIFY(!request.showMainWindow);
    }

    void nextcloudShare()
    {
        const QString link = QStringLiteral("https://cloud.example.org/s/abc");
        const Request request = parse({QStringLiteral("--nextcloud-share"), link});
        QCOMPARE(request.nextcloudShare, link);
        QVERIFY(!request.showMainWindow);
        QVERIFY(!request.showComposeWindow);
    }

    void background()
    {
        Request request = parse({QStringLiteral("--background")});
        QVERIFY(request.startInBackground);
        QVERIFY(!request.showMainWindow);
        request = parse({QStringLiteral("--background"), QStringLiteral("--mainwindow")});
        QVERIFY(request.startInBackground);
        QVERIFY(request.showMainWindow);
    }

    void startupSwitches()
    {
        Request request = parse({QStringLiteral("--log-to-disk")});
        QVERIFY(request.logToDisk);
        QVERIFY(request.showMainWindow);
        QVERIFY(parse({QStringLiteral("-l")}).logToDisk);
        request = parse({QStringLiteral("--reset-appearance"), QStringLiteral("--no-workspace-appearance")});
        QVERIFY(request.resetAppearance);
        QVERIFY(request.noWorkspaceAppearance);
        QVERIFY(request.showMainWindow);
        request = parse({});
        QVERIFY(!request.logToDisk);
        QVERIFY(!request.resetAppearance);
        QVERIFY(!request.noWorkspaceAppearance);
    }

    void badArguments()
    {
        QCOMPARE(parse({QStringLiteral("https://example.org")}).error,
            QStringLiteral("Unexpected argument 'https://example.org'."));
        QCOMPARE(parse({QStringLiteral("mailto:a@example.org"), QStringLiteral("mailto:b@example.org")}).error,
            QStringLiteral("Unexpected arguments."));
        QVERIFY(!parse({QStringLiteral("--no-such-option")}).error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(CommandLineTest)

#include "test_CommandLine.moc"
