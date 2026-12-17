/* Copyright (C) 2006 - 2015 Jan Kundrát <jkt@kde.org>

   This file is part of the Trojita Qt IMAP e-mail client,
   http://trojita.flaska.net/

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

#ifndef IMPRESARIO_WINDOW_H
#define IMPRESARIO_WINDOW_H

#include <QHash>
#include <QIcon>
#include <QMainWindow>
#include <QMap>
#include <QModelIndex>
#include <QPointer>
#include <QSet>
#include <QSystemTrayIcon>
#include <functional>
#include <memory>
#include <optional>

#include "Composer/Outbox.h"
#include "Composer/Recipients.h"
#include "Imap/ConnectionState.h"
#include "Imap/Model/Cache.h"
#include "Imap/Model/CopyMoveOperation.h"
#include "Imap/Model/GroupingMsgListModel.h"
#include "Imap/Model/SpecialFolder.h"
#include "Imap/Parser/Uids.h"
#include "MessageActionHandler.h"
#include "UiUtils/ActivationToken.h"
#include "UiUtils/ActivityLog.h"
#include "UiUtils/Agenda.h"
#include "UiUtils/DesktopFeedback.h"
#include "UiUtils/DestructiveActions.h"
#include "UiUtils/FollowedThemeWatcher.h"
#include "UiUtils/Keymap.h"
#include "UiUtils/MailStatus.h"
#include "UiUtils/MailTabs.h"
#include "UiUtils/MailToProductivity.h"
#include "UiUtils/PlasmaSearch.h"
#include "UiUtils/QuickFilters.h"
#include "UiUtils/RecentFolders.h"
#include "UiUtils/SavedSearches.h"
#include "UiUtils/SearchScope.h"
#include "UiUtils/ShortcutOverview.h"
#include "UiUtils/ViewStateStore.h"
#include "configure.cmake.h"

class QActionGroup;
class QAuthenticator;
class QBoxLayout;
class QFileSystemWatcher;
class QComboBox;
class QCloseEvent;
class QFile;
class QItemSelection;
class QLabel;
class QMessageBox;
class QModelIndex;
class QScrollArea;
class QSettings;
class QSplitter;
class QSslCertificate;
class QSslError;
class QStackedWidget;
class QStatusBar;
class QToolButton;
class QTreeView;

namespace Common {
class AccountRegistry;
class AccountStatusTracker;
} // namespace Common

namespace Composer {
class SenderIdentitiesModel;
}

namespace Imap {

class ImapAccess;

namespace Mailbox {

class FolderSearch;
class ImapTask;
class SearchTextFetcher;
class Model;
class PrettyMailboxModel;
class ThreadingMsgListModel;
class PrettyMsgListModel;
class PrettyUnifiedMsgListModel;
class UnifiedMsgListModel;
class FavoriteTagsModel;

} // namespace Mailbox
} // namespace Imap

namespace Plugins {
class PluginManager;
}

namespace UiUtils {
class AccountNotices;
class MessageIdLookup;
class SleepMonitor;
} // namespace UiUtils

namespace MSA {
class MSAFactory;
}
namespace Gui {

struct SettingsContext;
class PlasmaActivities;
class MailTabBar;
class VimMode;
class AccountSidebar;
class SavedSearchFolders;
class SearchFoldersDialog;
class SavedFilesSearchDialog;
class NextcloudBrowserDialog;
class NextcloudHub;
class NextcloudTransfers;
class SearchIndexDialog;
class CapabilityActionGate;
class ShellHeader;
class AgendaPanel;
class AttachmentPanel;
class ReaderActionBar;
class ContactPanel;
class EmbeddedPanel;
class MessageDetailsPanel;
class RelatedMessagesPanel;
class SearchResultsPanel;
class CompleteMessageWidget;
class ComposeWidget;
class DensityMenu;
class MessageRowsMenu;
class EmbeddedPanelsMenu;
class InlineNotificationBar;
class MailBoxTreeView;
class MessageListWidget;
class MessageSelectionRestorer;
class JmapSyncer;
class Pop3Fetcher;
class ProtocolLoggerWidget;
class ShortcutOverviewDialog;
class TaskProgressIndicator;
class MailAutomation;
class ActivityButton;
class ActivityDialog;
class OutboxDialog;
class RulesDialog;
class AccountStatusMonitor;
class DesktopIntegration;
class ShellLayoutCoordinator;
class SearchAcrossController;

class MainWindow : public QMainWindow {
  Q_OBJECT
  friend class SearchAcrossController;
  typedef QList<QPair<Composer::RecipientKind, QString>> RecipientsType;

  typedef enum { LAYOUT_COMPACT, LAYOUT_WIDE, LAYOUT_ONE_AT_TIME } LayoutMode;
  typedef enum { FOCUS_NONE, FOCUS_FOLDERS, FOCUS_LIST, FOCUS_READER } FocusPane;

public:
  enum class UnifiedFolder {
      Inbox,
      Junk,
      Sent,
      Drafts,
      Trash,
      Archive,
  };

  MainWindow(QSettings *settings);
  ~MainWindow() override;
  /** @short Show the window and bring it to the front, with the activation
   * token handed over for a request */
  void showMainWindow();
  /** @short Keep the token which lets the next window shown for a request come
  to the front

  Requests from launchers, other applications and Plasma Search hand their token
  over before they are handled; see UiUtils::ActivationToken.
  */
  void setActivationToken(const QString &token);
  /** @short Whether a handed-over activation token waits for a window */
  bool hasActivationToken() const;
  /** @short Save the unsent messages of every open composer as drafts, without
  asking

  Called when the desktop session ends; the next start reopens them, as after a
  crash.
  */
  void saveUnsentMessages();
  /** The unread count last shown on the task manager entry, or -1 before the
   * first one */
  int unreadCountOnTaskManager() const;
  QSize sizeHint() const override;

  Imap::Mailbox::Model *imapModel() const;

  /** Return the sender identities the active account sends from: its own, the
   * shared ones, or none. */
  Composer::SenderIdentitiesModel *senderIdentitiesModel();
  /** Return the identities shared by accounts that do not use their own. */
  Composer::SenderIdentitiesModel *sharedIdentitiesModel() {
    return m_senderIdentities;
  }
  /** Return the active account's own identities, whether or not it currently
   * uses them. */
  Composer::SenderIdentitiesModel *accountIdentitiesModel();
  Imap::Mailbox::FavoriteTagsModel *favoriteTagsModel() {
    return m_favoriteTags;
  }
  Plugins::PluginManager *pluginManager() { return m_pluginManager; }
  QSettings *settings() const { return m_settings; }

  /** Return the configuration of the active account. */
  QSettings *accountSettings() const;
  MSA::MSAFactory *msaFactory();

  // FIXME: this should be changed to some wrapper when support for multiple
  // accounts is available
  Imap::ImapAccess *imapAccess() const;

  /** @short The configured accounts in their order */
  QStringList accountIds() const;
  /** @short The name which the user gave @p accountId */
  QString accountName(const QString &accountId) const;
  /** @short The account which a composer opened now belongs to: the one of the
   * message handled now, or the shown one */
  QString composerAccountId() const;
  /** @short The name of the account which @p message belongs to while several
   * accounts are set up, otherwise empty */
  QString messageAccountName(const QModelIndex &message) const;
  /** @short The account ID whose connection model is @p model, or empty */
  QString accountIdOfModel(const Imap::Mailbox::Model *model) const;
  /** @short A setting of UiUtils::SettingsSchema for the account and folder of
   * @arg message, overrides included */
  QVariant messageSetting(const QString &key, const QModelIndex &message) const;
  /** @short What the groups of the application settings need to know about the
   * window */
  SettingsContext settingsContext();
  /** @short Show the search index dialog above @p parent, which may be modal */
  void showSearchIndexOver(QWidget *parent);
  /** @short The connected Nextcloud accounts */
  NextcloudHub *nextcloud() const { return m_nextcloud; }
  /** @short Files moved between the mail and the connected Nextcloud accounts
   */
  NextcloudTransfers *nextcloudTransfers() const {
    return m_nextcloudTransfers;
  }
  /** @short Ask for a Nextcloud account to connect, above @p parent; @p
   * connected runs with its ID once it is */
  void connectNextcloud(QWidget *parent,
                        std::function<void(const QString &id)> connected);
  /** @short Open the Nextcloud file browser, which offers to connect an account
   * when there is none */
  void browseNextcloud();
  /** @short A Nextcloud file browser above @p parent, deleted when closed,
   * which connects an account when asked */
  NextcloudBrowserDialog *createNextcloudBrowser(int mode, QWidget *parent);
  /** @short Ask for a Nextcloud folder, then upload the attachment @p part
   * there */
  void saveAttachmentToNextcloud(const QPersistentModelIndex &part);
  /** @short Show the Nextcloud share link @p link, handed over by another
   * application, with who can open it; a new draft gets it only when the user
   * accepts */
  void openNextcloudShare(const QUrl &link);
  /** @short Run @p fn while accountSettings(), imapAccess(), imapModel(),
  senderIdentitiesModel() and msaFactory() refer to @p accountId

  Returns false without running @p fn when the account is gone or has no
  connection set up.
  */
  bool withAccount(const QString &accountId, const std::function<void()> &fn);

  /** @short The messages waiting to be sent */
  Composer::Outbox *outbox() const { return m_outbox; }
  /** @short Whether a message from @p accountId can wait in the outbox, which
   * needs a server of its own to send to */
  bool canQueueMessages(const QString &accountId) const;
  /** @short Whether sending from @p accountId needs the network, unlike a local
   * sendmail program */
  bool sendsOverNetwork(const QString &accountId) const;
  /** @short Show the messages waiting to be sent */
  void showOutbox();

  void enableLoggingToDisk();

  static QWidget *messageSourceWidget(const QModelIndex &message);

  void registerComposeWindow(ComposeWidget *widget);

  /** @short Answer the confirmation of a permanent operation; receives the
   * kind, the title and the question */
  using ConfirmationPrompt =
      std::function<UiUtils::DestructiveActions::ConfirmationAnswer(
          UiUtils::DestructiveActions::Confirmation, const QString &,
          const QString &)>;
  /** @short Replace the confirmation dialog, for example in tests; an empty
   * function restores the dialog */
  void setConfirmationPrompt(const ConfirmationPrompt &prompt);

  /** @short Show a file in the file manager; calls the second argument with an
   * error message if that fails */
  using FileManagerLauncher = std::function<void(
      const QUrl &, const std::function<void(const QString &)> &)>;
  /** @short Replace the desktop's file manager service, for example in tests;
   * an empty function restores it */
  void setFileManagerLauncher(const FileManagerLauncher &launcher);

  /** @short Messages for Plasma Search: none unless it is turned on, and only
  from accounts with an offline search index

  Matches the subject and the sender of the indexed messages; the title and the
  subtext of each match are filled in.
  */
  QList<UiUtils::PlasmaSearch::Match>
  plasmaSearchMatches(const QString &query) const;
  /** @short Show the message which Plasma Search named by @arg matchId; unknown
   * IDs are ignored */
  void openPlasmaSearchMatch(const QString &matchId);

  /** @short Every account for the Plasma widgets, with the unread count of its
   * INBOX and its state */
  QList<UiUtils::MailStatus::Account> mailStatusAccounts() const;
  /** @short The newest unread messages for the Plasma widgets, only from
   * accounts with an offline search index */
  QList<UiUtils::MailStatus::Message>
  mailStatusUnread(const QStringList &accounts, const QStringList &folders,
                   int limit) const;
  /** @short Show the window with @arg accountId, as a Plasma widget asked; an
   * unknown account only shows the window */
  void showAccountFromWidget(const QString &accountId);

