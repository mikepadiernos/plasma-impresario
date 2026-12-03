/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QToolButton>
#include <QStandardPaths>
#include <QTest>

#include <KLocalizedString>

#include "Gui/NotificationsDialog.h"

using Gui::NotificationsDialog;
using UiUtils::NewMail::Content;
using UiUtils::NewMail::Mode;
using UiUtils::NewMail::Settings;

class NotificationsDialogTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void unchangedKeepsSettings();
    void editsPerAccount();
    void general();
    void summaryIntervalMatchesTheStoredRange();
    void accountContentOverride();
    void previewFollowsTheChoices();
    void knownFoldersAreChecked();
    void localStoreAccountsCannotBeChanged();
};

namespace {

const NotificationsDialog::Accounts accounts{{QStringLiteral("work"), QStringLiteral("Work")},
                                             {QStringLiteral("home"), QStringLiteral("Home")}};

template<typename T>
T *child(QWidget *dialog, const char *name)
{
    return dialog->findChild<T *>(QLatin1String(name));
}

QStringList checkedFolders(QListWidget *list)
{
    QStringList result;
    for (int row = 0; row < list->count(); ++row) {
        if (list->item(row)->checkState() == Qt::Checked)
            result << list->item(row)->text();
    }
    return result;
}

QStringList listedFolders(QListWidget *list)
{
    QStringList result;
    for (int row = 0; row < list->count(); ++row)
        result << list->item(row)->text();
    return result;
}

void setChecked(QListWidget *list, const QString &folder, bool checked)
{
    const auto items = list->findItems(folder, Qt::MatchExactly);
    QCOMPARE(items.size(), 1);
    QVERIFY(items.first()->flags().testFlag(Qt::ItemIsUserCheckable));
    items.first()->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}

void select(QComboBox *combo, int data)
{
    combo->setCurrentIndex(combo->findData(data));
}
}

void NotificationsDialogTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    KLocalizedString::setApplicationDomain("plasma-impresario");
}

void NotificationsDialogTest::unchangedKeepsSettings()
{
    Settings settings;
    settings.accountModes.insert(QStringLiteral("home"), Mode::Summary);
    settings.setAnnounces(QStringLiteral("work"), QStringLiteral("Lists/KDE"), true);
    settings.setAnnounces(QStringLiteral("home"), QStringLiteral("INBOX"), false);
    NotificationsDialog dialog(accounts, settings);
    dialog.selectAccount(QStringLiteral("home"));
    dialog.selectAccount(QStringLiteral("work"));
    QCOMPARE(dialog.settings(), settings);
}

void NotificationsDialogTest::editsPerAccount()
{
    // Without known folders, folders are added by name
    NotificationsDialog dialog(accounts, Settings{});
    auto *mode = child<QComboBox>(&dialog, "notifyMode");
    auto *inbox = child<QCheckBox>(&dialog, "notifyInbox");
    auto *folders = child<QListWidget>(&dialog, "notifyFolders");
    auto *add = child<QLineEdit>(&dialog, "notifyAddFolder");
    auto *addButton = child<QToolButton>(&dialog, "notifyAddFolderButton");
    QVERIFY(mode && inbox && folders && add && addButton);
    QVERIFY(inbox->isChecked());
    QCOMPARE(folders->count(), 0);
    QVERIFY(add->isVisibleTo(&dialog));
    QVERIFY(child<QLabel>(&dialog, "notifyFoldersNote")->isVisibleTo(&dialog));

    for (const QString &name : {QStringLiteral("Lists/KDE"), QStringLiteral("  Team  "), QStringLiteral("INBOX"),
             QStringLiteral("Team"), QString()}) {
        add->setText(name);
        addButton->click();
    }
    QCOMPARE(listedFolders(folders), (QStringList{QStringLiteral("Lists/KDE"), QStringLiteral("Team")}));
    QCOMPARE(checkedFolders(folders), listedFolders(folders));
    // Enter in the name field adds the folder instead of closing the dialog
    add->setText(QStringLiteral("Later"));
    QTest::keyClick(add, Qt::Key_Return);
    QVERIFY(add->text().isEmpty());
    QCOMPARE(folders->count(), 3);
    QCOMPARE(dialog.result(), 0);
    setChecked(folders, QStringLiteral("Later"), false);

    dialog.selectAccount(QStringLiteral("home"));
    QCOMPARE(folders->count(), 0);
    select(mode, static_cast<int>(Mode::Off));
    QVERIFY(!inbox->isEnabled());
    QVERIFY(!folders->isEnabled());
    QVERIFY(!add->isEnabled());

    dialog.selectAccount(QStringLiteral("work"));
    QCOMPARE(listedFolders(folders), (QStringList{QStringLiteral("Lists/KDE"), QStringLiteral("Team")}));
    QCOMPARE(checkedFolders(folders), listedFolders(folders));
    inbox->setChecked(false);
    setChecked(folders, QStringLiteral("Lists/KDE"), false);

    const Settings result = dialog.settings();
    QCOMPARE(result.mode(QStringLiteral("home")), Mode::Off);
    QCOMPARE(result.mode(QStringLiteral("work")), Mode::Each);
    QCOMPARE(result.extraFolders(QStringLiteral("work")), QStringList{QStringLiteral("Team")});
    QVERIFY(!result.announces(QStringLiteral("work"), QStringLiteral("INBOX")));
    QVERIFY(!result.announces(QStringLiteral("work"), QStringLiteral("Lists/KDE")));
    QVERIFY(result.announces(QStringLiteral("home"), QStringLiteral("INBOX")));
}

