/* Copyright (C) 2026 Plasma Impresario contributors

   This file is part of the Plasma Impresario project.

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License as
   published by the Free Software Foundation; either version 2 of
   the License or (at your option) version 3 or any later version
   accepted by the membership of KDE e.V. (or its successor approved
   by the membership of KDE e.V.), which shall act as a proxy
   defined in Section 14 of version 3 of the license.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/* Exchanges theme profiles and keymaps with Plasma Opus's own reader and
 * writer, built from its sources by tools/interop/plasma-opus. The path of that
 * tool is read from PLASMA_OPUS_INTEROP; without it every test is skipped. */

#include <QColor>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

#include "UiUtils/Keymap.h"
#include "UiUtils/Theme.h"
#include "UiUtils/ThemeProfiles.h"

using namespace UiUtils;

class PlasmaOpusInteropTest : public QObject
{
    Q_OBJECT

private:
    QString m_tool;
    QTemporaryDir m_dir;

    QString path(const QString &name) const
    {
        return m_dir.filePath(name);
    }

    /** Runs the Plasma Opus tool and returns what it printed */
    QJsonObject opus(const QStringList &arguments)
    {
        QProcess process;
        process.start(m_tool, arguments);
        if (!process.waitForFinished(30000))
            return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), QStringLiteral("timed out")}};
        return QJsonDocument::fromJson(process.readAllStandardOutput()).object();
    }

    static void write(const QString &file, const QByteArray &data)
    {
        QFile out(file);
        QVERIFY(out.open(QIODevice::WriteOnly | QIODevice::Truncate));
        out.write(data);
    }

    static QJsonObject appearanceOf(const QByteArray &json)
    {
        return QJsonDocument::fromJson(json).object().value(QStringLiteral("appearance")).toObject();
    }

    /** A profile with a non-default value in every shared option where one is easy to name */
    static ThemeProfiles::Profile changedProfile()
    {
        Theme::Values values = Theme::defaults();
        for (const QString &entry : Theme::entries()) {
            if (!Theme::profileEntries().contains(entry))
                values.remove(entry);
        }
        values.insert(QStringLiteral("CornerRadius"), QStringLiteral("Large"));
        values.insert(QStringLiteral("Dividers"), QStringLiteral("Thin"));
        values.insert(QStringLiteral("PaneTint"), QStringLiteral("ActivePane"));
        values.insert(QStringLiteral("PaneTintColor"), QColor(Qt::red));
        values.insert(QStringLiteral("PaneTintStrength"), 25);
        values.insert(QStringLiteral("WindowOpacity"), 90);
        values.insert(QStringLiteral("StripeRows"), true);
        values.insert(QStringLiteral("MessageListFont"), QStringLiteral("Noto Sans,10,-1,5,400,0,0,0,0,0"));
        values.insert(QStringLiteral("SpacingScale"), 110);
        values.insert(QStringLiteral("HoverHighlight"), false);
        return ThemeProfiles::fromValues(QStringLiteral("Shared"), values);
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        m_tool = qEnvironmentVariable("PLASMA_OPUS_INTEROP");
        if (m_tool.isEmpty())
            QSKIP("PLASMA_OPUS_INTEROP is not set; build tools/interop/plasma-opus to run these checks");
        QVERIFY2(QFileInfo(m_tool).isExecutable(), qPrintable(m_tool));
        QVERIFY(m_dir.isValid());
    }

    /** Every option written for Plasma Opus is one it knows, with a value it accepts unchanged */
    void themeWrittenForOpusIsReadByOpus()
    {
        const ThemeProfiles::Profile profile = changedProfile();
        const QString file = path(QStringLiteral("to-opus.theme.json"));
        QCOMPARE(ThemeProfiles::exportFile(profile, file, ThemeProfiles::Target::Opus), QString());
        QFile in(file);
        QVERIFY(in.open(QIODevice::ReadOnly));
        const QJsonObject written = appearanceOf(in.readAll());

        const QJsonObject read = opus({QStringLiteral("theme-read"), file});
        QVERIFY2(read.value(QStringLiteral("ok")).toBool(), qPrintable(read.value(QStringLiteral("error")).toString()));
        QCOMPARE(read.value(QStringLiteral("warnings")).toArray(), QJsonArray());
        QCOMPARE(read.value(QStringLiteral("name")).toString(), QStringLiteral("Shared"));
        const QJsonObject values = read.value(QStringLiteral("values")).toObject();
        for (auto it = written.constBegin(); it != written.constEnd(); ++it)
            QVERIFY2(values.value(it.key()) == it.value(), qPrintable(it.key()));
        QCOMPARE(
            values.value(QStringLiteral("FileListFont")).toString(), QStringLiteral("Noto Sans,10,-1,5,400,0,0,0,0,0"));
        QCOMPARE(values.value(QStringLiteral("StripeDetailsRows")).toBool(), true);
    }

    /** A profile goes to Plasma Opus, is exported again there and comes back unchanged */
    void themeRoundTripThroughOpus()
    {
        const ThemeProfiles::Profile profile = changedProfile();
        const QString out = path(QStringLiteral("round.theme.json"));
        const QString back = path(QStringLiteral("back.theme.json"));
        QCOMPARE(ThemeProfiles::exportFile(profile, out, ThemeProfiles::Target::Opus), QString());
        const QJsonObject rewritten = opus({QStringLiteral("theme-rewrite"), out, back});
        QVERIFY2(rewritten.value(QStringLiteral("ok")).toBool(),
            qPrintable(rewritten.value(QStringLiteral("error")).toString()));

        const ThemeProfiles::ParseResult parsed = ThemeProfiles::importFile(back);
        QVERIFY2(parsed.profile, qPrintable(parsed.error));
        QVERIFY(parsed.fromOpus);
        QCOMPARE(parsed.profile->name, profile.name);
        // Plasma Opus writes every option it has, and every one of them is known here
        QCOMPARE(parsed.warnings, QStringList());
        // Each shared option keeps its value; mail-only options fall back to their defaults
        const QJsonObject sent = appearanceOf(ThemeProfiles::toJson(profile, ThemeProfiles::Target::Opus));
        const QJsonObject received = appearanceOf(ThemeProfiles::toJson(*parsed.profile, ThemeProfiles::Target::Opus));
        QCOMPARE(received, sent);
        QCOMPARE(parsed.profile->values.value(QStringLiteral("MessageListFont")),
            profile.values.value(QStringLiteral("MessageListFont")));
        QCOMPARE(parsed.profile->values.value(QStringLiteral("StripeRows")).toBool(), true);
    }

    /** Plasma Opus's defaults, as it exports them, are read unchanged; options only Plasma Opus has are skipped and
     * named */
    void opusDefaultsAreRead()
    {
        const QString file = path(QStringLiteral("opus-defaults.theme.json"));
        const QJsonObject written = opus({QStringLiteral("theme-defaults"), file});
        QVERIFY2(written.value(QStringLiteral("ok")).toBool(),
            qPrintable(written.value(QStringLiteral("error")).toString()));
        const QJsonObject opusValues = written.value(QStringLiteral("values")).toObject();

        const ThemeProfiles::ParseResult parsed = ThemeProfiles::importFile(file);
        QVERIFY2(parsed.profile, qPrintable(parsed.error));
        QVERIFY(parsed.fromOpus);
        const QJsonObject shared = appearanceOf(ThemeProfiles::toJson(*parsed.profile, ThemeProfiles::Target::Opus));
        QStringList skipped;
        for (auto it = opusValues.constBegin(); it != opusValues.constEnd(); ++it) {
            if (shared.contains(it.key()))
                QVERIFY2(shared.value(it.key()) == it.value(), qPrintable(it.key()));
            else
                skipped << it.key();
        }
        // Options only Plasma Opus has, none as of its M32, are skipped with one warning each
        QCOMPARE(parsed.warnings.size(), skipped.size());
        for (const QString &entry : std::as_const(skipped)) {
            QVERIFY2(std::any_of(parsed.warnings.cbegin(), parsed.warnings.cend(),
                         [&entry](const QString &warning) { return warning.contains(entry); }),
                qPrintable(entry));
        }
    }

    /** Both applications default the options they share in the same way, but for one documented exception */
    void sharedDefaultsMatch()
    {
        const QString file = path(QStringLiteral("opus-defaults-2.theme.json"));
        const QJsonObject opusDefaults
            = opus({QStringLiteral("theme-defaults"), file}).value(QStringLiteral("values")).toObject();
        const QJsonObject ours = appearanceOf(ThemeProfiles::toJson(
            ThemeProfiles::fromValues(QStringLiteral("Defaults"), Theme::defaults()), ThemeProfiles::Target::Opus));
        QVERIFY(!ours.isEmpty());
        QStringList differing;
        for (auto it = ours.constBegin(); it != ours.constEnd(); ++it) {
            QVERIFY2(opusDefaults.contains(it.key()), qPrintable(it.key()));
            if (opusDefaults.value(it.key()) != it.value())
                differing << it.key();
        }
        // The one documented exception: striped message lists are on by default, striped Details views are not
        QCOMPARE(differing, QStringList{QStringLiteral("StripeDetailsRows")});
    }

    /** Invalid, unknown and missing options are treated alike by both applications */
    void validationAgrees_data()
    {
        QTest::addColumn<QByteArray>("json");
        QTest::addColumn<bool>("accepted");
        QTest::addColumn<int>("warnings");
        const auto opusFile = [](const QByteArray &appearance, int version = 1) {
            return QByteArray(R"({"format":"plasma-opus-theme","version":)") + QByteArray::number(version)
                + R"(,"name":"Check","appearance":)" + appearance + "}";
        };
        QTest::newRow("empty, defaults") << opusFile("{}") << true << 0;
        QTest::newRow("unknown option") << opusFile(R"({"NoSuchOption":1})") << true << 1;
        QTest::newRow("opacity too low") << opusFile(R"({"WindowOpacity":5})") << false << 0;
        QTest::newRow("wrong type") << opusFile(R"({"BackgroundBlur":"yes"})") << false << 0;
        QTest::newRow("unknown choice") << opusFile(R"({"Dividers":"Plaid"})") << false << 0;
        QTest::newRow("bad colour") << opusFile(R"({"PaneTintColor":"red-ish"})") << false << 0;
        QTest::newRow("stylesheet import") << opusFile(R"({"CustomStyleSheet":"@import x;"})") << false << 0;
        QTest::newRow("newer version") << opusFile("{}", 2) << false << 0;
        QTest::newRow("no appearance") << QByteArray(R"({"format":"plasma-opus-theme","version":1,"name":"x"})")
                                       << false << 0;
        QTest::newRow("too large") << QByteArray(ThemeProfiles::MaximumFileSize + 1, ' ') << false << 0;
    }

    void validationAgrees()
    {
        QFETCH(QByteArray, json);
        QFETCH(bool, accepted);
        QFETCH(int, warnings);
        const QString file = path(QStringLiteral("check.theme.json"));
        write(file, json);
        const ThemeProfiles::ParseResult ours = ThemeProfiles::importFile(file);
        const QJsonObject theirs = opus({QStringLiteral("theme-read"), file});
        QCOMPARE(ours.profile.has_value(), accepted);
        QCOMPARE(theirs.value(QStringLiteral("ok")).toBool(), accepted);
        if (accepted) {
            QCOMPARE(ours.warnings.size(), warnings);
            QCOMPARE(theirs.value(QStringLiteral("warnings")).toArray().size(), warnings);
        } else {
            QVERIFY(!ours.error.isEmpty());
            QVERIFY(!theirs.value(QStringLiteral("error")).toString().isEmpty());
        }
    }

    /** The keyboard settings written for Plasma Opus are read there unchanged and come back the same */
    void keymapRoundTripThroughOpus()
    {
        Keymap::Profile profile;
        profile.vimMode = true;
        profile.hints = false;
        profile.hintDelay = 750;
        profile.timeout = 1500;
        const QString out = path(QStringLiteral("to-opus.keymap.json"));
        const QString back = path(QStringLiteral("back.keymap.json"));
        write(out, Keymap::toOpusJson(profile, QDateTime::currentDateTimeUtc()));

        const QJsonObject read = opus({QStringLiteral("keymap-rewrite"), out, back});
        QVERIFY2(read.value(QStringLiteral("ok")).toBool(), qPrintable(read.value(QStringLiteral("error")).toString()));
        QCOMPARE(read.value(QStringLiteral("warnings")).toArray(), QJsonArray());
        const QJsonObject settings = read.value(QStringLiteral("settings")).toObject();
        QCOMPARE(settings.value(QStringLiteral("VimNavigation")).toBool(), true);
        QCOMPARE(settings.value(QStringLiteral("ShortcutHints")).toBool(), false);
        QCOMPARE(settings.value(QStringLiteral("ShortcutHintDelay")).toInt(), 750);
        QCOMPARE(settings.value(QStringLiteral("KeySequenceTimeout")).toInt(), 1500);

        QFile in(back);
        QVERIFY(in.open(QIODevice::ReadOnly));
        const Keymap::ParseResult parsed = Keymap::fromJson(in.readAll());
        QVERIFY2(parsed.profile, qPrintable(parsed.error));
        QCOMPARE(parsed.format, Keymap::Format::PlasmaOpus);
        QCOMPARE(parsed.profile->vimMode, profile.vimMode);
        QCOMPARE(parsed.profile->hints, profile.hints);
        QCOMPARE(parsed.profile->hintDelay, profile.hintDelay);
        QCOMPARE(parsed.profile->timeout, profile.timeout);
        QCOMPARE(parsed.adjusted, QList<Keymap::Change>());
    }

    /** Plasma Opus's window actions and a timeout that waits for Escape, as Plasma Opus writes them */
    void opusKeymapIsRead()
    {
        const QString in = path(QStringLiteral("opus-in.keymap.json"));
        const QString out = path(QStringLiteral("opus-out.keymap.json"));
        write(in, R"({"format":"plasma-opus-keymap","version":1,"application":"opus-file-manager",
                      "actions":{"open_gallery":["F9","Ctrl+K, G"]},
                      "settings":{"VimNavigation":true,"KeySequenceTimeout":0}})");
        const QJsonObject read = opus({QStringLiteral("keymap-rewrite"), in, out});
        QVERIFY2(read.value(QStringLiteral("ok")).toBool(), qPrintable(read.value(QStringLiteral("error")).toString()));

        QFile file(out);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const Keymap::ParseResult parsed = Keymap::fromJson(file.readAll());
        QVERIFY2(parsed.profile, qPrintable(parsed.error));
        QVERIFY(parsed.profile->vimMode);
        QCOMPARE(parsed.ignored, QStringList{QStringLiteral("open_gallery")});
        QCOMPARE(parsed.profile->timeout, Keymap::MaximumTimeout);
        QCOMPARE(parsed.adjusted.size(), 1);
    }

    /** Plasma Impresario's own keymap format is for this application; Plasma Opus refuses it rather than guessing */
    void ownKeymapFormatIsRefusedByOpus()
    {
        const QString file = path(QStringLiteral("own.keymap.json"));
        write(file, Keymap::toJson(Keymap::Profile()));
        const QJsonObject read = opus({QStringLiteral("keymap-read"), file});
        QVERIFY(!read.value(QStringLiteral("ok")).toBool());
        QVERIFY(!read.value(QStringLiteral("error")).toString().isEmpty());
    }
};

QTEST_GUILESS_MAIN(PlasmaOpusInteropTest)
#include "test_PlasmaOpusInterop.moc"