signals:
  /** @short An account was added, renamed or removed */
  void accountsChanged();
  /** @short Unread counts, account states or indexed messages may have changed,
   * as the Plasma widgets show them */
  void mailStatusChanged();

public slots:
  /** @short Compose from a mailto: link inside the application; attachments it
   * asks for are refused */
  void slotComposeMailUrl(const QUrl &url);
  /** @short Compose what another application asked for, such as a file manager
  through the e-mail portal

  The attachments requested by the mailto: @arg url, which may be empty, and the
  @arg files named on the command line are attached and listed in the composer.
  Nothing is sent without the user.
  */
  void composeMailFromOtherApplication(const QUrl &url,
                                       const QStringList &files);
  /** @short Open the message with @arg messageId, a Message-ID or a mid: URL,
  from the command line or another program

  The messages loaded and indexed on this computer are looked at first; the
  servers are searched only if the user agrees. Problems and the outcome are
  reported in the notification bar.
  */
  void openMessageById(const QString &messageId);
  /** @short Open the message named by a mid: URL (RFC 2392); see
   * openMessageById() */
  void openMessageUrl(const QUrl &url);
  void slotComposeMail();
  void invokeContactEditor();

protected:
  void closeEvent(QCloseEvent *event) override;
  bool eventFilter(QObject *o, QEvent *e) override;
  void changeEvent(QEvent *event) override;
private slots:
  /** @short Show, place or hide the tab bar as the settings say, restoring the
   * saved tabs when it appears */
  void applyTabSettings();
  /** @short Turn Vim mode on or off and use its settings and bindings */
  void applyVimSettings();
  /** @short Offer Add to Calendar and Save as Note when they are turned on and
   * can work */
  void applyProductivitySettings();
  /** @short Show what tab @p index holds */
  void activateTab(int index);
  void closeTab(int index);
  void showContextMenuMboxTree(const QPoint &position);
  void showContextMenuMsgListTree(const QPoint &position);
  void slotReloadMboxList();
  void slotResyncMbox();
  void alertReceived(const QString &message);
  void networkPolicyOffline();
  void networkPolicyExpensive();
  void networkPolicyOnline();
  void slotShowSettings();
  void slotShowAccountSettings();
  void slotShowSearchIndex();
  /** Find files which the user saved, such as attachments named @arg text, in
   * the default file manager */
  void findSavedFiles(const QString &text);
  void slotAddAccount();
  void slotRemoveAccount();
  void slotNextAccount();
  void slotPreviousAccount();
  void slotFocusMessageView();
  void slotFocusNextRegion();
  void slotFocusPreviousRegion();
  /** Find text in the open message while the reader has focus, or else move to
   * the quick search */
  void slotFind();
  void slotReturnToMessageList();
  void removeAccountNow(const QString &accountId);
  /** Authorize an OAuth account in the browser again, then reconnect it */
  void signInAccount(const QString &accountId);
  /** @short Connect @p accountId again right away, or check a POP3 or JMAP
   * account, instead of waiting */
  void reconnectAccount(const QString &accountId);
  void slotRenameAccount();
  /** Show the menu of an account's sidebar header, with its settings, renaming
   * and removal */
  void showAccountMenu(const QString &accountId, const QPoint &globalPos);
  void slotShowImapInfo();
  void slotExpunge();
  void imapError(const QString &message);
  void networkError(const QString &message);
  void cacheError(const QString &message);
  void authenticationRequested();
  void authenticationContinue(const QString &pass,
                              const QString &errorMessage = QString());
  void slotManageContact(const QUrl &url);
  void slotAddContact(const QUrl &url);
  /** Report a saved file and offer to show it in the file manager */
  void slotFileSaved(const QString &fileName);
  void showSavedFileInFolder(const QString &fileName);
  void slotEditDraft();
  void slotReplyTo();
  void slotReplyAllButMe();
  void slotReplyAll();
  void slotReplyList();
  void slotReplyGuess();
  void slotForwardAsAttachment();
  void slotResend();
  void slotUpdateMessageActions();
  void handleTag(const bool checked, const int index);
  void handleMarkAsRead(bool);
  void handleMarkAsUnread();
  void handleMarkAsDeleted(bool);
  void handleMarkAsFlagged(const bool);
  void handleMarkAsJunk(const bool);
  void handleMarkAsNotJunk(const bool);
  void slotMoveToArchiveFailed(const QString &error, int count = 0);
  void handleMoveToArchive();
  void slotMoveToFolder();
  void slotCopyToFolder();
  /** @short Put @p mailbox first among the active account's recent Move To and
   * Copy To destinations */
  void rememberRecentFolder(const QString &mailbox);
  void handleDeletePermanently();
  void slotNextUnread();
  void slotPreviousUnread();
  /** @short Mark the selected messages as read, then show the next unread one
   */
  void slotMarkReadAndNextUnread();
  /** @short Show the next or previous message in the list, read or not */
  void slotNextMessage();
  void slotPreviousMessage();
  void msgListClicked(const QModelIndex &);
  void saveMessageSelection(const QModelIndex &);
  /** @short Show the message which became current because the previous one left
   * the list */
  void slotMessageReplacedAfterRemoval(const QModelIndex &index);
  void slotShowShortcutOverview();
  void openCompleteMessageWidget();
  void slotCreateMailboxBelowCurrent();
  void slotMarkCurrentMailboxRead();
  /** @short Ask whether to download the text which the local search index lacks
   * in a folder, then do it */
  void slotDownloadTextForSearch();
  void slotCreateTopMailbox();
  void slotDeleteCurrentMailbox();
  void slotRenameCurrentMailbox();
  void handleTrayIconChange();
  void slotSubscribeCurrentMailbox();
  void slotShowOnlySubscribed();
  void updateMessageFlags();
  void updateMessageFlagsOf(const QModelIndex &index);
  void scheduleMessageFlagsUpdate();
  void scrollMessageUp();
  void slotMessageModelChanged(QAbstractItemModel *model);
  void showConnectionStatus(uint parserId, Imap::ConnectionState state);
  void slotShowLinkTarget(const QString &link);
  void slotShowAboutTrojita();

  void slotSaveCurrentMessageBody();
  void slotViewMsgSource();
  void slotViewMsgHeaders();
  void slotThreadMsgList();
  void slotHideRead();
  /** @short Clear the quick search, its date range and the quick filters, and
   * go back to where the list was before */
  void clearSearchAndFilters();
  void slotSortingPreferenceChanged();
  void slotSortingConfirmed(int column, Qt::SortOrder order);
  void slotSearchRequested(const QStringList &searchConditions);
  void slotCapabilitiesUpdated(const QStringList &capabilities);
  void slotGoToFolder();
  /** Open the next folder of the active account which has unread messages */
  void slotGoToNextUnreadFolder();
  /** Ask every online account for new mail, and resynchronize the open folder
   */
  void slotCheckMail();
  void updateGoToFolderActions();

  void slotMailboxDeleteFailed(const QString &mailbox, const QString &msg);
  void slotMailboxCreateFailed(const QString &mailbox, const QString &msg);
  void slotMailboxSyncFailed(const QString &mailbox, const QString &msg);
  void slotMailboxRenameSucceeded(const QString &oldName,
                                  const QString &newName);
  void slotMailboxRenameFailed(const QString &oldName, const QString &newName,
                               const QString &msg);
  void slotMailboxEmptied(const QString &mailbox);
  void slotMailboxEmptyFailed(const QString &mailbox, const QString &msg);
  void slotMailboxChanged(const QModelIndex &mailbox);

  void slotDownloadTransferError(const QString &errorString);
  void slotDownloadMessageFileNameRequested(QString *fileName);
  void slotScrollToUnseenMessage();
  void slotScrollToCurrent();
  void slotUpdateWindowTitle();
  /** @short Update the counts and the selection size below the message list
   * soon */
  void scheduleMessageListStatus();
  void updateMessageListStatus();
  /** @short Select the whole thread of the current message */
  void slotSelectThread();
  void slotInvertSelection();
  /** @short Enable the Show Related and Select Similar actions which the
   * current message supports */
  void updateRelatedActions();
  /** @short Switch to (or back from) compact rows without the panels which
   * triage does not need */
  void setDenseProcessingLayout(bool enabled);
  /** @short Show the sort column and order on the message list's Sort button */
  void updateSortButton();

  void slotLayoutCompact();
  void slotLayoutWide();
  void slotLayoutOneAtTime();
  void saveSizesAndState();
  void trackFocusPane(QWidget *focus);
  void restoreFocusPane(FocusPane pane);
  static QString focusPaneName(FocusPane pane);
  static FocusPane focusPaneFromName(const QString &name);
  void flushUiState();
  void saveRawStateSetting(bool enabled);
  void possiblyLoadMessageOnSplittersChanged();
  void updateNetworkIndication();

  void desktopGeometryChanged();

  void slotToggleSysTray();

  void slotResetReconnectState();

  void slotPluginsChanged();

  void showStatusMessage(const QString &message);

  void slotFavoriteTagsChanged();

  void recoverDrafts();

