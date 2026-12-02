/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KPageWidget>
#include <KPageWidgetModel>
#include <KSharedConfig>

#include "Common/MetaTypes.h"
#include "Common/SettingsNames.h"
#include "Gui/AppearanceManager.h"
#include "Gui/InlineNotificationBar.h"
#include "Gui/SettingsDialog.h"
#include "Gui/SettingsFieldProblem.h"
#include "Gui/SettingsGroups.h"
#include "Gui/SettingsSearchField.h"
#include "Gui/ThemeGroup.h"
#include "Gui/Window.h"
#include "Imap/Model/SystemNetworkWatcher.h"
#include "UiUtils/Keymap.h"
#include "UiUtils/SettingsSaving.h"
#include "UiUtils/SettingsStore.h"
#include "configure.cmake.h"
#ifdef IMPRESARIO_HAVE_WEBENGINE
#include "Gui/WebEngineMessageProfile.h"
#endif
#include "static_plugins.h"

using namespace Gui;
namespace SettingsStore = UiUtils::SettingsStore;

namespace {

KSharedConfig::Ptr config()
{
    return KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
}

void clearConfig()
{
    const auto cfg = config();
    for (const QString &group : cfg->groupList())
        cfg->deleteGroup(group);
    cfg->sync();
}

template<typename T> T *child(QWidget *parent, const QString &name)
{
    auto *widget = parent->findChild<T *>(name);
    if (!widget)
        qWarning() << "No child" << name;
    return widget;
}

/** @short The titles of the groups which @arg pages lists, as its search left them */
QStringList listedGroups(KPageWidget *pages)
{
    QStringList titles;
    QListView *list = nullptr;
    for (QListView *view : pages->findChildren<QListView *>()) {
        if (view->model() == pages->model())
            list = view;
    }
    if (!list)
        return {QStringLiteral("no group list")};
    for (int row = 0; row < pages->model()->rowCount(); ++row) {
        if (!list->isRowHidden(row))
            titles << pages->model()->index(row, 0).data().toString();
    }
    return titles;
}

/** @short Seed @arg settings with one account which stays offline, for a main window */
void seedOneAccount(const QTemporaryDir &directory, QSettings &settings)
{
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    settings.setValue(QStringLiteral("accounts/ids"), QStringList{QStringLiteral("account-1")});
    settings.setValue(QStringLiteral("accounts/active"), QStringLiteral("account-1"));
    settings.setValue(QStringLiteral("accounts/next"), 2);
    settings.setValue(QStringLiteral("accounts/legacy"), QStringLiteral("account-1"));
    settings.setValue(QStringLiteral("accounts/names/account-1"), QStringLiteral("Work"));
    QSettings account(directory.filePath(QStringLiteral("main-account-1.conf")), QSettings::IniFormat);
    account.setValue(Common::SettingsNames::imapMethodKey, Common::SettingsNames::methodSSL);
    account.setValue(Common::SettingsNames::imapHostKey, QStringLiteral("work.example.test"));
    account.setValue(Common::SettingsNames::imapStartMode, Common::SettingsNames::netOffline);
    account.sync();
}

/** @short Run each of @arg checks on the settings dialog which @arg trigger opens, one dialog after another as a Reload
 * opens the dialog anew, and cancel a dialog which is still open after its check; true when every check ran */
bool withSettingsDialogs(
    const std::function<void()> &trigger, const std::vector<std::function<void(QDialog *)>> &checks)
{
    size_t next = 0;
    QPointer<QDialog> last;
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, [&]() {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (next == checks.size() || !dialog || dialog == last.data() || !dialog->findChild<QTabWidget *>())
            return;
        last = dialog;
        checks[next++](dialog);
        if (dialog->isVisible())
            dialog->reject();
    });
    poll.start(20);
    trigger();
    return next == checks.size();
}

/** @short Run @arg check on the settings dialog which @arg trigger opens, and cancel the dialog if it is still open
 * afterwards, as when a check failed; false when no dialog opened */
bool withSettingsDialog(const std::function<void()> &trigger, const std::function<void(QDialog *)> &check)
{
    return withSettingsDialogs(trigger, {check});
}

QPushButton *dialogButton(QDialog *dialog, QDialogButtonBox::StandardButton which)
{
    auto *buttons = dialog->findChild<QDialogButtonBox *>(QString(), Qt::FindDirectChildrenOnly);
    return buttons ? buttons->button(which) : nullptr;
}

bool shownFlag(const QString &entry)
{
    return UiUtils::Theme::value(AppearanceManager::instance()->values(), entry).toBool();
}

/** @short Set Keyboard/VimMode in the file @arg path from another object, as a text editor or another window would */
void writeVimModeOutside(const QString &path, bool value)
{
    KConfig file(path, KConfig::SimpleConfig);
    file.group(QStringLiteral("Keyboard")).writeEntry(QStringLiteral("VimMode"), value);
    file.sync();
}

} // namespace

class SettingsDialogTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        KLocalizedString::setApplicationDomain(QByteArrayLiteral("plasma-impresario"));
        QVERIFY(m_directory.isValid());
    }

    void init()
    {
        clearConfig();
        m_work = std::make_unique<QSettings>(m_directory.filePath(QStringLiteral("work.ini")), QSettings::IniFormat);
        m_work->clear();
        m_context = SettingsContext();
        m_context.accounts = {{QStringLiteral("work"), QStringLiteral("Work")},
                              {QStringLiteral("home"), QStringLiteral("Home")}};
        m_context.folders = [](const QString &accountId) {
            return accountId == QLatin1String("work") ? QStringList{QStringLiteral("INBOX"), QStringLiteral("Lists")}
                                                       : QStringList{QStringLiteral("INBOX")};
        };
        m_context.accountSettings = [this](const QString &accountId) {
            return accountId == QLatin1String("work") ? m_work.get() : nullptr;
        };
    }

    void accountOverridesAreSavedAndRemoved()
    {
        AccountsGroup group(m_context, nullptr);
        auto *scope = child<QComboBox>(&group, QStringLiteral("overrideScope"));
        QVERIFY(scope);
        // The whole account, then its known folders
        QCOMPARE(scope->count(), 3);
        QCOMPARE(scope->itemData(2).toString(), QStringLiteral("Lists"));

        auto *check = child<QCheckBox>(&group, QStringLiteral("override-Reading/AutoMarkRead"));
        QVERIFY(check);
        QVERIFY(!check->isChecked());
        auto *value = child<QComboBox>(&group, QStringLiteral("overrideValue-Reading/AutoMarkRead"));
        QVERIFY(value && !value->isEnabled());
        check->setChecked(true);
        QVERIFY(value->isEnabled());
        value->setCurrentIndex(value->findData(false));

        scope->setCurrentIndex(2);
        auto *folderCheck = child<QCheckBox>(&group, QStringLiteral("override-Reading/PreferPlainText"));
        QVERIFY(folderCheck);
        folderCheck->setChecked(true);
        auto *folderValue = child<QComboBox>(&group, QStringLiteral("overrideValue-Reading/PreferPlainText"));
        folderValue->setCurrentIndex(folderValue->findData(true));

        QSettings unused;
        group.save(unused);
        QCOMPARE(SettingsStore::accountValues(*config(), QStringLiteral("work"))
                     .value(QStringLiteral("Reading/AutoMarkRead")),
                 QVariant(false));
        QCOMPARE(SettingsStore::folderValues(*config(), QStringLiteral("work"), QStringLiteral("Lists"))
                     .value(QStringLiteral("Reading/PreferPlainText")),
                 QVariant(true));
        QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Reading/AutoMarkRead"),
                                      QStringLiteral("home")),
                 QVariant(true));

        // A new page shows the overrides, and turning one off removes it
        AccountsGroup again(m_context, nullptr);
        auto *stored = child<QCheckBox>(&again, QStringLiteral("override-Reading/AutoMarkRead"));
        QVERIFY(stored && stored->isChecked());
        stored->setChecked(false);
        again.save(unused);
        QVERIFY(!SettingsStore::accountValues(*config(), QStringLiteral("work"))
                     .contains(QStringLiteral("Reading/AutoMarkRead")));
    }

    void readingSummarizesAccountAndFolderOverrides()
    {
        std::optional<UiUtils::SettingsSchema::Group> shown;
        m_context.showGroup = [&shown](UiUtils::SettingsSchema::Group group) { shown = group; };
        {
            ReadingGroup group(nullptr, m_context, nullptr);
            auto *summary = child<QLabel>(&group, QStringLiteral("overridesSummary"));
            QVERIFY(summary);
            QVERIFY(!summary->text().contains(QLatin1String("Replaced")));
            QVERIFY(summary->text().contains(QLatin1String("Accounts page")));
        }

        SettingsStore::setAccountValue(
            *config(), QStringLiteral("work"), QStringLiteral("Reading/AutoMarkRead"), false);
        SettingsStore::setAccountValue(*config(), QStringLiteral("home"), QStringLiteral("Reading/MarkReadDelay"), 5);
        SettingsStore::setFolderValue(*config(), QStringLiteral("work"), QStringLiteral("Lists"),
            QStringLiteral("Reading/PreferPlainText"), false);
        // Not a Reading setting
        SettingsStore::setFolderValue(*config(), QStringLiteral("home"), QStringLiteral("INBOX"),
            QStringLiteral("Shell/StartFolder"), QStringLiteral("INBOX"));
        config()->sync();
        ReadingGroup group(nullptr, m_context, nullptr);
        auto *summary = child<QLabel>(&group, QStringLiteral("overridesSummary"));
        QVERIFY(summary);
        QVERIFY2(summary->text().startsWith(QLatin1String("Replaced for 2 accounts and 1 folder")),
            qPrintable(summary->text()));

        // The note follows overrides saved while the dialog is open
        SettingsStore::setAccountValue(
            *config(), QStringLiteral("home"), QStringLiteral("Reading/MarkReadDelay"), QVariant());
        group.show();
        QVERIFY2(summary->text().startsWith(QLatin1String("Replaced for 1 account and 1 folder")),
            qPrintable(summary->text()));

        auto *show = child<QPushButton>(&group, QStringLiteral("showOverrides"));
        QVERIFY(show && show->isEnabled());
        show->click();
        QVERIFY(shown == UiUtils::SettingsSchema::Group::Accounts);

        m_context.showGroup = {};
        ReadingGroup alone(nullptr, m_context, nullptr);
        QVERIFY(!child<QPushButton>(&alone, QStringLiteral("showOverrides"))->isEnabled());
    }

    void accountsGroupExplainsUnlistedFoldersAndNotifications()
    {
        // Home is not connected, so none of its folders are known
        m_context.folders = [](const QString &accountId) {
            return accountId == QLatin1String("work") ? QStringList{QStringLiteral("INBOX")} : QStringList();
        };
        SettingsStore::setFolderValue(
            *config(), QStringLiteral("home"), QStringLiteral("Lists"), QStringLiteral("Reading/AutoMarkRead"), false);
        config()->sync();
        int configured = 0;
        m_context.configureNotifications = [&configured]() { ++configured; };

        AccountsGroup group(m_context, nullptr);
        auto *account = child<QComboBox>(&group, QStringLiteral("overrideAccount"));
        auto *scope = child<QComboBox>(&group, QStringLiteral("overrideScope"));
        auto *note = child<QLabel>(&group, QStringLiteral("overrideFoldersNote"));
        QVERIFY(account && scope && note);
        QCOMPARE(account->currentData().toString(), QStringLiteral("work"));
        QVERIFY(note->isHidden());

        account->setCurrentIndex(account->findData(QStringLiteral("home")));
        QVERIFY(!note->isHidden());
        QCOMPARE(note->text(),
            QStringLiteral("Connect the account to list its folders; folders that already have settings are "
                           "listed."));
        // The folder with settings of its own is still there
        QCOMPARE(scope->count(), 2);
        QCOMPARE(scope->itemData(1).toString(), QStringLiteral("Lists"));

        account->setCurrentIndex(account->findData(QStringLiteral("work")));
        QVERIFY(note->isHidden());

        auto *notifications = child<QPushButton>(&group, QStringLiteral("overridesConfigureNotifications"));
        QVERIFY(notifications && notifications->isEnabled());
        notifications->click();
        QCOMPARE(configured, 1);
        m_context.configureNotifications = {};
        AccountsGroup unhooked(m_context, nullptr);
        QVERIFY(!child<QPushButton>(&unhooked, QStringLiteral("overridesConfigureNotifications"))->isEnabled());
    }

    void overrideRowsFollowTheSchema()
    {
        AccountsGroup group(m_context, nullptr);
        auto *delay = child<QSpinBox>(&group, QStringLiteral("overrideValue-Reading/MarkReadDelay"));
        QVERIFY(delay);
        const auto *definition = UiUtils::SettingsSchema::definition(QStringLiteral("Reading/MarkReadDelay"));
        QCOMPARE(delay->minimum(), definition->minimum);
        QCOMPARE(delay->maximum(), definition->maximum);
        QCOMPARE(delay->suffix(), QStringLiteral(" s"));
        QVERIFY(!delay->specialValueText().isEmpty());

        // Each inherited row says whether the application's default or its own setting applies
        auto *note = child<QLabel>(&group, QStringLiteral("overrideNote-Reading/MarkReadDelay"));
        QVERIFY(note);
        QCOMPARE(note->text(), QStringLiteral("Inherited from the application default"));
        SettingsStore::setApplication(*config(), QStringLiteral("Reading/MarkReadDelay"), 4);
        SettingsStore::setAccountValue(
            *config(), QStringLiteral("work"), QStringLiteral("Reading/AutoMarkRead"), false);
        config()->sync();
        AccountsGroup again(m_context, nullptr);
        QCOMPARE(child<QLabel>(&again, QStringLiteral("overrideNote-Reading/MarkReadDelay"))->text(),
            QStringLiteral("Inherited from the application settings"));
        QCOMPARE(child<QLabel>(&again, QStringLiteral("overrideNote-Reading/AutoMarkRead"))->text(),
            QStringLiteral("Set for this account"));
        auto *scope = child<QComboBox>(&again, QStringLiteral("overrideScope"));
        scope->setCurrentIndex(scope->findData(QStringLiteral("Lists")));
        QCOMPARE(child<QLabel>(&again, QStringLiteral("overrideNote-Reading/AutoMarkRead"))->text(),
            QStringLiteral("Inherited from account Work"));
    }

    void largeAccountListsStayResponsive()
    {
        SettingsContext large;
        for (int i = 0; i < 500; ++i)
            large.accounts.append(
                SettingsContext::Account{QStringLiteral("account-%1").arg(i), QStringLiteral("Account %1").arg(i)});
        // Each folder read stands for a walk of the mailbox
        int reads = 0;
        large.folders = [&reads](const QString &) {
            ++reads;
            return QStringList{QStringLiteral("INBOX"), QStringLiteral("Lists"), QStringLiteral("Archive"),
                QStringLiteral("Projects")};
        };
        large.accountSettings = [](const QString &) -> QSettings * { return nullptr; };

        KPageWidget pages;
        pages.setFaceType(KPageView::List);
        QElapsedTimer timer;
        timer.start();
        auto *accounts = new AccountsGroup(large, nullptr);
        pages.addPage(accounts, QStringLiteral("Accounts"));
        pages.addPage(new SearchGroup(large, nullptr), QStringLiteral("Search"));
        pages.addPage(new ThemeGroup(large, nullptr), QStringLiteral("Appearance"));
        SettingsSearchField field(&pages);
        QVERIFY2(timer.elapsed() < 20000, qPrintable(QStringLiteral("Built in %1 ms").arg(timer.elapsed())));

        auto *account = child<QComboBox>(accounts, QStringLiteral("overrideAccount"));
        QVERIFY(account);
        QCOMPARE(account->count(), 500);
        QVERIFY(account->isEditable());
        QCOMPARE(reads, 1);
        // Switching accounts lists the folders of each account once
        for (const int index : {1, 0, 1, 0})
            account->setCurrentIndex(index);
        QCOMPARE(reads, 2);

        // A change not saved yet stays with its account while another account is shown
        account->setCurrentIndex(1);
        child<QCheckBox>(accounts, QStringLiteral("override-Reading/AutoMarkRead"))->setChecked(true);
        account->setCurrentIndex(0);
        account->setCurrentIndex(1);
        QVERIFY(child<QCheckBox>(accounts, QStringLiteral("override-Reading/AutoMarkRead"))->isChecked());

        QLineEdit *edit = field.lineEdit();
        timer.restart();
        edit->setText(QStringLiteral("zzqx"));
        QVERIFY2(timer.elapsed() < 5000, qPrintable(QStringLiteral("Searched in %1 ms").arg(timer.elapsed())));
        QCOMPARE(listedGroups(&pages), QStringList());
        QVERIFY(!field.noMatchNote()->isHidden());
        timer.restart();
        edit->clear();
        QVERIFY2(timer.elapsed() < 5000, qPrintable(QStringLiteral("Cleared in %1 ms").arg(timer.elapsed())));
        QCOMPARE(listedGroups(&pages),
            (QStringList{QStringLiteral("Accounts"), QStringLiteral("Search"), QStringLiteral("Appearance")}));
    }

    void typingNarrowsLongChoiceLists()
    {
        SettingsContext many;
        for (int i = 0; i < 12; ++i)
            many.accounts.append(
                SettingsContext::Account{QStringLiteral("account-%1").arg(i), QStringLiteral("Account %1").arg(i)});
        many.accountSettings = [](const QString &) -> QSettings * { return nullptr; };
        AccountsGroup group(many, nullptr);
        auto *account = child<QComboBox>(&group, QStringLiteral("overrideAccount"));
        QVERIFY(account);
        QVERIFY(account->isEditable());
        QCompleter *completer = account->completer();
        QVERIFY(completer);
        QCOMPARE(completer->filterMode(), Qt::MatchContains);
        QCOMPARE(completer->caseSensitivity(), Qt::CaseInsensitive);
        // "ACCOUNT 1" matches anywhere in a name, whatever the case: 1, 10 and 11
        completer->setCompletionPrefix(QStringLiteral("ACCOUNT 1"));
        QCOMPARE(completer->completionCount(), 3);

        QLineEdit *edit = account->lineEdit();
        edit->setText(QStringLiteral("Account 7"));
        QTest::keyClick(edit, Qt::Key_Return);
        QCOMPARE(account->currentIndex(), 7);
        // A name which matches nothing leaves the account as it was and does not stay in the box
        edit->setText(QStringLiteral("zzqx"));
        QTest::keyClick(edit, Qt::Key_Return);
        QCOMPARE(account->currentIndex(), 7);
        QCOMPARE(edit->text(), QStringLiteral("Account 7"));
        // Leaving the box with a name that matches nothing reverts it the same way
        edit->setText(QStringLiteral("zzqx"));
        QFocusEvent leave(QEvent::FocusOut, Qt::TabFocusReason);
        QCoreApplication::sendEvent(edit, &leave);
        QCOMPARE(account->currentIndex(), 7);
        QCOMPARE(edit->text(), QStringLiteral("Account 7"));
    }

    void integrationsExplainWhatIsMissing()
    {
        IntegrationsGroup group(m_context, nullptr);
        auto *calendar = child<QCheckBox>(&group, QStringLiteral("mailToCalendar"));
        auto *calendarReason = child<QLabel>(&group, QStringLiteral("mailToCalendarReason"));
        auto *notes = child<QCheckBox>(&group, QStringLiteral("mailToNotes"));
        auto *folder = child<QLineEdit>(&group, QStringLiteral("notesFolder"));
        QVERIFY(calendar && calendarReason && notes && folder);
        QVERIFY(!calendar->isEnabled());
        QVERIFY(!calendarReason->text().isEmpty());
        QVERIFY(!notes->isEnabled());

        const QString chosen = m_directory.filePath(QStringLiteral("Notes"));
        m_context.chooseFile = [&](QWidget *, const QString &, SettingsContext::FileMode mode, const QString &) {
            return mode == SettingsContext::FileMode::Directory ? chosen : QString();
        };
        child<QPushButton>(&group, QStringLiteral("chooseNotesFolder"))->click();
        QCOMPARE(folder->text(), chosen);
        QVERIFY(notes->isEnabled());
        notes->setChecked(true);
        QSettings unused;
        group.save(unused);
        QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Integrations/MailToNotes")), QVariant(true));
        QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Integrations/NotesFolder")).toString(), chosen);

        m_context.available = UiUtils::SettingsSchema::Feature::Calendar;
        IntegrationsGroup available(m_context, nullptr);
        QVERIFY(child<QCheckBox>(&available, QStringLiteral("mailToCalendar"))->isEnabled());
    }

    void integrationsConnectAndDisconnectNextcloud()
    {
        QList<SettingsContext::NextcloudAccount> accounts{{QStringLiteral("cloud"), QStringLiteral("Alice on cloud.example.com"), false},
                                                          {QStringLiteral("online"), QStringLiteral("Bob on example.org"), true}};
        int connects = 0;
        QStringList disconnected;
        bool confirmed = false;
        m_context.nextcloudAccounts = [&]() { return accounts; };
        m_context.connectNextcloud = [&](QWidget *, std::function<void()> changed) {
            ++connects;
            accounts.append({QStringLiteral("new"), QStringLiteral("Carol on cloud.example.com"), false});
            changed();
        };
        m_context.disconnectNextcloud = [&](QWidget *, const QString &id, std::function<void(const QString &)> done) {
            disconnected << id;
            accounts.removeIf([&id](const SettingsContext::NextcloudAccount &account) { return account.id == id; });
            done(QStringLiteral("The app password could not be revoked on the server."));
        };
        m_context.confirm = [&](QWidget *, const QString &, const QString &) { return confirmed; };

        IntegrationsGroup group(m_context, nullptr);
        auto *list = child<QListWidget>(&group, QStringLiteral("nextcloudAccountList"));
        auto *disconnect = child<QPushButton>(&group, QStringLiteral("disconnectNextcloud"));
        auto *status = child<QLabel>(&group, QStringLiteral("nextcloudStatus"));
        QVERIFY(list && disconnect && status);
        QCOMPARE(list->count(), 2);
        QCOMPARE(list->currentRow(), 0);
        QVERIFY(disconnect->isEnabled());
        list->setCurrentRow(1);
        QVERIFY(!disconnect->isEnabled());

        child<QPushButton>(&group, QStringLiteral("connectNextcloud"))->click();
        QCOMPARE(connects, 1);
        QCOMPARE(list->count(), 3);

        list->setCurrentRow(0);
        disconnect->click();
        QVERIFY(disconnected.isEmpty());
        confirmed = true;
        disconnect->click();
        QCOMPARE(disconnected, QStringList{QStringLiteral("cloud")});
        QCOMPARE(list->count(), 2);
        QVERIFY(!status->isHidden());
        QVERIFY(status->text().contains(QLatin1String("revoked")));
    }

    void notificationsPointToPlasmaSettings()
    {
        // kcm_notifications opens on the notifyrc that is installed as plasma-impresario.notifyrc
        QCOMPARE(plasmaNotificationSettingsArguments(),
            (QStringList{QStringLiteral("kcm_notifications"), QStringLiteral("--args"),
                QStringLiteral("--notifyrc plasma-impresario")}));

        int configured = 0;
        int opened = 0;
        m_context.configureNotifications = [&]() { ++configured; };
        m_context.plasmaNotificationSettings = [&]() { ++opened; };
        {
            NotificationsGroup group(nullptr, m_context, nullptr);
            auto *configure = child<QPushButton>(&group, QStringLiteral("configureNotifications"));
            auto *plasma = child<QPushButton>(&group, QStringLiteral("plasmaNotificationSettings"));
            auto *reason = child<QLabel>(&group, QStringLiteral("plasmaNotificationSettingsReason"));
            QVERIFY(configure && plasma && reason);
            QVERIFY(plasma->isEnabled());
            QVERIFY(reason->isHidden());
            plasma->click();
            QCOMPARE(opened, 1);
            QCOMPARE(configured, 0);
            configure->click();
            QCOMPARE(configured, 1);

            // The notes say what each place configures, and nothing the dialogs do not offer
            QStringList notes;
            for (const QLabel *label : group.findChildren<QLabel *>())
                notes << label->text();
            const QString text = notes.join(QLatin1Char('\n'));
            QVERIFY(!text.contains(QLatin1String("quiet hours")));
            QVERIFY(text.contains(QLatin1String("whether senders and subjects are shown")));
            QVERIFY(text.contains(
                QLatin1String("Popups, sounds and Do Not Disturb are set in Plasma's notification settings")));
        }

        // Without kcmshell6 the button is disabled and the page says why
        m_context.plasmaNotificationSettings = nullptr;
        NotificationsGroup group(nullptr, m_context, nullptr);
        auto *plasma = child<QPushButton>(&group, QStringLiteral("plasmaNotificationSettings"));
        auto *reason = child<QLabel>(&group, QStringLiteral("plasmaNotificationSettingsReason"));
        QVERIFY(plasma && reason);
        QVERIFY(!plasma->isEnabled());
        QVERIFY(!reason->isHidden());
        QVERIFY(reason->text().contains(QLatin1String("kcmshell6")));
        plasma->click();
        QCOMPARE(opened, 1);
    }

    void searchFindsGroupsByTheTextOfTheirOptions()
    {
        KPageWidget pages;
        pages.setFaceType(KPageView::List);
        pages.addPage(new ReadingGroup(nullptr, m_context, nullptr), QStringLiteral("Reading"));
        KPageWidgetItem *search = pages.addPage(new SearchGroup(m_context, nullptr), QStringLiteral("Search"));
        pages.addPage(new IntegrationsGroup(m_context, nullptr), QStringLiteral("Integrations"));
        KPageWidgetItem *keyboard = pages.addPage(new KeyboardGroup(m_context, nullptr), QStringLiteral("Keyboard"));
        SettingsSearchField field(&pages);
        QLineEdit *edit = field.lineEdit();
        QVERIFY(!edit->accessibleName().isEmpty());
        QVERIFY(!edit->placeholderText().isEmpty());
        // KPageView's own field, which would filter by other rules, is hidden
        const auto *model = qobject_cast<KPageWidgetModel *>(pages.model());
        for (const QLineEdit *other : pages.findChildren<QLineEdit *>()) {
            bool onAPage = false;
            for (int row = 0; row < model->rowCount(); ++row)
                onAPage = onAPage || model->item(model->index(row, 0))->widget()->isAncestorOf(other);
            QVERIFY(other == edit || onAPage || other->isHidden());
        }
        const QStringList all{QStringLiteral("Reading"), QStringLiteral("Search"), QStringLiteral("Integrations"),
            QStringLiteral("Keyboard")};
        QCOMPARE(listedGroups(&pages), all);

        pages.setCurrentPage(search);
        // An option's label, in another case, moves to the only group which has it
        edit->setText(QStringLiteral("VIM"));
        QCOMPARE(listedGroups(&pages), QStringList{QStringLiteral("Keyboard")});
        QCOMPARE(pages.currentPage(), keyboard);
        QVERIFY(field.noMatchNote()->isHidden());
        // A section title, a choice of a combo box and words of two options of one group
        edit->setText(QStringLiteral("offline index"));
        QCOMPARE(listedGroups(&pages), QStringList{QStringLiteral("Search")});
        edit->setText(QStringLiteral("server while online"));
        QCOMPARE(listedGroups(&pages), QStringList{QStringLiteral("Search")});
        edit->setText(QStringLiteral("suggest remember"));
        QCOMPARE(listedGroups(&pages), QStringList{QStringLiteral("Search")});
        // Accents and punctuation do not matter
        edit->setText(QStringLiteral("vím-style"));
        QCOMPARE(listedGroups(&pages), QStringList{QStringLiteral("Keyboard")});
        // A group's title
        edit->setText(QStringLiteral("integr"));
        QCOMPARE(listedGroups(&pages), QStringList{QStringLiteral("Integrations")});
        // The reason shown for a missing calendar application is found while it is shown
        edit->setText(QStringLiteral("no application is set up"));
        QCOMPARE(listedGroups(&pages), QStringList{QStringLiteral("Integrations")});

        // Clearing lists every group again and keeps the group shown
        edit->clear();
        QCOMPARE(listedGroups(&pages), all);
        QCOMPARE(pages.currentPage()->name(), QStringLiteral("Integrations"));
        QVERIFY(field.noMatchNote()->isHidden());
        QVERIFY(edit->accessibleDescription().isEmpty());
    }

    void searchWithoutMatchesSaysSo()
    {
        KPageWidget pages;
        pages.setFaceType(KPageView::List);
        pages.addPage(new SearchGroup(m_context, nullptr), QStringLiteral("Search"));
        pages.addPage(new KeyboardGroup(m_context, nullptr), QStringLiteral("Keyboard"));
        SettingsSearchField field(&pages);
        QVERIFY(field.isInPageView() || !field.parentWidget());
        field.lineEdit()->setText(QStringLiteral("  zzqx  "));
        QCOMPARE(listedGroups(&pages), QStringList());
        QLabel *note = field.noMatchNote();
        QVERIFY(!note->isHidden());
        QVERIFY2(note->text().contains(QStringLiteral("“zzqx”")), qPrintable(note->text()));
        // Screen readers hear it with the field
        QCOMPARE(field.lineEdit()->accessibleDescription(), note->text());

        // Hidden widgets, such as a note that is not shown now, are not searched
        auto *hidden = new QLabel(QStringLiteral("Zzqx hidden note"), pages.currentPage()->widget());
        hidden->hide();
        field.filter();
        QCOMPARE(listedGroups(&pages), QStringList());
        hidden->show();
        field.filter();
        QCOMPARE(listedGroups(&pages).size(), 1);
        QVERIFY(note->isHidden());

        field.lineEdit()->clear();
        QCOMPARE(listedGroups(&pages), (QStringList{QStringLiteral("Search"), QStringLiteral("Keyboard")}));
        QVERIFY(note->isHidden());
    }

    void searchResetRestoresDefaultsAndKeepsTheRest()
    {
        using UiUtils::SettingsSchema::Group;
        const auto cfg = config();
        SettingsStore::setApplication(*cfg, QStringLiteral("Search/DefaultPlaces"), QStringLiteral("all"));
        SettingsStore::setApplication(*cfg, QStringLiteral("Search/UseIndex"), QStringLiteral("server"));
        SettingsStore::setApplication(*cfg, QStringLiteral("Search/HistoryLimit"), 50);
        SettingsStore::setApplication(*cfg, QStringLiteral("QuickSearch/RememberSearches"), false);
        SettingsStore::setApplication(*cfg, QStringLiteral("QuickSearch/SuggestWhileTyping"), false);
        SettingsStore::setApplication(*cfg, QStringLiteral("QuickSearch/AllowRawSearch"), true);
        SettingsStore::setApplication(*cfg, QStringLiteral("Reading/AutoMarkRead"), false);
        cfg->sync();
        KConfigGroup history = KSharedConfig::openStateConfig()->group(QStringLiteral("SearchHistory"));
        history.writeEntry("Test", QStringList{QStringLiteral("from:alice")});
        history.sync();
        m_work->setValue(Common::SettingsNames::searchIndexKey, true);

        bool answer = false;
        m_context.confirm = [&](QWidget *, const QString &, const QString &) { return answer; };
        SearchGroup group(m_context, nullptr);
        auto *places = child<QComboBox>(&group, QStringLiteral("searchPlaces"));
        auto *limit = child<QSpinBox>(&group, QStringLiteral("searchHistoryLimit"));
        auto *remember = child<QCheckBox>(&group, QStringLiteral("searchRemember"));
        QCOMPARE(places->currentData().toString(), QStringLiteral("all"));
        QCOMPARE(limit->value(), 50);

        // Declined, nothing changes
        child<QPushButton>(&group, QStringLiteral("resetSearch"))->click();
        QCOMPARE(limit->value(), 50);
        QSettings unused;
        group.save(unused);
        QCOMPARE(SettingsStore::value(*cfg, QStringLiteral("Search/HistoryLimit")), QVariant(50));

        // Accepted, the page shows the defaults at once and saving leaves them unset
        answer = true;
        child<QPushButton>(&group, QStringLiteral("resetSearch"))->click();
        QCOMPARE(places->currentData().toString(), QStringLiteral("current"));
        QCOMPARE(limit->value(), 20);
        QVERIFY(remember->isChecked());
        group.save(unused);
        for (const auto &definition : UiUtils::SettingsSchema::definitions(Group::Search)) {
            QVERIFY2(!KConfigGroup(cfg, UiUtils::SettingsSchema::configGroup(definition.key))
                         .hasKey(UiUtils::SettingsSchema::configEntry(definition.key)),
                qPrintable(definition.key));
            QCOMPARE(SettingsStore::value(*cfg, definition.key), definition.defaultValue);
        }
        // Other groups, the history and each account's index are kept
        QCOMPARE(SettingsStore::value(*cfg, QStringLiteral("Reading/AutoMarkRead")), QVariant(false));
        QCOMPARE(
            KSharedConfig::openStateConfig()->group(QStringLiteral("SearchHistory")).readEntry("Test", QStringList()),
            QStringList{QStringLiteral("from:alice")});
        QVERIFY(m_work->value(Common::SettingsNames::searchIndexKey).toBool());

        SearchGroup again(m_context, nullptr);
        QCOMPARE(child<QSpinBox>(&again, QStringLiteral("searchHistoryLimit"))->value(), 20);
        QCOMPARE(child<QComboBox>(&again, QStringLiteral("searchPlaces"))->currentData().toString(),
            QStringLiteral("current"));
    }

    void unavailableIntegrationsSayWhy()
    {
        using UiUtils::SettingsSchema::Feature;
        namespace Schema = UiUtils::SettingsSchema;
        // Each setting which needs an integration, with its editor and the note giving the reason
        const QHash<QString, std::pair<QString, QString>> gated{
            {QStringLiteral("Integrations/MailToCalendar"),
                {QStringLiteral("mailToCalendar"), QStringLiteral("mailToCalendarReason")}},
            {QStringLiteral("Integrations/MailToNotes"),
                {QStringLiteral("mailToNotes"), QStringLiteral("mailToNotesReason")}},
            {QStringLiteral("Workspaces/FollowActivity"),
                {QStringLiteral("followActivity"), QStringLiteral("followActivityReason")}},
        };
        QStringList required;
        for (const auto &definition : Schema::definitions()) {
            if (definition.requirement != Feature::None)
                required << definition.key;
        }
        required.sort();
        QStringList covered = gated.keys();
        covered.sort();
        QCOMPARE(covered, required);

        SettingsStore::setApplication(*config(), QStringLiteral("Integrations/MailToCalendar"), false);
        config()->sync();
        const auto pageFor = [this](Schema::Group group) -> std::unique_ptr<SettingsGroupPage> {
            if (group == Schema::Group::Integrations)
                return std::make_unique<IntegrationsGroup>(m_context, nullptr);
            return std::make_unique<WorkspacesGroup>(m_context, nullptr);
        };
        for (auto it = gated.cbegin(); it != gated.cend(); ++it) {
            const Schema::Definition *definition = Schema::definition(it.key());
            const auto page = pageFor(definition->group);
            auto *editor = child<QWidget>(page.get(), it->first);
            auto *reason = child<QLabel>(page.get(), it->second);
            QVERIFY2(editor && reason, qPrintable(it.key()));
            QVERIFY2(!editor->isEnabled(), qPrintable(it.key()));
            QVERIFY2(reason->isVisibleTo(page.get()), qPrintable(it.key()));
            QCOMPARE(reason->text(), Schema::unavailableReason(definition->requirement));
        }

        // Options which depend on the same integrations say so too
        {
            IntegrationsGroup integrations(m_context, nullptr);
            QVERIFY(!child<QCheckBox>(&integrations, QStringLiteral("workContext"))->isEnabled());
            auto *workContextReason = child<QLabel>(&integrations, QStringLiteral("workContextReason"));
            QVERIFY(workContextReason->isVisibleTo(&integrations));
            QCOMPARE(workContextReason->text(), Schema::unavailableReason(Feature::Notes));
            // The stored choice is kept while its integration is missing
            QVERIFY(!child<QCheckBox>(&integrations, QStringLiteral("mailToCalendar"))->isChecked());
            QSettings unused;
            integrations.save(unused);
            QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Integrations/MailToCalendar")), QVariant(false));
            QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Integrations/MailToNotes")), QVariant(true));
        }
        {
            WorkspacesGroup workspaces(m_context, nullptr);
            auto *activity = child<QComboBox>(&workspaces, QStringLiteral("workspaceActivity"));
            QVERIFY(!activity->isEnabled());
            QCOMPARE(activity->toolTip(), Schema::unavailableReason(Feature::Activities));
            QCOMPARE(activity->accessibleDescription(), activity->toolTip());
        }

        // With every integration available, the editors are enabled and no reason is shown
        m_context.available = Feature::Calendar | Feature::Notes | Feature::Activities;
        m_context.activitiesAvailable = true;
        for (auto it = gated.cbegin(); it != gated.cend(); ++it) {
            const auto page = pageFor(Schema::definition(it.key())->group);
            QVERIFY2(child<QWidget>(page.get(), it->first)->isEnabled(), qPrintable(it.key()));
            const auto *reason = page->findChild<QLabel *>(it->second);
            QVERIFY2(!reason || !reason->isVisibleTo(page.get()), qPrintable(it.key()));
        }
        IntegrationsGroup integrations(m_context, nullptr);
        QVERIFY(child<QCheckBox>(&integrations, QStringLiteral("workContext"))->isEnabled());
        QVERIFY(!child<QLabel>(&integrations, QStringLiteral("workContextReason"))->isVisibleTo(&integrations));
        WorkspacesGroup workspaces(m_context, nullptr);
        QVERIFY(child<QComboBox>(&workspaces, QStringLiteral("workspaceActivity"))->toolTip().isEmpty());
    }

    void searchHooksAndIndexedAccounts()
    {
        int cleared = 0;
        QWidget *managedOver = nullptr;
        m_context.clearSearchHistory = [&]() { ++cleared; };
        m_context.manageSearchIndex = [&](QWidget *parent) { managedOver = parent; };
        SearchGroup group(m_context, nullptr);
        child<QPushButton>(&group, QStringLiteral("clearSearchHistory"))->click();
        child<QPushButton>(&group, QStringLiteral("manageSearchIndex"))->click();
        QCOMPARE(cleared, 1);
        QCOMPARE(managedOver, &group);

        // Only accounts with settings are listed
        auto *accounts = child<QTableWidget>(&group, QStringLiteral("searchIndexedAccounts"));
        QCOMPARE(accounts->rowCount(), 1);
        accounts->item(0, 1)->setCheckState(Qt::Checked);
        QVERIFY(accounts->item(0, 2)->flags() & Qt::ItemIsEnabled);
        child<QComboBox>(&group, QStringLiteral("searchPlaces"))->setCurrentIndex(2);
        QSettings unused;
        group.save(unused);
        QVERIFY(m_work->value(Common::SettingsNames::searchIndexKey).toBool());
        QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Search/DefaultPlaces")).toString(),
                 QStringLiteral("all"));

        // Reset asks first, and then leaves the defaults unset
        bool asked = false;
        m_context.confirm = [&](QWidget *, const QString &, const QString &) {
            asked = true;
            return true;
        };
        child<QPushButton>(&group, QStringLiteral("resetSearch"))->click();
        QVERIFY(asked);
        group.save(unused);
        QVERIFY(!KConfigGroup(config(), QStringLiteral("Search")).hasKey("DefaultPlaces"));
    }

    void workspacesAreEditedAndSaved()
    {
        WorkspacesGroup group(m_context, nullptr);
        auto *list = child<QListWidget>(&group, QStringLiteral("workspaceList"));
        QCOMPARE(list->count(), 0);
        QVERIFY(!child<QCheckBox>(&group, QStringLiteral("followActivity"))->isEnabled());
        child<QPushButton>(&group, QStringLiteral("addWorkspace"))->click();
        QCOMPARE(list->count(), 1);
        auto *name = child<QLineEdit>(&group, QStringLiteral("workspaceName"));
        name->setText(QStringLiteral("Office"));
        emit name->textEdited(name->text());
        auto *accounts = child<QListWidget>(&group, QStringLiteral("workspaceAccounts"));
        QCOMPARE(accounts->count(), 2);
        accounts->item(0)->setCheckState(Qt::Checked);
        QCOMPARE(list->item(0)->text(), QStringLiteral("Office"));

        QSettings unused;
        group.save(unused);
        const auto saved = SettingsStore::workspaces(*config());
        QCOMPARE(saved.size(), 1);
        QCOMPARE(saved.first().name, QStringLiteral("Office"));
        QCOMPARE(saved.first().accounts, QStringList{QStringLiteral("work")});
        QCOMPARE(saved.first().appearance, UiUtils::Workspaces::Workspace::Appearance::None);
    }

    void workspaceAppearanceIsAttached()
    {
        UiUtils::Theme::Values global;
        global.insert(QStringLiteral("MessageListStyle"), QStringLiteral("Cards"));
        SettingsStore::setTheme(*config(), global);
        UiUtils::ThemeProfiles::Profile calm = UiUtils::ThemeProfiles::fromValues(QStringLiteral("Calm"), {});
        calm.id = QStringLiteral("calm");
        SettingsStore::setThemeProfiles(*config(), {calm});
        UiUtils::Workspaces::Workspace office;
        office.id = QStringLiteral("office");
        office.name = QStringLiteral("Office");
        office.accounts = {QStringLiteral("work")};
        office.appearance = UiUtils::Workspaces::Workspace::Appearance::All;
        office.themeProfile = QStringLiteral("gone");
        SettingsStore::setWorkspaces(*config(), {office});
        config()->sync();

        WorkspacesGroup group(m_context, nullptr);
        auto *profile = child<QComboBox>(&group, QStringLiteral("workspaceThemeProfile"));
        QVERIFY(profile);
        QCOMPARE(profile->currentData().toString(), QStringLiteral("gone"));
        QVERIFY(!child<QLabel>(&group, QStringLiteral("workspaceProblems"))->text().isEmpty());
        profile->setCurrentIndex(profile->findData(QStringLiteral("calm")));

        auto *mode = child<QComboBox>(&group, QStringLiteral("workspaceAppearance"));
        mode->setCurrentIndex(mode->findData(static_cast<int>(UiUtils::Workspaces::Workspace::Appearance::Selected)));
        auto *options = child<QListWidget>(&group, QStringLiteral("workspaceAppearanceOptions"));
        QCOMPARE(options->count(), UiUtils::Theme::overrideEntries().size());
        for (int i = 0; i < options->count(); ++i) {
            if (options->item(i)->data(Qt::UserRole).toString() == QLatin1String("MessageListStyle"))
                options->item(i)->setCheckState(Qt::Checked);
        }
        auto *clear = child<QPushButton>(&group, QStringLiteral("clearWorkspaceOverrides"));
        QVERIFY(!clear->isEnabled());
        child<QPushButton>(&group, QStringLiteral("captureWorkspaceAppearance"))->click();
        QVERIFY(clear->isEnabled());

        QSettings unused;
        group.save(unused);
        const auto saved = SettingsStore::workspaces(*config());
        QCOMPARE(saved.size(), 1);
        QCOMPARE(saved.first().appearance, UiUtils::Workspaces::Workspace::Appearance::Selected);
        QCOMPARE(saved.first().themeProfile, QStringLiteral("calm"));
        QCOMPARE(saved.first().selectedAppearance, QStringList{QStringLiteral("MessageListStyle")});
        QCOMPARE(saved.first().appearanceOverrides.value(QStringLiteral("MessageListStyle")).toString(),
                 QStringLiteral("Cards"));
    }

    void everyThemeOptionHasALabel()
    {
        for (const QString &entry : UiUtils::Theme::entries())
            QVERIFY2(ThemeGroup::optionLabel(entry) != entry, qPrintable(entry));
    }

    void keymapExportImportAndUndo()
    {
        const QString exported = m_directory.filePath(QStringLiteral("exported.keymap.json"));
        QString next;
        m_context.chooseFile = [&](QWidget *, const QString &, SettingsContext::FileMode, const QString &) {
            return next;
        };
        bool confirmed = false;
        m_context.confirm = [&](QWidget *, const QString &, const QString &) {
            confirmed = true;
            return true;
        };
        KeyboardGroup group(m_context, nullptr);
        auto *vimMode = child<QCheckBox>(&group, QStringLiteral("vimMode"));
        auto *undo = child<QPushButton>(&group, QStringLiteral("undoKeymapImport"));
        QVERIFY(vimMode && undo);
        QVERIFY(!vimMode->isChecked());
        QVERIFY(!undo->isEnabled());

        next = exported;
        child<QPushButton>(&group, QStringLiteral("exportKeymap"))->click();
        QFile file(exported);
        QVERIFY(file.open(QIODevice::ReadOnly));
        auto parsed = UiUtils::Keymap::fromJson(file.readAll());
        file.close();
        QVERIFY(parsed.profile);
        QVERIFY(!parsed.profile->vimMode);

        // Importing the same keymap changes nothing and asks nothing
        child<QPushButton>(&group, QStringLiteral("importKeymap"))->click();
        QVERIFY(!confirmed);

        UiUtils::Keymap::Profile changed = *parsed.profile;
        changed.vimMode = true;
        changed.timeout = 1500;
        const QString incoming = m_directory.filePath(QStringLiteral("incoming.keymap.json"));
        QFile incomingFile(incoming);
        QVERIFY(incomingFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
        incomingFile.write(UiUtils::Keymap::toJson(changed));
        incomingFile.close();
        next = incoming;
        child<QPushButton>(&group, QStringLiteral("importKeymap"))->click();
        QVERIFY(confirmed);
        QVERIFY(vimMode->isChecked());
        QCOMPARE(child<QSpinBox>(&group, QStringLiteral("vimTimeout"))->value(), 1500);
        QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Keyboard/VimMode")), QVariant(true));
        QVERIFY(undo->isEnabled());

        undo->click();
        QVERIFY(!vimMode->isChecked());
        QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Keyboard/VimMode")), QVariant(false));
    }

    void keymapsAreExchangedWithPlasmaOpus()
    {
        QString next;
        QString suggested;
        m_context.chooseFile = [&](QWidget *, const QString &, SettingsContext::FileMode, const QString &name) {
            suggested = name;
            return next;
        };
        QString asked;
        m_context.confirm = [&](QWidget *, const QString &, const QString &text) {
            asked = text;
            return true;
        };
        KeyboardGroup group(m_context, nullptr);
        auto *vimMode = child<QCheckBox>(&group, QStringLiteral("vimMode"));
        auto *timeout = child<QSpinBox>(&group, QStringLiteral("vimTimeout"));
        QVERIFY(vimMode && timeout);
        timeout->setValue(1500);

        next = m_directory.filePath(QStringLiteral("for-opus.json"));
        child<QPushButton>(&group, QStringLiteral("exportOpusKeymap"))->click();
        QCOMPARE(suggested, QStringLiteral("plasma-opus-keymap.json"));
        QFile file(next);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
        QCOMPARE(root.value(QStringLiteral("format")).toString(), QStringLiteral("plasma-opus-keymap"));
        QCOMPARE(root.value(QStringLiteral("application")).toString(), QStringLiteral("opus-file-manager"));
        QCOMPARE(root.value(QStringLiteral("settings")).toObject().value(QStringLiteral("KeySequenceTimeout")),
                 QJsonValue(1500));

        // A keymap exported by Plasma Opus, with its window shortcuts and settings that have no counterpart here
        next = m_directory.filePath(QStringLiteral("from-opus.json"));
        QFile opus(next);
        QVERIFY(opus.open(QIODevice::WriteOnly | QIODevice::Truncate));
        opus.write(R"({"format":"plasma-opus-keymap","version":1,"application":"opus-file-manager",
            "actions":{"open_gallery":["F9"]},
            "settings":{"YaziKeyPreset":"Vim","VimNavigation":true,"KeySequenceTimeout":0}})");
        opus.close();
        child<QPushButton>(&group, QStringLiteral("importKeymap"))->click();
        QVERIFY(asked.contains(QLatin1String("open_gallery")));
        QVERIFY(asked.contains(QLatin1String("YaziKeyPreset")));
        QVERIFY(asked.contains(QString::number(UiUtils::Keymap::MaximumTimeout)));
        QVERIFY(vimMode->isChecked());
        QCOMPARE(timeout->value(), UiUtils::Keymap::MaximumTimeout);
        QCOMPARE(SettingsStore::value(*config(), QStringLiteral("Keyboard/VimMode")), QVariant(true));
        QVERIFY(child<QPushButton>(&group, QStringLiteral("undoKeymapImport"))->isEnabled());
    }

    void themeOptionsProfilesAndRulesAreSaved()
    {
        m_context.confirm = [](QWidget *, const QString &, const QString &) { return true; };
        m_context.chooseFile = [](QWidget *, const QString &, SettingsContext::FileMode, const QString &) {
            return QString();
        };
        ThemeGroup group(m_context, nullptr);
        child<QCheckBox>(&group, QStringLiteral("livePreview"))->setChecked(false);
        auto *stripes = child<QCheckBox>(&group, QStringLiteral("theme-StripeRows"));
        auto *blur = child<QCheckBox>(&group, QStringLiteral("theme-BackgroundBlur"));
        QVERIFY(stripes && blur);
        QVERIFY(stripes->isChecked());
        QVERIFY(!blur->isChecked());
        stripes->setChecked(false);
        blur->setChecked(true);
        QCOMPARE(UiUtils::Theme::value(group.values(), QStringLiteral("StripeRows")), QVariant(false));

        child<QLineEdit>(&group, QStringLiteral("profileName"))->setText(QStringLiteral("Calm"));
        child<QPushButton>(&group, QStringLiteral("saveProfile"))->click();
        QCOMPARE(child<QListWidget>(&group, QStringLiteral("themeProfiles"))->count(), 1);

        child<QLineEdit>(&group, QStringLiteral("rulePattern"))->setText(QStringLiteral("Lists"));
        child<QPushButton>(&group, QStringLiteral("addFolderRule"))->click();
        QCOMPARE(child<QListWidget>(&group, QStringLiteral("folderColorRules"))->count(), 1);

        QSettings unused;
        group.save(unused);
        const UiUtils::Theme::Values saved = SettingsStore::theme(*config());
        QCOMPARE(UiUtils::Theme::value(saved, QStringLiteral("StripeRows")), QVariant(false));
        QCOMPARE(UiUtils::Theme::value(saved, QStringLiteral("BackgroundBlur")), QVariant(true));
        const auto profiles = SettingsStore::themeProfiles(*config());
        QCOMPARE(profiles.size(), 1);
        QCOMPARE(profiles.first().name, QStringLiteral("Calm"));
        QCOMPARE(UiUtils::Theme::value(profiles.first().values, QStringLiteral("StripeRows")), QVariant(false));
        const auto rules = SettingsStore::folderColors(*config()).rules;
        QCOMPARE(rules.size(), 1);
        QCOMPARE(rules.first().pattern, QStringLiteral("Lists"));
    }

    void followedThemeExplainsWhenItCannotBeUsed()
    {
        // A missing followed file says that the options stay as they were last applied
        SettingsStore::setFollowedTheme(*config(), m_directory.filePath(QStringLiteral("gone.json")));
        config()->sync();
        {
            ThemeGroup group(m_context, nullptr);
            QVERIFY(child<QLabel>(&group, QStringLiteral("profileStatus"))->text().contains(QStringLiteral("missing")));
        }

        // A file from a newer format is refused and explained
        const QString newer = m_directory.filePath(QStringLiteral("newer.json"));
        QFile file(newer);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(R"({"format":"plasma-opus-theme","version":2,"name":"Future","appearance":{}})");
        file.close();
        SettingsStore::setFollowedTheme(*config(), newer);
        config()->sync();
        {
            ThemeGroup group(m_context, nullptr);
            const QString status = child<QLabel>(&group, QStringLiteral("profileStatus"))->text();
            QVERIFY(status.contains(QStringLiteral("cannot be used")));
            QVERIFY(status.contains(QStringLiteral("newer")));
        }

        // A readable file explains nothing
        const QString readable = m_directory.filePath(QStringLiteral("readable.json"));
        QFile good(readable);
        QVERIFY(good.open(QIODevice::WriteOnly));
        good.write(R"({"format":"plasma-impresario-theme","version":1,"name":"Calm","appearance":{}})");
        good.close();
        SettingsStore::setFollowedTheme(*config(), readable);
        config()->sync();
        ThemeGroup group(m_context, nullptr);
        QVERIFY(child<QLabel>(&group, QStringLiteral("profileStatus"))->text().isEmpty());
        SettingsStore::setFollowedTheme(*config(), QString());
        config()->sync();
    }

    void themeMarkersShowLayersAndReset()
    {
        // The global theme profile, a workspace's theme profile and its overrides
        auto cfg = config();
        SettingsStore::setTheme(*cfg, {{QStringLiteral("Dividers"), QStringLiteral("Thin")},
                                       {QStringLiteral("CornerRadius"), QStringLiteral("Medium")},
                                       {QStringLiteral("BackgroundBlur"), true},
                                       {QStringLiteral("UseCustomStyleSheet"), true},
                                       {QStringLiteral("CustomStyleSheet"), QStringLiteral("QLabel { color: red; }")}});
        SettingsStore::setThemeProfiles(*cfg, {{QStringLiteral("p"),
                                                QStringLiteral("Calm"),
                                                {{QStringLiteral("Dividers"), QStringLiteral("Hidden")},
                                                 {QStringLiteral("StripeRows"), false}}}});
        UiUtils::Workspaces::Workspace work;
        work.id = QStringLiteral("w");
        work.name = QStringLiteral("Office");
        work.accounts = {QStringLiteral("work")};
        work.appearance = UiUtils::Workspaces::Workspace::Appearance::Selected;
        work.themeProfile = QStringLiteral("p");
        work.selectedAppearance = {QStringLiteral("Dividers"), QStringLiteral("CornerRadius")};
        work.appearanceOverrides = {{QStringLiteral("CornerRadius"), QStringLiteral("Large")}};
        SettingsStore::setWorkspaces(*cfg, {work});
        cfg->sync();
        m_context.activeWorkspace = QStringLiteral("w");
        m_context.confirm = [](QWidget *, const QString &, const QString &) { return true; };

        ThemeGroup group(m_context, nullptr);
        child<QCheckBox>(&group, QStringLiteral("livePreview"))->setChecked(false);
        const auto source = [&group](const char *entry) {
            return child<QLabel>(&group, QLatin1String("themeSource-") + QLatin1String(entry));
        };
        const auto reset = [&group](const char *entry) {
            return child<QPushButton>(&group, QLatin1String("themeReset-") + QLatin1String(entry));
        };
        // Every layer is named in text, with an accessible description, and Plasma's values are not marked
        QVERIFY(source("CornerRadius")->text().contains(QLatin1String("Workspace override: Office")));
        QVERIFY(!source("CornerRadius")->accessibleDescription().isEmpty());
        QVERIFY(reset("CornerRadius")->accessibleName().contains(QLatin1String("Office")));
        QVERIFY(source("Dividers")->text().contains(QLatin1String("theme profile Calm")));
        QVERIFY(source("BackgroundBlur")->text().contains(QLatin1String("Global theme profile")));
        QVERIFY(source("CustomStyleSheet")->text().contains(QLatin1String("Custom stylesheet")));
        QVERIFY(source("StripeRows")->isHidden());
        QVERIFY(reset("StripeRows")->isHidden());
        QVERIFY(child<QLabel>(&group, QStringLiteral("themeSuspended-BackgroundBlur"))->isHidden());

        // Down one layer at a time: the workspace's override, the option it selected from its profile, then the
        // global value
        reset("CornerRadius")->click();
        QVERIFY(source("CornerRadius")->text().contains(QLatin1String("theme profile Calm")));
        reset("CornerRadius")->click();
        QVERIFY(source("CornerRadius")->text().contains(QLatin1String("Global theme profile")));
        QCOMPARE(child<QComboBox>(&group, QStringLiteral("theme-CornerRadius"))->currentData().toString(),
                 QStringLiteral("Medium"));
        reset("CornerRadius")->click();
        QVERIFY(source("CornerRadius")->isHidden());
        QCOMPARE(child<QComboBox>(&group, QStringLiteral("theme-CornerRadius"))->currentData().toString(),
                 QStringLiteral("FollowStyle"));
        // The profile's value, then the global one shows through
        reset("Dividers")->click();
        QVERIFY(source("Dividers")->text().contains(QLatin1String("Global theme profile")));

        QSettings unused;
        group.save(unused);
        // The selected options were deselected; the shared profile is unchanged
        work = SettingsStore::workspaces(*config()).constFirst();
        QVERIFY(work.appearanceOverrides.isEmpty());
        QVERIFY(work.selectedAppearance.isEmpty());
        QCOMPARE(UiUtils::Theme::value(SettingsStore::themeProfiles(*config()).constFirst().values,
                                       QStringLiteral("Dividers"))
                     .toString(),
                 QStringLiteral("Hidden"));
        const UiUtils::Theme::Values saved = SettingsStore::theme(*config());
        QCOMPARE(UiUtils::Theme::value(saved, QStringLiteral("CornerRadius")).toString(), QStringLiteral("FollowStyle"));
        QCOMPARE(UiUtils::Theme::value(saved, QStringLiteral("Dividers")).toString(), QStringLiteral("Thin"));

        // With the whole profile, a reset returns the profile's value to Plasma's, after asking
        work.appearance = UiUtils::Workspaces::Workspace::Appearance::All;
        SettingsStore::setWorkspaces(*config(), {work});
        config()->sync();
        bool asked = false;
        m_context.confirm = [&asked](QWidget *, const QString &, const QString &) { return asked = true; };
        ThemeGroup whole(m_context, nullptr);
        auto *stripes = child<QLabel>(&whole, QStringLiteral("themeSource-StripeRows"));
        QVERIFY(stripes->text().contains(QLatin1String("theme profile Calm")));
        child<QPushButton>(&whole, QStringLiteral("themeReset-StripeRows"))->click();
        QVERIFY(asked);
        QVERIFY(stripes->isHidden());
        whole.save(unused);
        QCOMPARE(UiUtils::Theme::value(SettingsStore::themeProfiles(*config()).constFirst().values,
                                       QStringLiteral("StripeRows")),
                 QVariant(true));
    }

    void themeResetSurvivesTheWorkspacesSave()
    {
        UiUtils::Workspaces::Workspace work;
        work.id = QStringLiteral("w");
        work.name = QStringLiteral("Office");
        work.appearance = UiUtils::Workspaces::Workspace::Appearance::All;
        work.appearanceOverrides = {{QStringLiteral("Dividers"), QStringLiteral("Hidden")}};
        SettingsStore::setWorkspaces(*config(), {work});
        config()->sync();
        m_context.activeWorkspace = QStringLiteral("w");

        // Wired as the dialog does, and saved in its order: the Themes group first
        ThemeGroup themes(m_context, nullptr);
        WorkspacesGroup workspaces(m_context, nullptr);
        themes.setWorkspaces([&workspaces]() { return workspaces.workspaces(); },
                             [&workspaces](const UiUtils::Workspaces::Workspace &changed) {
                                 workspaces.updateWorkspace(changed);
                             });
        child<QPushButton>(&themes, QStringLiteral("themeReset-Dividers"))->click();
        QVERIFY(workspaces.workspaces().constFirst().appearanceOverrides.isEmpty());
        QSettings unused;
        themes.save(unused);
        workspaces.save(unused);
        QVERIFY(SettingsStore::workspaces(*config()).constFirst().appearanceOverrides.isEmpty());
    }

    void themeMarkersSaySuspendedInHighContrast()
    {
        auto cfg = config();
        SettingsStore::setTheme(*cfg, {{QStringLiteral("BackgroundBlur"), true}});
        cfg->sync();
        auto *appearance = AppearanceManager::instance();
        appearance->apply({{QStringLiteral("ColorScheme"), QStringLiteral("BreezeHighContrast")}}, {});
        QVERIFY(appearance->highContrast());
        {
            ThemeGroup group(m_context, nullptr);
            auto *suspended = child<QLabel>(&group, QStringLiteral("themeSuspended-BackgroundBlur"));
            QVERIFY(suspended && !suspended->isHidden());
            QVERIFY(!suspended->text().isEmpty());
            QVERIFY(!suspended->accessibleDescription().isEmpty());
            // Options which stay in effect are not marked
            QVERIFY(child<QLabel>(&group, QStringLiteral("themeSuspended-Dividers"))->isHidden());
        }
        appearance->apply(UiUtils::Theme::defaults(), {});
    }

    void immediateControlsSayCancelKeepsThem()
    {
        m_context.configureNotifications = []() { };
        m_context.plasmaNotificationSettings = []() { };
        const auto noted = [](QWidget *group, const QString &name, const QString &noteName) {
            auto *note = group->findChild<QLabel *>(QStringLiteral("immediateNote-") + noteName);
            auto *control = group->findChild<QWidget *>(name);
            QVERIFY2(note && control, qPrintable(name));
            QVERIFY2(!note->isHidden(), qPrintable(name));
            QVERIFY2(note->text().contains(QLatin1String("Cancel")), qPrintable(name));
            // Read with the control, which a screen reader reaches without the note
            QCOMPARE(control->accessibleDescription(), note->text());
        };
        AccountsGroup accounts(m_context, nullptr);
        noted(&accounts, QStringLiteral("overridesConfigureNotifications"),
            QStringLiteral("overridesConfigureNotifications"));
        {
            NotificationsGroup notifications(nullptr, m_context, nullptr);
            noted(&notifications, QStringLiteral("configureNotifications"), QStringLiteral("configureNotifications"));
            noted(&notifications, QStringLiteral("plasmaNotificationSettings"),
                QStringLiteral("plasmaNotificationSettings"));
        }
        SearchGroup search(m_context, nullptr);
        noted(&search, QStringLiteral("clearSearchHistory"), QStringLiteral("clearSearchHistory"));
        noted(&search, QStringLiteral("manageSearchIndex"), QStringLiteral("manageSearchIndex"));
        IntegrationsGroup integrations(m_context, nullptr);
        noted(&integrations, QStringLiteral("connectNextcloud"), QStringLiteral("connectNextcloud"));
        noted(&integrations, QStringLiteral("disconnectNextcloud"), QStringLiteral("connectNextcloud"));
        KeyboardGroup keyboard(m_context, nullptr);
        noted(&keyboard, QStringLiteral("importKeymap"), QStringLiteral("importKeymap"));
        noted(&keyboard, QStringLiteral("undoKeymapImport"), QStringLiteral("importKeymap"));

        // What waits for Save is not marked
        QVERIFY(!search.findChild<QLabel *>(QStringLiteral("immediateNote-resetSearch")));
        QVERIFY(!keyboard.findChild<QLabel *>(QStringLiteral("immediateNote-restoreDefaultKeys")));
        QVERIFY(!keyboard.findChild<QLabel *>(QStringLiteral("immediateNote-chooseFollowedKeymap")));
        QVERIFY(child<QWidget>(&keyboard, QStringLiteral("restoreDefaultKeys"))->accessibleDescription().isEmpty());

        // Without Plasma's notification settings there is nothing to keep
        m_context.plasmaNotificationSettings = {};
        NotificationsGroup unavailable(nullptr, m_context, nullptr);
        QVERIFY(child<QLabel>(&unavailable, QStringLiteral("immediateNote-plasmaNotificationSettings"))->isHidden());
    }

    void cancelledThemePreviewGoesBack()
    {
        auto *appearance = AppearanceManager::instance();
        appearance->apply(UiUtils::Theme::defaults(), {});
        QSettings unused;
        {
            ThemeGroup group(m_context, nullptr);
            child<QCheckBox>(&group, QStringLiteral("livePreview"))->setChecked(true);
            child<QCheckBox>(&group, QStringLiteral("theme-StripeRows"))->setChecked(false);
            QVERIFY(!shownFlag(QStringLiteral("StripeRows")));
            group.discardChanges();
            QVERIFY(shownFlag(QStringLiteral("StripeRows")));

            // As Apply does: saved, then changed again and cancelled
            child<QCheckBox>(&group, QStringLiteral("theme-StripeRows"))->setChecked(false);
            group.save(unused);
            child<QCheckBox>(&group, QStringLiteral("theme-HoverHighlight"))->setChecked(false);
            QVERIFY(!shownFlag(QStringLiteral("HoverHighlight")));
            group.discardChanges();
            QVERIFY(!shownFlag(QStringLiteral("StripeRows")));
            QVERIFY(shownFlag(QStringLiteral("HoverHighlight")));

            // Closed without Cancel, as when the window goes away
            child<QCheckBox>(&group, QStringLiteral("theme-HoverHighlight"))->setChecked(false);
        }
        QVERIFY(shownFlag(QStringLiteral("HoverHighlight")));
        QVERIFY(!shownFlag(QStringLiteral("StripeRows")));
        appearance->apply(UiUtils::Theme::defaults(), {});
    }

    // The slots below share one main window, which the process can have only once

    void applySavesWithoutClosingAndCancelKeepsIt()
    {
        MainWindow *main = window();
        QVERIFY(!SettingsStore::value(*config(), QStringLiteral("Keyboard/VimMode")).toBool());
        QVERIFY(withSettingsDialog([&]() { QMetaObject::invokeMethod(main, "slotShowSettings", Qt::DirectConnection); },
            [&](QDialog *dialog) {
                auto *settings = qobject_cast<SettingsDialog *>(dialog);
                QPushButton *apply = dialogButton(dialog, QDialogButtonBox::Apply);
                QPushButton *save = dialogButton(dialog, QDialogButtonBox::Save);
                QPushButton *cancel = dialogButton(dialog, QDialogButtonBox::Cancel);
                QVERIFY(settings && apply && save && cancel);
                QVERIFY(save->toolTip().contains(QLatin1String("close")));
                QVERIFY(apply->toolTip().contains(QLatin1String("keep the dialog open")));
                QVERIFY(cancel->toolTip().contains(QLatin1String("since the last Save or Apply")));
                // No dirty tracking, so Apply is always offered
                QVERIFY(apply->isEnabled());

                auto *keyboard = child<QWidget>(dialog, QStringLiteral("settingsGroup-keyboard"));
                QVERIFY(keyboard);
                auto *vim = child<QCheckBox>(keyboard, QStringLiteral("vimMode"));
                QVERIFY(vim && !vim->isChecked());
                QSignalSpy applied(settings, &SettingsDialog::applied);
                vim->setChecked(true);
                apply->click();
                QTRY_COMPARE(applied.count(), 1);
                QVERIFY(dialog->isVisible());
                QVERIFY(apply->isEnabled() && save->isEnabled() && vim->isEnabled());
                QVERIFY(SettingsStore::value(*config(), QStringLiteral("Keyboard/VimMode")).toBool());

                // Cancel drops what changed since Apply, and only that
                vim->setChecked(false);
                cancel->click();
                QVERIFY(!dialog->isVisible());
            }));
        QVERIFY(SettingsStore::value(*config(), QStringLiteral("Keyboard/VimMode")).toBool());
    }

    void cancelRestoresThePreviewedAppearanceButKeepsApplied()
    {
        MainWindow *main = window();
        const auto open = [main]() { QMetaObject::invokeMethod(main, "slotShowSettings", Qt::DirectConnection); };
        const auto themes
            = [](QDialog *dialog) { return child<QWidget>(dialog, QStringLiteral("settingsGroup-theme")); };
        QVERIFY(shownFlag(QStringLiteral("StripeRows")));

        QVERIFY(withSettingsDialog(open, [&](QDialog *dialog) {
            QWidget *page = themes(dialog);
            QVERIFY(page);
            child<QCheckBox>(page, QStringLiteral("livePreview"))->setChecked(true);
            child<QCheckBox>(page, QStringLiteral("theme-StripeRows"))->setChecked(false);
            QVERIFY(!shownFlag(QStringLiteral("StripeRows")));
            dialogButton(dialog, QDialogButtonBox::Cancel)->click();
        }));
        QVERIFY(shownFlag(QStringLiteral("StripeRows")));
        QCOMPARE(UiUtils::Theme::value(SettingsStore::theme(*config()), QStringLiteral("StripeRows")), QVariant(true));

        QVERIFY(withSettingsDialog(open, [&](QDialog *dialog) {
            QWidget *page = themes(dialog);
            QVERIFY(page);
            child<QCheckBox>(page, QStringLiteral("livePreview"))->setChecked(true);
            child<QCheckBox>(page, QStringLiteral("theme-StripeRows"))->setChecked(false);
            QPushButton *apply = dialogButton(dialog, QDialogButtonBox::Apply);
            apply->click();
            QTRY_VERIFY(apply->isEnabled());
            child<QCheckBox>(page, QStringLiteral("theme-HoverHighlight"))->setChecked(false);
            QVERIFY(!shownFlag(QStringLiteral("HoverHighlight")));
            dialogButton(dialog, QDialogButtonBox::Cancel)->click();
        }));
        QVERIFY(!shownFlag(QStringLiteral("StripeRows")));
        QVERIFY(shownFlag(QStringLiteral("HoverHighlight")));
        QCOMPARE(UiUtils::Theme::value(SettingsStore::theme(*config()), QStringLiteral("StripeRows")), QVariant(false));
        AppearanceManager::instance()->apply(UiUtils::Theme::defaults(), {});
    }

    void accountSettingsSaveAndCancelExplainThemselves()
    {
        MainWindow *main = window();
        auto *action = main->findChild<QAction *>(QStringLiteral("action_account_settings"));
        QVERIFY(action);
        QVERIFY(withSettingsDialog([action]() { action->trigger(); },
            [](QDialog *dialog) {
                // Saving reconnects the account, whose connection the open tabs use, so there is no Apply
                QVERIFY(!dialogButton(dialog, QDialogButtonBox::Apply));
                QPushButton *save = dialogButton(dialog, QDialogButtonBox::Save);
                QPushButton *cancel = dialogButton(dialog, QDialogButtonBox::Cancel);
                QVERIFY(save && cancel);
                QVERIFY(save->toolTip().contains(QLatin1String("every tab")));
                QVERIFY(cancel->toolTip().contains(QLatin1String("without saving")));
                cancel->click();
            }));
    }

    void accountSettingsMarksAnEmptyHostUntilTyped()
    {
        MainWindow *main = window();
        auto *action = main->findChild<QAction *>(QStringLiteral("action_account_settings"));
        QVERIFY(action);
        QVERIFY(withSettingsDialog([action]() { action->trigger(); },
            [](QDialog *dialog) {
                QLineEdit *host = child<QLineEdit>(dialog, QStringLiteral("imapHost"));
                QVERIFY(host);
                const QString original = host->text();
                host->clear();
                dialogButton(dialog, QDialogButtonBox::Save)->click();
                // Nothing is saved, and the field with the problem is shown and marked
                QVERIFY(dialog->isVisible());
                QCOMPARE(Gui::SettingsFieldProblem::firstProblem(dialog), host);
                QVERIFY(host->isVisibleTo(dialog));
                QVERIFY(host->toolTip().contains(QLatin1String("hostname is missing")));
                host->setText(original);
                QVERIFY(!Gui::SettingsFieldProblem::firstProblem(dialog));
                dialogButton(dialog, QDialogButtonBox::Cancel)->click();
            }));
    }

    void saveFailureKeepsTheDialogOpenAndSaysWhy()
    {
        MainWindow *main = window();
        const QString path = UiUtils::SettingsSaving::filePath(*config());
        writeVimModeOutside(path, false);
        config()->reparseConfiguration();
        // A folder which has the name of the file cannot be written; the file is put back afterwards
        QVERIFY(QFile::rename(path, path + QStringLiteral(".aside")));
        QVERIFY(QDir().mkdir(path));
        const auto open = [main]() { QMetaObject::invokeMethod(main, "slotShowSettings", Qt::DirectConnection); };
        QVERIFY(withSettingsDialog(open, [](QDialog *dialog) {
            auto *notice = child<Gui::InlineNotificationBar>(dialog, QStringLiteral("settingsSaveNotice"));
            QVERIFY(notice);
            QVERIFY(!notice->isVisible());
            auto *keyboard = child<QWidget>(dialog, QStringLiteral("settingsGroup-keyboard"));
            QVERIFY(keyboard);
            child<QCheckBox>(keyboard, QStringLiteral("vimMode"))->setChecked(true);
            dialogButton(dialog, QDialogButtonBox::Save)->click();
            // Nothing is applied or closed, so the changes stay for another try
            QVERIFY(dialog->isVisible());
            QVERIFY(notice->isVisible());
            QVERIFY(notice->text().contains(QLatin1String("could not be saved")));
            dialogButton(dialog, QDialogButtonBox::Cancel)->click();
        }));
        QVERIFY(QDir(path).removeRecursively());
        QVERIFY(QFile::rename(path + QStringLiteral(".aside"), path));
        // Cancel dropped the rejected value, so the file still has the saved one and a later sync writes nothing new
        KConfig restored(path, KConfig::SimpleConfig);
        QVERIFY(!restored.group(QStringLiteral("Keyboard")).readEntry(QStringLiteral("VimMode"), true));
        config()->reparseConfiguration();
        QVERIFY(!SettingsStore::value(*config(), QStringLiteral("Keyboard/VimMode")).toBool());
    }

    void changeOutsideTheDialogOffersReloadAndKeep()
    {
        MainWindow *main = window();
        const QString path = UiUtils::SettingsSaving::filePath(*config());
        writeVimModeOutside(path, false);
        config()->reparseConfiguration();
        const auto open = [main]() { QMetaObject::invokeMethod(main, "slotShowSettings", Qt::DirectConnection); };
        QVERIFY(withSettingsDialog(open, [&path](QDialog *dialog) {
            auto *notice = child<Gui::InlineNotificationBar>(dialog, QStringLiteral("settingsChangeNotice"));
            QVERIFY(notice);
            QVERIFY(!notice->isVisible());
            writeVimModeOutside(path, true);
            QTRY_VERIFY(notice->isVisible());
            QVERIFY(notice->offersAction(QStringLiteral("settingsChangeReload")));
            QVERIFY(notice->offersAction(QStringLiteral("settingsChangeKeep")));
            QVERIFY(notice->triggerAction(QStringLiteral("settingsChangeKeep")));
            QVERIFY(!notice->isVisible());
            dialogButton(dialog, QDialogButtonBox::Cancel)->click();
        }));
        writeVimModeOutside(path, false);
        config()->reparseConfiguration();
    }

    void changeOutsideTheDialogReloadsTheSavedValues()
    {
        MainWindow *main = window();
        const QString path = UiUtils::SettingsSaving::filePath(*config());
        writeVimModeOutside(path, false);
        config()->reparseConfiguration();
        const auto open = [main]() { QMetaObject::invokeMethod(main, "slotShowSettings", Qt::DirectConnection); };
        // Reload closes the dialog and opens it anew, which the second check sees
        QVERIFY(withSettingsDialogs(open,
            {[&path](QDialog *dialog) {
                 auto *notice = child<Gui::InlineNotificationBar>(dialog, QStringLiteral("settingsChangeNotice"));
                 QVERIFY(notice);
                 writeVimModeOutside(path, true);
                 QTRY_VERIFY(notice->isVisible());
                 QVERIFY(notice->triggerAction(QStringLiteral("settingsChangeReload")));
             },
                [](QDialog *dialog) {
                    auto *keyboard = child<QWidget>(dialog, QStringLiteral("settingsGroup-keyboard"));
                    QVERIFY(keyboard);
                    QVERIFY(child<QCheckBox>(keyboard, QStringLiteral("vimMode"))->isChecked());
                    dialogButton(dialog, QDialogButtonBox::Cancel)->click();
                }}));
        writeVimModeOutside(path, false);
        config()->reparseConfiguration();
    }

    void fieldProblemMarkClearsWhenTyped()
    {
        QWidget root;
        auto *second = new QLineEdit(&root);
        second->setToolTip(QStringLiteral("Enter the server"));
        QVERIFY(!Gui::SettingsFieldProblem::firstProblem(&root));
        Gui::SettingsFieldProblem::show(second, QStringLiteral("Missing"));
        QCOMPARE(Gui::SettingsFieldProblem::firstProblem(&root), second);
        QCOMPARE(second->toolTip(), QStringLiteral("Missing"));
        QCOMPARE(second->accessibleDescription(), QStringLiteral("Missing"));
        // A repeated check keeps the tooltip which was there before the first mark
        Gui::SettingsFieldProblem::show(second, QStringLiteral("Still missing"));
        QCOMPARE(second->toolTip(), QStringLiteral("Still missing"));
        QCOMPARE(Gui::SettingsFieldProblem::firstProblem(&root), second);
        second->setText(QStringLiteral("x"));
        QVERIFY(!Gui::SettingsFieldProblem::firstProblem(&root));
        QCOMPARE(second->toolTip(), QStringLiteral("Enter the server"));
        QVERIFY(second->accessibleDescription().isEmpty());
    }

    void restoreDefaultKeysAsksAndWaitsForSave()
    {
        const auto defaults = UiUtils::Keymap::defaultBindings();
        const QString id = defaults.constBegin().key();
        auto custom = defaults;
        custom.insert(id, QStringLiteral("<C-x>"));
        SettingsStore::setBindings(*config(), custom);
        config()->sync();
        QCOMPARE(SettingsStore::bindings(*config()).value(id), QStringLiteral("<C-x>"));

        bool asked = false;
        bool answer = false;
        m_context.confirm = [&](QWidget *, const QString &, const QString &) {
            asked = true;
            return answer;
        };
        KeyboardGroup group(m_context, nullptr);
        QSettings unused;
        // Declined, the custom keys stay
        child<QPushButton>(&group, QStringLiteral("restoreDefaultKeys"))->click();
        QVERIFY(asked);
        group.save(unused);
        QCOMPARE(SettingsStore::bindings(*config()).value(id), QStringLiteral("<C-x>"));

        // Accepted, the defaults only replace the keys when the page is saved
        answer = true;
        child<QPushButton>(&group, QStringLiteral("restoreDefaultKeys"))->click();
        QCOMPARE(SettingsStore::bindings(*config()).value(id), QStringLiteral("<C-x>"));
        group.save(unused);
        QCOMPARE(SettingsStore::bindings(*config()).value(id), defaults.value(id));
    }

    void workspaceOverridesClearAsksAndWaitsForSave()
    {
        UiUtils::Workspaces::Workspace office;
        office.id = QStringLiteral("office");
        office.name = QStringLiteral("Office");
        office.appearanceOverrides.insert(QStringLiteral("MessageListStyle"), QStringLiteral("Cards"));
        SettingsStore::setWorkspaces(*config(), {office});
        config()->sync();

        bool answer = false;
        QString asked;
        m_context.confirm = [&](QWidget *, const QString &, const QString &text) {
            asked = text;
            return answer;
        };
        WorkspacesGroup group(m_context, nullptr);
        auto *clear = child<QPushButton>(&group, QStringLiteral("clearWorkspaceOverrides"));
        QVERIFY(clear->isEnabled());
        QSettings unused;
        // Declined, the overrides stay
        clear->click();
        QVERIFY(asked.contains(QLatin1String("Office")));
        group.save(unused);
        QCOMPARE(SettingsStore::workspaces(*config()).first().appearanceOverrides.size(), 1);

        // Accepted, saving removes them
        answer = true;
        clear->click();
        QVERIFY(!clear->isEnabled());
        group.save(unused);
        QVERIFY(SettingsStore::workspaces(*config()).first().appearanceOverrides.isEmpty());
    }

    void passwordsNoteSaysWhatResetsLeaveAlone()
    {
        MainWindow *main = window();
        QVERIFY(withSettingsDialog([&]() { QMetaObject::invokeMethod(main, "slotShowSettings", Qt::DirectConnection); },
            [&](QDialog *dialog) {
                auto *privacy = child<QWidget>(dialog, QStringLiteral("settingsGroup-privacy"));
                QVERIFY(privacy);
                auto *note = child<QLabel>(privacy, QStringLiteral("passwordsNote"));
                QVERIFY(note);
                QVERIFY(note->text().contains(QLatin1String("KWallet")));
                QVERIFY(note->text().contains(QLatin1String("No reset")));
            }));
    }

    void cleanupTestCase()
    {
        m_window.reset();
        m_mainSettings.reset();
    }

