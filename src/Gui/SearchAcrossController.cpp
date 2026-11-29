/* Copyright (C) 2026 Espen Sandøy Hustad <espen@ehustad.com>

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

#include <algorithm>
#include <utility>

#include <KLocalizedString>
#include <KSharedConfig>

#include "Common/AccountRegistry.h"
#include "Common/AccountStatus.h"
#include "Imap/Model/FolderSearch.h"
#include "Imap/Model/ImapAccess.h"
#include "Imap/Model/Model.h"
#include "Imap/Model/MsgListModel.h"
#include "Imap/Model/NetworkWatcher.h"
#include "Imap/Model/SearchIndexer.h"
#include "Imap/Model/SearchResultsModel.h"
#include "Imap/Model/SearchSnippets.h"
#include "Imap/Model/ThreadingMsgListModel.h"
#include "Imap/Model/UnifiedMsgListModel.h"
#include "InlineNotificationBar.h"
#include "MessageListWidget.h"
#include "MessageSelectionRestorer.h"
#include "RelatedMessagesPanel.h"
#include "SearchAcrossController.h"
#include "SearchResultsPanel.h"
#include "UiUtils/MessageIdLookup.h"
#include "UiUtils/Relevance.h"
#include "UiUtils/SearchScope.h"
#include "UiUtils/SettingsStore.h"
#include "Window.h"

namespace Gui {

namespace {

/** @short Select the account's shown folder again after a search selected other
 * folders */
void reselectShownFolder(Imap::ImapAccess *access) {
  auto *model = access
                    ? qobject_cast<Imap::Mailbox::Model *>(access->imapModel())
                    : nullptr;
  auto *msgList =
      access
          ? qobject_cast<Imap::Mailbox::MsgListModel *>(access->msgListModel())
          : nullptr;
  if (model && msgList && msgList->currentMailbox().isValid())
    model->switchToMailbox(msgList->currentMailbox());
}

} // namespace

SearchAcrossController::SearchAcrossController(MainWindow *window)
    : m_window(window) {}