protected:
  void resizeEvent(QResizeEvent *) override;

private:
  /** Show @arg window and bring it to the front with the activation token,
   * which is spent */
  void activateForRequest(QWidget *window);
  void reply(const Composer::ReplyMode mode);
  /** @short Select and open a mailbox of the active account, showing the
   * message list */
  void goToMailbox(const QString &mailbox);
  void goToSpecialFolder(Imap::Mailbox::SpecialUse kind);

  void defineActions();
  void createMenus();
  void createActions();
  void createWidgets();

  /** Load the account list, migrating a single-account profile into the first
   * account. */
  void setupAccounts();

  /** Return the ImapAccess of an account, creating it on first use. */
  Imap::ImapAccess *accountAccess(const QString &accountId);

  /** Make another account the one shown in the window; models of other accounts
   * stay alive. */
  void switchAccount(const QString &accountId);

  /** Ask for a new name of an account. */
  void renameAccount(const QString &accountId);

  /** Ask whether to remove an account, and remove it. */
  void confirmRemoveAccount(const QString &accountId);
  /** Whether another account signs in with the same provider, client and user,
   * so a revocation would reach it */
  bool sharesOAuthGrant(const QString &accountId) const;

  /** Disconnect the window from the models of the active account. */
  void detachAccountModels();

  /** Record connection and authentication status of an account from its IMAP
   * model signals. */
  void monitorAccount(const QString &accountId);

  /** Connect accounts other than the active one so they keep running in the
   * background. */
  void connectBackgroundAccounts();

  /** Update the unread INBOX counts in the account sidebar soon, coalescing
   * repeated requests. */
  void scheduleAccountUnreadRefresh();
  void refreshAccountUnread();
  void publishUnreadCount(int unread);

  /** Supply the stored password to an account that is not shown, or mark it as
   * needing one. */
  void requestStoredPassword(const QString &accountId);
  /** Ask whether to trust the TLS connection of @p accountId and answer its
   * access, not the active one */
  void checkSslPolicy(const QString &accountId);

  /** Switch to the account @p step positions after the active one, wrapping
   * around. */
  void cycleAccount(int step);
  /** Move keyboard focus to the next visible shell region in @p step direction
   */
  void cycleFocusRegion(int step);
  /** Folders expanded in the active account's mailbox tree */
  QStringList expandedMailboxes() const;

  /** Rebuild the account selector from the account list. */
  void refreshAccountSwitcher();

  /** @short The key under which the account @p accountId keeps its saved
   * searches, as ImapAccess::credentialAccountId() */
  QString savedSearchOwner(const QString &accountId) const;
  /** @short Show the saved searches of every account in the sidebar, with the
   * counts from when they last ran */
  void reloadSavedSearchFolders();
  /** @short Show the virtual folder of the search @p id of @p owner, switching
   * to the owner when the search needs it */
  void activateSavedSearch(const QString &owner, const QString &id);
  /** @short As activateSavedSearch(), but let the user change the search,
   * previewing it in the list */
  void editSavedSearch(const QString &owner, const QString &id);
  /** @short Run the search, or edit it with @p edit; a search whose account was
   * removed is offered to be moved */
  void openSavedSearch(const QString &owner, const QString &id, bool edit);
  /** @short Give the search @p id of @p owner to the account key @p newOwner */
  void changeSavedSearchOwner(const QString &owner, const QString &id,
                              const QString &newOwner);
  /** @short Let the user choose the folders which the search @p id of @p owner
   * looks at */
  void chooseSavedSearchFolders(const QString &owner, const QString &id);
  /** @short Leave the folders which are gone out of the search @p id of @p
   * owner */
  void removeMissingSavedSearchFolders(const QString &owner, const QString &id);
  /** @short Keep @p searches in their order */
  void storeSavedSearchOrder(const QList<UiUtils::SavedSearch> &searches);
  /** @short Mark the saved searches whose account or chosen folders are gone */
  void refreshSavedSearchProblems();
  /** @short Whether the folder @p folder is still listed by its account */
  UiUtils::SavedSearches::FolderPresence
  folderPresence(const UiUtils::SearchScope::Folder &folder) const;
  /** @short Offer every account's folders in @p dialog */
  void addSearchFolderAccounts(SearchFoldersDialog *dialog);
  /** @short Count the messages of the shown virtual folder soon, coalescing
   * repeated requests */
  void scheduleSavedSearchCount();
  /** @short Count the messages which the shown virtual folder lists, and
   * remember them once the search is done */
  void countActiveSavedSearch();

  /** Show the other accounts that need attention in the footer. */
  void updateBackgroundAlerts();

  /** Tell the user that an account other than the shown one needs attention. */
  void notifyBackgroundAccount(const QString &accountId);

  /** @short Create the mail rules and new-mail announcements, before the first
   * account is set up */
  void setupMailAutomation();
  /** @short Show the connection state of @p accountId in the activity log */
  void recordSyncActivity(const QString &accountId);
  /** @short Let the automation watch the IMAP account @p accountId, or stop
   * when it has no IMAP model */
  void registerAutomationAccount(const QString &accountId,
                                 Imap::ImapAccess *access);
  /** @short The accounts which the automation covers, with their names, in the
   * order of the accounts */
  QList<QPair<QString, QString>> automationAccounts() const;
  /** @short The folders listed for @p accountId, in the order of its folder
   * tree; only those which can hold messages when @p selectableOnly; empty
   * when they are not known */
  QStringList knownFolders(const QString &accountId,
                           bool selectableOnly = false) const;
  /** @short Edit the mail rules, selecting @p ruleId; @p prepare runs once the
   * dialog is shown */
  void showMailRules(const QString &ruleId = QString(),
                     const std::function<void(RulesDialog &)> &prepare = {});
  /** @short Offer a rule made from the quick search of the message list */
  void createRuleFromSearch();
  /** @short Offer a rule made from the saved search @p id of @p owner */
  void createRuleFromSavedSearch(const QString &owner, const QString &id);
  /** @short Offer a rule made from the search @p text, called @p name, or say
   * why it cannot be one */
  void offerRuleFromQuery(const QString &text, const QString &name);
  void showActivity();
  void configureNotifications();
  /** @short Keep the messages waiting to be sent, and show what happens to them
   * in the activity log */
  void setupOutbox();
  /** @short Let the outbox send the messages of @p accountId through its server
   */
  void registerOutboxAccount(const QString &accountId);
  void updateOutboxButton();
  /** @short Open the draft or saved message at @p path, as one which the server
   * refused */
  void openSavedDraft(const QString &path);
  bool outboxAccountOnline(const QString &accountId) const;
  /** @short Show the outbox message @p message in the activity log;
   * Action::Retry sends it now */
  void recordOutboxEntry(const Composer::Outbox::Entry &message,
                         UiUtils::ActivityLog::State state,
                         const QString &detail, const QString &error,
                         UiUtils::ActivityLog::Action action,
                         const QString &target = QString());
  /** @short Show the state of the outbox message @p message in the activity log
   */
  void recordOutboxState(const Composer::Outbox::Entry &message);
  /** @short Apply the application settings which the window shows, after the
   * settings dialog saved them */
  void applyApplicationSettings();
  /** @short Show the account of @p activityId's workspace, when the workspaces
   * follow the activities */
  void followActivity(const QString &activityId);
  /** @short Register the window, its panes and its fonts with the appearance
   * options, and apply them */
  void registerAppearance();
  /** @short Apply the appearance options of the global theme and of the active
   * workspace */
  void applyAppearance();
  /** @short Stripe the message list and the folder tree as the appearance
   * options ask */
  void applyListAppearance();
  /** @short Watch the keymap shared with Plasma Opus, when it is followed, and
   * import it when it changes */
  void watchSharedKeymap();
  /** @short Follow the theme profile file in the settings, applying it on start and whenever it changes */
  void watchFollowedTheme();
  /** @short Make @arg profile the global appearance, when it differs from the one in use */
  void applyFollowedTheme(const UiUtils::ThemeProfiles::Profile &profile);
  /** @short Colours for the folder @arg mailbox of the active account, kept
   * locally */
  QMenu *folderColorMenu(const QModelIndex &mailbox);
  /** @short The part of the window @p focus is in, as Vim mode sees it */
  std::optional<UiUtils::Keymap::Context> vimContext(QWidget *focus) const;
  /** @short Hand the message in the reader to the calendar application as a new
   * event to review */
  void messageToCalendar();
  /** @short Save the message in the reader as a Markdown note in the notes
   * folder */
  void messageToNote();
  /** @short Where notes go: the current workspace's folder with Work Context
   * on, or else the notes folder */
  QString notesFolder() const;
  /** @short Call @p fn with the message in the reader, its text read first
   * unless it is encrypted */
  void withReaderMessage(
      const std::function<void(const UiUtils::MailToProductivity::Message &)>
          &fn);
  /** @short Carry out the Vim command @p command typed in @p context */
  void runVimCommand(const QString &command, UiUtils::Keymap::Context context);
  /** @short Put the tab bar in its region, or take it out when tabs are off */
  void placeTabBar();
  /** @short Show the session's tabs in the tab bar and save the session */
  void refreshTabs();
  /** @short Let the current tab follow the folder and message shown */
  void syncCurrentTab();
  /** @short Open @p tab after the current tab and show it */
  void openTab(const UiUtils::MailTabs::Tab &tab);
  /** @short Save the tabs in the state file, without the subjects of their
   * messages */
  void saveTabs();
  /** @short The folder and message shown, as a tab; no account when nothing a
   * tab can hold is shown */
  UiUtils::MailTabs::Tab currentLocationTab() const;
  /** @short The message at @p message, of any account, as a tab */
  UiUtils::MailTabs::Tab messageTab(const QModelIndex &message) const;
  /** @short Show the mail which a notification announced: message @p uid of @p
   * folder, or the folder when 0 */
  void openAnnouncedMail(const QString &accountId, const QString &folder,
                         uint uid, const QString &activationToken);
  /** @short Point the folder's Notify About New Mail action at @p mailbox */
  void prepareNotifyFolderAction(const QModelIndex &mailbox);
  /** Pass the system's sleep state to the network watcher of an account */
  void applySystemSleep(Imap::ImapAccess *access);

  /** @param reconnect connect the account to its server; false when its models
   * already exist */
  void setupModels(bool reconnect = true);
  QStringList copyrightHolders(QFile *file) const;

  void nukeModels();
  void connectModelActions();

  /** @short Apply the active account's quick filters to the message list */
  void applyMessageListFilters();
  /** @short Remember the message list's quick filters for the active account */
  void saveMessageListFilters();
  /** @short Show the state of the quick filters on their actions and buttons */
  void syncMessageListFilterUi();
  /** @short Whether the current cross-folder results can continue on server. */
  bool canContinueSearchOnServer() const;
  /** @short Show or hide the search status actions for the current list view.
   */
  void updateSearchStatusActionVisibility(bool inList, bool searchRunning,
                                          bool canRetry, bool canSearchServer);
  /** @short Mirror search status and actions to the Search Results panel. */
  void syncSearchResultsPanelStatus(const QStringList &parts,
                                    const QString &details, bool searchRunning,
                                    bool canRetry, bool canSearchServer);
  /** @short Fold one folder-search state into aggregate progress counters. */
  void
  accumulateSearchCoverage(const QPointer<Imap::Mailbox::FolderSearch> &search,
                           int &folders, int &searched, bool &local,
                           bool &localOnline, bool &incomplete) const;
  /** @short Append local-index coverage hints to the search status. */
  void appendSearchCoverageStatus(QStringList &parts, bool local,
                                  bool localOnline, bool incomplete,
                                  bool searchRunning) const;
  /** @short Build the message-list status parts and details for a cross-folder
   * search, and update search panel actions when needed. */
  void collectSearchStatus(QStringList &parts, QString &details, bool inList);
  /** @short Group Unified Inbox account names by availability state. */
  void collectUnifiedAccountAvailability(QStringList &offline,
                                         QStringList &unavailable) const;
  /** @short Append Unified Inbox account availability to the list status. */
  void appendUnifiedAvailabilityStatus(QStringList &parts,
                                       const QStringList &offline,
                                       const QStringList &unavailable) const;
  /** @short Build the message-list status parts for the Unified Inbox. */
  void collectUnifiedInboxStatus(QStringList &parts) const;
  /** @short Append mailbox-search failure state when a search cannot run. */
  void collectMailboxSearchFailureStatus(QStringList &parts,
                                         QString &details) const;
  /** @short Append message and unread counts from mailbox status roles. */
  void appendMailboxCountStatus(QStringList &parts, const QVariant &total,
                                const QVariant &unread) const;
  /** @short Append mailbox filter visibility status for the current list. */
  void appendMailboxFilterStatus(QStringList &parts,
                                 const QVariant &total) const;
  /** @short Build the message-list status parts and details for a regular
   * mailbox list. */
  void collectMailboxStatus(QStringList &parts, QString &details) const;
  /** @short Append selected-message count to the list status when relevant. */
  void appendSelectionStatus(QStringList &parts) const;
  /** @short Enable Clear Search and Filters when the list is narrowed. */
  void updateClearSearchAndFiltersActionState();
  /** @short Apply the current list status and refresh dependent action state.
   */
  void applyMessageListStatus(const QStringList &parts, const QString &details);
  /** Narrows both message lists by the facets chosen above them */
  void applySearchFacets();
  /** @short Whether a search or a quick filter hides messages of the list */
  bool messageListNarrowed() const;
  /** @short Note where the folder's list is before a search or a filter narrows
   * it, for clearSearchAndFilters() */
  void rememberUnnarrowedPosition();
  void updateSelectionActions();
  /** @short Whether Select Thread applies to the current list state. */
  bool canSelectCurrentThread() const;
  /** @short Whether @p current has a non-empty value for @p field. */
  bool hasKnownField(const QModelIndex &current,
                     UiUtils::FieldFilter field) const;
  /** @short Enable and show the related-message actions supported by @p
   * current. */
  void applyRelatedActionState(const QModelIndex &current);
  /** @short Disable all server-side related-message actions. */
  void disableRelatedActions();
  /** @short Enable the list-wide selection actions when the list has rows. */
  void updateBulkSelectionActions();
  /** @short Limit the quick search to messages sharing @p field with the
   * current message */
  void showRelatedMessages(UiUtils::FieldFilter field);
  /** @short Select the loaded messages of the list which match @p criterion */
  void selectSimilarMessages(UiUtils::SimilarMessages criterion);
  void goToAdjacentMessage(bool forward);
  /** @short Open the next or previous message of the current message's
   * conversation */
  void goToMessageInConversation(bool forward);
  /** @short Whether the message list shows threads, rather than a flat list or
   * groups */
  bool showsThreads() const;
  /** @short The row of the message list for @arg message of the IMAP model,
   * shown even if the quick filters hide it */
  QModelIndex revealMessage(const QModelIndex &message);
  /** @short Show the folder of @arg message, of an IMAP model, and select the
  message there

  Results shown in the message list give way to the folder; those in the Search
  Results panel stay.
  */
  void revealInFolder(const QModelIndex &message);
  /** @short Show @arg mailbox of @arg accountId and select the message @arg uid
   * there; see revealInFolder() */
  void revealLocation(const QString &accountId, const QString &mailbox,
                      uint uidValidity, uint uid);
  /** @short Whether a message of @arg mailbox of the shown account is about to
  be revealed or still being selected

  Restoring the folder's saved position or selection then would replace the
  revealed message.
  */
  bool isRevealing(const QString &mailbox) const;
  /** @short Search the servers for the message of openMessageById(), after the
   * user agreed */
  void searchServersForMessage();
  void messageLookupFinished();

  void createMailboxBelow(const QModelIndex &index);

  void updateActionsOnlineOffline(bool online);

  /** Place the mailbox sidebar on the requested side of the current layout. */
  void setMailboxSidebarRight(bool right);

  /** Remember the navigation toolbar position named by the setting and move
   * the toolbar there. A full-height placement is only meaningful for the left
   * and right edges. */
  void setNavigationToolbarPosition(const QString &position);
  /** Put the navigation toolbar where m_navigationPosition says, if the layout
   * allows it */
  void placeNavigationToolbar();

  /** Move the status bar into the shell for full-height navigation, or back
   * below the window otherwise. */
  void placeStatusBar(bool inShell);

  /** Create the shell: the header above the left, main and right columns, and a
   * footer below them. */
  void createShell();
  /** Put the mailbox tree into the column chosen for it. */
  void placeMailboxSidebar();
  /** The index in @p region where the mailbox tree and the panels start: after
   * the navigation toolbar when it is at the top of the column */
  int firstShellIndex(const QSplitter *region) const;
  /** Move each embedded panel into the region chosen by its placement
   * preference. */
  void placeEmbeddedPanels();
  bool shellRegionHasContent(const QSplitter *region) const;
  /** The splitter which holds @p panel at its current placement */
  QSplitter *panelRegion(const EmbeddedPanel *panel) const;
  /** Select a message picked in the related messages panel. */
  void activateRelatedMessage(const QModelIndex &message);
  /** @short Read calendars for My Day only while the panel is on */
  void updateAgendaSource();
  /** @short Collect the messages to follow up for My Day soon, once a burst of
   * changes is over */
  void scheduleAgendaMessages();
  /** @short Give My Day the flagged and $TODO messages of the local indexes and
   * of the shown folder */
  void refreshAgendaMessages();
  /** @short Open a message listed in My Day in the reader, without leaving the
  shown folder

  A message which no list has loaded is looked up in its folder first, by its
  Message-ID or its UID.
  */
  void openAgendaMessage(const UiUtils::Agenda::Item &message);
  void agendaSearchFinished();
  /** @short Stop looking up a message of My Day, and select the shown folder
   * again */
  void cancelAgendaSearch();
  /** @short Hand an event or task of My Day off to the KDE PIM calendar
   * application */
  void openCalendarApplication();
  void joinMeeting(const QUrl &url);
  /** @short Run @p fn while actions work on the message open in the reader, and
   * on its account */
  void actOnOpenMessage(const std::function<void()> &fn);
  /** Bring the reader's action bar in line with the open message and its
   * account */
  void updateReaderActions();
  /** Show the attachments panel, even when it was turned off, and move the
   * focus into it */
  void showAttachmentPanel();

  /** Display the current connection status in the window footer. */
  void updateConnectionStatus(const QString &message);

  /** Resume the selected mailbox when network access returns. */
  void resumeCurrentMailbox();

  void applySizesAndState();
  QString layoutToString(const LayoutMode layout) const;
  void convertSizesAndStateSettings();
  void convertSizesAndStateSetting(const LayoutMode layout);
  QList<int> migrateLegacyPaneSizes();
  QString settingsKeyForLayout(const LayoutMode layout);

  /** Whether closing the window keeps the application running, as chosen in the
   * settings */
  /** Keep the cache user-only and remove copies of opened attachments after a
   * day */
  void keepPrivateFilesTidy();

  /** @short The selected messages as indexes of the MsgListModel, without the
   * headers of groups */
  Q_INVOKABLE QModelIndexList translatedSelection() const;

  /** @short Show the message list flat, in conversations or in groups; @p
   * remember stores the choice for the account */
  void
  setMessageListGrouping(Imap::Mailbox::GroupingMsgListModel::Grouping grouping,
                         bool remember = true);
  /** @short Arrange the message list as remembered for the current folder, or
   * as the account's default */
  void applyMessageListView();
  /** @short Sort the message list as the arrangement of the current folder
   * says, unless it is sorted by relevance */
  void applyMessageListSort();
  /** @short The threading or grouping which the message list shows */
  Imap::Mailbox::GroupingMsgListModel::Grouping shownGrouping() const;
  /** @short Remember the shown threading and grouping as the arrangement of the
   * current folder */
  void rememberMessageListView();
  /** @short Remember a sorting picked by the user as the arrangement of the
   * current folder */
  void rememberMessageListSort(int column, Qt::SortOrder order);
  /** @short Store m_view for the current folder, or as the account's default
   * when no folder is open */
  void storeMessageListView();
  void saveMessageListViews();
  /** @short Make the current folder's arrangement the account's default for all
   * folders, after asking */
  void applyMessageListViewToAllFolders();
  /** @short Let the current folder follow the account's default arrangement
   * again */
  void resetMessageListViewForFolder();
  void updateMessageListViewActions();
  /** @short Forget the arrangements and positions of folders which are gone */
  void pruneFolderStates();
  /** @short The remembered positions in the message lists of the active
   * account's folders */
  UiUtils::FolderPositionStore &folderPositions();
  /** @short Note where the message list of the open folder is, so that coming
   * back can restore it */
  void captureFolderPosition(bool anchorOnly = false);
  /** @short Remember the noted position of the folder which the message list
   * showed */
  void commitFolderPosition();
  /** @short Go back to the remembered position in the message list of the open
   * folder */
  void restoreFolderPosition();
  void saveFolderPositions();
  /** @short Show the account and the folder of the message list */
  void updateMessageListScope();
  void syncGroupByActions();
  /** @short Show @p model in the message list, keeping the current and the
   * selected messages */
  void swapMessageListModel(QAbstractItemModel *model);
  void connectMessageListSelection();
  void updateOpenMessageWindow();
  /** @short Expand the groups except those which the user has collapsed */
  void applyGroupExpansion();
  /** @short Sort by relevance while @p searchConditions look for text,
   * otherwise go back to the previous sorting */
  void updateRelevanceSorting(const QStringList &searchConditions);
  /** @short Offer sorting by relevance in a unified list while a search across
   * looks for text */
  void updateUnifiedRelevance();
  /** @short Show the snippets of the shown search in the message list, or hide
   * them */
  void updateSearchSnippets();
  /** @short What the shown search looks for in text, as from
   * UiUtils::relevanceTerms(); empty without a search */
  QStringList currentSearchTerms() const;
  /** @short Whether the last choice of sorting during a search was relevance */
  bool remembersRelevanceSorting() const;
  void rememberRelevanceSorting(bool relevance);
  /** @short Map an index of the message list view to the PrettyMsgListModel, an
   * invalid index for a group's header */
  QModelIndex toPrettyIndex(const QModelIndex &viewIndex) const;
  QModelIndex fromPrettyIndex(const QModelIndex &prettyIndex) const;

  /** @short Where a move which can be undone went */
  enum class MoveKind {
    Trash,
    Archive,
    Folder,
  };
  /** @short Name of the mailbox shown in the message list */
  QString currentMailboxName() const;
  /** @short The mailbox holding all of @arg messages, such as a message opened
   * from another folder, else the list's */
  QString sourceMailboxName(const QModelIndexList &messages) const;
  /** @short Move @arg messages just marked as @arg junk or not junk between the
   * Junk folder and the inbox, if turned on */
  void moveAfterJunkMark(const QModelIndexList &messages, bool junk);
  /** @short Ask before a permanent operation unless the user opted out; true
   * means go ahead */
  bool confirmPermanentAction(UiUtils::DestructiveActions::Confirmation kind,
                              const QString &title, const QString &text,
                              const QString &acceptText);
  /** @short The active account's "Move Deleted Messages to Trash" setting */
  bool deleteMovesToTrash() const;
  /** @short The Trash folder which Delete moves the selected messages to, or an
   * empty string to mark them */
  QString deleteTrashTarget() const;
  /** @short Make the Delete action either move to Trash or toggle the \\Deleted
   * mark */
  void updateDeleteActionMode();
  /** @short Move @p messages from @p source to @p target and report the result,
  offering Undo if possible

  A failure stays in the activity log, whose Retry moves the messages which are
  still in their folder. A retry passes the key of its entry as @p retryKey, so
  that its result updates that entry.
  */
  void trackMove(const QModelIndexList &messages, const QString &source,
                 const QString &target, MoveKind kind,
                 const QString &retryKey = QString());
  /** @short Copy @p messages to @p target and report the result; see
   * trackMove() */
  void trackCopy(const QModelIndexList &messages, const QString &target,
                 const QString &retryKey = QString());
  /** @short Show @p busyText while @p task runs for longer than a moment, until
   * its result replaces it */
  void showBusyWhileRunning(Imap::Mailbox::ImapTask *task,
                            const QString &busyText);
  /** @short Changes the flags of messages of a model, returning the task or
   * nullptr */
  using FlagOperation = std::function<Imap::Mailbox::ImapTask *(
      Imap::Mailbox::Model *, const QModelIndexList &)>;
  /** @short Run @p operation on @p messages and report the result of changing
  their flags

  @p doneText is shown on success unless it is empty; @p failedText builds the
  error from the server's message. A failure stays in the activity log, whose
  Retry runs @p operation again on the messages which still exist; see
  trackMove().
  */
  void
  trackFlagChange(const QModelIndexList &messages,
                  const FlagOperation &operation, const QString &busyText,
                  const QString &doneText,
                  const std::function<QString(const QString &)> &failedText,
                  const QString &retryKey = QString());
  /** @short A message named by its folder and UID, which still finds it after
   * the folder list was loaded again */
  struct MessageRef {
    QString mailbox;
    uint uidValidity = 0;
    uint uid = 0;
  };
  static QList<MessageRef> messageRefs(const QModelIndexList &messages);
  /** @short The messages of @p refs which @p model still has in the same
   * folders */
  static QModelIndexList resolveMessageRefs(Imap::Mailbox::Model *model,
                                            const QList<MessageRef> &refs);
  /** @short Starts a failed operation again with the key of its activity entry;
   * false when nothing is left to do */
  using Rerun = std::function<bool(const QString &key)>;
  /** @short Keep the failure of @p title in the activity log for any account,
  with a Retry which calls @p rerun

  An empty @p key makes a new entry. Retrying while the account is offline keeps
  the entry failed; retrying when
  @p rerun finds nothing left to do, as when another client already moved the
  messages, resolves it.
  */
  void recordFailedOperation(Imap::Mailbox::Model *model, QString key,
                             const QString &title, const QString &error,
                             const Rerun &rerun);
  /** @short Mark the retried operation of the activity entry @p key as done */
  void recordOperationDone(const QString &key);
  /** @short Keep the failed synchronization of @p mailbox in the activity log,
   * with a Retry which opens it again */
  void recordFolderSyncFailed(const QString &accountId, const QString &mailbox,
                              const QString &message);
  /** @short Ask whether to download the text which the local search index lacks
   * in @p mailbox of the shown account, then do it */
  void downloadTextForSearch(const QString &mailbox);
  /** @short Let the failed text download @p failed of @p mailbox run again
   * from the activity log, in its account */
  void offerSearchTextRetry(const UiUtils::ActivityLog::Entry &failed,
                            const QString &mailbox);
  /** @short The actions defined in ShortcutHandler, each with the menu or the
   * part of the window it belongs to */
  QList<UiUtils::ShortcutOverview::Entry> shortcutOverviewEntries() const;
  /** @short The folder which Archive moves messages to */
  QString archiveTarget() const;
  /** @short Copy or move the messages to @p mailbox, remembering it as a recent
   * destination */
  void copyOrMoveToFolder(const QModelIndexList &messages,
                          const QString &mailbox,
                          Imap::Mailbox::CopyMoveOperation op);
  /** @short Let the user choose the folder to copy or move the selected
   * messages to */
  void pickFolder(Imap::Mailbox::CopyMoveOperation op);
  /** @short Fill a Move To or Copy To menu with the recent destinations of the
   * active account */
  void populateRecentFoldersMenu(QMenu *menu,
                                 Imap::Mailbox::CopyMoveOperation op);
  /** @short Move messages which an earlier move put into @p target back to @p
   * source */
  void undoMove(const QString &source, const QString &target, uint uidValidity,
                const Imap::Uids &uids);
  /** @short Open the message list's mailbox again after an operation had to
   * select @p usedMailbox */
  void reopenCurrentMailbox(const QString &usedMailbox);
  bool canRenameMailbox(const QModelIndex &index) const;
  void emptySpecialFolder(Imap::Mailbox::SpecialUse kind);

  /** @short The account which actions work on: the shown one, or the one of the
   * messages handled right now */
  Imap::ImapAccess *currentAccess() const;
  QString currentAccountId() const;
  /** @short Whether the message list shows messages of @p model, so that
   * feedback about them makes sense */
  bool showsModel(const Imap::Mailbox::Model *model) const;
  /** @short The ID of the account which @p model belongs to, or an empty string
   */
  QString accountOfModel(const Imap::Mailbox::Model *model) const;
  /** @short Run @p fn while actions work on @p accountId and its messages in @p
   * selection */
  void actAs(const QString &accountId, const QModelIndexList &selection,
             const std::function<void()> &fn);
  /** @short Run @p fn while actions work on the account of @p model; false when
   * that account is gone */
  bool actOnModel(const Imap::Mailbox::Model *model,
                  const std::function<void()> &fn);
  /** @short Run @p fn once for each account of the selected messages in the
  Unified Inbox

  Returns false, doing nothing, when the messages all belong to the shown
  account or no unified list is shown. With
  @p singleAccount, messages of several accounts are refused with an error. An
  empty @p selection means the selected messages.
  */
  bool
  routeToMessageAccounts(const std::function<void()> &fn,
                         bool singleAccount = false,
                         const QModelIndexList &selection = QModelIndexList());
  /** @short @p text, prefixed with the account of @p model while the Unified
   * Inbox shows several accounts */
  QString forAccountOf(const Imap::Mailbox::Model *model,
                       const QString &text) const;
  /** @short Show the INBOX of all accounts in one list, or go back to the
   * folder which was shown before */
  void setUnifiedInbox(bool enabled, bool returnToFolder = true);
  /** @short Show the Junk/Spam folders of all accounts in one list, or go back
   * to the folder which was shown before */
  void setUnifiedSpam(bool enabled, bool returnToFolder = true);
  /** @short Show one unified folder of all accounts, or leave it */
  void setUnifiedFolder(UnifiedFolder folder, bool enabled,
                        bool returnToFolder = true);
  void syncUnifiedSources();
  void updateUnifiedStates();
  QStringList unifiedAccountIds() const;
  void populateUnifiedAccountsMenu();
  /** @short Whether the list shows messages of several folders or accounts: the
   * Unified Inbox or search results */
  bool showsUnifiedList() const;
  /** @short Show the unified list instead of the folder's list, or the folder's
   * list again */
  void showUnifiedListModel();
  void showFolderListModel();
  /** @short Offer the actions which only make sense for one folder, or disable
   * them for a unified list */
  void setFolderViewActionsEnabled(bool enabled);
  /** @short Search the places chosen in the quick search, which span several
   * folders or accounts */
  void startSearchAcross(const QStringList &conditions);
  /** @short Whether the shown search lists its results in the message list
   * rather than in the Search Results panel */
  bool searchShownInList() const;
  /** @short Whether a search started now would list its results in the Search
  Results panel

  Saved searches are virtual folders, so they always show in the message list.
  */
  bool wantsSearchInPanel() const;
  /** @short The results which the shown search fills, of the Search Results
   * panel or of the message list */
  Imap::Mailbox::UnifiedMsgListModel *searchModel() const;
  Imap::Mailbox::PrettyUnifiedMsgListModel *searchPrettyModel() const;
  /** @short Run the shown search again where its results now belong, after the
   * Search Results panel was toggled */
  void moveSearchResults();
  /** @short Stop searching several folders and show the list from before the
   * search */
  void leaveSearchAcross();
  void cancelFolderSearches();
  /** @short Search @p mailboxes, or all folders, of @p accountId for the shown
  results, or report why it cannot be

  With @p retrying, the places are searched again and the results found before
  stay; an account which lost its connection is asked to connect first.
  */
  void searchAccount(const QString &accountId, const QStringList &mailboxes,
                     bool allFolders, bool retrying);
  void addSearchProblem(const QString &accountId, const QString &mailbox,
                        const QString &text);
  bool isSearchAcrossRunning() const;
  /** @short Stop the running searches and keep the results found so far */
  void stopSearchAcross();
  /** @short Search the places which could not be searched again */
  void retrySearchAcross();
  /** @short Search on the server the places which the local index answered
   * while online, keeping the results */
  void continueSearchOnServer();
  /** @short Progress of each account, for the tooltip of the status */
  QString searchProgressDetails() const;
  void folderSearchFinished(const QString &accountId);
  /** @short Ask which folders the quick search looks at */
  void chooseSearchFolders();
  /** @short Ask which folders of @arg accountId the related messages panel
   * searches on the server */
  void chooseRelatedFolders(const QString &accountId);
  /** @short Let the related messages panel search the server again once the
   * search across folders is done */
  void resumeRelatedSearch();

  Common::AccountRegistry *m_accounts = nullptr;
  Common::AccountStatusTracker *m_accountStatus = nullptr;
  /** Sets the IMAP accounts' statuses from what their models report */
  AccountStatusMonitor *m_statusMonitor = nullptr;
  /** One desktop notification per background account that needs attention */
  UiUtils::AccountNotices *m_accountNotices = nullptr;
  /** Closes the connections before the system sleeps and reconnects after it
   * wakes */
  UiUtils::SleepMonitor *m_sleepMonitor = nullptr;
  QHash<QString, Imap::ImapAccess *> m_accountAccess;
  /** Checks the servers of the POP3 accounts; each belongs to its account's
   * access */
  QHash<QString, QPointer<Pop3Fetcher>> m_pop3Fetchers;
  /** Synchronize the JMAP accounts with their mail on this computer; each
   * belongs to its account's access */
  QHash<QString, QPointer<JmapSyncer>> m_jmapSyncers;
  /** @short The connection state which the status bar showed last */
  Imap::ConnectionState m_shownConnectionState = Imap::CONN_STATE_NONE;
  /** @short Numbers the activity entries of failed message operations */
  quint64 m_operationSerial = 0;
  QComboBox *m_accountSwitcher = nullptr;
  Imap::ImapAccess *m_imapAccess;

  Imap::Mailbox::PrettyMailboxModel *prettyMboxModel = nullptr;
  Imap::Mailbox::PrettyMsgListModel *prettyMsgListModel = nullptr;
  /** Shown on top of prettyMsgListModel while the messages are grouped by
   * something else than conversations */
  Imap::Mailbox::GroupingMsgListModel *m_groupingMsgListModel = nullptr;
  Imap::Mailbox::GroupingMsgListModel::Grouping m_groupBy =
      Imap::Mailbox::GroupingMsgListModel::Grouping::None;
  /** Arrangements of the message list of the active account's folders */
  UiUtils::ViewStateStore m_viewStore;
  /** Arrangement which the message list should have for m_viewMailbox */
  UiUtils::MessageListView m_view;
  QString m_viewMailbox;
  /** Nonzero while the message list is arranged from m_view rather than by the
   * user */
  int m_applyingView = 0;
  /** Counts link hovers, so that a delayed tooltip for a link left meanwhile is
   * not shown */
  unsigned m_hoveredLinkGeneration = 0;
  /** Sorting from the saved header state, the default of all accounts */
  std::optional<std::pair<int, Qt::SortOrder>> m_globalSort;
  /** Positions in the message lists, per account ID */
  QHash<QString, UiUtils::FolderPositionStore> m_folderPositions;
  /** Folder which the message list shows, and where in it the list is */
  QString m_positionMailbox;
  /** The list which the facets were chosen for; they are cleared when another
   * one is shown */
  QString m_facetScope;
  UiUtils::FolderPosition m_livePosition;
  /** Folder whose list was narrowed by a search or a filter, and where in it
   * the list was before */
  QString m_unnarrowedMailbox;
  UiUtils::FolderPosition m_unnarrowedPosition;
  /** Whether the user opened a message while the list was narrowed, which then
   * stays current after clearing */
  bool m_pickedWhileNarrowed = false;
  QPointer<MessageSelectionRestorer> m_messageRestorer;
  /** Keys of the groups which the user has collapsed during this session */
  QSet<QString> m_collapsedGroups;
  Composer::SenderIdentitiesModel *m_senderIdentities;
  QHash<QString, Composer::SenderIdentitiesModel *> m_accountIdentities;
  /** Always empty; used by accounts that send without an identity */
  Composer::SenderIdentitiesModel *m_noIdentities = nullptr;
  Imap::Mailbox::FavoriteTagsModel *m_favoriteTags;

  MailBoxTreeView *mboxTree = nullptr;
  MessageListWidget *msgListWidget = nullptr;
  QTreeView *allTree = nullptr;
  QDockWidget *allDock = nullptr;
  QTreeView *taskTree = nullptr;
  QDockWidget *taskDock = nullptr;
  QTreeView *mailMimeTree = nullptr;
  QDockWidget *mailMimeDock = nullptr;