void NotificationsDialogTest::general()
{
    NotificationsDialog dialog(accounts, Settings{});
    child<QSpinBox>(&dialog, "notifySummaryMinutes")->setValue(30);
    child<QCheckBox>(&dialog, "notifyQuietWhileActive")->setChecked(false);
    child<QCheckBox>(&dialog, "notifyShowContent")->setChecked(false);
    const Settings result = dialog.settings();
    QCOMPARE(result.summaryMinutes, 30);
    QVERIFY(!result.quietWhileActive);
    QVERIFY(!result.showContent);
}

void NotificationsDialogTest::summaryIntervalMatchesTheStoredRange()
{
    // The dialog offers the whole range that NewMailSettings stores and docs/reference/settings.md documents
    Settings settings;
    settings.summaryMinutes = 24 * 60;
    NotificationsDialog dialog(accounts, settings);
    auto *minutes = child<QSpinBox>(&dialog, "notifySummaryMinutes");
    QVERIFY(minutes);
    QCOMPARE(minutes->minimum(), 1);
    QCOMPARE(minutes->maximum(), 1440);
    QCOMPARE(minutes->value(), 1440);
    QCOMPARE(dialog.settings().summaryMinutes, 1440);

    minutes->setValue(600);
    QCOMPARE(dialog.settings().summaryMinutes, 600);
    minutes->setValue(5000);
    QCOMPARE(dialog.settings().summaryMinutes, 1440);
    minutes->setValue(0);
    QCOMPARE(dialog.settings().summaryMinutes, 1);
}

void NotificationsDialogTest::accountContentOverride()
{
    Settings settings;
    settings.showContent = false;
    settings.setContent(QStringLiteral("home"), Content::Show);
    NotificationsDialog dialog(accounts, settings);
    auto *content = child<QComboBox>(&dialog, "notifyAccountContent");
    auto *general = child<QCheckBox>(&dialog, "notifyShowContent");
    QVERIFY(content && general);
    QCOMPARE(content->currentData().toInt(), static_cast<int>(Content::Inherit));
    // The inherited choice names what every account does
    QVERIFY(content->currentText().contains(QLatin1String("hidden")));
    general->setChecked(true);
    QVERIFY(content->currentText().contains(QLatin1String("shown")));
    general->setChecked(false);

    dialog.selectAccount(QStringLiteral("home"));
    QCOMPARE(content->currentData().toInt(), static_cast<int>(Content::Show));
    select(content, static_cast<int>(Content::Hide));
    dialog.selectAccount(QStringLiteral("work"));
    QCOMPARE(content->currentData().toInt(), static_cast<int>(Content::Inherit));
    select(content, static_cast<int>(Content::Show));

    const Settings result = dialog.settings();
    QVERIFY(!result.showContent);
    QCOMPARE(result.content(QStringLiteral("home")), Content::Hide);
    QCOMPARE(result.content(QStringLiteral("work")), Content::Show);
    QVERIFY(result.showsContent(QStringLiteral("work")));
    QVERIFY(!result.showsContent(QStringLiteral("home")));
}