void SearchAcrossController::startSearchAcross(const QStringList &conditions) {
  using namespace UiUtils::SearchScope;
  using Imap::Mailbox::FolderSearch;
  if (!m_window->m_unifiedModel || !m_window->m_prettyUnifiedModel ||
      !m_window->prettyMsgListModel)
    return;
  const QString activeAccount = m_window->m_accounts->activeAccount();
  QList<Folder> shown;
  if (m_window->m_unifiedInbox) {
    for (const QString &accountId : m_window->unifiedAccountIds())
      shown << Folder{accountId, QStringLiteral("INBOX")};
  } else if (const QString mailbox = m_window->currentMailboxName();
             !mailbox.isEmpty()) {
    shown << Folder{activeAccount, mailbox};
  }
  QList<Folder> selected;
  const QStringList selectedKeys = m_window->msgListWidget->selectedFolders();
  for (const QString &key : selectedKeys)
    selected << folderFromKey(key);
  const QList<AccountFolders> plan =
      foldersToSearch(m_window->msgListWidget->searchPlaces(), activeAccount,
                      shown, selected, m_window->m_accounts->accountIds());

  const bool inPanel = m_window->wantsSearchInPanel();
  // The results move between the message list and the Search Results panel
  if (m_window->m_searchAcross && m_window->m_searchInPanel != inPanel)
    leaveSearchAcross();
  const bool entering = !m_window->m_searchAcross;
  if (inPanel) {
    // The folder shows all of its messages while the panel lists the results
    auto *threading = qobject_cast<Imap::Mailbox::ThreadingMsgListModel *>(
        m_window->m_imapAccess->threadingMsgListModel());
    if (threading && !threading->currentSearchCondition().isEmpty()) {
      threading->setUserSearchingSortingPreference(
          QStringList(), threading->currentSortCriterium(),
          threading->currentSortOrder());
    }
    m_window->updateRelevanceSorting(QStringList());
  } else if (entering && !m_window->m_unifiedInbox) {
    m_window->captureFolderPosition();
    m_window->commitFolderPosition();
    if (m_window->m_messageRestorer)
      m_window->m_messageRestorer->cancel();
    // The folder's own search would still hide messages once the folder is
    // shown again
    auto *threading = qobject_cast<Imap::Mailbox::ThreadingMsgListModel *>(
        m_window->m_imapAccess->threadingMsgListModel());
    if (threading && !threading->currentSearchCondition().isEmpty()) {
      threading->setUserSearchingSortingPreference(
          QStringList(), threading->currentSortCriterium(),
          threading->currentSortOrder());
    }
  }
  cancelFolderSearches();
  m_window->m_searchAcross = true;
  m_window->m_searchInPanel = inPanel;
  m_window->m_searchProblems.clear();
  if (m_window->m_notificationBar && m_window->m_notificationBar->isVisible() &&
      m_window->m_notificationBar->text() == m_window->m_searchProblemsNotice)
    m_window->m_notificationBar->dismiss();
  m_window->m_searchedPlaces.clear();
  Imap::Mailbox::UnifiedMsgListModel *results = m_window->searchModel();
  results->setShowsFolders(true);
  const QStringList listed = results->accountIds();
  for (const QString &accountId : listed)
    results->removeAccount(accountId);
  if (inPanel) {
    m_window->m_searchResultsPanel->prettyResults()->setFilters(
        m_window->prettyMsgListModel->filters());
    m_window->m_searchResultsPanel->setSearchShown(
        true, UiUtils::relevanceTerms(conditions));
  }

  m_window->m_searchConditions = conditions;
  m_window->m_searchPlan = plan;
  m_window->m_searchStopped = false;
  const QString separator =
      i18nc("@info:tooltip separator of folder names", ", ");
  for (const AccountFolders &folders : plan) {
    const QString name = m_window->m_accounts->displayName(folders.accountId);
    m_window->m_searchedPlaces
        << (folders.allFolders
                ? i18nc("@info:tooltip account name", "%1: all folders", name)
                : i18nc("@info:tooltip account name, list of folders", "%1: %2",
                        name, folders.mailboxes.join(separator)));
    searchAccount(folders.accountId, folders.mailboxes, folders.allFolders,
                  false);
  }
  m_window->updateUnifiedStates();
  if (entering && !m_window->m_unifiedInbox && !inPanel)
    m_window->showUnifiedListModel();
  m_window->updateUnifiedRelevance();
  m_window->updateMessageListScope();
  m_window->updateMessageFlags();
  m_window->scheduleMessageListStatus();
  if (!isSearchAcrossRunning())
    folderSearchFinished(QString());
}

void SearchAcrossController::cancelFolderSearches() {
  const auto searches = std::exchange(m_window->m_folderSearches, {});
  for (auto it = searches.cbegin(); it != searches.cend(); ++it) {
    Imap::Mailbox::FolderSearch *search = it.value();
    if (!search)
      continue;
    if (m_window->m_unifiedModel &&
        m_window->m_unifiedModel->accountSource(it.key()) == search->results())
      m_window->m_unifiedModel->removeAccount(it.key());
    if (m_window->m_searchResultsPanel &&
        m_window->m_searchResultsPanel->results()->accountSource(it.key()) ==
            search->results())
      m_window->m_searchResultsPanel->results()->removeAccount(it.key());
    const bool running = search->isRunning();
    search->cancel();
    if (running)
      reselectShownFolder(m_window->m_accountAccess.value(it.key()));
    search->deleteLater();
  }
}

