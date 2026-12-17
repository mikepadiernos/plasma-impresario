/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTest>
#include <QTreeWidget>

#include <KLocalizedString>

#include "Gui/ActivityDialog.h"

using Gui::ActivityButton;
using Gui::ActivityDialog;
using UiUtils::ActivityLog;

class ActivityDialogTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void showsEntriesAndActions();
    void clearKeepsFailures();
    void buttonCounts();
    void accountColumnAndFilter();
    void detailsPaneShowsTheError();
    void copyDetails();
    void sessionNote();
};

namespace {

ActivityLog::Entry entry(const QString &key, ActivityLog::State state, const QString &title,
                         ActivityLog::Action action = ActivityLog::Action::None)
{
    ActivityLog::Entry result;
    result.key = key;
    result.state = state;
    result.title = title;
    result.action = action;
    result.target = key;
    return result;
}

}

void ActivityDialogTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    KLocalizedString::setApplicationDomain("plasma-impresario");
}

void ActivityDialogTest::showsEntriesAndActions()
{
    ActivityLog log;
    ActivityDialog dialog(&log);
    QCOMPARE(dialog.tree()->topLevelItemCount(), 0);

    log.record(entry(QStringLiteral("sync:a"), ActivityLog::State::Done, QStringLiteral("Synced")));
    auto review = entry(QStringLiteral("rule-review:r1"), ActivityLog::State::Waiting, QStringLiteral("Rule waits"),
                        ActivityLog::Action::ReviewRule);
    log.record(review);
    QCOMPARE(dialog.tree()->topLevelItemCount(), 2);
    // Newest first
    QCOMPARE(dialog.tree()->topLevelItem(0)->text(1), QStringLiteral("Rule waits"));

    auto *action = dialog.findChild<QPushButton *>(QStringLiteral("activityAction"));
    QVERIFY(action);
    dialog.tree()->setCurrentItem(dialog.tree()->topLevelItem(1));
    QVERIFY(!action->isEnabled());
    dialog.tree()->setCurrentItem(dialog.tree()->topLevelItem(0));
    QVERIFY(action->isEnabled());
    QCOMPARE(action->text(), ActivityLog::actionName(ActivityLog::Action::ReviewRule));

    QList<ActivityLog::Entry> requested;
    connect(&dialog, &ActivityDialog::actionRequested, this,
            [&requested](const ActivityLog::Entry &e) { requested << e; });
    action->click();
    QCOMPARE(requested.size(), 1);
    QCOMPARE(requested.at(0).target, QStringLiteral("rule-review:r1"));

    // An update keeps the selection on the same entry
    log.finish(QStringLiteral("sync:a"), ActivityLog::State::Failed, QStringLiteral("Connection refused"));
    QCOMPARE(dialog.tree()->currentItem()->text(1), QStringLiteral("Rule waits"));
    QCOMPARE(dialog.tree()->topLevelItem(0)->text(3), QStringLiteral("Connection refused"));
}

void ActivityDialogTest::clearKeepsFailures()
{
    ActivityLog log;
    ActivityDialog dialog(&log);
    log.record(entry(QStringLiteral("a"), ActivityLog::State::Done, QStringLiteral("A")));
    log.record(entry(QStringLiteral("b"), ActivityLog::State::Failed, QStringLiteral("B")));
    auto *clear = dialog.findChild<QPushButton *>(QStringLiteral("activityClear"));
    QVERIFY(clear->isEnabled());
    clear->click();
    QCOMPARE(dialog.tree()->topLevelItemCount(), 1);
    QCOMPARE(dialog.tree()->topLevelItem(0)->text(1), QStringLiteral("B"));
    QVERIFY(!clear->isEnabled());
}

void ActivityDialogTest::buttonCounts()
{
    ActivityLog log;
    ActivityButton button(&log);
    QVERIFY(button.text().isEmpty());
    QVERIFY(!button.toolTip().isEmpty());
    log.record(entry(QStringLiteral("a"), ActivityLog::State::Running, QStringLiteral("A")));
    log.record(entry(QStringLiteral("b"), ActivityLog::State::Failed, QStringLiteral("B")));
    QVERIFY(button.text().contains(QLatin1Char('1')));
    QCOMPARE(button.text().count(QLatin1Char('1')), 2);
    log.finish(QStringLiteral("a"), ActivityLog::State::Done);
    QCOMPARE(button.text().count(QLatin1Char('1')), 1);
}