private:
    /** @short The main window, made at the first call; the tray stays off so that applying settings leaves it be */
    MainWindow *window()
    {
        SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
        if (!m_window) {
            m_mainSettings
                = std::make_unique<QSettings>(m_directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
            seedOneAccount(m_directory, *m_mainSettings);
            m_window = std::make_unique<MainWindow>(m_mainSettings.get());
        }
        return m_window.get();
    }

    QTemporaryDir m_directory;
    std::unique_ptr<QSettings> m_work;
    SettingsContext m_context;
    std::unique_ptr<QSettings> m_mainSettings;
    std::unique_ptr<MainWindow> m_window;
};

int main(int argc, char **argv)
{
    // The main window of the dialog's tests reads and writes the home folder
    QTemporaryDir home;
    if (!home.isValid())
        return 1;
    qputenv("HOME", home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
    qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
    qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toUtf8());
    qputenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent/plasma-impresario-test");
    qunsetenv("PLASMA_IMPRESARIO_PROFILE");
    QStandardPaths::setTestModeEnabled(true);
#ifdef IMPRESARIO_HAVE_WEBENGINE
    Gui::WebEngineMessageProfile::registerScheme();
#endif
    Common::registerMetaTypes();
    QApplication app(argc, argv);
    Q_INIT_RESOURCE(icons);
    Q_INIT_RESOURCE(license);
    KLocalizedString::setApplicationDomain("plasma-impresario");
    if (!Imap::Mailbox::SystemNetworkWatcher::init())
        return 1;
    SettingsDialogTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_SettingsDialog.moc"