void SearchAcrossController::searchAccount(const QString &accountId,
                                           const QStringList &mailboxes,
                                           bool allFolders, bool retrying) {
  using Common::AccountStatusKind;
  using Imap::Mailbox::FolderSearch;
  const QString name = m_window->m_accounts->displayName(accountId);
  Imap::ImapAccess *access = m_window->m_accountAccess.value(accountId);
  auto *model = access && access->isConfigured()
                    ? qobject_cast<Imap::Mailbox::Model *>(access->imapModel())
                    : nullptr;
  Common::AccountStatus status = m_window->m_accountStatus->status(accountId);
  Imap::Mailbox::SearchIndexer *indexer =
      access ? access->searchIndexer() : nullptr;
  if (retrying && model && !model->isNetworkAvailable() &&
      status.kind == AccountStatusKind::NetworkError) {
    // Connect now instead of waiting for the next attempt to reconnect
    auto *watcher =
        qobject_cast<Imap::Mailbox::NetworkWatcher *>(access->networkWatcher());
    if (watcher &&
        watcher->desiredNetworkPolicy() == Imap::Mailbox::NETWORK_ONLINE)
      watcher->setNetworkOnline();
    else if (watcher && watcher->desiredNetworkPolicy() ==
                            Imap::Mailbox::NETWORK_EXPENSIVE)
      watcher->setNetworkExpensive();
    status = m_window->m_accountStatus->status(accountId);
  }
  // Without a connection, the mail indexed on this computer is searched instead
  const bool local = model && !model->isNetworkAvailable() && indexer &&
                     indexer->isAvailable();
  // Searching on the server only leaves the index out while the server can be
  // reached
  if (!local && model && model->isNetworkAvailable() &&
      UiUtils::SettingsStore::value(
          *KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc")),
          nullptr, QStringLiteral("Search/UseIndex"))
              .toString() == QLatin1String("server"))
    indexer = nullptr;
  QString problem;
  if (!model) {
    problem = i18nc("@info account name", "%1 is not set up", name);
  } else if (!local && (status.kind == AccountStatusKind::Offline ||
                        !model->isNetworkAvailable())) {
    problem = i18nc("@info account name", "%1 is offline", name);
  } else if (!local && access->protocol() == Imap::AccountProtocol::Imap &&
             ((status.kind == AccountStatusKind::NetworkError && !retrying) ||
              status.kind == AccountStatusKind::AuthRequired ||
              status.kind == AccountStatusKind::AuthFailed)) {
    problem = i18nc("@info account name, reason", "%1: %2", name,
                    status.detail.isEmpty()
                        ? Common::AccountStatusTracker::label(status.kind)
                        : status.detail);
  }
  if (!problem.isEmpty()) {
    m_window->addSearchProblem(accountId, QString(), problem);
    return;
  }
  // Both searches would select folders on the same connection
  if (m_window->m_relatedMessagesPanel &&
      m_window->m_relatedMessagesPanel->serverSearch()->isRunning() &&
      m_window->m_relatedMessagesPanel->serverSearch()->message().model() ==
          model)
    m_window->m_relatedMessagesPanel->restartServerSearch();
  if (m_window->m_messageLookup &&
      m_window->m_messageLookup->state() ==
          UiUtils::MessageIdLookup::State::SearchingServers) {
    m_window->m_messageLookupStopped = true;
    m_window->m_messageLookup->cancel();
  }
  if (m_window->m_agendaSearch && m_window->m_agendaSearch->model() == model)
    m_window->cancelAgendaSearch();
  if (FolderSearch *search = m_window->m_folderSearches.value(accountId);
      search && search->model() == model) {
    search->setSearchIndex(indexer);
    search->retry(mailboxes, allFolders);
    return;
  }
  auto *search = new FolderSearch(model, m_window);
  search->setSearchIndex(indexer);
  search->results()->snippets()->setModel(model);
  search->results()->snippets()->setTerms(
      UiUtils::relevanceTerms(m_window->m_searchConditions));
  m_window->m_folderSearches.insert(accountId, search);
  QObject::connect(search, &FolderSearch::progressChanged, m_window,
                   &MainWindow::scheduleMessageListStatus);
  QObject::connect(
      search, &FolderSearch::folderFailed, m_window,
      [this, accountId, name](const QString &mailbox, const QString &reason) {
        m_window->addSearchProblem(
            accountId, mailbox,
            mailbox.isEmpty()
                ? i18nc("@info account name, reason", "%1: %2", name, reason)
                : i18nc("@info account name, folder, reason", "%1, %2: %3",
                        name, mailbox, reason));
      });
  QObject::connect(search, &FolderSearch::finished, m_window,
                   [this, accountId]() { folderSearchFinished(accountId); });
  m_window->searchModel()->setAccountSource(accountId, name, search->results());
  search->start(mailboxes, allFolders, m_window->m_searchConditions);
}

