/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Common/AccountRegistry.h"
#include "Common/AccountStatus.h"
#include "Common/MetaTypes.h"
#include "Common/Paths.h"
#include "Common/SettingsNames.h"
#include "Gui/AccountSidebar.h"
#include "Gui/ComposeWidget.h"
#include "Gui/InlineNotificationBar.h"
#include "Gui/MailAutomation.h"
#include "UiUtils/ActivityLog.h"
#include "Gui/CapabilityActionGate.h"
#include "Gui/MailBoxTreeView.h"
#include "Gui/MsgListView.h"
#include "Gui/NextcloudBrowserDialog.h"
#include "Gui/NextcloudShareReviewDialog.h"
#include "Gui/SectionHeader.h"
#include "Gui/ShellHeader.h"
#include "Gui/Window.h"
#include "UiUtils/BackgroundRunning.h"
#include "UiUtils/DesktopFeedback.h"
#include "UiUtils/SettingsStore.h"
#include "Imap/Model/AccountCapabilities.h"
#include "Imap/Model/ImapAccess.h"
#include "Imap/Model/Model.h"
#include "Imap/Model/SystemNetworkWatcher.h"
#include "IPC/MainWindowBridge.h"
#include "configure.cmake.h"
#ifdef IMPRESARIO_HAVE_WEBENGINE
#include "Gui/WebEngineMessageProfile.h"
#endif
#include "static_plugins.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QAction>
#include <QToolBar>
#include <QComboBox>
#include <QClipboard>
#include <QCoreApplication>
#include <QEvent>
#include <QApplication>
#include <QScreen>
#include <QMenu>
#include <QMenuBar>
#include <QDialogButtonBox>
#include <QSettings>
#include <QTextEdit>
#include <QSignalSpy>
#include <QScopeGuard>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QDialog>
#include <QDir>
#include <QImage>
#include <QLineEdit>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <algorithm>
#include <functional>
#include <QTreeView>
#include <QVBoxLayout>

namespace {

void configureOffline(QSettings &settings, const QString &host) {
  settings.setValue(Common::SettingsNames::imapMethodKey,
                    Common::SettingsNames::methodSSL);
  settings.setValue(Common::SettingsNames::imapHostKey, host);
  settings.setValue(Common::SettingsNames::imapStartMode,
                    Common::SettingsNames::netOffline);
}

/** Two offline accounts, Work (active) and Home; Home uses @p secondProtocol */
void seedTwoAccounts(
    const QTemporaryDir &directory, QSettings &settings,
    Imap::AccountProtocol secondProtocol = Imap::AccountProtocol::Imap) {
  settings.setValue(Common::SettingsNames::guiShowSystray, false);
  UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
  settings.setValue(
      QStringLiteral("accounts/ids"),
      QStringList{QStringLiteral("account-1"), QStringLiteral("account-2")});
  settings.setValue(QStringLiteral("accounts/active"),
                    QStringLiteral("account-1"));
  settings.setValue(QStringLiteral("accounts/next"), 3);
  settings.setValue(QStringLiteral("accounts/legacy"),
                    QStringLiteral("account-1"));
  settings.setValue(QStringLiteral("accounts/names/account-1"),
                    QStringLiteral("Work"));
  settings.setValue(QStringLiteral("accounts/names/account-2"),
                    QStringLiteral("Home"));
  QSettings first(directory.filePath(QStringLiteral("main-account-1.conf")),
                  QSettings::IniFormat);
  configureOffline(first, QStringLiteral("work.example.test"));
  first.sync();
  QSettings second(directory.filePath(QStringLiteral("main-account-2.conf")),
                   QSettings::IniFormat);
  configureOffline(second, QStringLiteral("home.example.test"));
  Imap::AccountCapabilities::setProtocol(second, secondProtocol);
  second.sync();
}

QAction *action(Gui::MainWindow &window, const QString &shortcutName) {
  for (QAction *candidate : window.findChildren<QAction *>()) {
    if (candidate->objectName() == shortcutName)
      return candidate;
  }
  return nullptr;
}

QAction *actionByText(Gui::MainWindow &window, const QString &text) {
  for (QAction *candidate : window.findChildren<QAction *>()) {
    if (candidate->text() == text)
      return candidate;
  }
  return nullptr;
}

/** @short Answer the next modal dialog with @arg answer once it is shown */
void answerNextDialog(std::function<void(QWidget *)> answer) {
  auto *poll = new QTimer;
  QObject::connect(poll, &QTimer::timeout, poll, [poll, answer]() {
    if (QWidget *dialog = QApplication::activeModalWidget()) {
      poll->deleteLater();
      poll->stop();
      answer(dialog);
    }
  });
  poll->start(20);
}

QMenu *openAccountMenu(Gui::MainWindow &window, QToolButton *header) {
  emit header->customContextMenuRequested(QPoint(1, 1));
  QMenu *menu = nullptr;
  for (QMenu *candidate : window.findChildren<QMenu *>(
           QStringLiteral("accountMenu"))) {
    if (candidate->isVisible())
      menu = candidate;
  }
  return menu;
}

std::unique_ptr<Common::AccountRegistry>
registry(const QTemporaryDir &directory, QSettings &index) {
  const QString prefix = directory.filePath(QStringLiteral("account-"));
  return std::make_unique<Common::AccountRegistry>(
      &index, [prefix](const QString &accountId) {
        return std::make_unique<QSettings>(
            prefix + accountId + QStringLiteral(".conf"), QSettings::IniFormat);
      });
}

/** A splitter state as saved by the builds before the shell */
QByteArray legacySplitterState(Qt::Orientation orientation,
                               const QList<int> &sizes) {
  QSplitter splitter(orientation);
  int extent = splitter.handleWidth() * (int(sizes.size()) - 1);
  for (int size : sizes) {
    splitter.addWidget(new QWidget);
    extent += size;
  }
  splitter.resize(orientation == Qt::Horizontal ? QSize(extent, 400)
                                                : QSize(400, extent));
  splitter.show();
  if (!QTest::qWaitForWindowExposed(&splitter))
    return {};
  splitter.setSizes(sizes);
  return splitter.saveState();
}

/** Main settings for one offline account, with pane sizes of an older build
 * in @p layoutKey's group */
QString seedLegacyLayout(QSettings &settings, const QString &layoutKey,
                         const QByteArray &outer, const QByteArray &inner,
                         bool treeOnRight) {
  configureOffline(settings, QStringLiteral("work.example.test"));
  settings.setValue(Common::SettingsNames::guiShowSystray, false);
  UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
  settings.setValue(Common::SettingsNames::settingsVersion, 2);
  const QString group = layoutKey.arg(QString::number(
      QGuiApplication::primaryScreen()->availableGeometry().width()));
  settings.beginGroup(group);
  settings.setValue(Common::SettingsNames::mainHSplitterState, outer);
  if (!inner.isEmpty())
    settings.setValue(Common::SettingsNames::mainVSplitterState, inner);
  settings.setValue(QStringLiteral("mailboxSidebarOnRight"), treeOnRight);
  settings.endGroup();
  return group;
}

void verifyLegacyKeysRemoved(QSettings &settings, const QString &group) {
  settings.beginGroup(group);
  QVERIFY(!settings.contains(Common::SettingsNames::mainHSplitterState));
  QVERIFY(!settings.contains(Common::SettingsNames::mainVSplitterState));
  settings.endGroup();
}

void verifyClose(bool background) {
  auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
  QTemporaryDir directory;
  QVERIFY(directory.isValid());
  QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                     QSettings::IniFormat);
  configureOffline(settings, QStringLiteral("work.example.test"));
  settings.setValue(Common::SettingsNames::settingsVersion, 2);
  // The notice about running on is answered as if told not to ask again
  settings.setValue(Common::SettingsNames::guiOnSystrayClose,
                    int(QMessageBox::Ok));
  UiUtils::BackgroundRunning::setRunsInBackground(*config, background);
  Gui::MainWindow window(&settings);
  window.show();
  QVERIFY(QTest::qWaitForWindowExposed(&window));
  // Off by default, closing the last window quits, also with a tray icon
  QCOMPARE(qApp->quitOnLastWindowClosed(), !background);
  // In the background the close is refused and the window only hidden, so the
  // accounts stay connected
  QCOMPARE(window.close(), !background);
  QVERIFY(window.isHidden());
  UiUtils::BackgroundRunning::setRunsInBackground(*config, false);
}

// The pixels the menu marker paints on @arg button, found by drawing the
// button with and without the marker property
QList<QPoint> menuMarkerPixels(QToolButton *button)
{
    const char *property = "plasmaImpresarioMenuMarker";
    const bool marked = button->property(property).toBool();
    const QImage withMarker = button->grab().toImage();
    button->setProperty(property, false);
    const QImage withoutMarker = button->grab().toImage();
    button->setProperty(property, marked);
    QList<QPoint> changed;
    for (int y = 0; y < withMarker.height(); ++y) {
        for (int x = 0; x < withMarker.width(); ++x) {
            if (withMarker.pixel(x, y) != withoutMarker.pixel(x, y))
                changed.append(QPoint(x, y));
        }
    }
    return changed;
}

// Menu-marked buttons in @arg toolbar, optionally only the ones shown
int markedShownCount(QToolBar *toolbar, bool onlyShown)
{
    int count = 0;
    for (QToolButton *button : toolbar->findChildren<QToolButton *>()) {
        if (button->property("plasmaImpresarioMenuMarker").toBool() && (!onlyShown || button->isVisible()))
            ++count;
    }
    return count;
}

} // namespace

class MainWindowShellTest : public QObject {
  Q_OBJECT
private slots:
  void capabilityGateHidesOnlyUnsupportedActions() {
    QAction folders(QStringLiteral("Create folder"));
    QAction move(QStringLiteral("Archive"));
    QAction local(QStringLiteral("Mark as read"));
    QAction hiddenElsewhere(QStringLiteral("Hidden for another reason"));
    hiddenElsewhere.setVisible(false);
    Gui::CapabilityActionGate gate;
    gate.addAction(&folders, Imap::AccountOperation::ServerFolders);
    gate.addAction(&move, Imap::AccountOperation::ServerSideMove);
    gate.addAction(&hiddenElsewhere, Imap::AccountOperation::ServerFolders);

    gate.apply(Imap::AccountCapabilities(Imap::AccountProtocol::Imap));
    QVERIFY(folders.isVisible());
    QVERIFY(move.isVisible());
    QVERIFY(!hiddenElsewhere.isVisible());

    gate.apply(Imap::AccountCapabilities(Imap::AccountProtocol::Pop3));
    QVERIFY(!folders.isVisible());
    QVERIFY(!move.isVisible());
    QVERIFY(local.isVisible());
    QVERIFY(gate.isHiddenByGate(&folders));
    QVERIFY(!gate.isHiddenByGate(&hiddenElsewhere));

    // Applying the same capabilities twice changes nothing
    gate.apply(Imap::AccountCapabilities(Imap::AccountProtocol::Pop3));
    QVERIFY(!folders.isVisible());

    gate.apply(Imap::AccountCapabilities(Imap::AccountProtocol::Jmap));
    QVERIFY(folders.isVisible());
    QVERIFY(move.isVisible());
    // An action hidden for another reason is not shown by the gate
    QVERIFY(!hiddenElsewhere.isVisible());
    QVERIFY(!gate.isHiddenByGate(&folders));
  }

  void unsupportedActionsFollowTheActiveAccount() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    seedTwoAccounts(directory, settings, Imap::AccountProtocol::Pop3);