#ifdef IMPRESARIO_HAVE_WEBENGINE
  CompleteMessageWidget *m_messageWidget = nullptr;
#else
  QLabel *m_messageWidget = nullptr;
#endif
  /** The reader and the embedded panels which follow its message, stacked
   * vertically */
  QSplitter *m_readerColumn = nullptr;
  AttachmentPanel *m_attachmentPanel = nullptr;
  /** Actions above the reader which work on the open message */
  ReaderActionBar *m_readerActions = nullptr;
  MessageDetailsPanel *m_messageDetailsPanel = nullptr;
  ContactPanel *m_contactPanel = nullptr;
  RelatedMessagesPanel *m_relatedMessagesPanel = nullptr;
  SearchResultsPanel *m_searchResultsPanel = nullptr;
  AgendaPanel *m_agendaPanel = nullptr;
  /** Events and tasks for My Day, while the panel is on and calendars can be
   * read */
  UiUtils::AgendaSource *m_agendaSource = nullptr;
  QTimer *m_agendaMessagesTimer = nullptr;
  /** Looks up a message of My Day which no list has loaded */
  QPointer<Imap::Mailbox::FolderSearch> m_agendaSearch;
  UiUtils::Agenda::Item m_agendaSearchItem;
  quint64 m_agendaBusy = 0;
  /** Connections to the shown message list, which may change My Day */
  QList<QMetaObject::Connection> m_agendaListConnections;
  /** All embedded panels, in their canonical order within a region */
  QList<EmbeddedPanel *> m_embeddedPanels;

  /** The shell: shellRow above the footer */
  QSplitter *m_shellBody = nullptr;
  /** The left column, the main column and the right column */
  QSplitter *m_shellRow = nullptr;
  /** The message list and the reader column side by side or stacked, or one
   * panel at a time */
  QSplitter *m_mainColumn = nullptr;
  /** The main column with the tab bar beside it, when the tab bar is in the
   * main region */
  QWidget *m_mainArea = nullptr;
  QBoxLayout *m_mainAreaLayout = nullptr;
  /** The header, the shell body and the tab bar when it is in the header or the
   * footer */
  QBoxLayout *m_shellLayout = nullptr;
  /** The folder tree grouped by account, in the column chosen for the mailbox
   * sidebar */
  AccountSidebar *m_accountSidebar = nullptr;
  /** The saved searches of every account, as virtual folders below the folder
   * tree */
  SavedSearchFolders *m_savedSearchFolders = nullptr;
  QTimer *m_savedSearchCountTimer = nullptr;
  /** Checks the saved searches again once the folders of an account were listed
   */
  QTimer *m_savedSearchProblemsTimer = nullptr;
  /** The header region above the columns, off by default */
  ShellHeader *m_shellHeader = nullptr;
  /** Hides the actions which the active account's protocol does not support */
  CapabilityActionGate *m_capabilityGate = nullptr;

  ProtocolLoggerWidget *protocolLogger = nullptr;
  QDockWidget *protocolLoggerDock = nullptr;

  QPointer<QStackedWidget> m_mainStack;
  QLabel *m_connectionStatus = nullptr;
  /** Footer button listing the other accounts that need attention */
  QToolButton *m_backgroundAlerts = nullptr;
  /** Footer button which signs the shown OAuth account in again after its
   * sign-in failed */
  QToolButton *m_oauthSignIn = nullptr;
  bool m_connectionError = false;

  LayoutMode m_layoutMode;
  bool m_mailboxSidebarOnRight = false;
  /** The Appearance/NavigationToolbarPosition value in effect */
  QString m_navigationPosition = QStringLiteral("left");
  // True while applySizesAndState() restores the shell. Sizes read then are
  // the pre-restore ones, so remembering them would undo the saved extents.
  bool m_restoringShellState = false;
  /** Whether the side and footer regions are hidden, as in the Focus layout
   * preset */
  bool m_focusLayout = false;
  PlasmaActivities *m_activities = nullptr;
  QFileSystemWatcher *m_keymapWatcher = nullptr;
  UiUtils::FollowedThemeWatcher *m_themeWatcher = nullptr;
  QPointer<QMenu> m_folderColorMenu;
  MailTabBar *m_tabBar = nullptr;
  VimMode *m_vimMode = nullptr;
  QAction *m_actionMessageToCalendar = nullptr;
  QAction *m_actionMessageToNote = nullptr;
  /** Shows the keys of an incomplete Vim sequence, while Vim mode is on */
  QLabel *m_vimPending = nullptr;
  UiUtils::MailTabs::Session m_tabSession;
  bool m_tabsEnabled = false;
  /** While a tab's folder and message are being opened, the tab is not changed
   * to what is shown on the way */
  bool m_activatingTab = false;
  QAction *m_actionOpenInNewTab = nullptr;
  QAction *m_actionNewTab = nullptr;
  QAction *m_actionCloseTab = nullptr;
  QAction *m_actionNextTab = nullptr;
  QAction *m_actionPreviousTab = nullptr;
  /** The message or folder which the context menu offers to open in a new tab
   */
  UiUtils::MailTabs::Tab m_newTabCandidate;
  bool m_skipSavingOfUI;
  /** Set while the window is destroyed: the reader's web page answers pending
   * requests, such as quoting for a reply, while its children are deleted, and
   * QPointer<MainWindow> is cleared only after that */
  bool m_destroying = false;
  /** Pane that held keyboard focus, restored once at startup */
  FocusPane m_focusedPane = FOCUS_NONE;
  bool m_focusRestorePending = true;
  QTimer *m_delayedStateSaving;

  QAction *reloadMboxList = nullptr;
  QAction *reloadAllMailboxes = nullptr;
  QAction *resyncMbox = nullptr;
  QAction *netOffline = nullptr;
  QAction *netExpensive = nullptr;
  QAction *netOnline = nullptr;
  QAction *m_netToolbarDefaultAction = nullptr;
  QAction *exitAction = nullptr;
  QAction *showFullView = nullptr;
  QAction *showTaskView = nullptr;
  QAction *showMimeView = nullptr;
  QAction *showProtocolLogger = nullptr;
  QAction *logPersistent = nullptr;
  QAction *showImapCapabilities = nullptr;
  QAction *showMenuBar = nullptr;
  QAction *showToolBar = nullptr;
  QAction *configSettings = nullptr;
  QAction *m_actionAddAccount = nullptr;
  QAction *m_actionAccountSettings = nullptr;
  QAction *m_actionRenameAccount = nullptr;
  QAction *m_actionRemoveAccount = nullptr;
  QAction *m_oneAtTimeGoBack = nullptr;
  QAction *composeMail = nullptr;
  QAction *m_editDraft = nullptr;
  QAction *m_replyPrivate = nullptr;
  QAction *m_replyAllButMe = nullptr;
  QAction *m_replyAll = nullptr;
  QAction *m_replyList = nullptr;
  QAction *m_replyGuess = nullptr;
  QAction *m_forwardAsAttachment = nullptr;
  QAction *m_resend = nullptr;
  QAction *expunge = nullptr;
  QAction *createChildMailbox = nullptr;
  QAction *createTopMailbox = nullptr;
  QAction *deleteCurrentMailbox = nullptr;
  QAction *m_renameMailbox = nullptr;
  QAction *m_emptyTrash = nullptr;
  QAction *m_emptyJunk = nullptr;
  QAction *aboutTrojita = nullptr;

  QAction *tag1 = nullptr;
  QAction *tag2 = nullptr;
  QAction *tag3 = nullptr;
  QAction *tag4 = nullptr;
  QAction *tag5 = nullptr;
  QAction *tag6 = nullptr;
  QAction *tag7 = nullptr;
  QAction *tag8 = nullptr;
  QAction *tag9 = nullptr;
  QAction *markAsRead = nullptr;
  QAction *markAsDeleted = nullptr;
  QAction *markAsFlagged = nullptr;
  QAction *markAsJunk = nullptr;
  QAction *markAsNotJunk = nullptr;
  QAction *moveToArchive = nullptr;
  QAction *m_markAsUnread = nullptr;
  QAction *m_moveToFolder = nullptr;
  /** Presses the notice's Undo button from the keyboard while it is offered */
  QAction *m_undoMove = nullptr;
  /** Opens the list's current message in a window of its own */
  QAction *m_openMessageWindow = nullptr;
  QAction *m_copyToFolder = nullptr;
  QMenu *m_moveToMenu = nullptr;
  QMenu *m_copyToMenu = nullptr;
  QToolButton *m_moveButton = nullptr;
  QAction *m_deletePermanently = nullptr;
  QAction *m_deleteMovesToTrash = nullptr;
  /** @short Text and icon of the Delete action while it toggles the \\Deleted
   * mark */
  QString m_markAsDeletedText;
  QIcon m_markAsDeletedIcon;
  /** The Trash folder which Delete moves to, empty when it marks messages;
   * unset until the mode is first applied */
  std::optional<QString> m_deleteActionTrash;
  bool m_messageFlagsUpdatePending = false;
  QAction *saveWholeMessage = nullptr;
  QAction *viewMsgSource = nullptr;
  QAction *viewMsgHeaders = nullptr;
  QAction *m_nextMessage = nullptr;
  QAction *m_previousMessage = nullptr;

  QAction *actionThreadMsgList = nullptr;
  QAction *actionHideRead = nullptr;
  QAction *m_actionSortByArrival = nullptr;
  QAction *m_actionSortByCc = nullptr;
  QAction *m_actionSortByDate = nullptr;
  QAction *m_actionSortByFrom = nullptr;
  QAction *m_actionSortBySize = nullptr;
  QAction *m_actionSortBySubject = nullptr;
  QAction *m_actionSortByTo = nullptr;
  QAction *m_actionSortThreading = nullptr;
  QAction *m_actionSortNone;
  QAction *m_actionSortAscending = nullptr;
  QAction *m_actionSortDescending = nullptr;
  QAction *m_actionSortByRelevance = nullptr;
  QActionGroup *m_groupByActions = nullptr;
  QMenu *m_groupByMenu = nullptr;
  QAction *m_actionExpandAllGroups = nullptr;
  QAction *m_actionViewForAllFolders = nullptr;
  QAction *m_actionResetFolderView = nullptr;
  QAction *m_actionCollapseAllGroups = nullptr;
  QAction *m_actionLayoutCompact = nullptr;
  QAction *m_actionLayoutWide = nullptr;
  QAction *m_actionLayoutOneAtTime = nullptr;
  QAction *m_actionMarkMailboxAsRead = nullptr;
  QAction *m_actionDownloadSearchText = nullptr;
  QPointer<Imap::Mailbox::SearchTextFetcher> m_searchTextFetcher;
  QAction *m_actionSearchIndex = nullptr;
  MailAutomation *m_mailAutomation = nullptr;
  ActivityButton *m_activityButton = nullptr;
  QPointer<ActivityDialog> m_activityDialog;
  Composer::Outbox *m_outbox = nullptr;
  QToolButton *m_outboxButton = nullptr;
  QPointer<OutboxDialog> m_outboxDialog;
  QAction *m_actionMailRules = nullptr;
  QAction *m_actionActivity = nullptr;
  QAction *m_actionConfigureNotifications = nullptr;
  QAction *m_actionRuleFromSearch = nullptr;
  QAction *m_actionNotifyFolder = nullptr;
  QPointer<SearchIndexDialog> m_searchIndexDialog;
  QPointer<SavedFilesSearchDialog> m_savedFilesDialog;
  QAction *m_actionFindSavedFiles = nullptr;
  NextcloudHub *m_nextcloud = nullptr;
  NextcloudTransfers *m_nextcloudTransfers = nullptr;
  QPointer<NextcloudBrowserDialog> m_nextcloudBrowser;
  QAction *m_actionBrowseNextcloud = nullptr;
  QAction *m_actionFilterUnread = nullptr;
  QAction *m_actionFilterFlagged = nullptr;
  QAction *m_actionFilterAttachments = nullptr;
  QAction *m_actionClearFilters = nullptr;
  QToolButton *m_clearFiltersButton = nullptr;
  QToolButton *m_sortButton = nullptr;
  QAction *m_actionSelectAllMessages = nullptr;
  QAction *m_actionSelectThread = nullptr;
  QAction *m_actionInvertSelection = nullptr;
  QAction *m_actionDeselectMessages = nullptr;
  QMenu *m_showRelatedMenu = nullptr;
  QAction *m_actionRelatedSender = nullptr;
  QAction *m_actionRelatedRecipient = nullptr;
  QAction *m_actionRelatedSubject = nullptr;
  QAction *m_actionRelatedList = nullptr;
  QMenu *m_selectSimilarMenu = nullptr;
  QAction *m_actionSelectSameSender = nullptr;
  QAction *m_actionSelectSameSubject = nullptr;
  QAction *m_actionSelectUnread = nullptr;
  QAction *m_actionSelectFlagged = nullptr;
  QAction *m_markReadNextUnread = nullptr;
  QAction *m_nextAnyMessage = nullptr;
  QAction *m_previousAnyMessage = nullptr;
  QAction *m_nextInConversation = nullptr;
  QAction *m_previousInConversation = nullptr;
  QAction *m_expandAllConversations = nullptr;
  QAction *m_collapseAllConversations = nullptr;
  QAction *m_actionDenseProcessing = nullptr;
  DensityMenu *m_densityMenu = nullptr;
  MessageRowsMenu *m_messageRowsMenu = nullptr;
  EmbeddedPanelsMenu *m_embeddedPanelsMenu = nullptr;
  QTimer *m_listStatusTimer = nullptr;
  QAction *m_actionShortcutOverview = nullptr;
  QPointer<ShortcutOverviewDialog> m_shortcutOverview;

  QAction *m_actionSubscribeMailbox = nullptr;
  QAction *m_actionShowOnlySubscribed = nullptr;

  QAction *m_goToFolder = nullptr;
  /** Opens the search builder of the message list */
  QAction *m_searchBuilder = nullptr;
  QAction *m_actionFind = nullptr;
  /** Clears the search and the quick filters of the message list at once */
  QAction *m_clearSearchAndFilters = nullptr;
  QAction *m_goToNextUnreadFolder = nullptr;
  QAction *m_checkMail = nullptr;
  QTimer *m_accountUnreadTimer = nullptr;
  /** The unread INBOX count of each account last read, negative while not known
   */
  QHash<QString, int> m_inboxUnread;
  QMenu *m_goToFolderMenu = nullptr;
  QMap<Imap::Mailbox::SpecialUse, QAction *> m_goToSpecialFolderActions;

  QAction *m_actionContactEditor = nullptr;

  /** The one status bar of the window. QMainWindow owns it in the default
   * placement; the shell layout owns it in the full-height placements. */
  QStatusBar *m_statusBar = nullptr;
  /** Container for the permanent status bar items; moves with the bar. */
  QWidget *m_statusItems = nullptr;
  QBoxLayout *m_statusItemsLayout = nullptr;
  QToolBar *m_mainToolbar = nullptr;
  QToolButton *m_menuFromToolBar = nullptr;
  QToolButton *m_replyButton = nullptr;
  QMenu *m_replyMenu = nullptr;
  QToolButton *m_composeButton = nullptr;
  QMenu *m_composeMenu = nullptr;

  TaskProgressIndicator *busyParsersIndicator = nullptr;
  QToolButton *networkIndicator = nullptr;

  bool m_ignoreStoredPassword;

  QSettings *m_settings;
  Plugins::PluginManager *m_pluginManager;
  MessageActionHandler m_msgActionHandler;

  QMessageBox *m_networkErrorMessageBox;

  /** @short Feedback about operations on messages and folders, above the
   * message list */
  InlineNotificationBar *m_notificationBar = nullptr;
  ConfirmationPrompt m_confirmationPrompt;
  FileManagerLauncher m_fileManagerLauncher;
  /** @short For each folder being renamed, the new name of the open mailbox
   * which the rename affects */
  QHash<QString, QString> m_renamedCurrentMailbox;

  Imap::Mailbox::UnifiedMsgListModel *m_unifiedModel = nullptr;
  Imap::Mailbox::PrettyUnifiedMsgListModel *m_prettyUnifiedModel = nullptr;
  bool m_unifiedInbox = false;
  UnifiedFolder m_unifiedFolder = UnifiedFolder::Inbox;
  QString m_unifiedFolderId;
  QAction *m_actionUnifiedInbox = nullptr;
  QAction *m_actionUnifiedSpam = nullptr;
  QMenu *m_unifiedAccountsMenu = nullptr;
  /** The folder to go back to when the unified list is left */
  QString m_unifiedReturnMailbox;
  /** Whether threading could be chosen before the unified list disabled it */
  bool m_unifiedThreadingEnabled = true;
  /** Search-across orchestration extracted from MainWindow for focused
   * decomposition */
  std::unique_ptr<SearchAcrossController> m_searchAcrossController;
  /** Tray icon, task manager count and window activation; a child */
  DesktopIntegration *m_desktop = nullptr;
  /** Sizes of the shell regions and their panels; a child */
  ShellLayoutCoordinator *m_shellCoordinator = nullptr;
  /** While the list shows the results of a search in several folders or
   * accounts */
  bool m_searchAcross = false;
  /** The running or finished searches of the shown results, by account */
  QHash<QString, QPointer<Imap::Mailbox::FolderSearch>> m_folderSearches;
  /** The searched places, for the tooltip of the list */
  QStringList m_searchedPlaces;
  struct SearchProblem {
    QString accountId;
    /** Full mailbox name, or empty when the account could not be searched at
     * all */
    QString mailbox;
    QString text;
  };
  /** Accounts and folders which could not be searched */
  QList<SearchProblem> m_searchProblems;
  /** The conditions and the places of the shown results, for searching places
   * again */
  QStringList m_searchConditions;
  /** What the search of the shown folder looks for in text; its model knows
   * only a search which it could run */
  QStringList m_folderSearchTerms;
  QList<UiUtils::SearchScope::AccountFolders> m_searchPlan;
  /** The user stopped the search before all places were searched */
  bool m_searchStopped = false;
  /** The notification which lists the places which could not be searched */
  QString m_searchProblemsNotice;
  QAction *m_actionStopSearch = nullptr;
  QAction *m_actionRetrySearch = nullptr;
  QAction *m_actionSearchServer = nullptr;
  /** While the shown search lists its results in the Search Results panel
   * rather than in the message list */
  bool m_searchInPanel = false;
  /** The conditions of the quick search, which are searched again when the
   * results move */
  QStringList m_lastSearchConditions;
  /** Shows the folder of a message of the search results or the Unified Inbox
   */
  QAction *m_actionRevealInFolder = nullptr;
  /** A message to select once its folder is shown, from revealInFolder() */
  struct PendingReveal {
    QString accountId;
    QString mailbox;
    uint uidValidity = 0;
    uint uid = 0;
  };
  PendingReveal m_pendingReveal;
  /** The reveal which the message restorer is selecting, so that a queued
   * restore of the folder's position keeps it */
  PendingReveal m_activeReveal;
  /** Finds the message of openMessageById() */
  UiUtils::MessageIdLookup *m_messageLookup = nullptr;
  /** Whether the user stopped the server search of m_messageLookup */
  bool m_messageLookupStopped = false;
  /** While an action works on messages of another account than the shown one */
  Imap::ImapAccess *m_actingAccess = nullptr;
  QString m_actingAccountId;
  QModelIndexList m_actingSelection;
  bool m_acting = false;

  MainWindow(const MainWindow &);            // don't implement
  MainWindow &operator=(const MainWindow &); // don't implement

  QPoint m_headerDragStart;
};

} // namespace Gui

#endif