bool SearchAcrossController::isSearchAcrossRunning() const {
  return std::any_of(m_window->m_folderSearches.cbegin(),
                     m_window->m_folderSearches.cend(),
                     [](const QPointer<Imap::Mailbox::FolderSearch> &search) {
                       return search && search->isRunning();
                     });
}

void SearchAcrossController::stopSearchAcross() {
  if (!m_window->m_searchAcross || !isSearchAcrossRunning())
    return;
  for (auto it = m_window->m_folderSearches.cbegin();
       it != m_window->m_folderSearches.cend(); ++it) {
    Imap::Mailbox::FolderSearch *search = it.value();
    if (!search || !search->isRunning())
      continue;
    search->cancel();
    reselectShownFolder(m_window->m_accountAccess.value(it.key()));
  }
  m_window->m_searchStopped = true;
  folderSearchFinished(QString());
}

void SearchAcrossController::retrySearchAcross() {
  if (!m_window->m_searchAcross || isSearchAcrossRunning() ||
      m_window->m_searchProblems.isEmpty())
    return;
  const QList<MainWindow::SearchProblem> problems =
      std::exchange(m_window->m_searchProblems, {});
  if (m_window->m_notificationBar && m_window->m_notificationBar->isVisible() &&
      m_window->m_notificationBar->text() == m_window->m_searchProblemsNotice)
    m_window->m_notificationBar->dismiss();
  m_window->m_searchStopped = false;
  for (const UiUtils::SearchScope::AccountFolders &planned :
       std::as_const(m_window->m_searchPlan)) {
    bool whole = false;
    QStringList mailboxes;
    for (const MainWindow::SearchProblem &problem : problems) {
      if (problem.accountId != planned.accountId)
        continue;
      if (problem.mailbox.isEmpty())
        whole = true;
      else if (!mailboxes.contains(problem.mailbox))
        mailboxes << problem.mailbox;
    }
    if (whole)
      searchAccount(planned.accountId, planned.mailboxes, planned.allFolders,
                    true);
    else if (!mailboxes.isEmpty())
      searchAccount(planned.accountId, mailboxes, false, true);
  }
  m_window->updateUnifiedStates();
  m_window->updateMessageListScope();
  m_window->scheduleMessageListStatus();
  if (!isSearchAcrossRunning())
    folderSearchFinished(QString());
}

void SearchAcrossController::continueSearchOnServer() {
  if (!m_window->m_searchAcross || isSearchAcrossRunning())
    return;
  QStringList accounts;
  for (auto it = m_window->m_folderSearches.cbegin();
       it != m_window->m_folderSearches.cend(); ++it) {
    if (it.value() && it.value()->canContinueOnServer())
      accounts << it.key();
  }
  if (accounts.isEmpty())
    return;
  // The server searches these places again, including those which could not be
  // opened from the index
  m_window->m_searchProblems.erase(
      std::remove_if(m_window->m_searchProblems.begin(),
                     m_window->m_searchProblems.end(),
                     [&accounts](const MainWindow::SearchProblem &problem) {
                       return accounts.contains(problem.accountId);
                     }),
      m_window->m_searchProblems.end());
  if (m_window->m_notificationBar && m_window->m_notificationBar->isVisible() &&
      m_window->m_notificationBar->text() == m_window->m_searchProblemsNotice)
    m_window->m_notificationBar->dismiss();
  m_window->m_searchStopped = false;
  for (const QString &accountId : std::as_const(accounts)) {
    Imap::Mailbox::FolderSearch *search =
        m_window->m_folderSearches.value(accountId);
    // Both searches would select folders on the same connection
    if (m_window->m_relatedMessagesPanel &&
        m_window->m_relatedMessagesPanel->serverSearch()->isRunning() &&
        m_window->m_relatedMessagesPanel->serverSearch()->message().model() ==
            search->model())
      m_window->m_relatedMessagesPanel->restartServerSearch();
    search->continueOnServer();
  }
  m_window->updateUnifiedStates();
  m_window->updateMessageListScope();
  m_window->scheduleMessageListStatus();
  if (!isSearchAcrossRunning())
    folderSearchFinished(QString());
}

