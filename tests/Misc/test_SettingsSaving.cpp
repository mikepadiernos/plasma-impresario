/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <KConfig>
#include <KConfigGroup>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include "UiUtils/SettingsSaving.h"

using namespace UiUtils::SettingsSaving;

class SettingsSavingTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    QString path(const QString &name) const
    {
        return m_dir.filePath(name);
    }

    void writeFile(const QString &name, const QString &text)
    {
        QFile file(path(name));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write(text.toUtf8());
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
    }

    void missingFileInWritableFolderCanBeSaved()
    {
        QCOMPARE(probe(path(QStringLiteral("plasma-impresariorc"))), Failure::None);
    }

    void folderWithTheNameOfTheFileIsReported()
    {
        QVERIFY(QDir(m_dir.path()).mkdir(QStringLiteral("settings")));
        QCOMPARE(probe(path(QStringLiteral("settings"))), Failure::IsFolder);
    }

    void fileOnTheWayToTheFolderIsReported()
    {
        writeFile(QStringLiteral("blocker"), QStringLiteral("[General]\n"));
        QCOMPARE(probe(path(QStringLiteral("blocker/sub/settings.conf"))), Failure::NoFolder);
    }

    void readOnlyFileIsReported()
    {
        writeFile(QStringLiteral("locked.conf"), QStringLiteral("[General]\n"));
        const QString file = path(QStringLiteral("locked.conf"));
        QVERIFY(QFile::setPermissions(file, QFileDevice::ReadOwner | QFileDevice::ReadUser));
        // A process with the rights of root writes read-only files, so the check cannot fail there
        if (QFileInfo(file).isWritable())
            QSKIP("the file is writable for this user, so it cannot be read-only");
        QCOMPARE(probe(file), Failure::NotWritable);
        QVERIFY(QFile::setPermissions(
            file, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser));
    }

    void settingsStatusMapsToFailures()
    {
        const QString file = path(QStringLiteral("status.conf"));
        QCOMPARE(failure(QSettings::NoError, file), Failure::None);
        QCOMPARE(failure(QSettings::FormatError, file), Failure::Unreadable);
        // An access error only counts while the file system still shows a reason
        QCOMPARE(failure(QSettings::AccessError, file), Failure::None);
        QVERIFY(QDir(m_dir.path()).mkdir(QStringLiteral("status.conf.d")));
        QCOMPARE(failure(QSettings::AccessError, path(QStringLiteral("status.conf.d"))), Failure::IsFolder);
    }

    void failedKConfigSyncNamesTheReason()
    {
        QCOMPARE(failure(true, path(QStringLiteral("ok.conf"))), Failure::None);
        // Nothing visible stops a write, so the failure is reported as unknown
        QCOMPARE(failure(false, path(QStringLiteral("ok.conf"))), Failure::Unknown);
        QCOMPARE(failure(false, path(QStringLiteral("blocker/sub/x.conf"))), Failure::NoFolder);
    }

    void messageNamesTheFileAndIsEmptyWithoutFailure()
    {
        QVERIFY(message(Failure::None, path(QStringLiteral("x"))).isEmpty());
        const QList<Failure> failures = {Failure::NotWritable, Failure::FolderNotWritable, Failure::IsFolder,
            Failure::NoFolder, Failure::Unreadable, Failure::Unknown};
        for (const Failure reason : failures) {
            const QString text = message(reason, path(QStringLiteral("plasma-impresariorc")));
            QVERIFY2(!text.isEmpty(), qPrintable(QString::number(static_cast<int>(reason))));
            QVERIFY(text.contains(QDir::toNativeSeparators(path(QStringLiteral("plasma-impresariorc")))));
        }
    }

    void snapshotReadsGroupsAndKeys()
    {
        writeFile(
            QStringLiteral("app.conf"), QStringLiteral("[General]\nLanguage=de\n\n[Notifications][Quiet]\nHours=22\n"));
        const std::optional<Snapshot> entries = snapshot(path(QStringLiteral("app.conf")));
        QVERIFY(entries.has_value());
        QCOMPARE(entries->size(), 2);
    }

    void snapshotOfMissingFileIsEmptyAndOfFolderIsUnreadable()
    {
        const std::optional<Snapshot> missing = snapshot(path(QStringLiteral("absent.conf")));
        QVERIFY(missing.has_value());
        QVERIFY(missing->isEmpty());
        QVERIFY(QDir(m_dir.path()).mkdir(QStringLiteral("folder.conf")));
        QVERIFY(!snapshot(path(QStringLiteral("folder.conf"))).has_value());
    }

    void externalChangeIsReportedButOwnWriteIsNot()
    {
        const QString name = QStringLiteral("watch.conf");
        writeFile(name, QStringLiteral("[General]\nLanguage=de\nTheme=dark\n"));
        const Snapshot before = snapshot(path(name)).value();
        // The dialog holds the file as it was when it opened
        KConfig current(path(name), KConfig::SimpleConfig);

        // This process saves Theme, which it holds too; then another program changes Language
        current.group(QStringLiteral("General")).writeEntry("Theme", QStringLiteral("light"));
        current.sync();
        writeFile(name, QStringLiteral("[General]\nLanguage=fr\nTheme=light\n"));
        const Snapshot now = snapshot(path(name)).value();

        QCOMPARE(externalChanges(before, now, current), QStringList{QStringLiteral("General/Language")});
    }

    void ownWriteIsNotAnExternalChange()
    {
        const QString name = QStringLiteral("own.conf");
        writeFile(name, QStringLiteral("[General]\nTheme=dark\n"));
        const Snapshot before = snapshot(path(name)).value();
        KConfig current(path(name), KConfig::SimpleConfig);

        current.group(QStringLiteral("General")).writeEntry("Theme", QStringLiteral("light"));
        current.sync();
        const Snapshot now = snapshot(path(name)).value();

        QVERIFY(externalChanges(before, now, current).isEmpty());
    }

    void nestedGroupsAreNamedByTheirPath()
    {
        const QString name = QStringLiteral("nested.conf");
        writeFile(name, QStringLiteral("[Notifications][Quiet]\nHours=22\n"));
        const Snapshot before = snapshot(path(name)).value();
        KConfig current(path(name), KConfig::SimpleConfig);

        writeFile(name, QStringLiteral("[Notifications][Quiet]\nHours=7\n"));
        const Snapshot now = snapshot(path(name)).value();

        QCOMPARE(externalChanges(before, now, current), QStringList{QStringLiteral("Notifications/Quiet/Hours")});
    }
};

QTEST_GUILESS_MAIN(SettingsSavingTest)

#include "test_SettingsSaving.moc"