    Gui::MainWindow window(&settings);
    QAction *archive = action(window, QStringLiteral("action_archive"));
    QAction *junk = action(window, QStringLiteral("action_mark_as_junk"));
    QAction *tag = action(window, QStringLiteral("action_tag_1"));
    QAction *read = action(window, QStringLiteral("action_mark_as_read"));
    QAction *createFolder =
        actionByText(window, QStringLiteral("Create &New Mailbox..."));
    QAction *subscribed =
        actionByText(window, QStringLiteral("Show Only S&ubscribed Folders"));
    QVERIFY(archive && junk && tag && read && createFolder && subscribed);
    for (QAction *each : {archive, junk, tag, read, createFolder, subscribed})
      QVERIFY2(each->isVisible(), qPrintable(each->text()));
    // Mail operations that need server folders follow the same gate
    QAction *moveTo = action(window, QStringLiteral("action_move_to_folder"));
    QAction *copyTo = action(window, QStringLiteral("action_copy_to_folder"));
    QAction *goTo = action(window, QStringLiteral("action_go_to_folder"));
    QAction *rename = actionByText(window, QStringLiteral("Re&name Folder\u2026"));
    QAction *emptyTrash = actionByText(window, QStringLiteral("Empty &Trash\u2026"));
    QVERIFY(moveTo && copyTo && goTo && rename && emptyTrash);
    const QList<QAction *> folderOperations{moveTo, copyTo, goTo, rename, emptyTrash};
    for (QAction *each : folderOperations)
      QVERIFY2(each->isVisible(), qPrintable(each->text()));

    auto *sidebar = window.findChild<Gui::AccountSidebar *>();
    QVERIFY(sidebar);
    QCOMPARE(sidebar->headers().size(), 2);
    // Work is the migrated account, so it keeps the legacy credential id
    const QString workCredentials = window.imapAccess()->credentialAccountId();
    sidebar->headers().at(1)->click();
    QCOMPARE(window.imapAccess()->credentialAccountId(),
             QStringLiteral("account-2"));
    for (QAction *each : {archive, junk, tag, createFolder, subscribed})
      QVERIFY2(!each->isVisible(), qPrintable(each->text()));
    // Read state can be kept locally, so it stays available
    QVERIFY(read->isVisible());
    for (QAction *each : folderOperations)
      QVERIFY2(!each->isVisible(), qPrintable(each->text()));