QString SearchAcrossController::searchProgressDetails() const {
  QStringList lines;
  for (const UiUtils::SearchScope::AccountFolders &planned :
       std::as_const(m_window->m_searchPlan)) {
    const QString name = m_window->m_accounts->displayName(planned.accountId);
    const Imap::Mailbox::FolderSearch *search =
        m_window->m_folderSearches.value(planned.accountId);
    const bool failed = std::any_of(
        m_window->m_searchProblems.cbegin(), m_window->m_searchProblems.cend(),
        [&](const MainWindow::SearchProblem &problem) {
          return problem.accountId == planned.accountId &&
                 problem.mailbox.isEmpty();
        });
    if (!search) {
      lines << i18nc("@info:tooltip account name", "%1: could not be searched",
                     name);
      continue;
    }
    const int found = search->results()->rowCount();
    const int folders = search->folderCount();
    const int searched = search->searchedCount();
    if (search->isRunning()) {
      const QString folder = search->currentFolder();
      lines << (folder.isEmpty()
                    ? i18nc("@info:tooltip account name", "%1: listing folders",
                            name)
                    : i18nc("@info:tooltip account name, folder name, folders "
                            "done, all folders, messages found",
                            "%1: searching %2, %3 of %4 folders, %5 found",
                            name, folder,
                            std::min(searched + 1, std::max(folders, 1)),
                            std::max(folders, 1), found));
    } else if (failed && found == 0 && searched == 0) {
      lines << i18nc("@info:tooltip account name", "%1: could not be searched",
                     name);
    } else if (m_window->m_searchStopped && searched < folders) {
      lines << i18nc("@info:tooltip account name, folders done, all folders, "
                     "messages found",
                     "%1: stopped after %2 of %3 folders, %4 found", name,
                     searched, folders, found);
    } else if (search->usedLocalIndex()) {
      lines << i18ncp(
          "@info:tooltip %2 is an account name, %1 the messages found",
          "%2: %1 found in mail indexed on this computer",
          "%2: %1 found in mail indexed on this computer", found, name);
    } else {
      lines << i18ncp(
          "@info:tooltip %2 is an account name, %1 the messages found",
          "%2: %1 found", "%2: %1 found", found, name);
    }
    if (!search->isRunning() && search->messagesWithoutText() > 0) {
      lines << i18ncp("@info:tooltip %2 is an account name",
                      "%2: the text of %1 message is not on this computer, so "
                      "only its headers were searched",
                      "%2: the text of %1 messages is not on this computer, so "
                      "only their headers were searched",
                      search->messagesWithoutText(), name);
    }
    const int excluded = int(search->excludedFolders().size());
    if (!search->isRunning() && search->incompleteFolders().size() > excluded) {
      lines << i18ncp("@info:tooltip %2 is an account name",
                      "%2: %1 folder is not fully indexed on this computer, so "
                      "results may be incomplete",
                      "%2: %1 folders are not fully indexed on this computer, "
                      "so results may be incomplete",
                      int(search->incompleteFolders().size()) - excluded, name);
    }
    if (!search->isRunning() && excluded > 0) {
      lines << i18ncp("@info:tooltip %2 is an account name",
                      "%2: %1 folder is kept out of the index, so only Search "
                      "Server can search it",
                      "%2: %1 folders are kept out of the index, so only "
                      "Search Server can search them",
                      excluded, name);
    }
    if (!search->isRunning() && !search->discardedFolders().isEmpty()) {
      lines << i18ncp("@info:tooltip %2 is an account name",
                      "%2: %1 folder was renumbered on the server since it was "
                      "indexed, so its indexed matches "
                      "were left out",
                      "%2: %1 folders were renumbered on the server since they "
                      "were indexed, so their indexed "
                      "matches were left out",
                      int(search->discardedFolders().size()), name);
    }
    if (!search->isRunning() && search->canContinueOnServer()) {
      lines << i18nc("@info:tooltip account name",
                     "%1: Search Server adds the messages found on the server",
                     name);
    }
    if (!search->isRunning() && search->indexPaused()) {
      lines << i18nc("@info:tooltip account name",
                     "%1: indexing is paused, so recent changes may be missing",
                     name);
    } else if (!search->isRunning() && search->indexPending()) {
      lines << i18nc("@info:tooltip account name",
                     "%1: the index was still being updated", name);
    }
  }
  if (!m_window->m_searchProblems.isEmpty()) {
    lines << i18nc("@info:tooltip followed by places and reasons, one per line",
                   "Could not be searched:");
    for (const MainWindow::SearchProblem &problem :
         std::as_const(m_window->m_searchProblems))
      lines << problem.text;
  }
  return lines.join(QLatin1Char('\n'));
}