void ActivityDialogTest::accountColumnAndFilter()
{
    ActivityLog log;
    log.setAccountNames([](const QString &id) {
        if (id == QLatin1String("home"))
            return QStringLiteral("Home Mail");
        return id == QLatin1String("work") ? QStringLiteral("Work Mail") : QString();
    });
    ActivityDialog dialog(&log);
    auto work = entry(QStringLiteral("w"), ActivityLog::State::Failed, QStringLiteral("Work sync"));
    work.accountId = QStringLiteral("work");
    log.record(work);
    auto home = entry(QStringLiteral("h"), ActivityLog::State::Done, QStringLiteral("Home sync"));
    home.accountId = QStringLiteral("home");
    log.record(home);
    log.record(entry(QStringLiteral("app"), ActivityLog::State::Done, QStringLiteral("Announcement")));

    QCOMPARE(dialog.tree()->topLevelItemCount(), 3);
    QCOMPARE(dialog.tree()->headerItem()->text(2), i18nc("@title:column", "Account"));
    QCOMPARE(dialog.tree()->topLevelItem(0)->text(2), log.accountName(QString()));
    QCOMPARE(dialog.tree()->topLevelItem(1)->text(2), QStringLiteral("Home Mail"));
    QCOMPARE(dialog.tree()->topLevelItem(2)->text(2), QStringLiteral("Work Mail"));

    auto *filter = dialog.accountFilter();
    QVERIFY(filter);
    QCOMPARE(filter->objectName(), QStringLiteral("activityAccountFilter"));
    QVERIFY(!filter->accessibleName().isEmpty());
    // All accounts, then each account by name, the application's own entries last
    QCOMPARE(filter->count(), 4);
    QVERIFY(!filter->itemData(0).isValid());
    QCOMPARE(filter->itemText(1), QStringLiteral("Home Mail"));
    QCOMPARE(filter->itemText(2), QStringLiteral("Work Mail"));
    QCOMPARE(filter->itemData(3).toString(), QString());

    filter->setCurrentIndex(2);
    QCOMPARE(dialog.tree()->topLevelItemCount(), 1);
    QCOMPARE(dialog.tree()->topLevelItem(0)->text(1), QStringLiteral("Work sync"));
    filter->setCurrentIndex(3);
    QCOMPARE(dialog.tree()->topLevelItemCount(), 1);
    QCOMPARE(dialog.tree()->topLevelItem(0)->text(1), QStringLiteral("Announcement"));

    // New entries of other accounts stay hidden; the filter keeps its choice
    auto more = entry(QStringLiteral("w2"), ActivityLog::State::Done, QStringLiteral("Work again"));
    more.accountId = QStringLiteral("work");
    log.record(more);
    QCOMPARE(filter->currentIndex(), 3);
    QCOMPARE(dialog.tree()->topLevelItemCount(), 1);

    // When the chosen account's entries go, the filter falls back to every account
    filter->setCurrentIndex(filter->findText(QStringLiteral("Home Mail")));
    QCOMPARE(dialog.tree()->topLevelItemCount(), 1);
    log.clearFinished();
    QVERIFY(!filter->currentData().isValid());
    QCOMPARE(dialog.tree()->topLevelItemCount(), 1);
    QCOMPARE(dialog.tree()->topLevelItem(0)->text(1), QStringLiteral("Work sync"));
}

void ActivityDialogTest::detailsPaneShowsTheError()
{
    ActivityLog log;
    ActivityDialog dialog(&log);
    auto *details = dialog.details();
    QVERIFY(details);
    QCOMPARE(details->objectName(), QStringLiteral("activityDetails"));
    QVERIFY(details->isReadOnly());
    QVERIFY(details->textInteractionFlags() & Qt::TextSelectableByMouse);
    QVERIFY(details->textInteractionFlags() & Qt::TextSelectableByKeyboard);
    QVERIFY(!details->accessibleName().isEmpty());
    QVERIFY(details->toPlainText().isEmpty());

    auto failed = entry(QStringLiteral("sync:a"), ActivityLog::State::Failed, QStringLiteral("Could not sync INBOX"));
    failed.kind = ActivityLog::Kind::Sync;
    failed.error = QStringLiteral("The server refused the login.");
    failed.response = QStringLiteral("A1 NO [AUTHENTICATIONFAILED] Invalid credentials");
    log.record(failed);
    dialog.tree()->setCurrentItem(dialog.tree()->topLevelItem(0));
    const QString text = details->toPlainText();
    QCOMPARE(text, log.detailsText(0));
    QVERIFY(text.contains(QStringLiteral("Could not sync INBOX")));
    QVERIFY(text.contains(QStringLiteral("The server refused the login.")));
    QVERIFY(text.contains(QStringLiteral("AUTHENTICATIONFAILED")));
    QVERIFY(text.contains(ActivityLog::kindName(ActivityLog::Kind::Sync)));

    dialog.tree()->setCurrentItem(nullptr);
    QVERIFY(details->toPlainText().isEmpty());
}

void ActivityDialogTest::copyDetails()
{
    ActivityLog log;
    ActivityDialog dialog(&log);
    auto *copy = dialog.copyButton();
    QVERIFY(copy);
    QCOMPARE(copy->objectName(), QStringLiteral("activityCopy"));
    QVERIFY(!copy->isEnabled());

    auto failed = entry(QStringLiteral("scan"), ActivityLog::State::Failed, QStringLiteral("Could not scan"));
    failed.error = QStringLiteral("The virus scanner is not available.");
    failed.response = QStringLiteral("clamd replied: UNKNOWN COMMAND");
    log.record(failed);
    QVERIFY(!copy->isEnabled());
    dialog.tree()->setCurrentItem(dialog.tree()->topLevelItem(0));
    QVERIFY(copy->isEnabled());

    auto *clipboard = QGuiApplication::clipboard();
    clipboard->clear();
    copy->click();
    QCOMPARE(clipboard->text(), log.detailsText(0));
    QVERIFY(clipboard->text().contains(QStringLiteral("UNKNOWN COMMAND")));

    // Ctrl+C on the list copies too
    clipboard->clear();
    QVERIFY(clipboard->text().isEmpty());
    dialog.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dialog));
    dialog.tree()->setFocus();
    QTest::keyClick(dialog.tree(), Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(clipboard->text(), log.detailsText(0));

    dialog.tree()->setCurrentItem(nullptr);
    QVERIFY(!copy->isEnabled());
}

void ActivityDialogTest::sessionNote()
{
    ActivityLog log;
    ActivityDialog dialog(&log);
    auto *note = dialog.findChild<QLabel *>(QStringLiteral("activitySessionNote"));
    QVERIFY(note);
    QVERIFY(note->text().contains(QStringLiteral("session only")));
    QVERIFY(note->text().contains(QString::number(ActivityLog::capacity)));
}

QTEST_MAIN(ActivityDialogTest)
#include "test_ActivityDialog.moc"