    sidebar->headers().at(0)->click();
    QCOMPARE(window.imapAccess()->credentialAccountId(), workCredentials);
    for (QAction *each : {archive, junk, tag, read, createFolder, subscribed})
      QVERIFY2(each->isVisible(), qPrintable(each->text()));
    for (QAction *each : folderOperations)
      QVERIFY2(each->isVisible(), qPrintable(each->text()));
  }

  void sidebarShowsHeadersOnlyForSeveralAccounts() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings index(directory.filePath(QStringLiteral("index.ini")),
                    QSettings::IniFormat);
    auto accounts = registry(directory, index);
    const QString work = accounts->addAccount(QStringLiteral("Work"));
    accounts->setActiveAccount(work);
    Common::AccountStatusTracker status;

    QWidget host;
    auto *layout = new QVBoxLayout(&host);
    auto *folders = new QTreeView;
    auto *sidebar = new Gui::AccountSidebar(folders);
    layout->addWidget(sidebar);
    sidebar->refresh(*accounts, status);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));

    // A single account looks as before: only the folder tree
    QVERIFY(sidebar->headers().isEmpty());
    QVERIFY(folders->isVisible());
    QCOMPARE(sidebar->folders(), folders);

    const QString home = accounts->addAccount(QStringLiteral("Home"));
    const QString archive = accounts->addAccount(QStringLiteral("Archive"));
    accounts->setActiveAccount(home);
    status.setStatus(archive, Common::AccountStatusKind::AuthFailed,
                     QStringLiteral("Rejected password"));
    sidebar->refresh(*accounts, status);
    const QList<QToolButton *> headers = sidebar->headers();
    QCOMPARE(headers.size(), 3);
    QCOMPARE(headers.at(0)->text(), QStringLiteral("Work"));
    QCOMPARE(headers.at(1)->text(), QStringLiteral("Home"));
    QCOMPARE(headers.at(2)->text(), QStringLiteral("Archive"));
    auto *unifiedInbox =
        sidebar->findChild<QToolButton *>(QStringLiteral("unifiedInboxHeader"));
    auto *unifiedSpam =
        sidebar->findChild<QToolButton *>(QStringLiteral("unifiedSpamHeader"));
    QVERIFY(unifiedInbox);
    QVERIFY(unifiedSpam);
    QVERIFY(unifiedInbox->isVisible());
    QVERIFY(unifiedSpam->isVisible());
    // Section headers like Plasma Opus: an icon leads the title, and only a
    // section which opens and closes has a caret, at the trailing edge
    for (QToolButton *row : {unifiedInbox, unifiedSpam}) {
      auto *section = qobject_cast<Gui::SectionHeader *>(row);
      QVERIFY(section);
      QVERIFY(!section->isExpandable());
      QVERIFY(section->caretRect().isNull());
      QVERIFY(section->iconRect().right() < section->titleRect().left());
      QVERIFY(section->iconRect().left() < section->width() / 2);
    }
    // The folders follow the active account's header
    auto *sidebarLayout = sidebar->layout();
    QCOMPARE(sidebarLayout->indexOf(folders),
             sidebarLayout->indexOf(headers.at(1)) + 1);
    QVERIFY(sidebarLayout->indexOf(headers.at(2)) >
            sidebarLayout->indexOf(folders));
    QVERIFY(
        headers.at(2)->toolTip().contains(QStringLiteral("Rejected password")));
    QVERIFY(!headers.at(1)->toolTip().contains(QLatin1Char(':')));
    sidebar->setUnifiedFolderMode(true);
    QVERIFY(!folders->isVisible());
    QCOMPARE(sidebar->headers().size(), 0);
    const QList<QToolButton *> unifiedRows = sidebar->unifiedFolderRows();
    QCOMPARE(unifiedRows.size(), 9);
    QCOMPARE(
        (QStringList{unifiedRows.at(0)->text(), unifiedRows.at(1)->text(),
                     unifiedRows.at(2)->text(), unifiedRows.at(3)->text(),
                     unifiedRows.at(4)->text(), unifiedRows.at(5)->text(),
                     unifiedRows.at(6)->text(), unifiedRows.at(7)->text(),
                     unifiedRows.at(8)->text()}),
        (QStringList{QStringLiteral("All Messages"), QStringLiteral("Unread"),
                     QStringLiteral("Received"), QStringLiteral("Sent"),
                     QStringLiteral("Drafts"), QStringLiteral("Outbox"),
                     QStringLiteral("Spam"), QStringLiteral("Trash"),
                     QStringLiteral("Archive")}));
    sidebar->setUnifiedFolderActive(QStringLiteral("received"));
    QCOMPARE(unifiedRows.at(2)->isChecked(), true);
    QSignalSpy unifiedActivated(sidebar,
                                &Gui::AccountSidebar::unifiedFolderActivated);
    unifiedRows.at(7)->click();
    QCOMPARE(unifiedActivated.size(), 1);
    QCOMPARE(unifiedActivated.at(0).at(0).toString(),
             QStringLiteral("trash"));
    sidebar->setUnifiedFolderMode(false);
    QVERIFY(folders->isVisible());
    QCOMPARE(sidebar->headers().size(), 3);
    for (QToolButton *header : headers) {
      QCOMPARE(header->focusPolicy(), Qt::StrongFocus);
      auto *section = qobject_cast<Gui::SectionHeader *>(header);
      QVERIFY(section);
      QVERIFY(section->isExpandable());
      QCOMPARE(section->isExpanded(), header == headers.at(1));
      QVERIFY(section->caretRect().left() > section->titleRect().right());
      QCOMPARE(section->caretRect().right() + 8, section->width() - 1);
    }
    // Only the account which needs attention has an icon, before its title
    QVERIFY(headers.at(0)->icon().isNull());
    QVERIFY(!headers.at(2)->icon().isNull());
    auto *attention = qobject_cast<Gui::SectionHeader *>(headers.at(2));
    QVERIFY(attention->iconRect().right() < attention->titleRect().left());

    // A status change keeps the header widgets, so that keyboard focus stays
    // where it is
    status.setStatus(archive, Common::AccountStatusKind::Connected);
    sidebar->refresh(*accounts, status);
    QCOMPARE(sidebar->headers(), headers);
    QVERIFY(!headers.at(2)->toolTip().contains(
        QStringLiteral("Rejected password")));

    // The active header collapses and expands its folders, and its caret
    // follows
    headers.at(1)->click();
    QVERIFY(!sidebar->foldersExpanded());
    QVERIFY(!folders->isVisible());
    QVERIFY(!qobject_cast<Gui::SectionHeader *>(headers.at(1))->isExpanded());
    headers.at(1)->click();
    QVERIFY(folders->isVisible());
    QVERIFY(qobject_cast<Gui::SectionHeader *>(headers.at(1))->isExpanded());

    // Another header asks to switch accounts
    QSignalSpy activated(sidebar, &Gui::AccountSidebar::accountActivated);
    headers.at(0)->click();
    QCOMPARE(activated.size(), 1);
    QCOMPARE(activated.at(0).at(0).toString(), work);

    // Keyboard: arrows move between headers, Return activates
    headers.at(1)->setFocus();
    QTest::keyClick(headers.at(1), Qt::Key_Down);
    QCOMPARE(QApplication::focusWidget(), headers.at(2));
    QTest::keyClick(headers.at(2), Qt::Key_Return);
    QCOMPARE(activated.size(), 2);
    QCOMPARE(activated.at(1).at(0).toString(), archive);
    QTest::keyClick(headers.at(2), Qt::Key_Up);
    QTest::keyClick(headers.at(1), Qt::Key_Up);
    QCOMPARE(QApplication::focusWidget(), headers.at(0));

    // A collapsed account opens again when it becomes active through other
    // means, such as the toolbar selector
    headers.at(1)->click();
    QVERIFY(!folders->isVisible());
    accounts->setActiveAccount(work);
    sidebar->refresh(*accounts, status);
    QVERIFY(folders->isVisible());
    QCOMPARE(sidebarLayout->indexOf(folders),
             sidebarLayout->indexOf(headers.at(0)) + 1);

    // An ampersand in an account name is shown, not taken as a mnemonic
    accounts->setDisplayName(archive, QStringLiteral("R&D"));
    sidebar->refresh(*accounts, status);
    QCOMPARE(headers.at(2)->text(), QStringLiteral("R&&D"));
    QCOMPARE(headers.at(2)->accessibleName(), QStringLiteral("R&D"));

    // Removing accounts down to one hides the headers again
    accounts->removeAccount(home);
    accounts->removeAccount(archive);
    sidebar->refresh(*accounts, status);
    QVERIFY(sidebar->headers().isEmpty());
    QVERIFY(folders->isVisible());
  }

  void sidebarShowsUnreadCounts() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings index(directory.filePath(QStringLiteral("index.ini")),
                    QSettings::IniFormat);
    auto accounts = registry(directory, index);
    const QString work = accounts->addAccount(QStringLiteral("Work"));
    const QString home = accounts->addAccount(QStringLiteral("Home"));
    accounts->setActiveAccount(work);
    Common::AccountStatusTracker status;
    auto *folders = new QTreeView;
    Gui::AccountSidebar sidebar(folders);
    sidebar.refresh(*accounts, status);
    const QList<QToolButton *> headers = sidebar.headers();
    QCOMPARE(headers.size(), 2);
    QCOMPARE(sidebar.unreadCount(home), -1);

    sidebar.setUnreadCount(home, 3);
    QCOMPARE(sidebar.unreadCount(home), 3);
    QCOMPARE(headers.at(1)->text(), QStringLiteral("Home (3)"));
    QCOMPARE(headers.at(1)->accessibleName(), QStringLiteral("Home, 3 unread"));
    QVERIFY(headers.at(1)->toolTip().contains(QStringLiteral("3 unread")));
    QVERIFY(headers.at(1)->font().bold());
    QCOMPARE(headers.at(0)->text(), QStringLiteral("Work"));
    QVERIFY(!headers.at(0)->font().bold());

    // A status change keeps the count, and the status joins it in the tooltip
    status.setStatus(home, Common::AccountStatusKind::AuthFailed,
                     QStringLiteral("Rejected password"));
    sidebar.refresh(*accounts, status);
    QCOMPARE(headers.at(1)->text(), QStringLiteral("Home (3)"));
    QVERIFY(headers.at(1)->toolTip().contains(QStringLiteral("Rejected password")));
    QVERIFY(headers.at(1)->toolTip().contains(QStringLiteral("3 unread")));

    // Read mail and unknown counts show only the name
    sidebar.setUnreadCount(home, 0);
    QCOMPARE(headers.at(1)->text(), QStringLiteral("Home"));
    QCOMPARE(headers.at(1)->accessibleName(), QStringLiteral("Home"));
    QVERIFY(!headers.at(1)->font().bold());
    sidebar.setUnreadCount(home, 2);
    sidebar.setUnreadCount(home, -1);
    QCOMPARE(headers.at(1)->text(), QStringLiteral("Home"));
    QCOMPARE(sidebar.unreadCount(home), -1);

    // A removed account forgets its count
    sidebar.setUnreadCount(home, 4);
    accounts->removeAccount(home);
    sidebar.refresh(*accounts, status);
    QCOMPARE(sidebar.unreadCount(home), -1);
  }

  void sidebarGroupsAccountsInTheWindow() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    seedTwoAccounts(directory, settings);

    Gui::MainWindow window(&settings);
    window.resize(1000, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *sidebar = window.findChild<Gui::AccountSidebar *>();
    auto *tree = window.findChild<Gui::MailBoxTreeView *>();
    auto *leftColumn =
        window.findChild<QSplitter *>(QStringLiteral("shellLeftColumn"));
    QVERIFY(sidebar && tree && leftColumn);
    QCOMPARE(sidebar->folders(), tree);
    QCOMPARE(sidebar->parentWidget(), leftColumn);
    QCOMPARE(sidebar->headers().size(), 2);
    QCOMPARE(sidebar->headers().at(0)->text(), QStringLiteral("Work"));

    sidebar->headers().at(1)->click();
    QCOMPARE(settings.value(QStringLiteral("accounts/active")).toString(),
             QStringLiteral("account-2"));
    QVERIFY(tree->isVisible());
    QCOMPARE(sidebar->layout()->indexOf(tree),
             sidebar->layout()->indexOf(sidebar->headers().at(1)) + 1);

    // The sidebar, headers included, is the first page of the one-at-a-time
    // layout
    QVERIFY(QMetaObject::invokeMethod(&window, "slotLayoutOneAtTime"));
    auto *stack = qobject_cast<QStackedWidget *>(sidebar->parentWidget());
    QVERIFY(stack);
    QCOMPARE(stack->currentWidget(), sidebar);
    QVERIFY(QMetaObject::invokeMethod(&window, "slotLayoutCompact"));
    QCOMPARE(sidebar->parentWidget(), leftColumn);
    QVERIFY(sidebar->isVisible());

    // F6 enters the sidebar at the folder tree, and focus on a header counts as
    // being in the sidebar
    auto *next =
        window.findChild<QAction *>(QStringLiteral("action_focus_next_region"));
    auto *messages = window.findChild<Gui::MsgListView *>(QStringLiteral("messageListView"));
    QVERIFY(next && messages);
    window.activateWindow();
    sidebar->headers().at(0)->setFocus();
    next->trigger();
    QCOMPARE(window.focusWidget(), messages);
  }

  void mailAutomationFollowsTheWindow() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    seedTwoAccounts(directory, settings, Imap::AccountProtocol::Pop3);

    Gui::MainWindow window(&settings);
    auto *automation =
        window.findChild<Gui::MailAutomation *>(QStringLiteral("mailAutomation"));
    QVERIFY(automation);
    // POP3 mail is read from a local store, which rules do not watch
    QVERIFY(automation->accounts().contains(QStringLiteral("account-1")));
    QVERIFY(!automation->accounts().contains(QStringLiteral("account-2")));
    QCOMPARE(automation->activeAccount(), QStringLiteral("account-1"));
    for (const char *name :
         {"action_mail_rules", "action_activity",
          "action_configure_notifications", "action_rule_from_search",
          "action_notify_folder"})
      QVERIFY2(action(window, QString::fromLatin1(name)), name);
    QVERIFY(window.findChild<QToolButton *>(QStringLiteral("activityButton")));
    QVERIFY(action(window, QStringLiteral("action_notify_folder"))->isCheckable());

    // Connection problems of any account show up in the activity log: a lost
    // connection can be retried, rejected credentials lead to the account
    auto *tracker = window.findChild<Common::AccountStatusTracker *>();
    QVERIFY(tracker);
    tracker->setStatus(QStringLiteral("account-2"),
                       Common::AccountStatusKind::NetworkError,
                       QStringLiteral("Timed out"));
    UiUtils::ActivityLog *log = automation->activity();
    int row = -1;
    for (int i = 0; i < log->count(); ++i) {
      if (log->entry(i).key == QLatin1String("sync:account-2"))
        row = i;
    }
    QVERIFY(row >= 0);
    QCOMPARE(log->entry(row).kind, UiUtils::ActivityLog::Kind::Sync);
    QCOMPARE(log->entry(row).state, UiUtils::ActivityLog::State::Failed);
    QCOMPARE(log->entry(row).error, QStringLiteral("Timed out"));
    QCOMPARE(log->entry(row).action, UiUtils::ActivityLog::Action::Retry);
    QCOMPARE(log->entry(row).target, QStringLiteral("account-2"));
    QVERIFY(log->canRetry(QStringLiteral("sync:account-2")));

    tracker->setStatus(
        QStringLiteral("account-2"), Common::AccountStatusKind::AuthFailed, QStringLiteral("Wrong password"));
    row = log->find(QStringLiteral("sync:account-2"));
    QVERIFY(row >= 0);
    QCOMPARE(log->entry(row).state, UiUtils::ActivityLog::State::Failed);
    QCOMPARE(log->entry(row).error, QStringLiteral("Wrong password"));
    QCOMPARE(log->entry(row).action, UiUtils::ActivityLog::Action::OpenAccount);
    QCOMPARE(log->entry(row).target, QStringLiteral("account-2"));

    auto *sidebar = window.findChild<Gui::AccountSidebar *>();
    QVERIFY(sidebar);
    sidebar->headers().at(1)->click();
    QCOMPARE(automation->activeAccount(), QStringLiteral("account-2"));
    QVERIFY(!automation->accounts().contains(QStringLiteral("account-2")));

    // Notify About New Mail says why it is disabled, in the menu and the
    // status bar
    QAction *notify = action(window, QStringLiteral("action_notify_folder"));
    QMenu *mailboxMenu = nullptr;
    for (QObject *owner : notify->associatedObjects()) {
      if (auto *menu = qobject_cast<QMenu *>(owner))
        mailboxMenu = menu;
    }
    QVERIFY(mailboxMenu);
    QVERIFY(mailboxMenu->toolTipsVisible());
    Q_EMIT mailboxMenu->aboutToShow();
    QVERIFY(!notify->isEnabled());
    QVERIFY(notify->toolTip().contains(QLatin1String("POP3 and JMAP")));
    QCOMPARE(notify->statusTip(), notify->toolTip());
    sidebar->headers().at(0)->click();
    Q_EMIT mailboxMenu->aboutToShow();
    if (notify->isEnabled())
      QVERIFY(notify->statusTip().isEmpty());
    else
      QVERIFY(!notify->statusTip().isEmpty());
    QVERIFY(!notify->toolTip().contains(QLatin1String("POP3")));

    // Configure Notifications lists the POP3 account to say why its choices
    // do not apply
    bool answered = false;
    answerNextDialog([&answered](QWidget *dialog) {
      auto *accountList = dialog->findChild<QComboBox *>(
          QStringLiteral("notifyAccount"));
      auto *note =
          dialog->findChild<QWidget *>(QStringLiteral("notifyLocalStoreNote"));
      auto *mode = dialog->findChild<QComboBox *>(QStringLiteral("notifyMode"));
      QVERIFY(accountList && note && mode);
      QCOMPARE(accountList->count(), 2);
      QCOMPARE(accountList->currentData().toString(),
               QStringLiteral("account-1"));
      QVERIFY(!note->isVisible());
      QVERIFY(mode->isEnabled());
      accountList->setCurrentIndex(
          accountList->findData(QStringLiteral("account-2")));
      QVERIFY(note->isVisible());
      QVERIFY(!mode->isEnabled());
      answered = true;
      qobject_cast<QDialog *>(dialog)->reject();
    });
    action(window, QStringLiteral("action_configure_notifications"))
        ->trigger();
    QTRY_VERIFY(answered);
  }

  void sidebarHeaderMenuActsOnItsAccount() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    seedTwoAccounts(directory, settings);
    auto active = [&settings]() {
      return settings.value(QStringLiteral("accounts/active")).toString();
    };

    Gui::MainWindow window(&settings);
    window.resize(1000, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *sidebar = window.findChild<Gui::AccountSidebar *>();
    QVERIFY(sidebar);
    QCOMPARE(sidebar->headers().size(), 2);
    for (QToolButton *header : sidebar->headers())
      QCOMPARE(header->contextMenuPolicy(), Qt::CustomContextMenu);

    // Renaming another account leaves the active one alone
    QMenu *menu = openAccountMenu(window, sidebar->headers().at(1));
    QVERIFY(menu);
    auto *rename = menu->findChild<QAction *>(
        QStringLiteral("action_account_menu_rename"));
    auto *remove = menu->findChild<QAction *>(
        QStringLiteral("action_account_menu_remove"));
    QVERIFY(rename && remove);
    QVERIFY(remove->isEnabled());
    answerNextDialog([](QWidget *dialog) {
      auto *input = qobject_cast<QInputDialog *>(dialog);
      QVERIFY(input);
      input->setTextValue(QStringLiteral("Family"));
      input->accept();
    });
    rename->trigger();
    menu->close();
    QTRY_COMPARE(
        settings.value(QStringLiteral("accounts/names/account-2")).toString(),
        QStringLiteral("Family"));
    QCOMPARE(active(), QStringLiteral("account-1"));
    QCOMPARE(sidebar->headers().at(1)->text(), QStringLiteral("Family"));

    // The settings dialog edits the shown account, so it switches first
    menu = openAccountMenu(window, sidebar->headers().at(1));
    QVERIFY(menu);
    auto *accountSettings = menu->findChild<QAction *>(
        QStringLiteral("action_account_menu_settings"));
    QVERIFY(accountSettings);
    QString dialogTitle;
    answerNextDialog([&dialogTitle](QWidget *dialog) {
      dialogTitle = dialog->windowTitle();
      qobject_cast<QDialog *>(dialog)->reject();
    });
    accountSettings->trigger();
    menu->close();
    QTRY_VERIFY(dialogTitle.contains(QStringLiteral("Family")));
    QCOMPARE(active(), QStringLiteral("account-2"));

    // Removing the account that is not shown keeps the shown one
    menu = openAccountMenu(window, sidebar->headers().at(0));
    QVERIFY(menu);
    remove = menu->findChild<QAction *>(
        QStringLiteral("action_account_menu_remove"));
    QVERIFY(remove);
    QString question;
    answerNextDialog([&question](QWidget *dialog) {
      auto *box = qobject_cast<QMessageBox *>(dialog);
      QVERIFY(box);
      question = box->text();
      box->button(QMessageBox::Yes)->click();
    });
    remove->trigger();
    menu->close();
    QTRY_COMPARE(settings.value(QStringLiteral("accounts/ids")).toStringList(),
                 QStringList{QStringLiteral("account-2")});
    QVERIFY(question.contains(QStringLiteral("Work")));
    QCOMPARE(active(), QStringLiteral("account-2"));
    QVERIFY(sidebar->headers().isEmpty());
  }

  void navigationToolbarPlacement()
  {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      // Current settings version, so the legacy conversion does not clear the saved state
      settings.setValue(Common::SettingsNames::settingsVersion, 2);
      auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
      KConfigGroup appearance(config, QStringLiteral("Appearance"));
      appearance.writeEntry("NavigationToolbarPosition", QStringLiteral("top"));
      QVERIFY(config->sync());

      QByteArray savedState;
      {
          Gui::MainWindow window(&settings);
          window.show();
          QVERIFY(QTest::qWaitForWindowExposed(&window));
          auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
          QVERIFY(toolbar);
          // The setting places the toolbar on the top edge, where it runs across
          QCOMPARE(window.toolBarArea(toolbar), Qt::TopToolBarArea);
          QCOMPARE(toolbar->orientation(), Qt::Horizontal);

          // The View menu moves it to the right edge, where it runs vertically
          auto *right = window.findChild<QAction *>(QStringLiteral("navigationToolbar_right"));
          QVERIFY(right);
          QVERIFY(!right->isChecked());
          right->trigger();
          QVERIFY(right->isChecked());
          QCOMPARE(window.toolBarArea(toolbar), Qt::RightToolBarArea);
          QCOMPARE(toolbar->orientation(), Qt::Vertical);
          config->reparseConfiguration();
          QCOMPARE(KConfigGroup(config, QStringLiteral("Appearance")).readEntry("NavigationToolbarPosition", QString()),
              QStringLiteral("right"));

          // Moving the toolbar does not show it when the user has hidden it
          toolbar->hide();
          window.findChild<QAction *>(QStringLiteral("navigationToolbar_left"))->trigger();
          QCOMPARE(window.toolBarArea(toolbar), Qt::LeftToolBarArea);
          QVERIFY(toolbar->isHidden());
          toolbar->show();
          savedState = window.saveState();
      }

      // The saved window state records the toolbar on the left edge; the bottom
      // edge chosen in the settings must still win over it
      appearance.writeEntry("NavigationToolbarPosition", QStringLiteral("bottom"));
      QVERIFY(config->sync());
      settings.setValue(Common::SettingsNames::windowState, savedState);
      Gui::MainWindow restored(&settings);
      restored.show();
      QVERIFY(QTest::qWaitForWindowExposed(&restored));
      auto *restoredToolbar = restored.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
      QVERIFY(restoredToolbar);
      QCOMPARE(restored.toolBarArea(restoredToolbar), Qt::BottomToolBarArea);
  }

  void navigationToolbarSettingAppliesWithoutRestart() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);
      auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
      KConfigGroup(config, QStringLiteral("Appearance")).writeEntry("NavigationToolbarPosition", QStringLiteral("left"));
      QVERIFY(config->sync());

      Gui::MainWindow window(&settings);
      window.resize(1000, 700);
      window.show();
      QVERIFY(QTest::qWaitForWindowExposed(&window));
      auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
      QVERIFY(toolbar);
      QCOMPARE(window.toolBarArea(toolbar), Qt::LeftToolBarArea);

      // On the left edge the toolbar runs the full height of the shell, from
      // its top edge to its bottom edge, and does not reach the status bar
      QWidget *shell = window.centralWidget();
      QVERIFY(shell);
      const int shellTop = shell->mapToGlobal(QPoint(0, 0)).y();
      const int shellBottom = shellTop + shell->height();
      const int toolbarTop = toolbar->mapToGlobal(QPoint(0, 0)).y();
      const int toolbarBottom = toolbarTop + toolbar->height();
      QVERIFY(qAbs(toolbarTop - shellTop) <= 2);
      QVERIFY(qAbs(toolbarBottom - shellBottom) <= 2);

      // The settings dialog offers the edge with the saved value selected, and
      // saving it moves the toolbar without a restart
      bool sawControl = false;
      answerNextDialog([&sawControl](QWidget *widget) {
          auto *dialog = qobject_cast<QDialog *>(widget);
          QVERIFY(dialog);
          auto *edge = dialog->findChild<QComboBox *>(QStringLiteral("navigationToolbarPosition"));
          QVERIFY(edge);
          QCOMPARE(edge->currentData().toString(), QStringLiteral("left"));
          sawControl = true;
          edge->setCurrentIndex(edge->findData(QStringLiteral("top")));
          dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
      });
      QMetaObject::invokeMethod(&window, "slotShowSettings", Qt::DirectConnection);
      QVERIFY(sawControl);
      QCOMPARE(window.toolBarArea(toolbar), Qt::TopToolBarArea);
      QCOMPARE(toolbar->orientation(), Qt::Horizontal);
      auto *top = window.findChild<QAction *>(QStringLiteral("navigationToolbar_top"));
      QVERIFY(top && top->isChecked());
      auto *left = window.findChild<QAction *>(QStringLiteral("navigationToolbar_left"));
      QVERIFY(left && !left->isChecked());
      config->reparseConfiguration();
      QCOMPARE(KConfigGroup(config, QStringLiteral("Appearance")).readEntry("NavigationToolbarPosition", QString()),
          QStringLiteral("top"));
  }

  void navigationToolbarFullHeight() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);
      auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
      KConfigGroup appearance(config, QStringLiteral("Appearance"));
      appearance.writeEntry("NavigationToolbarPosition", QStringLiteral("full-left"));
      QVERIFY(config->sync());

      // The toolbar spans the shell's full height; the one status bar moves into
      // the shell beside it, so its bottom lines up with the toolbar's bottom
      auto checkFullHeight = [](Gui::MainWindow &window, Qt::ToolBarArea area) {
          auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
          QVERIFY(toolbar);
          QCOMPARE(window.toolBarArea(toolbar), area);
          QCOMPARE(toolbar->orientation(),
                   area == Qt::LeftToolBarArea || area == Qt::RightToolBarArea ? Qt::Vertical : Qt::Horizontal);
          QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
          QCoreApplication::processEvents();
          const QList<QStatusBar *> bars = window.findChildren<QStatusBar *>();
          QCOMPARE(bars.size(), 1);
          QStatusBar *statusBar = bars.first();
          QVERIFY(statusBar->isVisible());
          QCOMPARE(statusBar->parentWidget(), window.centralWidget());
          QCOMPARE(window.findChild<QWidget *>(QStringLiteral("statusItems"))->parentWidget(), statusBar);

          const auto globalRect = [](const QWidget *widget) {
              return QRect(widget->mapToGlobal(QPoint(0, 0)), widget->size());
          };
          const QRect toolbarRect = globalRect(toolbar);
          const QRect statusRect = globalRect(statusBar);
          QVERIFY(qAbs(toolbarRect.bottom() - statusRect.bottom()) <= 2);
          if (area == Qt::LeftToolBarArea)
              QVERIFY(statusRect.left() > toolbarRect.right());
          else
              QVERIFY(statusRect.right() < toolbarRect.left());
      };

      {
          Gui::MainWindow window(&settings);
          window.resize(1000, 700);
          window.show();
          QVERIFY(QTest::qWaitForWindowExposed(&window));
          checkFullHeight(window, Qt::LeftToolBarArea);

          // The View menu moves the full-height toolbar to the right edge, with the
          // status bar still beside it and still the only one
          window.findChild<QAction *>(QStringLiteral("navigationToolbar_full-right"))->trigger();
          checkFullHeight(window, Qt::RightToolBarArea);

          // The default bottom edge gives the status bar back to the window
          auto *bottom = window.findChild<QAction *>(QStringLiteral("navigationToolbar_bottom"));
          QVERIFY(bottom);
          bottom->trigger();
          auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
          QCOMPARE(window.toolBarArea(toolbar), Qt::BottomToolBarArea);
          QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
          const QList<QStatusBar *> bars = window.findChildren<QStatusBar *>();
          QCOMPARE(bars.size(), 1);
          QCOMPARE(bars.first()->parentWidget(), static_cast<QWidget *>(&window));
          QCOMPARE(window.findChild<QWidget *>(QStringLiteral("statusItems"))->parentWidget(), bars.first());
          window.findChild<QAction *>(QStringLiteral("navigationToolbar_full-left"))->trigger();
          checkFullHeight(window, Qt::LeftToolBarArea);
      }

      // A restart applies the saved full-height setting in the same layout
      Gui::MainWindow restored(&settings);
      restored.resize(1000, 700);
      restored.show();
      QVERIFY(QTest::qWaitForWindowExposed(&restored));
      checkFullHeight(restored, Qt::LeftToolBarArea);
  }

  // The toolbar position is a desktop setting shared by every test in this
  // process, so each test starts from the default placement
  void cleanup() {
      auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
      KConfigGroup(config, QStringLiteral("Appearance")).deleteEntry(QStringLiteral("NavigationToolbarPosition"));
      config->sync();
  }

  void navigationToolbarInSideColumn() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);
      auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
      KConfigGroup appearance(config, QStringLiteral("Appearance"));
      appearance.writeEntry("NavigationToolbarPosition", QStringLiteral("left-column-top"));
      QVERIFY(config->sync());

      Gui::MainWindow window(&settings);
      window.resize(1000, 700);
      window.show();
      QVERIFY(QTest::qWaitForWindowExposed(&window));
      auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
      auto *leftColumn = window.findChild<QSplitter *>(QStringLiteral("shellLeftColumn"));
      auto *rightColumn = window.findChild<QSplitter *>(QStringLiteral("shellRightColumn"));
      auto *sidebar = window.findChild<Gui::AccountSidebar *>();
      QVERIFY(toolbar && leftColumn && rightColumn && sidebar);

      // The toolbar leads the left column, runs across it, and the folder tree
      // follows it
      QCOMPARE(toolbar->parentWidget(), leftColumn);
      QCOMPARE(leftColumn->indexOf(toolbar), 0);
      QCOMPARE(leftColumn->indexOf(sidebar), 1);
      QCOMPARE(toolbar->orientation(), Qt::Horizontal);
      QVERIFY(toolbar->isVisible());
      QVERIFY(leftColumn->isVisible());

      // The bottom of the right column takes the toolbar and shows that column
      window.findChild<QAction *>(QStringLiteral("navigationToolbar_right-column-bottom"))->trigger();
      QCOMPARE(toolbar->parentWidget(), rightColumn);
      QCOMPARE(rightColumn->indexOf(toolbar), rightColumn->count() - 1);
      QCOMPARE(toolbar->orientation(), Qt::Horizontal);
      QVERIFY(toolbar->isVisible());
      QTRY_VERIFY(rightColumn->isVisible());
      QCOMPARE(sidebar->parentWidget(), leftColumn);

      // Moving back to the window's left edge makes the toolbar vertical again
      // and hides the column it leaves
      window.findChild<QAction *>(QStringLiteral("navigationToolbar_left"))->trigger();
      QCOMPARE(window.toolBarArea(toolbar), Qt::LeftToolBarArea);
      QCOMPARE(toolbar->orientation(), Qt::Vertical);
      QVERIFY(toolbar->isVisible());
      QTRY_VERIFY(!rightColumn->isVisible());

      // A hidden toolbar stays hidden when it moves into a column
      toolbar->hide();
      window.findChild<QAction *>(QStringLiteral("navigationToolbar_left-column-bottom"))->trigger();
      QCOMPARE(toolbar->parentWidget(), leftColumn);
      QCOMPARE(leftColumn->indexOf(toolbar), leftColumn->count() - 1);
      QVERIFY(toolbar->isHidden());
      toolbar->show();
      QTRY_VERIFY(toolbar->isVisible());

      // The one-at-a-time layout owns the side columns, so the toolbar falls
      // back to the window's left edge until that layout is left
      QVERIFY(QMetaObject::invokeMethod(&window, "slotLayoutOneAtTime"));
      QCOMPARE(window.toolBarArea(toolbar), Qt::LeftToolBarArea);
      QCOMPARE(toolbar->orientation(), Qt::Vertical);
      QVERIFY(toolbar->isVisible());
      QVERIFY(QMetaObject::invokeMethod(&window, "slotLayoutCompact"));
      QCOMPARE(toolbar->parentWidget(), leftColumn);
      QCOMPARE(leftColumn->indexOf(toolbar), leftColumn->count() - 1);
      QCOMPARE(toolbar->orientation(), Qt::Horizontal);
      QVERIFY(toolbar->isVisible());
  }

  // Each placement keeps the menu markers in the bottom trailing corner of the
  // toolbar buttons that are shown, across a column or down a window edge
  void navigationToolbarMenuMarkersInEveryPlacement() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);

      Gui::MainWindow window(&settings);
      window.resize(1400, 800);
      window.show();
      QVERIFY(QTest::qWaitForWindowExposed(&window));
      auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
      QVERIFY(toolbar);

      const QStringList placements = {
          QStringLiteral("top"),
          QStringLiteral("bottom"),
          QStringLiteral("left"),
          QStringLiteral("right"),
          QStringLiteral("full-left"),
          QStringLiteral("full-right"),
          QStringLiteral("left-column-top"),
          QStringLiteral("left-column-bottom"),
          QStringLiteral("right-column-top"),
          QStringLiteral("right-column-bottom"),
      };
      // The menu-marked buttons that are shown; the toolbar lays out its items
      // asynchronously after a move, so callers wait for it to settle
      auto markedShown = [toolbar]() {
          QList<QToolButton *> shown;
          for (QToolButton *button : toolbar->findChildren<QToolButton *>()) {
              if (button->property("plasmaImpresarioMenuMarker").toBool() && button->isVisible())
                  shown.append(button);
          }
          return shown;
      };
      // New Message, Reply, Move to Folder, the network indicator and the main menu
      QCOMPARE(markedShownCount(toolbar, false), 5);
      for (const QString &placement : placements) {
          window.findChild<QAction *>(QStringLiteral("navigationToolbar_") + placement)->trigger();
          QTRY_VERIFY(toolbar->isVisible());
          // Compose and reply lead the toolbar, so at least those are always shown
          QTRY_VERIFY(markedShown().size() >= 2);
          QTRY_VERIFY(toolbar->height() > 0 && markedShown().first()->height() > 0);
          const QList<QToolButton *> shown = markedShown();
          for (QToolButton *button : shown) {
              const QList<QPoint> pixels = menuMarkerPixels(button);
              QVERIFY2(pixels.size() >= 5,
                       qPrintable(QStringLiteral("%1: no marker on %2 (%3, %4 x %5)")
                                      .arg(placement, button->objectName(), button->text())
                                      .arg(button->width())
                                      .arg(button->height())));
              for (const QPoint &pixel : pixels) {
                  QVERIFY2(pixel.x() >= button->width() - 12 && pixel.y() >= button->height() - 12,
                           qPrintable(QStringLiteral("%1: marker pixel %2,%3 is outside the corner")
                                          .arg(placement)
                                          .arg(pixel.x())
                                          .arg(pixel.y())));
              }
          }
      }
  }

  // The side-column toolbar cannot show every item at the default width. The
  // menu-bearing buttons that overflow are hidden in the toolbar and are not
  // listed in the extension menu, so their menus cannot be opened from there.
  // This is a known gap (#151); the expected failure flips to a pass when the
  // overflow presents those menus.
  void sideColumnOverflowListsHiddenMenuButtons() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);

      Gui::MainWindow window(&settings);
      window.resize(1400, 800);
      window.show();
      QVERIFY(QTest::qWaitForWindowExposed(&window));
      auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
      QVERIFY(toolbar);
      window.findChild<QAction *>(QStringLiteral("navigationToolbar_left-column-top"))->trigger();
      QTRY_VERIFY(toolbar->isVisible());
      auto *extension = toolbar->findChild<QToolButton *>(QStringLiteral("qt_toolbar_ext_button"));
      QVERIFY(extension);
      QTRY_VERIFY(extension->isVisible());

      int hiddenMenuButtons = 0;
      for (QToolButton *button : toolbar->findChildren<QToolButton *>()) {
          if (button != extension && button->menu() && !button->isVisible())
              ++hiddenMenuButtons;
      }
      QVERIFY2(hiddenMenuButtons > 0, "the default column width should overflow menu buttons");

      // The extension button shows its menu with a blocking event loop. Count
      // the listed submenus from a queued aboutToShow and close the menu there;
      // the timer is only a bound so a broken menu cannot hang the run.
      QMenu *overflow = extension->menu();
      QVERIFY(overflow);
      int listedSubmenus = -1;
      connect(
          overflow, &QMenu::aboutToShow, overflow,
          [overflow, &listedSubmenus]() {
              listedSubmenus = 0;
              for (QAction *action : overflow->actions()) {
                  if (action->menu())
                      ++listedSubmenus;
              }
              overflow->close();
          },
          Qt::QueuedConnection);
      QTimer::singleShot(3000, overflow, [overflow]() {
          if (overflow->isVisible())
              overflow->close();
      });
      QTest::mouseClick(extension, Qt::LeftButton);

      QEXPECT_FAIL("", "#151: hidden menu buttons are not listed in the overflow menu", Continue);
      QCOMPARE(listedSubmenus, hiddenMenuButtons);
  }

  void mainToolbarSpacerPushesUtilityItemsToTheFarEnd() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);

      Gui::MainWindow window(&settings);
      window.resize(1400, 800);
      window.show();
      QVERIFY(QTest::qWaitForWindowExposed(&window));
      auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
      QVERIFY(toolbar);
      window.findChild<QAction *>(QStringLiteral("navigationToolbar_top"))->trigger();
      QTRY_VERIFY(toolbar->isVisible());
      auto *spacer = toolbar->findChild<QWidget *>(QStringLiteral("mainToolbarSpacer"));
      auto *moveButton = toolbar->findChild<QToolButton *>(QStringLiteral("moveToFolderButton"));
      QVERIFY(spacer);
      QVERIFY(moveButton);

      // The spacer takes the free width after the mail actions, so the status
      // indicators and the main menu end at the far side of the toolbar
      QTRY_VERIFY(spacer->width() >= 100);
      const int moveRight = moveButton->mapTo(toolbar, QPoint(moveButton->width(), 0)).x();
      const int spacerLeft = spacer->mapTo(toolbar, QPoint(0, 0)).x();
      const int spacerRight = spacerLeft + spacer->width();
      QVERIFY2(moveRight <= spacerLeft,
               qPrintable(QStringLiteral("mail ends at %1, spacer starts at %2").arg(moveRight).arg(spacerLeft)));

      QWidget *last = nullptr;
      QLayout *layout = toolbar->layout();
      for (int i = 0; i < layout->count(); ++i) {
          QWidget *widget = layout->itemAt(i)->widget();
          if (widget && widget->isVisible())
              last = widget;
      }
      QVERIFY(last);
      const int lastRight = last->mapTo(toolbar, QPoint(last->width(), 0)).x();
      QVERIFY2(lastRight >= spacerRight,
               qPrintable(QStringLiteral("utility ends at %1, spacer ends at %2").arg(lastRight).arg(spacerRight)));
      const int missing = toolbar->width() - lastRight;
      QVERIFY2(missing <= 16, qPrintable(QStringLiteral("utility items stop %1 px short").arg(missing)));
  }

  void navigationToolbarColumnSurvivesRestart() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);
      auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
      KConfigGroup appearance(config, QStringLiteral("Appearance"));
      appearance.writeEntry("NavigationToolbarPosition", QStringLiteral("right-column-top"));
      QVERIFY(config->sync());

      {
          Gui::MainWindow window(&settings);
          window.resize(1000, 700);
          window.show();
          QVERIFY(QTest::qWaitForWindowExposed(&window));
          auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
          auto *rightColumn = window.findChild<QSplitter *>(QStringLiteral("shellRightColumn"));
          QVERIFY(toolbar && rightColumn);
          QCOMPARE(toolbar->parentWidget(), rightColumn);
          QCOMPARE(rightColumn->indexOf(toolbar), 0);
      }

      // The window state saved on exit does not undo the column the setting names
      Gui::MainWindow restored(&settings);
      restored.resize(1000, 700);
      restored.show();
      QVERIFY(QTest::qWaitForWindowExposed(&restored));
      auto *toolbar = restored.findChild<QToolBar *>(QStringLiteral("mainToolbar"));
      auto *rightColumn = restored.findChild<QSplitter *>(QStringLiteral("shellRightColumn"));
      QVERIFY(toolbar && rightColumn);
      QCOMPARE(toolbar->parentWidget(), rightColumn);
      QCOMPARE(rightColumn->indexOf(toolbar), 0);
      QCOMPARE(toolbar->orientation(), Qt::Horizontal);
      QVERIFY(toolbar->isVisible());
  }

  void panesSurviveRestart() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);

      QList<int> savedRow;
      QList<int> savedMain;
      {
          Gui::MainWindow window(&settings);
          window.resize(1000, 700);
          window.show();
          QVERIFY(QTest::qWaitForWindowExposed(&window));
          auto *row = window.findChild<QSplitter *>(QStringLiteral("shellRow"));
          auto *mainColumn = window.findChild<QSplitter *>(QStringLiteral("shellMainColumn"));
          QVERIFY(row);
          QVERIFY(mainColumn);
          // The account sidebar opens on the left; the drag leaves it open
          row->setSizes({300, 700, 0});
          mainColumn->setSizes({180, 420});
          QCoreApplication::processEvents();
          savedRow = row->sizes();
          savedMain = mainColumn->sizes();
          QVERIFY(savedRow.at(0) > 0);
          QVERIFY(savedMain.at(0) > 0);

          window.menuBar()->setVisible(false);
          QVERIFY(window.close());
      }

      Gui::MainWindow restored(&settings);
      restored.resize(1000, 700);
      restored.show();
      QVERIFY(QTest::qWaitForWindowExposed(&restored));
      QCoreApplication::processEvents();
      auto *row = restored.findChild<QSplitter *>(QStringLiteral("shellRow"));
      auto *mainColumn = restored.findChild<QSplitter *>(QStringLiteral("shellMainColumn"));
      QVERIFY(row);
      QVERIFY(mainColumn);
      QCOMPARE(row->sizes().size(), savedRow.size());
      for (int i = 0; i < savedRow.size(); ++i)
          QVERIFY(qAbs(row->sizes().at(i) - savedRow.at(i)) <= 2);
      QCOMPARE(mainColumn->sizes().size(), savedMain.size());
      for (int i = 0; i < savedMain.size(); ++i)
          QVERIFY(qAbs(mainColumn->sizes().at(i) - savedMain.at(i)) <= 2);
      QVERIFY(!restored.menuBar()->isVisible());
  }

  void collapsedColumnsSurviveRestart() {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                         QSettings::IniFormat);
      seedTwoAccounts(directory, settings);
      settings.setValue(Common::SettingsNames::settingsVersion, 2);

      QList<int> savedRow;
      {
          Gui::MainWindow window(&settings);
          window.resize(1000, 700);
          window.show();
          QVERIFY(QTest::qWaitForWindowExposed(&window));
          auto *row = window.findChild<QSplitter *>(QStringLiteral("shellRow"));
          QVERIFY(row);
          // Collapse the account sidebar and keep the main column open
          row->setSizes({0, 1000, 0});
          QCoreApplication::processEvents();
          savedRow = row->sizes();
          QCOMPARE(savedRow.at(0), 0);
          QVERIFY(savedRow.at(1) > 0);
          QVERIFY(window.close());
      }

      Gui::MainWindow restored(&settings);
      restored.resize(1000, 700);
      restored.show();
      QVERIFY(QTest::qWaitForWindowExposed(&restored));
      QCoreApplication::processEvents();
      auto *row = restored.findChild<QSplitter *>(QStringLiteral("shellRow"));
      QVERIFY(row);
      QCOMPARE(row->sizes().size(), savedRow.size());
      // A collapsed column stays collapsed, and the open main column stays open
      QCOMPARE(row->sizes().at(0), 0);
      QVERIFY(row->sizes().at(1) > 0);
  }

  static bool focusIsWithin(QWidget *pane) {
    QWidget *focus = QApplication::focusWidget();
    return focus && (focus == pane || pane->isAncestorOf(focus));
  }

  void focusPaneSurvivesRestart() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    seedTwoAccounts(directory, settings);
    settings.setValue(Common::SettingsNames::settingsVersion, 2);

    {
      Gui::MainWindow window(&settings);
      window.resize(1000, 700);
      window.show();
      QVERIFY(QTest::qWaitForWindowExposed(&window));
      QVERIFY(QTest::qWaitForWindowActive(&window));
      auto *messages = window.findChild<Gui::MsgListView *>(
          QStringLiteral("messageListView"));
      QVERIFY(messages);
      window.activateWindow();
      messages->setFocus(Qt::OtherFocusReason);
      QTRY_VERIFY(focusIsWithin(messages));
      QVERIFY(window.close());
    }

    Gui::MainWindow restored(&settings);
    restored.resize(1000, 700);
    restored.show();
    QVERIFY(QTest::qWaitForWindowExposed(&restored));
    QVERIFY(QTest::qWaitForWindowActive(&restored));
    auto *restoredMessages = restored.findChild<Gui::MsgListView *>(
        QStringLiteral("messageListView"));
    QVERIFY(restoredMessages);
    restored.activateWindow();
    QTRY_VERIFY(focusIsWithin(restoredMessages));
  }

  void headerRegionIsOptional() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    seedTwoAccounts(directory, settings);

    Gui::MainWindow window(&settings);
    window.resize(1000, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *header = window.findChild<Gui::ShellHeader *>();
    auto *body = window.findChild<QSplitter *>(QStringLiteral("shellBody"));
    QVERIFY(header && body);
    QCOMPARE(header->parentWidget(), window.centralWidget());
    QCOMPARE(body->parentWidget(), window.centralWidget());
    auto *shellLayout = window.centralWidget()->layout();
    QVERIFY(shellLayout->indexOf(header) < shellLayout->indexOf(body));

    // Off by default, so the default look is unchanged
    QVERIFY(!header->isVisible());
    QAction *toggle = header->toggleAction();
    QVERIFY(!toggle->isChecked());
    bool inViewMenu = false;
    for (QMenu *menu : window.menuBar()->findChildren<QMenu *>()) {
      if (menu->actions().contains(toggle))
        inViewMenu = true;
    }
    QVERIFY(inViewMenu);

    QCOMPARE(header->contextText(), QStringLiteral("Work"));
    toggle->trigger();
    QVERIFY(header->isVisible());
    auto config =
        KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
    config->reparseConfiguration();
    QVERIFY(KConfigGroup(config, QStringLiteral("Appearance"))
                .readEntry("ShowHeader", false));

    auto *sidebar = window.findChild<Gui::AccountSidebar *>();
    QVERIFY(sidebar);
    sidebar->headers().at(1)->click();
    QCOMPARE(header->contextText(), QStringLiteral("Home"));
    QVERIFY(header->statusText().isEmpty());

    // The header is a focus region of its own while it is shown
    auto *previous = window.findChild<QAction *>(
        QStringLiteral("action_focus_previous_region"));
    QVERIFY(previous);
    window.activateWindow();
    window.findChild<QAction *>(QStringLiteral("action_focus_mailbox_tree"))
        ->trigger();
    previous->trigger();
    // The toolbar's account selector comes between the header and the folders
    // when the toolbar shows it
    if (window.focusWidget() != header->focusTarget())
      previous->trigger();
    QCOMPARE(window.focusWidget(), header->focusTarget());

    toggle->trigger();
    QVERIFY(!header->isVisible());
    config->reparseConfiguration();
    QVERIFY(!KConfigGroup(config, QStringLiteral("Appearance"))
                 .readEntry("ShowHeader", true));
  }

  void legacyCompactPaneSizesCarryOver() {
    const QByteArray outer = legacySplitterState(Qt::Horizontal, {220, 780});
    const QByteArray inner = legacySplitterState(Qt::Vertical, {100, 500});
    QVERIFY(!outer.isEmpty() && !inner.isEmpty());
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    const QString group = seedLegacyLayout(
        settings, Common::SettingsNames::guiSizesInMainWinWhenCompact, outer,
        inner, false);

    Gui::MainWindow window(&settings);
    window.resize(1000, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *row = window.findChild<QSplitter *>(QStringLiteral("shellRow"));
    auto *mainColumn =
        window.findChild<QSplitter *>(QStringLiteral("shellMainColumn"));
    QVERIFY(row && mainColumn);
    QCOMPARE(mainColumn->orientation(), Qt::Vertical);
    QTRY_VERIFY2(qAbs(row->sizes().first() - 220) <= 2,
                 qPrintable(QString::number(row->sizes().first())));
    // The message list keeps about a sixth of the column
    const QList<int> panes = mainColumn->sizes();
    QCOMPARE(panes.size(), 2);
    QVERIFY2(panes.at(1) > panes.at(0) * 3,
             qPrintable(QStringLiteral("%1 and %2")
                            .arg(panes.at(0))
                            .arg(panes.at(1))));
    verifyLegacyKeysRemoved(settings, group);
  }

  void legacyWidePaneSizesCarryOver() {
    // The folder tree was on the right; the shell shows it on the left
    const QByteArray outer =
        legacySplitterState(Qt::Horizontal, {250, 550, 200});
    QVERIFY(!outer.isEmpty());
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    settings.setValue(Common::SettingsNames::guiMainWindowLayout,
                      Common::SettingsNames::guiMainWindowLayoutWide);
    // The layout is an application setting, shared by every test here
    UiUtils::SettingsStore::setAppValue(
        QStringLiteral("Appearance/Layout"),
        Common::SettingsNames::guiMainWindowLayoutWide);
    const auto resetLayout = qScopeGuard([] {
      UiUtils::SettingsStore::setAppValue(QStringLiteral("Appearance/Layout"),
                                          QVariant());
    });
    const QString group = seedLegacyLayout(
        settings, Common::SettingsNames::guiSizesInMainWinWhenWide, outer,
        QByteArray(), true);

    Gui::MainWindow window(&settings);
    // Wide enough that the reader is not held at its minimum width
    window.resize(1600, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *row = window.findChild<QSplitter *>(QStringLiteral("shellRow"));
    auto *mainColumn =
        window.findChild<QSplitter *>(QStringLiteral("shellMainColumn"));
    auto *sidebar = window.findChild<Gui::AccountSidebar *>();
    QVERIFY(row && mainColumn && sidebar);
    QCOMPARE(sidebar->parentWidget()->objectName(),
             QStringLiteral("shellLeftColumn"));
    QCOMPARE(mainColumn->orientation(), Qt::Horizontal);
    QTRY_VERIFY2(qAbs(row->sizes().first() - 200) <= 2,
                 qPrintable(QString::number(row->sizes().first())));
    // The message list and the reader keep their 5:11 split instead of halves
    const QList<int> panes = mainColumn->sizes();
    QCOMPARE(panes.size(), 2);
    const double ratio = double(panes.at(0)) / std::max(1, panes.at(1));
    QVERIFY2(ratio > 0.35 && ratio < 0.6, qPrintable(QString::number(ratio)));
    verifyLegacyKeysRemoved(settings, group);
  }

  void requestsBringTheirWindowForward() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    Gui::MainWindow window(&settings);
    window.accountSettings()->setValue(Common::SettingsNames::msaMethodKey,
                                       Common::SettingsNames::methodSENDMAIL);
    window.accountSettings()->setValue(Common::SettingsNames::sendmailKey,
                                       QStringLiteral("/bin/false"));
    // As registered on the session bus for requests from other processes
    auto *bridge = new IPC::MainWindowBridge(&window);

    // Unusable tokens are not kept
    bridge->setActivationToken(QStringLiteral("not a token"));
    QVERIFY(!window.hasActivationToken());

    // A launch of the application shows the hidden window and spends the token
    QVERIFY(window.isHidden());
    bridge->setActivationToken(QStringLiteral("launcher-token"));
    QVERIFY(window.hasActivationToken());
    bridge->showMainWindow();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(!window.hasActivationToken());
    QTRY_COMPARE(QApplication::activeWindow(), &window);

    // A mailto: request brings its composer forward, not the main window
    bridge->setActivationToken(QStringLiteral("portal-token"));
    bridge->composeMail(QStringLiteral("mailto:bob@example.test?subject=Hello"));
    QVERIFY(!window.hasActivationToken());
    Gui::ComposeWidget *composer = nullptr;
    for (QWidget *widget : QApplication::topLevelWidgets()) {
      if (auto *found = qobject_cast<Gui::ComposeWidget *>(widget))
        composer = found;
    }
    QVERIFY(composer);
    QVERIFY(QTest::qWaitForWindowExposed(composer));
    QTRY_COMPARE(QApplication::activeWindow(), composer);

    // Plasma Search and notifications show the main window again
    bridge->setActivationToken(QStringLiteral("runner-token"));
    window.showMainWindow();
    QVERIFY(!window.hasActivationToken());
    QTRY_COMPARE(QApplication::activeWindow(), &window);
    delete composer;
  }

  void sessionEndSavesUnsentMessages() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    Gui::MainWindow window(&settings);
    window.accountSettings()->setValue(Common::SettingsNames::msaMethodKey,
                                       Common::SettingsNames::methodSENDMAIL);
    window.accountSettings()->setValue(Common::SettingsNames::sendmailKey,
                                       QStringLiteral("/bin/false"));
    const QDir drafts(Common::writablePath(Common::LOCATION_CACHE) +
                      QLatin1String("Drafts/"));
    const QStringList filter{QStringLiteral("*.draft")};
    const QStringList before = drafts.entryList(filter, QDir::Files);
    const auto newDrafts = [&]() {
      QStringList found = drafts.entryList(filter, QDir::Files);
      found.removeIf(
          [&](const QString &name) { return before.contains(name); });
      return found;
    };

    // One composer has an unsent message; another was never edited
    auto *edited = Gui::ComposeWidget::createBlank(&window);
    QVERIFY(edited);
    QTest::qWait(2);
    auto *untouched = Gui::ComposeWidget::createBlank(&window);
    QVERIFY(untouched);
    auto *subject = edited->findChild<QLineEdit *>(QStringLiteral("subject"));
    QVERIFY(subject);
    subject->setText(QStringLiteral("Unsent at logout"));

    // The session ends: only the unsent message is saved, without asking
    window.saveUnsentMessages();
    const QStringList saved = newDrafts();
    QCOMPARE(saved.size(), 1);
    const QString path = drafts.filePath(saved.first());

    // The draft reopens with the message
    auto *recovered = Gui::ComposeWidget::createDraft(&window, path);
    QVERIFY(recovered);
    QCOMPARE(recovered->findChild<QLineEdit *>(QStringLiteral("subject"))->text(),
             QStringLiteral("Unsent at logout"));
    delete recovered;

    // Nothing changed since, so nothing is written again
    QVERIFY(QFile::remove(path));
    window.saveUnsentMessages();
    QVERIFY(newDrafts().isEmpty());
    delete edited;
    delete untouched;
  }

  void composerAttachesFromNextcloud() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    Gui::MainWindow window(&settings);
    QVERIFY(window.nextcloudTransfers());
    window.accountSettings()->setValue(Common::SettingsNames::msaMethodKey,
                                       Common::SettingsNames::methodSENDMAIL);
    window.accountSettings()->setValue(Common::SettingsNames::sendmailKey,
                                       QStringLiteral("/bin/false"));
    auto *composer = Gui::ComposeWidget::createBlank(&window);
    QVERIFY(composer);
    auto *button = composer->findChild<QPushButton *>(
        QStringLiteral("composerFromNextcloud"));
    QVERIFY(button);
    QVERIFY(!button->toolTip().isEmpty());
    button->click();
    auto *browser = composer->findChild<Gui::NextcloudBrowserDialog *>();
    QVERIFY(browser);
    QCOMPARE(browser->mode(), Gui::NextcloudBrowserDialog::Mode::ChooseFiles);
    // Links are inserted only for files which are already shared
    bool links = false;
    for (auto *candidate : browser->findChildren<QPushButton *>())
      links = links || candidate->text().contains(QLatin1String("Links"));
    QVERIFY(links);
    browser->close();
    delete composer;
  }

  void composerPointsOutCleanedHeaders() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    Gui::MainWindow window(&settings);
    window.accountSettings()->setValue(Common::SettingsNames::msaMethodKey,
                                       Common::SettingsNames::methodSENDMAIL);
    window.accountSettings()->setValue(Common::SettingsNames::sendmailKey,
                                       QStringLiteral("/bin/false"));
    auto *composer = Gui::ComposeWidget::createBlank(&window);
    QVERIFY(composer);
    auto *notice = composer->findChild<Gui::InlineNotificationBar *>(
        QStringLiteral("composerHeaderNotice"));
    QVERIFY(notice);
    QVERIFY(!notice->isVisibleTo(composer));

    auto *subject = composer->findChild<QLineEdit *>(QStringLiteral("subject"));
    QVERIFY(subject);
    QApplication::clipboard()->setText(
        QStringLiteral("Minutes\r\nBcc: everyone@example.org"));
    subject->paste();
    QCOMPARE(subject->text(),
             QStringLiteral("Minutes Bcc: everyone@example.org"));
    QTRY_VERIFY(notice->isVisibleTo(composer));
    QVERIFY(notice->text().contains(QLatin1String("Subject")));

    QLineEdit *recipient = nullptr;
    for (auto *edit : composer->findChildren<QLineEdit *>()) {
      if (edit->accessibleName() == QLatin1String("To address"))
        recipient = edit;
    }
    QVERIFY(recipient);
    notice->dismiss();
    QApplication::clipboard()->setText(
        QStringLiteral("a@example.org\nb@example.org"));
    recipient->paste();
    QCOMPARE(recipient->text(), QStringLiteral("a@example.org b@example.org"));
    QTRY_VERIFY(notice->isVisibleTo(composer));
    QVERIFY(notice->text().contains(QLatin1String("To address")));
    delete composer;
  }

  void handedOverShareLinksAreReviewedBeforeTheDraft() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    Gui::MainWindow window(&settings);
    window.accountSettings()->setValue(Common::SettingsNames::msaMethodKey,
                                       Common::SettingsNames::methodSENDMAIL);
    window.accountSettings()->setValue(Common::SettingsNames::sendmailKey,
                                       QStringLiteral("/bin/false"));
    auto *bridge = new IPC::MainWindowBridge(&window);
    auto composers = []() {
      QList<Gui::ComposeWidget *> found;
      for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (auto *composer = qobject_cast<Gui::ComposeWidget *>(widget))
          found << composer;
      }
      return found;
    };
    const QList<Gui::ComposeWidget *> earlier = composers();
    const int before = earlier.size();

    // Anything but a share link is refused before reaching a draft
    bridge->openNextcloudShare(QStringLiteral("https://cloud.example.test/apps/files/"));
    auto *refused = window.findChild<Gui::NextcloudShareReviewDialog *>();
    QVERIFY(refused);
    QVERIFY(!refused->canInsert());
    refused->reject();
    QTRY_VERIFY(!window.findChild<Gui::NextcloudShareReviewDialog *>());

    // A link of no connected account is shown as unknown, and opens a draft only when accepted
    const QString link = QStringLiteral("https://cloud.example.test/s/AbCdEfGh1234");
    bridge->openNextcloudShare(link);
    auto *dialog = window.findChild<Gui::NextcloudShareReviewDialog *>();
    QVERIFY(dialog);
    QTRY_VERIFY(!dialog->isBusy());
    QVERIFY(dialog->accountId().isEmpty());
    QVERIFY(dialog->detailsText().contains(QLatin1String("unknown")));
    QCOMPARE(composers().size(), before);
    auto *insert = dialog->findChild<QPushButton *>(QStringLiteral("nextcloudShareInsert"));
    QVERIFY(insert);
    QVERIFY(insert->isEnabled());
    insert->click();
    QTRY_COMPARE(composers().size(), before + 1);
    Gui::ComposeWidget *composer = nullptr;
    for (Gui::ComposeWidget *candidate : composers()) {
      if (!earlier.contains(candidate))
        composer = candidate;
    }
    QVERIFY(composer);
    bool inBody = false;
    for (auto *text : composer->findChildren<QTextEdit *>())
      inBody = inBody || text->toPlainText().contains(link);
    QVERIFY(inBody);
    delete composer;
  }

  void composerConfirmsShareLinksBeforeSending() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    Gui::MainWindow window(&settings);
    window.accountSettings()->setValue(Common::SettingsNames::msaMethodKey,
                                       Common::SettingsNames::methodSENDMAIL);
    window.accountSettings()->setValue(Common::SettingsNames::sendmailKey,
                                       QStringLiteral("/bin/false"));
    const QString link = QStringLiteral("https://cloud.example.test/s/AbCdEfGh1234");
    QUrl mailto(QStringLiteral("mailto:someone@example.test"));
    mailto.setQuery(QStringLiteral("subject=Report&body=See ") + link);
    auto *composer = Gui::ComposeWidget::createFromUrl(&window, mailto);
    QVERIFY(composer);
    auto *sender = composer->findChild<QComboBox *>(QStringLiteral("sender"));
    QVERIFY(sender);
    sender->setEditText(QStringLiteral("Me <me@example.test>"));
    auto *buttons = composer->findChild<QDialogButtonBox *>(QStringLiteral("buttonBox"));
    QVERIFY(buttons);
    QAbstractButton *send = nullptr;
    for (QAbstractButton *candidate : buttons->buttons()) {
      if (buttons->buttonRole(candidate) == QDialogButtonBox::AcceptRole)
        send = candidate;
    }
    QVERIFY(send);
    auto confirmation = [composer]() {
      for (auto *box : composer->findChildren<QMessageBox *>(QStringLiteral("nextcloudShareConfirm"))) {
        if (box->isVisible())
          return box;
      }
      return static_cast<QMessageBox *>(nullptr);
    };

    // Errors, and whatever sendmail answers, are dismissed
    QStringList dismissed;
    QTimer dismiss;
    QObject::connect(&dismiss, &QTimer::timeout, [&dismissed]() {
      if (auto *modal = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
        dismissed << modal->text();
        modal->reject();
      }
    });
    dismiss.start(20);

    // Who can open the link is shown first, and cancelling leaves the draft as it was
    send->click();
    QTRY_VERIFY2(confirmation(), qPrintable(dismissed.join(QLatin1Char('|'))));
    QMessageBox *box = confirmation();
    QVERIFY(box->informativeText().contains(link));
    QVERIFY(box->informativeText().contains(QLatin1String("could not be checked")));
    QVERIFY(!buttons->isEnabled());
    box->button(QMessageBox::Cancel)->click();
    QTRY_VERIFY(!confirmation());
    QVERIFY(buttons->isEnabled());

    // Until confirmed, every attempt asks again
    send->click();
    QTRY_VERIFY(confirmation());
    box = confirmation();
    auto *sendButton = box->findChild<QPushButton *>(QStringLiteral("nextcloudShareSend"));
    QVERIFY(sendButton);
    QVERIFY(dismissed.isEmpty());
    sendButton->click();
    QTRY_VERIFY(!confirmation());
    // The message went on to sendmail, which refused it, without asking again
    QTRY_VERIFY(!dismissed.isEmpty());
    QVERIFY(!confirmation());
    delete composer;
    // Sending saved the draft first, which the next window would recover
    QDir drafts(Common::writablePath(Common::LOCATION_CACHE) + QLatin1String("Drafts/"));
    for (const QString &draft : drafts.entryList({QStringLiteral("*.draft*")}, QDir::Files))
      QVERIFY(drafts.remove(draft));
  }

  void taskManagerShowsTheUnreadCount() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    auto config =
        KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
    QVERIFY(UiUtils::DesktopFeedback::showsUnreadCount(*config));
    Gui::MainWindow window(&settings);
    // Nothing is known offline, so the first count clears whatever an earlier
    // run left on the task manager entry
    QTRY_COMPARE(window.unreadCountOnTaskManager(), 0);
  }

  void mailToNotesNeedsANotesFolder() {
#ifndef IMPRESARIO_HAVE_WEBENGINE
    QSKIP("The actions read the message from the reader");
#endif
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    configureOffline(settings, QStringLiteral("work.example.test"));
    settings.setValue(Common::SettingsNames::settingsVersion, 2);
    settings.setValue(Common::SettingsNames::guiShowSystray, false);
    UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    auto config =
        KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
    Gui::MainWindow window(&settings);
    auto *note =
        window.findChild<QAction *>(QStringLiteral("action_message_to_note"));
    auto *calendar = window.findChild<QAction *>(
        QStringLiteral("action_message_to_calendar"));
    QVERIFY(note && calendar);
    // On by default, but a note has nowhere to go until a folder is chosen
    QVERIFY(!note->isVisible());
    // Nothing is shown in the reader yet
    QVERIFY(!note->isEnabled());
    QVERIFY(!calendar->isEnabled());

    QTemporaryDir notes;
    QVERIFY(notes.isValid());
    UiUtils::SettingsStore::setApplication(
        *config, QStringLiteral("Integrations/NotesFolder"),
        notes.path());
    config->sync();
    QVERIFY(QMetaObject::invokeMethod(&window, "applyProductivitySettings"));
    QVERIFY(note->isVisible());

    UiUtils::SettingsStore::setApplication(
        *config, QStringLiteral("Integrations/MailToNotes"), false);
    config->sync();
    QVERIFY(QMetaObject::invokeMethod(&window, "applyProductivitySettings"));
    QVERIFY(!note->isVisible());
    config->deleteGroup(QStringLiteral("Integrations"));
    config->sync();
  }

  void closingQuitsByDefault() { verifyClose(false); }

  void closingHidesWhenRunningInBackground() { verifyClose(true); }

  void failedFolderSyncStaysInTheActivityLog()
  {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);

      Gui::MainWindow window(&settings);
      auto *automation = window.findChild<Gui::MailAutomation *>(QStringLiteral("mailAutomation"));
      QVERIFY(automation);
      QVERIFY(window.imapModel());
      UiUtils::ActivityLog *log = automation->activity();
      const QString key = QStringLiteral("folder-sync:account-1:INBOX");

      // A folder which could not be opened is not a modal box: the failure stays
      // in the activity log with a Retry, and the window offers to try again
      emit window.imapModel()->mailboxSyncFailed(QStringLiteral("INBOX"), QStringLiteral("Mailbox locked"));
      int row = log->find(key);
      QVERIFY(row >= 0);
      QCOMPARE(log->entry(row).kind, UiUtils::ActivityLog::Kind::Sync);
      QCOMPARE(log->entry(row).state, UiUtils::ActivityLog::State::Failed);
      QCOMPARE(log->entry(row).accountId, QStringLiteral("account-1"));
      QCOMPARE(log->entry(row).error, QStringLiteral("Mailbox locked"));
      QCOMPARE(log->entry(row).action, UiUtils::ActivityLog::Action::Retry);
      QVERIFY(log->canRetry(key));
      QVERIFY(!QApplication::activeModalWidget());

      // Retrying an offline account keeps the failure, with the reason why
      auto *tryAgain = window.findChild<QAbstractButton *>(QStringLiteral("retryFolderSync"));
      QVERIFY(tryAgain);
      tryAgain->click();
      row = log->find(key);
      QVERIFY(row >= 0);
      QCOMPARE(log->entry(row).state, UiUtils::ActivityLog::State::Failed);
      QVERIFY(!log->entry(row).error.isEmpty());
      QVERIFY(log->entry(row).error != QStringLiteral("Mailbox locked"));
      QVERIFY(log->canRetry(key));

      // Another failure of the same folder updates its entry instead of adding one
      const int count = log->count();
      emit window.imapModel()->mailboxSyncFailed(QStringLiteral("INBOX"), QStringLiteral("Still locked"));
      QCOMPARE(log->count(), count);
      QCOMPARE(log->entry(log->find(key)).error, QStringLiteral("Still locked"));
  }

  void protocolErrorStaysInTheActivityLog()
  {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);

      Gui::MainWindow window(&settings);
      auto *automation = window.findChild<Gui::MailAutomation *>(QStringLiteral("mailAutomation"));
      QVERIFY(automation);
      QVERIFY(window.imapModel());
      UiUtils::ActivityLog *log = automation->activity();

      // The message box goes away once read; the log keeps the server's words, with the account
      emit window.imapModel()->imapError(QStringLiteral("Unexpected BYE: server shutting down"));
      const int row = log->find(QStringLiteral("imap-error:account-1"));
      QVERIFY(row >= 0);
      const UiUtils::ActivityLog::Entry entry = log->entry(row);
      QCOMPARE(entry.kind, UiUtils::ActivityLog::Kind::Sync);
      QCOMPARE(entry.state, UiUtils::ActivityLog::State::Failed);
      QCOMPARE(entry.accountId, QStringLiteral("account-1"));
      QCOMPARE(entry.error, QStringLiteral("Unexpected BYE: server shutting down"));
      QVERIFY(!entry.detail.isEmpty());
      QVERIFY(log->detailsText(row).contains(entry.error));
  }

  void accountStatusCombinesItsConnections()
  {
      QTemporaryDir directory;
      QVERIFY(directory.isValid());
      QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
      seedTwoAccounts(directory, settings);

      Gui::MainWindow window(&settings);
      auto *tracker = window.findChild<Common::AccountStatusTracker *>();
      QVERIFY(tracker);
      Imap::Mailbox::Model *model = window.imapModel();
      QVERIFY(model);
      const QString account = QStringLiteral("account-1");
      const auto kind = [&]() { return tracker->status(account).kind; };

      // One connection closing while another stays logged in keeps the account
      // connected; the last one closing does not
      emit model->connectionStateChanged(41, Imap::CONN_STATE_AUTHENTICATED);
      QCOMPARE(kind(), Common::AccountStatusKind::Connected);
      emit model->connectionStateChanged(42, Imap::CONN_STATE_LOGIN);
      QCOMPARE(kind(), Common::AccountStatusKind::Connected);
      emit model->connectionStateChanged(42, Imap::CONN_STATE_SELECTED);
      emit model->connectionStateChanged(41, Imap::CONN_STATE_LOGOUT);
      QCOMPARE(kind(), Common::AccountStatusKind::Connected);
      emit model->connectionStateChanged(42, Imap::CONN_STATE_LOGOUT);
      QCOMPARE(kind(), Common::AccountStatusKind::Idle);

      // Connections which close because the account went offline leave it offline
      emit model->connectionStateChanged(43, Imap::CONN_STATE_SELECTED);
      QCOMPARE(kind(), Common::AccountStatusKind::Connected);
      emit model->networkPolicyOffline();
      QCOMPARE(kind(), Common::AccountStatusKind::Offline);
      emit model->connectionStateChanged(43, Imap::CONN_STATE_LOGOUT);
      QCOMPARE(kind(), Common::AccountStatusKind::Offline);

      // A lost connection keeps saying so while the account logs in again
      tracker->setStatus(account, Common::AccountStatusKind::NetworkError, QStringLiteral("Timed out"));
      emit model->connectionStateChanged(44, Imap::CONN_STATE_LOGOUT);
      QCOMPARE(kind(), Common::AccountStatusKind::NetworkError);
      emit model->connectionStateChanged(45, Imap::CONN_STATE_AUTHENTICATED);
      QCOMPARE(kind(), Common::AccountStatusKind::Connected);
  }

  // The focus layout takes the side columns out of the window: the list and the
  // reader take the width, and F6 cycles through what is on screen only
  void focusLayoutKeepsReadingAndCyclesVisiblePanes()
  {
    UiUtils::SettingsStore::setAppValue(QStringLiteral("Appearance/FocusLayout"), true);
    auto reset = qScopeGuard([] {
      UiUtils::SettingsStore::setAppValue(QStringLiteral("Appearance/FocusLayout"), false);
    });
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
    seedTwoAccounts(directory, settings);
    settings.setValue(Common::SettingsNames::settingsVersion, 2);

    Gui::MainWindow window(&settings);
    window.resize(1000, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    auto *row = window.findChild<QSplitter *>(QStringLiteral("shellRow"));
    auto *mailboxes = window.findChild<Gui::MailBoxTreeView *>();
    auto *messages = window.findChild<Gui::MsgListView *>(QStringLiteral("messageListView"));
    auto *reader = window.findChild<QSplitter *>(QStringLiteral("readerColumn"));
    auto *next = window.findChild<QAction *>(QStringLiteral("action_focus_next_region"));
    auto *toList = window.findChild<QAction *>(QStringLiteral("action_focus_msg_list"));
    QVERIFY(row && mailboxes && messages && reader && next && toList);

    QTRY_VERIFY(!row->widget(0)->isVisible());
    QVERIFY(!row->widget(2)->isVisible());
    QVERIFY(!mailboxes->isVisible());
    QVERIFY(row->sizes().at(1) > 0);
    QVERIFY(messages->isVisible() && !messages->visibleRegion().isEmpty());
    QVERIFY(reader->isVisible() && !reader->visibleRegion().isEmpty());

    // From the list, F6 visits the reader and comes back to the list within one round,
    // never stopping on the hidden folder tree
    toList->trigger();
    QList<QWidget *> stops;
    for (int i = 0; i < 12; ++i) {
      next->trigger();
      QWidget *focus = window.focusWidget();
      if (focus == messages)
        break;
      stops << focus;
    }
    QCOMPARE(window.focusWidget(), messages);
    QVERIFY(!stops.isEmpty());
    bool readerStop = false;
    for (QWidget *stop : stops) {
      QVERIFY(stop);
      QVERIFY(stop != mailboxes);
      QVERIFY(stop->isVisible() && !stop->visibleRegion().isEmpty());
      readerStop = readerStop || reader->isAncestorOf(stop);
    }
    QVERIFY(readerStop);
  }

  void focusLayoutOffKeepsSideColumns()
  {
    UiUtils::SettingsStore::setAppValue(QStringLiteral("Appearance/FocusLayout"), false);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
    seedTwoAccounts(directory, settings);
    settings.setValue(Common::SettingsNames::settingsVersion, 2);

    Gui::MainWindow window(&settings);
    window.resize(1000, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *row = window.findChild<QSplitter *>(QStringLiteral("shellRow"));
    auto *mailboxes = window.findChild<Gui::MailBoxTreeView *>();
    QVERIFY(row && mailboxes);
    QTRY_VERIFY(mailboxes->isVisible() && !mailboxes->visibleRegion().isEmpty());
    QVERIFY(row->sizes().first() > 0);
  }

  void headerShowsFolderAndStatus() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings index(directory.filePath(QStringLiteral("index.ini")),
                    QSettings::IniFormat);
    auto accounts = registry(directory, index);
    const QString work = accounts->addAccount(QStringLiteral("Work"));
    accounts->setActiveAccount(work);
    Common::AccountStatusTracker status;
    Gui::ShellHeader header(
        KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc")));
    header.setAccount(*accounts, status);
    QCOMPARE(header.contextText(), QStringLiteral("Work"));
    header.setFolder(QStringLiteral("INBOX"));
    QCOMPARE(header.contextText(),
             i18nc("@label account name, then the folder shown from it",
                   "%1 › %2", QStringLiteral("Work"), QStringLiteral("INBOX")));
    status.setStatus(work, Common::AccountStatusKind::AuthRequired);
    header.setAccount(*accounts, status);
    QCOMPARE(header.statusText(), Common::AccountStatusTracker::label(
                                      Common::AccountStatusKind::AuthRequired));
    QVERIFY(header.focusTarget()->accessibleDescription().contains(
        header.statusText()));
    status.setStatus(work, Common::AccountStatusKind::Connected);
    header.setAccount(*accounts, status);
    QVERIFY(header.statusText().isEmpty());
    header.setFolder(QString());
    QCOMPARE(header.contextText(), QStringLiteral("Work"));
  }

  void everyVisibleControlHasAnAccessibleName() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings settings(directory.filePath(QStringLiteral("main.ini")),
                       QSettings::IniFormat);
    seedTwoAccounts(directory, settings);

    Gui::MainWindow window(&settings);
    window.resize(1200, 800);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    QStringList unnamed;
    const auto widgets = window.findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
      if (!widget->isVisibleTo(&window) ||
          !(widget->focusPolicy() & Qt::TabFocus))
        continue;
      if (!qobject_cast<QAbstractButton *>(widget) &&
          !qobject_cast<QLineEdit *>(widget) &&
          !qobject_cast<QComboBox *>(widget) &&
          !qobject_cast<QAbstractItemView *>(widget) &&
          !qobject_cast<QAbstractSpinBox *>(widget))
        continue;
      QAccessibleInterface *accessible =
          QAccessible::queryAccessibleInterface(widget);
      if (!accessible ||
          accessible->text(QAccessible::Name).trimmed().isEmpty())
        unnamed << QStringLiteral("%1 \"%2\" in %3").arg(
            QString::fromLatin1(widget->metaObject()->className()),
            widget->objectName(),
            QString::fromLatin1(
                widget->parentWidget()->metaObject()->className()));
    }
    QVERIFY2(unnamed.isEmpty(),
             qPrintable(unnamed.join(QStringLiteral(", "))));
  }
};

int main(int argc, char **argv) {
  QTemporaryDir home;
  if (!home.isValid())
    return 1;
  qputenv("HOME", home.path().toUtf8());
  qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
  qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
  qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toUtf8());
  qputenv("DBUS_SESSION_BUS_ADDRESS",
          "unix:path=/nonexistent/plasma-impresario-test");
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
  MainWindowShellTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_MainWindowShell.moc"
