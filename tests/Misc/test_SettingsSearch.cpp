/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QTest>

#include "UiUtils/SettingsSearch.h"

namespace SettingsSearch = UiUtils::SettingsSearch;

class SettingsSearchTest : public QObject
{
    Q_OBJECT
private slots:
    void fold_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("folded");
        QTest::newRow("case") << QStringLiteral("Mark as READ") << QStringLiteral("mark as read");
        QTest::newRow("accents") << QStringLiteral("Café, Ångström") << QStringLiteral("cafe angstrom");
        QTest::newRow("mnemonic") << QStringLiteral("&Save Settings") << QStringLiteral("save settings");
        QTest::newRow("mnemonic inside a word") << QStringLiteral("Se&arch") << QStringLiteral("search");
        QTest::newRow("literal ampersand") << QStringLiteral("Tom && Jerry") << QStringLiteral("tom jerry");
        QTest::newRow("punctuation") << QStringLiteral("Vim-like keys…") << QStringLiteral("vim like keys");
        QTest::newRow("quotes and colon") << QStringLiteral("“Search in:”") << QStringLiteral("search in");
        QTest::newRow("spaces") << QStringLiteral("  two \t\n words ") << QStringLiteral("two words");
        QTest::newRow("numbers") << QStringLiteral("Wait 1000 ms") << QStringLiteral("wait 1000 ms");
        QTest::newRow("ligature") << QStringLiteral("\uFB01le") << QStringLiteral("file");
        QTest::newRow("empty") << QString() << QString();
        QTest::newRow("only punctuation") << QStringLiteral("— & …") << QString();
    }

    void fold()
    {
        QFETCH(QString, text);
        QFETCH(QString, folded);
        QCOMPARE(SettingsSearch::fold(text), folded);
    }

    void keywordsDropRepeatsAndEmptyTexts()
    {
        const QString keywords = SettingsSearch::keywords({QStringLiteral("Reading"), QString(),
            QStringLiteral("&Reading"), QStringLiteral("…"), QStringLiteral("Show plain text")});
        QCOMPARE(keywords, QStringLiteral("reading\nshow plain text"));
    }

    void matches_data()
    {
        QTest::addColumn<QString>("query");
        QTest::addColumn<bool>("matches");
        QTest::newRow("empty") << QString() << true;
        QTest::newRow("only spaces") << QStringLiteral("   ") << true;
        QTest::newRow("part of a word") << QStringLiteral("unrea") << true;
        QTest::newRow("other case") << QStringLiteral("VIM") << true;
        QTest::newRow("accented query") << QStringLiteral("vím") << true;
        QTest::newRow("accent in the label") << QStringLiteral("cafe") << true;
        QTest::newRow("words in any order") << QStringLiteral("keys vim") << true;
        QTest::newRow("words of different options") << QStringLiteral("vim unread") << true;
        QTest::newRow("punctuated query") << QStringLiteral("vim-style") << true;
        QTest::newRow("one word missing") << QStringLiteral("vim calendar") << false;
        QTest::newRow("no word") << QStringLiteral("calendar") << false;
        QTest::newRow("across two options") << QStringLiteral("keysshow") << false;
    }

    void matches()
    {
        QFETCH(QString, query);
        QFETCH(bool, matches);
        const QString keywords = SettingsSearch::keywords({QStringLiteral("Use Vim-style keys"),
            QStringLiteral("Show the unread count"), QStringLiteral("Café mode")});
        QCOMPARE(SettingsSearch::matches(keywords, query), matches);
    }
};

QTEST_GUILESS_MAIN(SettingsSearchTest)
#include "test_SettingsSearch.moc"