void NotificationsDialogTest::previewFollowsTheChoices()
{
    NotificationsDialog dialog(accounts, Settings{});
    dialog.setFolders(QStringLiteral("work"), {QStringLiteral("INBOX"), QStringLiteral("Lists/KDE")});
    auto *preview = child<QLabel>(&dialog, "notifyPreview");
    auto *content = child<QComboBox>(&dialog, "notifyAccountContent");
    auto *general = child<QCheckBox>(&dialog, "notifyShowContent");
    auto *folders = child<QListWidget>(&dialog, "notifyFolders");
    auto *inbox = child<QCheckBox>(&dialog, "notifyInbox");
    auto *mode = child<QComboBox>(&dialog, "notifyMode");
    QVERIFY(preview && content && general && folders && inbox && mode);
    QVERIFY(preview->isVisibleTo(&dialog));
    QCOMPARE(preview->text(), QStringLiteral("Preview: New message in Work — Alice: Lunch tomorrow"));

    // Hidden for every account: no sender and no subject
    general->setChecked(false);
    QCOMPARE(preview->text(), QStringLiteral("Preview: New message in Work — 1 in Inbox"));
    // The account's own choice wins
    select(content, static_cast<int>(Content::Show));
    QVERIFY(preview->text().contains(QLatin1String("Alice: Lunch tomorrow")));
    select(content, static_cast<int>(Content::Hide));
    general->setChecked(true);
    QCOMPARE(preview->text(), QStringLiteral("Preview: New message in Work — 1 in Inbox"));

    // The folder selected in the list
    QCOMPARE(folders->count(), 1);
    folders->setCurrentRow(0);
    QVERIFY(preview->text().contains(QLatin1String("not announced")));
    QVERIFY(preview->text().contains(QLatin1String("Lists/KDE")));
    setChecked(folders, QStringLiteral("Lists/KDE"), true);
    QCOMPARE(preview->text(), QStringLiteral("Preview: New message in Work — 1 in KDE"));
    folders->setCurrentRow(-1);
    inbox->setChecked(false);
    QVERIFY(preview->text().contains(QLatin1String("not announced")));
    inbox->setChecked(true);

    select(mode, static_cast<int>(Mode::Off));
    QVERIFY(preview->text().contains(QLatin1String("announces nothing")));
    select(mode, static_cast<int>(Mode::Summary));

    // Another account, with its own name
    dialog.selectAccount(QStringLiteral("home"));
    QCOMPARE(preview->text(), QStringLiteral("Preview: New message in Home — Alice: Lunch tomorrow"));
}