void SearchAcrossController::folderSearchFinished(const QString &accountId) {
  if (!accountId.isEmpty())
    reselectShownFolder(m_window->m_accountAccess.value(accountId));
  m_window->scheduleMessageListStatus();
  m_window->resumeRelatedSearch();
  if (isSearchAcrossRunning() || m_window->m_searchProblems.isEmpty() ||
      !m_window->m_notificationBar)
    return;
  // A long list of folders would fill the window
  constexpr int shownProblems = 5;
  QStringList lines;
  for (const MainWindow::SearchProblem &problem :
       std::as_const(m_window->m_searchProblems)) {
    if (lines.size() == shownProblems &&
        m_window->m_searchProblems.size() > shownProblems + 1) {
      lines << i18ncp("@info", "and %1 more", "and %1 more",
                      int(m_window->m_searchProblems.size()) - shownProblems);
      break;
    }
    lines << problem.text;
  }
  m_window->m_searchProblemsNotice = i18ncp(
      "@info %2 is a list of places and reasons, one per line",
      "This place could not be searched:\n%2",
      "These places could not be searched:\n%2",
      int(m_window->m_searchProblems.size()), lines.join(QLatin1Char('\n')));
  m_window->m_notificationBar->showError(
      m_window->m_searchProblemsNotice,
      {{i18nc("@action:button", "Retry"), QStringLiteral("view-refresh"),
        QStringLiteral("searchRetry"), [this]() { retrySearchAcross(); }}});
}

void SearchAcrossController::leaveSearchAcross() {
  if (!m_window->m_searchAcross)
    return;
  cancelFolderSearches();
  m_window->resumeRelatedSearch();
  m_window->m_searchAcross = false;
  m_window->m_searchProblems.clear();
  m_window->m_searchedPlaces.clear();
  m_window->m_searchConditions.clear();
  m_window->m_searchPlan.clear();
  m_window->m_searchStopped = false;
  if (m_window->m_notificationBar && m_window->m_notificationBar->isVisible() &&
      m_window->m_notificationBar->text() == m_window->m_searchProblemsNotice)
    m_window->m_notificationBar->dismiss();
  if (std::exchange(m_window->m_searchInPanel, false)) {
    // The message list kept showing its folder
    if (m_window->m_searchResultsPanel) {
      Imap::Mailbox::UnifiedMsgListModel *results =
          m_window->m_searchResultsPanel->results();
      const QStringList listed = results->accountIds();
      for (const QString &accountId : listed)
        results->removeAccount(accountId);
      m_window->m_searchResultsPanel->setStatus(QString(), QString());
      m_window->m_searchResultsPanel->setSearchActions(false, false, false);
      m_window->m_searchResultsPanel->setSearchShown(false);
    }
    m_window->applySearchFacets();
    m_window->updateMessageListScope();
    m_window->scheduleMessageListStatus();
    return;
  }
  if (m_window->m_unifiedModel) {
    m_window->m_unifiedModel->setShowsFolders(false);
    const QStringList listed = m_window->m_unifiedModel->accountIds();
    for (const QString &accountId : listed)
      m_window->m_unifiedModel->removeAccount(accountId);
  }
  if (m_window->m_unifiedInbox) {
    m_window->syncUnifiedSources();
    m_window->updateUnifiedRelevance();
  } else {
    m_window->updateUnifiedRelevance();
    m_window->showFolderListModel();
    m_window->applyMessageListView();
    if (auto *threading = qobject_cast<Imap::Mailbox::ThreadingMsgListModel *>(
            m_window->m_imapAccess->threadingMsgListModel()))
      m_window->updateRelevanceSorting(threading->currentSearchCondition());
    m_window->restoreFolderPosition();
  }
  m_window->updateMessageListScope();
  m_window->updateMessageFlags();
  m_window->scheduleMessageListStatus();
}

} // namespace Gui
