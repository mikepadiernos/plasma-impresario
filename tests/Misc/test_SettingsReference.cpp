/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <KConfig>
#include <QColor>
#include <QFile>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include "UiUtils/BackgroundRunning.h"
#include "UiUtils/DesktopFeedback.h"
#include "UiUtils/MailSafetySettings.h"
#include "UiUtils/MailStatus.h"
#include "UiUtils/NewMailSettings.h"
#include "UiUtils/PlasmaSearch.h"
#include "UiUtils/SettingsSchema.h"
#include "UiUtils/SettingsStore.h"
#include "UiUtils/Theme.h"

using namespace UiUtils;
using SettingsSchema::Definition;

namespace {

struct Row {
    QString scope;
    QString stored;
    QString defaultValue;
    QString applies;
    QString effect;
};

/** Rows of docs/settings.md whose second cell is a schema key, by key */
QHash<QString, Row> referenceRows(QStringList *duplicates)
{
    QFile file(QStringLiteral(IMPRESARIO_SOURCE_DIR "/docs/settings.md"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    static const QRegularExpression keyCell(QStringLiteral("^`([A-Za-z]+/[A-Za-z]+)`$"));
    QHash<QString, Row> rows;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (!line.startsWith(QLatin1Char('|')))
            continue;
        QStringList cells = line.split(QLatin1Char('|'));
        // The text before the first bar and after the last one
        cells = cells.mid(1, cells.size() - 2);
        if (cells.size() != 7)
            continue;
        for (QString &cell : cells)
            cell = cell.trimmed();
        const auto match = keyCell.match(cells.at(1));
        if (!match.hasMatch())
            continue;
        const QString key = match.captured(1);
        if (rows.contains(key))
            duplicates->append(key);
        QString defaultValue = cells.at(4);
        if (defaultValue.size() >= 2 && defaultValue.startsWith(QLatin1Char('`'))
            && defaultValue.endsWith(QLatin1Char('`')))
            defaultValue = defaultValue.mid(1, defaultValue.size() - 2);
        rows.insert(key, Row{cells.at(2), cells.at(3), defaultValue, cells.at(5), cells.at(6)});
    }
    return rows;
}

/** A default as the reference writes it: strings quoted, lists in brackets, colours by name */
QString written(const QVariant &value)
{
    switch (value.typeId()) {
    case QMetaType::Bool:
        return value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
    case QMetaType::Int:
        return QString::number(value.toInt());
    case QMetaType::QString:
        return QLatin1Char('"') + value.toString() + QLatin1Char('"');
    case QMetaType::QStringList: {
        QStringList items;
        for (const QString &item : value.toStringList())
            items << QLatin1Char('"') + item + QLatin1Char('"');
        return QLatin1Char('[') + items.join(QStringLiteral(", ")) + QLatin1Char(']');
    }
    case QMetaType::QColor:
        return value.value<QColor>().name();
    default:
        break;
    }
    return QStringLiteral("<unsupported %1>").arg(QString::fromLatin1(value.typeName()));
}

QString scopeText(SettingsSchema::Scopes scopes)
{
    if (scopes.testFlag(SettingsSchema::Scope::Folder))
        return QStringLiteral("Application, account, folder");
    if (scopes.testFlag(SettingsSchema::Scope::Account))
        return QStringLiteral("Application, account");
    return QStringLiteral("Application");
}

QString appliesText(SettingsSchema::ApplyMode mode)
{
    return mode == SettingsSchema::ApplyMode::Instant ? QStringLiteral("Immediately") : QStringLiteral("On Save");
}

QString effectText(SettingsSchema::Activation activation)
{
    switch (activation) {
    case SettingsSchema::Activation::Restart:
        return QStringLiteral("Restart");
    case SettingsSchema::Activation::Reconnect:
        return QStringLiteral("Reconnect");
    case SettingsSchema::Activation::None:
        break;
    }
    return QStringLiteral("At once");
}

}

class SettingsReferenceTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_directory.isValid());
    }

    void everySchemaSettingIsDescribed()
    {
        QStringList duplicates;
        const QHash<QString, Row> rows = referenceRows(&duplicates);
        QVERIFY2(!rows.isEmpty(), "docs/settings.md could not be read");
        QVERIFY2(duplicates.isEmpty(), qPrintable(duplicates.join(QStringLiteral(", "))));
        for (const Definition &def : SettingsSchema::definitions()) {
            QVERIFY2(rows.contains(def.key), qPrintable(def.key + QStringLiteral(" is missing from docs/settings.md")));
            const Row &row = rows.value(def.key);
            QCOMPARE(row.defaultValue, written(def.defaultValue));
            QCOMPARE(row.scope, scopeText(def.scopes));
            QCOMPARE(row.applies, appliesText(def.applyMode));
            QCOMPARE(row.effect, effectText(def.activation));
            if (def.legacyKey.isEmpty())
                QCOMPARE(row.stored, QStringLiteral("KConfig"));
            else
                QCOMPARE(row.stored, QStringLiteral("Profile `%1`").arg(def.legacyKey));
        }
    }

    void everyThemeOptionIsDescribed()
    {
        QStringList duplicates;
        const QHash<QString, Row> rows = referenceRows(&duplicates);
        for (const Theme::Option &option : Theme::options()) {
            const QString key = QLatin1String(Theme::Group) + QLatin1Char('/') + option.entry;
            QVERIFY2(rows.contains(key), qPrintable(key + QStringLiteral(" is missing from docs/settings.md")));
            const Row &row = rows.value(key);
            QCOMPARE(row.defaultValue, written(option.defaultValue));
            QCOMPARE(row.scope, QStringLiteral("Application"));
            QCOMPARE(row.stored, QStringLiteral("KConfig"));
            QCOMPARE(row.applies, QStringLiteral("On Save, with preview"));
            QCOMPARE(row.effect, QStringLiteral("At once"));
        }
    }

    void describedKeysExist()
    {
        // A row left behind after a setting is removed or renamed
        QStringList duplicates;
        const QHash<QString, Row> rows = referenceRows(&duplicates);
        for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
            const QString &key = it.key();
            const bool known = SettingsSchema::definition(key)
                || (SettingsSchema::configGroup(key) == QLatin1String(Theme::Group)
                    && Theme::option(SettingsSchema::configEntry(key)));
            QVERIFY2(known, qPrintable(key + QStringLiteral(" is described but not defined")));
        }
    }

    void readersUseTheSchemaDefaults()
    {
        // The settings with readers of their own must agree with the schema, which the dialog and the reference use
        const KConfig empty(m_directory.filePath(QStringLiteral("empty-rc")), KConfig::SimpleConfig);
        const auto defaultOf
            = [](const char *key) { return SettingsSchema::definition(QLatin1String(key))->defaultValue; };
        QCOMPARE(QVariant(BackgroundRunning::runsInBackground(empty)), defaultOf("Background/RunInBackground"));
        QCOMPARE(QVariant(BackgroundRunning::startsAfterLogin(empty)), defaultOf("Background/StartAfterLogin"));
        QCOMPARE(QVariant(PlasmaSearch::isEnabled(empty)), defaultOf("PlasmaSearch/ShowMail"));
        QCOMPARE(QVariant(MailStatus::sharingName(MailStatus::sharing(empty))), defaultOf("PlasmaWidgets/Share"));
        QCOMPARE(QVariant(MailSafetySettings::scansAttachments(empty)), defaultOf("MailSafety/ScanAttachments"));
        QCOMPARE(QVariant(MailSafetySettings::movesJunk(empty)), defaultOf("MailSafety/MoveJunk"));
        QCOMPARE(QVariant(MailSafetySettings::scannerSocket(empty)), defaultOf("MailSafety/ClamdSocket"));
        QCOMPARE(
            QVariant(DesktopFeedback::showsUnreadCount(empty)), defaultOf("DesktopFeedback/UnreadCountOnTaskManager"));
        const NewMail::Settings notifications = NewMailSettings::load(empty);
        QCOMPARE(QVariant(notifications.quietWhileActive), defaultOf("Notifications/QuietWhileActive"));
        QCOMPARE(QVariant(notifications.showContent), defaultOf("Notifications/ShowContent"));
        QCOMPARE(QVariant(notifications.summaryMinutes), defaultOf("Notifications/SummaryMinutes"));
    }

    void legacySettingsShowTheirDefaults()
    {
        // The settings dialog shows a profile setting which was never saved at the default which the reader uses
        const KConfig config(m_directory.filePath(QStringLiteral("legacy-rc")), KConfig::SimpleConfig);
        QSettings legacy(m_directory.filePath(QStringLiteral("legacy.ini")), QSettings::IniFormat);
        for (const Definition &def : SettingsSchema::definitions()) {
            if (def.legacyKey.isEmpty())
                continue;
            QCOMPARE(SettingsStore::value(config, &legacy, def.key), def.defaultValue);
        }
        QCOMPARE(SettingsStore::value(config, &legacy, QStringLiteral("Reading/PreferPlainText")), QVariant(true));
    }

    void activationNotesAreWritten()
    {
        for (const Definition &def : SettingsSchema::definitions()) {
            const QString note = SettingsSchema::activationNote(def.activation);
            QCOMPARE(note.isEmpty(), def.activation == SettingsSchema::Activation::None);
        }
    }

private:
    QTemporaryDir m_directory;
};

QTEST_GUILESS_MAIN(SettingsReferenceTest)
#include "test_SettingsReference.moc"