void NotificationsDialogTest::knownFoldersAreChecked()
{
    Settings settings;
    settings.setAnnounces(QStringLiteral("work"), QStringLiteral("Lists/KDE"), true);
    settings.setAnnounces(QStringLiteral("work"), QStringLiteral("Gone"), true);
    settings.setAnnounces(QStringLiteral("home"), QStringLiteral("Saved"), true);
    NotificationsDialog dialog(accounts, settings);
    dialog.setFolders(QStringLiteral("work"),
        {QStringLiteral("INBOX"), QStringLiteral("Lists"), QStringLiteral("Lists/KDE"), QStringLiteral("Team")});
    auto *folders = child<QListWidget>(&dialog, "notifyFolders");
    auto *add = child<QLineEdit>(&dialog, "notifyAddFolder");
    auto *note = child<QLabel>(&dialog, "notifyFoldersNote");
    QVERIFY(folders && add && note);

    // The account's folders, in their order, the INBOX left to its own switch; a folder announced so far but not
    // known now stays listed and checked
    QCOMPARE(listedFolders(folders),
        (QStringList{
            QStringLiteral("Lists"), QStringLiteral("Lists/KDE"), QStringLiteral("Team"), QStringLiteral("Gone")}));
    QCOMPARE(checkedFolders(folders), (QStringList{QStringLiteral("Lists/KDE"), QStringLiteral("Gone")}));
    QVERIFY(!folders->item(3)->toolTip().isEmpty());
    QVERIFY(!add->isVisibleTo(&dialog));
    QVERIFY(!note->isVisibleTo(&dialog));
    // Unchanged, the settings stay as they were
    QCOMPARE(dialog.settings(), settings);

    setChecked(folders, QStringLiteral("Team"), true);
    setChecked(folders, QStringLiteral("Gone"), false);

    // An account whose folders are not known lists what was saved and lets others be added by name
    dialog.selectAccount(QStringLiteral("home"));
    QCOMPARE(listedFolders(folders), QStringList{QStringLiteral("Saved")});
    QCOMPARE(checkedFolders(folders), QStringList{QStringLiteral("Saved")});
    QVERIFY(add->isVisibleTo(&dialog));
    QVERIFY(note->isVisibleTo(&dialog));

    const Settings result = dialog.settings();
    QCOMPARE(result.extraFolders(QStringLiteral("work")),
        (QStringList{QStringLiteral("Lists/KDE"), QStringLiteral("Team")}));
    QCOMPARE(result.extraFolders(QStringLiteral("home")), QStringList{QStringLiteral("Saved")});
}

void NotificationsDialogTest::localStoreAccountsCannotBeChanged()
{
    const NotificationsDialog::Accounts mixed{{QStringLiteral("work"), QStringLiteral("Work")},
        {QStringLiteral("pop"), QStringLiteral("Pop")}, {QStringLiteral("jmap"), QStringLiteral("Jmap")}};
    Settings settings;
    settings.setAnnounces(QStringLiteral("pop"), QStringLiteral("Saved"), true);
    NotificationsDialog dialog(mixed, settings);
    dialog.setLocalStoreAccounts({QStringLiteral("pop"), QStringLiteral("jmap")});
    auto *note = child<QLabel>(&dialog, "notifyLocalStoreNote");
    auto *mode = child<QComboBox>(&dialog, "notifyMode");
    auto *content = child<QComboBox>(&dialog, "notifyAccountContent");
    auto *inbox = child<QCheckBox>(&dialog, "notifyInbox");
    auto *folders = child<QListWidget>(&dialog, "notifyFolders");
    auto *add = child<QLineEdit>(&dialog, "notifyAddFolder");
    auto *foldersNote = child<QLabel>(&dialog, "notifyFoldersNote");
    auto *preview = child<QLabel>(&dialog, "notifyPreview");
    QVERIFY(note && mode && content && inbox && folders && add && foldersNote && preview);

    QVERIFY(!note->isVisibleTo(&dialog));
    QVERIFY(mode->isEnabled() && inbox->isEnabled() && folders->isEnabled());

    for (const QString &id : {QStringLiteral("pop"), QStringLiteral("jmap")}) {
        dialog.selectAccount(id);
        QVERIFY2(note->isVisibleTo(&dialog), qPrintable(id));
        QVERIFY(note->text().contains(QLatin1String("POP3 and JMAP")));
        QVERIFY(!mode->isEnabled());
        QVERIFY(!content->isEnabled());
        QVERIFY(!inbox->isEnabled());
        QVERIFY(!folders->isEnabled());
        QVERIFY(!add->isVisibleTo(&dialog));
        QVERIFY(!foldersNote->isVisibleTo(&dialog));
        QVERIFY(preview->text().contains(QLatin1String("not announced")));
    }

    // What was stored for them is kept as it is
    dialog.selectAccount(QStringLiteral("pop"));
    QCOMPARE(checkedFolders(folders), QStringList{QStringLiteral("Saved")});
    dialog.selectAccount(QStringLiteral("work"));
    QVERIFY(!note->isVisibleTo(&dialog));
    QVERIFY(mode->isEnabled());
    QCOMPARE(dialog.settings(), settings);
}

QTEST_MAIN(NotificationsDialogTest)
#include "test_NotificationsDialog.moc"
