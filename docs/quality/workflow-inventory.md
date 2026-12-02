# Workflow inventory

**[Documentation hub](../README.md)** · **[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Cross-product quality](../refinements/00-cross-product-quality.md)** ·
**[End-to-end coverage](e2e-coverage.md)** · **[Caveats](../CAVEATS.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page lists every way a person or another program can start a workflow in
Plasma Impresario, and the check that covers each one
([#144](https://github.com/mikepadiernos/plasma-impresario/issues/144)). The
[end-to-end coverage](e2e-coverage.md) page maps whole workflows to their live
tests; this page goes one level down, to the menu item, shortcut, command-line
option or D-Bus method that starts them. Recorded on 2026-11-30.

![Issue #144: Completed][badge-issue]
![Checked by test_WorkflowInventory][badge-test]
![Plasma session: M14][badge-session]

Legend: ![Run][run] a check starts the workflow from this entry point and
verifies the result · ![Logic][logic] a check runs the code behind it, but not
from this entry point · ![State][state] a check verifies only that it is
present, enabled, placed or bound to its shortcut · ![Manual][manual] only a
[manual check](#manual-checks) covers it

> [!IMPORTANT]
>
> `test_WorkflowInventory` keeps this page honest. It opens the main window
> offscreen and fails when a menu item, a shortcut action, a command-line
> option or a D-Bus method has no row here, or when a row names something that
> no longer exists. It also checks that every test slot, desktop scenario and
> manual check named in a row exists. It cannot check that a depth is right;
> that is reviewed by hand.

## Contents

- [How to read the rows](#how-to-read-the-rows)
- [Summary](#summary)
- [Menu bar](#menu-bar)
  - [Application](#application)
  - [View](#view)
  - [Mailbox](#mailbox)
  - [Message](#message)
  - [Help](#help)
- [Shortcuts outside the menus](#shortcuts-outside-the-menus)
- [Command line](#command-line)
- [D-Bus](#d-bus)
- [Other surfaces](#other-surfaces)
- [Manual checks](#manual-checks)
- [Gaps](#gaps)

## How to read the rows

- **Entry point:** a menu path such as `Message > Archive`, an action name from
  the shortcut registry such as `action_focus_msg_list`, a command-line option,
  or a D-Bus method as `interface.Method`. A path ending in `> *` covers that
  item and everything below it, for menus filled at run time or groups of
  items one check covers. An action name ending in `*` covers every action
  with that prefix.
- **Checks:** `test_Name::slot` is a QtTest slot; slots of `test_Live*` tests
  run against a disposable server
  ([how to run them](e2e-coverage.md#how-to-run)). `scenario:name` is a
  [desktop scenario](e2e-coverage.md#desktop-scenarios). `ctest:name` is a
  ctest entry that runs a program, such as the application binary.
  `manual:Mnn` is a [manual check](#manual-checks) on this page.
- **Depth** describes the strongest check in the row.

## Summary

| Kind                        | Rows | ![Run][run] | ![Logic][logic] | ![State][state] | ![Manual][manual] |
| --------------------------- | ---- | ----------- | --------------- | --------------- | ----------------- |
| Menu bar                    | 89   | 70          | 8               | 6               | 5                 |
| Shortcuts outside the menus | 17   | 15          | 0               | 2               | 0                 |
| Command line                | 12   | 1           | 11              | 0               | 0                 |
| D-Bus                       | 20   | 5           | 14              | 0               | 1                 |
| Other surfaces              | 19   | 14          | 4               | 0               | 1                 |
| Total                       | 157  | 105         | 37              | 8               | 7                 |

## Menu bar

### Application

| Entry point                                | Workflow         | Depth             | Checks                                                                                                                                                                       |
| ------------------------------------------ | ---------------- | ----------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Application > Address Book...`            | Address book     | ![Manual][manual] | manual:M07                                                                                                                                                                   |
| `Application > Network Access > *`         | Offline use      | ![Manual][manual] | manual:M01                                                                                                                                                                   |
| `Application > Debugging > *`              | Diagnostics      | ![Manual][manual] | manual:M02                                                                                                                                                                   |
| `Application > Add Account...`             | Account setup    | ![Run][run]       | test_AccountSettingsDialog::addingAnAccountOpensItsAccountSettings, test_AccessibilityAudit::dialogControlsHaveNames                                                         |
| `Application > Account Settings...`        | Account setup    | ![Run][run]       | test_AccountSettingsDialog::accountSettingsEditOnlyTheActiveAccount, test_AccountSettingsDialog::cancellingAccountSettingsKeepsTheAccount                                    |
| `Application > Offline Search Index…`      | Search           | ![Run][run]       | test_AccountSettingsDialog::searchIndexPrivacyIsKeptPerAccount, test_LiveImapSearch::searchesIndexedMailOffline                                                              |
| `Application > Rename Account...`          | Several accounts | ![Logic][logic]   | test_MainWindowShell::sidebarHeaderMenuActsOnItsAccount                                                                                                                      |
| `Application > Remove Account...`          | Several accounts | ![Logic][logic]   | test_MainWindowAccounts::removingAccountDeletesItsSettingsAndPasswords, test_MainWindowShell::sidebarHeaderMenuActsOnItsAccount                                              |
| `Application > Settings...`                | Settings         | ![Run][run]       | test_AccessibilityAudit::dialogControlsHaveNames, test_SettingsDialog::accountOverridesAreSavedAndRemoved                                                                    |
| `Application > Configure Notifications…`   | Notifications    | ![Run][run]       | test_AccessibilityAudit::dialogControlsHaveNames, test_NotificationsDialog::editsPerAccount                                                                                  |
| `Application > Mail Rules…`                | Mail rules       | ![Run][run]       | test_AccessibilityAudit::dialogControlsHaveNames, test_RulesDialog::addRuleGoesThroughEditor                                                                                 |
| `Application > Activity…`                  | Activity log     | ![Run][run]       | test_AccessibilityAudit::dialogControlsHaveNames, test_ActivityDialog::showsEntriesAndActions, test_ActivityDialog::copyDetails, test_ActivityDialog::accountColumnAndFilter |
| `Application > Configure Shortcuts...`     | Settings         | ![Run][run]       | test_AccessibilityAudit::dialogControlsHaveNames, test_SettingsDialog::keymapExportImportAndUndo                                                                             |
| `Application > About Plasma Impresario...` | Help             | ![Run][run]       | test_AccessibilityAudit::dialogControlsHaveNames                                                                                                                             |
| `Application > Exit`                       | Quit and restart | ![Run][run]       | scenario:restart, test_MainWindowShell::sessionEndSavesUnsentMessages, manual:M09                                                                                            |

### View

| Entry point                            | Workflow           | Depth             | Checks                                                                                                                                             |
| -------------------------------------- | ------------------ | ----------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| `View > Show Main Menu Bar`            | Shell layout       | ![Manual][manual] | manual:M06                                                                                                                                         |
| `View > Show Toolbar`                  | Shell layout       | ![Manual][manual] | manual:M06                                                                                                                                         |
| `View > Show Header`                   | Shell layout       | ![Run][run]       | test_MainWindowShell::headerRegionIsOptional                                                                                                       |
| `View > Layout > *`                    | Shell layout       | ![Logic][logic]   | test_LayoutReadability::layoutsStayReadable, test_LiveImapPanels::panelsFollowLiveMessages                                                         |
| `View > Folder Sidebar Position > *`   | Shell layout       | ![Run][run]       | test_MainWindowAccounts::focusFollowsScreenOrder, test_LiveImapPanels::panelsFollowLiveMessages                                                    |
| `View > Navigation Toolbar Position > *` | Shell layout     | ![Run][run]       | test_MainWindowShell::navigationToolbarPlacement, test_MainWindowShell::navigationToolbarSettingAppliesWithoutRestart, test_MainWindowShell::navigationToolbarFullHeight |
| `View > Row Density > *`               | Shell layout       | ![Run][run]       | test_DensityMenu::changesBothViewsWithoutChangingSelection, test_MainWindowDensity::densityReachesBothMailboxViews                                 |
| `View > Message Rows > *`              | Message list       | ![Run][run]       | test_MessageRows::menuDefaultsToTwoLinesAndSavesTheChoice, test_MessageRows::cardsAreTallerTwoLineRowsAndSaveTheStyle                              |
| `View > Embedded Panels > *`           | Embedded panels    | ![Run][run]       | test_EmbeddedPanels::menuControlsEveryPanel, test_AttachmentPanel::menuPersistsPreferences, test_LiveImapPanels::panelsFollowLiveMessages          |
| `View > Dense Processing Layout`       | Triage             | ![Run][run]       | test_MainWindowAccounts::powerUserProcessingOffline                                                                                                |
| `View > Unified Inbox`                 | Several accounts   | ![Run][run]       | test_MainWindowAccounts::unifiedInboxOffline, test_LiveImapAccounts::repliesSendFromTheMessagesAccount                                             |
| `View > Unified Spam`                  | Several accounts   | ![Run][run]       | test_MainWindowAccounts::unifiedSpamIsRestored                                                                                                     |
| `View > Unified Accounts > *`          | Several accounts   | ![Logic][logic]   | test_MainWindowAccounts::unifiedInboxOffline                                                                                                       |
| `View > Filter > *`                    | Search and filters | ![Run][run]       | test_MainWindowAccounts::messageListFiltersOffline, test_LiveImapSearch::clearsSearchAndFiltersInOneStep, test_SavedSearch::narrowsResultsByFacets |
| `View > Group By > *`                  | Message list       | ![Run][run]       | test_MainWindowAccounts::groupingAndRelevanceOffline, test_LiveImapPanels::panelsFollowLiveMessages                                                |
| `View > Use This View for All Folders` | Message list       | ![Run][run]       | test_MainWindowAccounts::folderViewStateOffline                                                                                                    |
| `View > Reset View for This Folder`    | Message list       | ![Run][run]       | test_MainWindowAccounts::folderViewStateOffline                                                                                                    |
| `View > Show Only Subscribed Folders`  | Folder navigation  | ![State][state]   | test_MainWindowShell::unsupportedActionsFollowTheActiveAccount, manual:M10                                                                         |
| `View > New Tab`                       | Tabs               | ![State][state]   | test_MainWindowTabs::tabsAreOffByDefault, manual:M11                                                                                               |
| `View > Close Tab`                     | Tabs               | ![Run][run]       | test_MainWindowTabs::savedTabsComeBackInTheirRegion                                                                                                |
| `View > Next Tab`                      | Tabs               | ![Run][run]       | test_MainWindowTabs::tabsAreOffByDefault, test_MainWindowTabs::vimKeysSwitchTabsFromTheMessageList                                                 |
| `View > Previous Tab`                  | Tabs               | ![Run][run]       | test_MainWindowTabs::vimKeysSwitchTabsFromTheMessageList                                                                                           |

### Mailbox

| Entry point                                  | Workflow           | Depth           | Checks                                                                                                                                                                    |
| -------------------------------------------- | ------------------ | --------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Mailbox > Go to Folder > *`                 | Folder navigation  | ![State][state] | test_MainWindowAccounts::goToFolderActionsWithoutFolders, test_LiveImapCompose::readerExtrasAndNavigation, manual:M12                                                     |
| `Mailbox > Go to Folder...`                  | Folder navigation  | ![Run][run]     | test_MainWindowAccounts::goToFolderActionsWithoutFolders, test_MailboxNavigation::pickerFiltersAndAcceptsFromTheKeyboard, test_LiveImapCompose::readerExtrasAndNavigation |
| `Mailbox > Go to Next Unread Folder`         | Folder navigation  | ![Run][run]     | test_MainWindowAccounts::checkMailAndNextUnreadFolder                                                                                                                     |
| `Mailbox > Check for New Mail`               | New mail           | ![Run][run]     | test_MainWindowAccounts::checkMailAndNextUnreadFolder, test_LiveImapCompose::newMailRulesAndNotifications                                                                 |
| `Mailbox > Find...`                          | Search and filters | ![Run][run]     | test_MainWindowAccounts::findMovesToSearchOrFindsInMessage                                                                                                                |
| `Mailbox > Search Builder...`                | Search and filters | ![Logic][logic] | test_SavedSearch::buildsQueries, test_AccessibilityAudit::dialogControlsHaveNames                                                                                         |
| `Mailbox > Find Saved Files…`                | Saved files        | ![Run][run]     | test_MainWindowAccounts::findSavedFilesOpensTheDialog, test_SavedFilesSearchDialog::opensTheSearchInTheFileManager                                                        |
| `Mailbox > Browse Nextcloud…`                | Nextcloud          | ![Logic][logic] | test_NextcloudDialogs::browsesFoldersWithTheirAccess, manual:M07                                                                                                          |
| `Mailbox > Create Rule from Search…`         | Mail rules         | ![State][state] | test_MainWindowShell::mailAutomationFollowsTheWindow, manual:M13                                                                                                          |
| `Mailbox > Sorting > *`                      | Message list       | ![Run][run]     | test_MainWindowAccounts::groupingAndRelevanceOffline, test_MainWindowAccounts::messageListFiltersOffline, manual:M12                                                      |
| `Mailbox > Previous Unread Message`          | Triage             | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::powerUserProcessingOffline                                                                      |
| `Mailbox > Next Unread Message`              | Triage             | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::powerUserProcessingOffline                                                                      |
| `Mailbox > Previous Message`                 | Triage             | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::powerUserProcessingOffline                                                                      |
| `Mailbox > Next Message`                     | Triage             | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::powerUserProcessingOffline                                                                      |
| `Mailbox > Previous Message in Conversation` | Conversations      | ![Run][run]     | test_LiveImapPanels::panelsFollowLiveMessages                                                                                                                             |
| `Mailbox > Next Message in Conversation`     | Conversations      | ![Run][run]     | test_LiveImapPanels::panelsFollowLiveMessages                                                                                                                             |
| `Mailbox > Expunge`                          | Destructive        | ![Logic][logic] | test_LiveImapOperations::destructiveActions                                                                                                                               |
| `Mailbox > Rename Folder…`                   | Folder management  | ![Run][run]     | test_LiveImapOperations::destructiveActions, test_MainWindowAccounts::destructiveActionsOffline                                                                           |
| `Mailbox > Notify About New Mail`            | Notifications      | ![State][state] | test_MainWindowShell::mailAutomationFollowsTheWindow, manual:M13                                                                                                          |
| `Mailbox > Empty Trash…`                     | Destructive        | ![Run][run]     | test_LiveImapOperations::destructiveActions, test_MainWindowAccounts::destructiveActionsOffline                                                                           |
| `Mailbox > Empty Junk…`                      | Destructive        | ![Run][run]     | test_LiveImapOperations::destructiveActions, test_MainWindowAccounts::destructiveActionsOffline                                                                           |

### Message

| Entry point                                    | Workflow             | Depth           | Checks                                                                                                                                                |
| ---------------------------------------------- | -------------------- | --------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Message > New Message...`                     | Compose and send     | ![Run][run]     | test_LiveImapCompose::composeSendAndRecover, scenario:compose                                                                                         |
| `Message > Edit Draft...`                      | Compose and send     | ![Run][run]     | test_LiveImapCompose::responsesFromTheWindow, manual:M03                                                                                              |
| `Message > Open message in New Window...`      | Reading              | ![Run][run]     | test_MainWindowAccounts::openMessageWindowFromTheMenu, test_LiveImapPanels::panelsFollowLiveMessages, test_LiveImapCompose::readerExtrasAndNavigation |
| `Message > Reply by Guess`                     | Responses            | ![Run][run]     | test_LiveImapCompose::responsesFromTheWindow, test_Composer_responses::testResponseAddresses                                                          |
| `Message > Private Reply`                      | Responses            | ![Run][run]     | test_LiveImapCompose::firstStartToReply, test_LiveImapAccounts::repliesSendFromTheMessagesAccount                                                     |
| `Message > Reply to All`                       | Responses            | ![Run][run]     | test_LiveImapCompose::responsesFromTheWindow, test_Composer_responses::testResponseAddresses                                                          |
| `Message > Reply to All but Me`                | Responses            | ![Run][run]     | test_LiveImapCompose::readingFlowToResponses, test_Composer_responses::testReplyAllButMeExcludesOtherOwnAddresses                                     |
| `Message > Reply to Mailing List`              | Responses            | ![Run][run]     | test_LiveImapCompose::responsesFromTheWindow, test_Composer_responses::testResponseAddresses                                                          |
| `Message > Forward`                            | Responses            | ![Run][run]     | test_LiveImapCompose::readingFlowToResponses                                                                                                          |
| `Message > Resend...`                          | Responses            | ![Run][run]     | test_LiveImapCompose::responsesFromTheWindow                                                                                                          |
| `Message > Undo Move`                          | Destructive          | ![Run][run]     | test_LiveImapOperations::destructiveActions, test_MainWindowAccounts::undoMoveFromTheKeyboard                                                         |
| `Message > Mark as Deleted`                    | Destructive          | ![Run][run]     | test_LiveImapOperations::destructiveActions, test_MainWindowAccounts::destructiveActionsOffline, scenario:delete-undo                                 |
| `Message > Delete Permanently…`                | Destructive          | ![Run][run]     | test_LiveImapOperations::destructiveActions, test_MainWindowAccounts::destructiveActionsOffline                                                       |
| `Message > Move Deleted Messages to Trash`     | Destructive          | ![Run][run]     | test_LiveImapOperations::destructiveActions                                                                                                           |
| `Message > Mark as Read`                       | Triage               | ![Run][run]     | test_LiveImapSearch::showsSavedSearchesAsVirtualFolders                                                                                               |
| `Message > Mark as Unread`                     | Triage               | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::quickActionsOffline, test_ReaderActionBar::requestsActOnTheMessage          |
| `Message > Mark as Read and Go to Next Unread` | Triage               | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::powerUserProcessingOffline                                                  |
| `Message > Mark as Flagged`                    | Triage               | ![Run][run]     | test_LiveImapCompose::firstStartToReply, test_LiveImapPanels::panelsFollowLiveMessages                                                                |
| `Message > Archive`                            | Triage               | ![Run][run]     | test_LiveImapCompose::firstStartToReply, test_MainWindowShell::unsupportedActionsFollowTheActiveAccount                                               |
| `Message > Move To > *`                        | Triage               | ![Run][run]     | test_MainWindowAccounts::quickActionsOffline                                                                                                          |
| `Message > Copy To > *`                        | Triage               | ![State][state] | test_MainWindowShell::unsupportedActionsFollowTheActiveAccount, manual:M12                                                                            |
| `Message > Move to Folder…`                    | Triage               | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::quickActionsOffline                                                         |
| `Message > Copy to Folder…`                    | Triage               | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation, test_MainWindowAccounts::quickActionsOffline                                                         |
| `Message > Add to Calendar…`                   | Mail to productivity | ![Logic][logic] | test_MailToProductivity::eventsAreWrittenAndOldOnesRemoved, test_MainWindowShell::mailToNotesNeedsANotesFolder                                        |
| `Message > Save as Note`                       | Mail to productivity | ![Run][run]     | test_MainWindowShell::mailToNotesNeedsANotesFolder, test_MailToProductivity::notesAreNewFilesInTheFolder                                              |
| `Message > Select All`                         | Selection            | ![Run][run]     | test_MainWindowAccounts::groupingAndRelevanceOffline                                                                                                  |
| `Message > Select Thread`                      | Selection            | ![Run][run]     | test_MainWindowAccounts::messageListFiltersOffline                                                                                                    |
| `Message > Invert Selection`                   | Selection            | ![Run][run]     | test_MainWindowAccounts::messageListFiltersOffline                                                                                                    |
| `Message > Deselect`                           | Selection            | ![Run][run]     | test_MainWindowAccounts::messageListFiltersOffline                                                                                                    |
| `Message > Select Similar > *`                 | Selection            | ![Run][run]     | test_MainWindowAccounts::powerUserProcessingOffline                                                                                                   |
| `Message > Show Related > *`                   | Search and filters   | ![Run][run]     | test_MainWindowAccounts::powerUserProcessingOffline                                                                                                   |

### Help

| Entry point                 | Workflow | Depth       | Checks                                                                                                        |
| --------------------------- | -------- | ----------- | ------------------------------------------------------------------------------------------------------------- |
| `Help > Keyboard Shortcuts` | Help     | ![Run][run] | test_MainWindowAccounts::shortcutOverviewAndSelectionOffline, test_ShortcutOverview::groupsFollowTheAreaOrder |

## Shortcuts outside the menus

These actions are in the shortcut registry, so they can be rebound in
**Configure Shortcuts**, but no menu-bar item shows them. Most act from the
reader, the message list or a standalone message window.

| Entry point                    | Workflow         | Depth           | Checks                                                                                                          |
| ------------------------------ | ---------------- | --------------- | --------------------------------------------------------------------------------------------------------------- |
| `action_focus_mailbox_tree`    | Keyboard focus   | ![Run][run]     | test_MainWindowAccounts::focusCyclesThroughShellRegions, test_MainWindowAccounts::accountsSwitchFromTheKeyboard |
| `action_focus_msg_list`        | Keyboard focus   | ![Run][run]     | test_MainWindowAccounts::focusSkipsHiddenAndCollapsedPanes, test_LiveImapPanels::panelsFollowLiveMessages       |
| `action_focus_message_view`    | Keyboard focus   | ![Run][run]     | test_MainWindowAccounts::accountsSwitchFromTheKeyboard                                                          |
| `action_focus_next_region`     | Keyboard focus   | ![Run][run]     | test_MainWindowAccounts::focusCyclesThroughShellRegions, test_MainWindowAccounts::focusFollowsScreenOrder       |
| `action_focus_previous_region` | Keyboard focus   | ![Run][run]     | test_MainWindowAccounts::focusCyclesThroughShellRegions, test_MainWindowShell::headerRegionIsOptional           |
| `action_focus_quick_search`    | Keyboard focus   | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation                                                                 |
| `action_next_account`          | Several accounts | ![Run][run]     | test_MainWindowAccounts::accountsSwitchFromTheKeyboard                                                          |
| `action_previous_account`      | Several accounts | ![Run][run]     | test_MainWindowAccounts::accountsSwitchFromTheKeyboard                                                          |
| `action_mark_as_junk`          | Junk             | ![Run][run]     | test_LiveImapOperations::destructiveActions, test_LiveImapPanels::panelsFollowLiveMessages                      |
| `action_mark_as_notjunk`       | Junk             | ![Run][run]     | test_LiveImapOperations::destructiveActions                                                                     |
| `action_tag_*`                 | Tags             | ![State][state] | test_MainWindowShell::unsupportedActionsFollowTheActiveAccount, manual:M05                                      |
| `action_zoom_*`                | Reading          | ![State][state] | test_MainWindowAccounts::shortcutOverviewAndSelectionOffline, manual:M04                                        |
| `action_save_message_as`       | Reading          | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation                                                                 |
| `action_view_message_source`   | Reading          | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation                                                                 |
| `action_view_message_headers`  | Reading          | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation                                                                 |
| `action_messagewindow_close`   | Reading          | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation                                                                 |
| `action_oneattime_go_back`     | Reading          | ![Run][run]     | test_LiveImapCompose::readerExtrasAndNavigation                                                                 |

## Command line

`UiUtils::CommandLine` defines the options and decides what each launch asks
for; `test_CommandLine` covers every option, and two ctest entries run the
application binary with `--version` and with an argument it refuses. When a
window of the same profile is already running, each request goes to it over
the `net.flaska.trojita` D-Bus interface, whose methods are tested below.

| Entry point                 | Workflow           | Depth           | Checks                                                                                                                                              |
| --------------------------- | ------------------ | --------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| `--version`                 | Help               | ![Run][run]     | ctest:test_CommandLineVersion, test_CommandLine::version                                                                                            |
| `--mainwindow`              | Start              | ![Logic][logic] | test_CommandLine::windowsOnly, test_MainWindowShell::requestsBringTheirWindowForward, manual:M08                                                    |
| `--profile`                 | Several profiles   | ![Logic][logic] | test_CommandLine::profile, test_BackgroundRunning::commandLineCarriesTheProfile, manual:M08                                                         |
| `--compose`                 | Compose and send   | ![Logic][logic] | test_CommandLine::windowsOnly, test_MainWindowShell::requestsBringTheirWindowForward, manual:M08                                                    |
| `--attach`                  | Attachments        | ![Logic][logic] | test_CommandLine::attachmentsAreAbsolute, test_LiveImapCompose::filesFromOtherApplications, manual:M08                                              |
| `--message-id`              | Search             | ![Logic][logic] | test_CommandLine::messageIds, test_LiveImapSearch::opensMessagesByMessageId, manual:M08                                                             |
| `--nextcloud-share`         | Nextcloud          | ![Logic][logic] | test_CommandLine::nextcloudShare, test_MainWindowShell::handedOverShareLinksAreReviewedBeforeTheDraft, manual:M08                                   |
| `--addressbook`             | Address book       | ![Logic][logic] | test_CommandLine::windowsOnly, manual:M07, manual:M08                                                                                               |
| `--log-to-disk`             | Diagnostics        | ![Logic][logic] | test_CommandLine::startupSwitches, manual:M02, manual:M08                                                                                           |
| `--background`              | Background running | ![Logic][logic] | test_CommandLine::background, test_MainWindowShell::closingHidesWhenRunningInBackground, test_BackgroundRunning::autostartEntryContents, manual:M08 |
| `--reset-appearance`        | Appearance         | ![Logic][logic] | test_CommandLine::startupSwitches, test_Theme::resetKeepsFolderRules, manual:M08                                                                    |
| `--no-workspace-appearance` | Appearance         | ![Logic][logic] | test_CommandLine::startupSwitches, test_Theme::workspaceAppearance, manual:M08                                                                      |

Positional `mailto:` and `mid:` URLs are listed under
[other surfaces](#other-surfaces).

## D-Bus

| Entry point                                                           | Workflow          | Depth             | Checks                                                                                |
| --------------------------------------------------------------------- | ----------------- | ----------------- | ------------------------------------------------------------------------------------- |
| `net.flaska.trojita.setActivationToken`                               | Window activation | ![Run][run]       | test_MainWindowShell::requestsBringTheirWindowForward                                 |
| `net.flaska.trojita.showMainWindow`                                   | Window activation | ![Run][run]       | test_MainWindowShell::requestsBringTheirWindowForward                                 |
| `net.flaska.trojita.showAddressbookWindow`                            | Address book      | ![Manual][manual] | manual:M07                                                                            |
| `net.flaska.trojita.composeMail`                                      | Compose and send  | ![Run][run]       | test_MainWindowShell::requestsBringTheirWindowForward                                 |
| `net.flaska.trojita.composeMailWithFiles`                             | Attachments       | ![Run][run]       | test_LiveImapCompose::filesFromOtherApplications, test_LiveImapCompose::remoteFiles   |
| `net.flaska.trojita.openMessage`                                      | Search            | ![Logic][logic]   | test_LiveImapSearch::opensMessagesByMessageId                                         |
| `net.flaska.trojita.openNextcloudShare`                               | Nextcloud         | ![Run][run]       | test_MainWindowShell::handedOverShareLinksAreReviewedBeforeTheDraft                   |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.Version`        | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::directCalls, test_MailStatusBridge::peerToPeer                 |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.Sharing`        | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::directCalls, test_MailStatus::sharingNames                     |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.Accounts`       | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::directCalls, test_MailStatusClient::filtersAndMessages         |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.UnreadMessages` | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::directCalls, test_MailStatusClient::filtersAndMessages         |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.OpenMessage`    | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::directCalls, test_MailStatusClient::actions                    |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.Compose`        | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::directCalls, test_MailStatusClient::actions                    |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.ShowAccount`    | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::directCalls, test_MailStatusClient::actions                    |
| `io.github.mikepadiernos.PlasmaImpresario.MailStatus1.Changed`        | Plasma widgets    | ![Logic][logic]   | test_MailStatusBridge::changesCoalesced, test_MailStatusClient::followsTheApplication |
| `org.kde.krunner1.Actions`                                            | Plasma search     | ![Logic][logic]   | test_KRunnerBridge::signatures, test_KRunnerBridge::peerToPeer                        |
| `org.kde.krunner1.Match`                                              | Plasma search     | ![Logic][logic]   | test_KRunnerBridge::directCalls, test_KRunnerBridge::peerToPeer                       |
| `org.kde.krunner1.SetActivationToken`                                 | Plasma search     | ![Logic][logic]   | test_KRunnerBridge::directCalls                                                       |
| `org.kde.krunner1.Run`                                                | Plasma search     | ![Logic][logic]   | test_KRunnerBridge::directCalls, test_KRunnerBridge::peerToPeer                       |
| `org.kde.krunner1.Teardown`                                           | Plasma search     | ![Logic][logic]   | test_KRunnerBridge::directCalls                                                       |

The `MailStatus1` and `krunner1` rows are ![Logic][logic]: the tests call the
bridges over a private peer-to-peer bus with stand-in handlers, not the
handlers the main window installs. Plasma's own KRunner and widget hosts are
part of the [M14 session verification](../TODO.md#m14-real-plasma-session-verification).

## Other surfaces

These are not enumerated by the test, because they are created on demand or
live outside the main window, but the checks they name are still verified to
exist.

| Entry point                          | Workflow              | Depth             | Checks                                                                                                                              |
| ------------------------------------ | --------------------- | ----------------- | ----------------------------------------------------------------------------------------------------------------------------------- |
| `First start`                        | Account setup         | ![Run][run]       | test_LiveImapCompose::firstStartToReply, scenario:setup                                                                             |
| `mailto: URL`                        | Compose and send      | ![Logic][logic]   | test_CommandLine::mailtoComposes, test_Composer_responses::testRFC6068Mailto, test_MainWindowShell::requestsBringTheirWindowForward |
| `mid: URL`                           | Search                | ![Logic][logic]   | test_CommandLine::messageIds, test_MessageId::parses, test_LiveImapSearch::opensMessagesByMessageId                                 |
| `Main toolbar`                       | Triage                | ![Run][run]       | test_MainWindowShell::capabilityGateHidesOnlyUnsupportedActions, scenario:reading                                                   |
| `Reader action bar`                  | Reading and responses | ![Run][run]       | test_ReaderActionBar::requestsActOnTheMessage, scenario:delete-undo                                                                 |
| `Single-key triage and Vim keys`     | Triage                | ![Run][run]       | test_VimMode::singleKeysRunCommands, test_MainWindowTabs::vimKeysSwitchTabsFromTheMessageList                                       |
| `Message list selection keys`        | Selection             | ![Run][run]       | test_MsgListViewSelection::shiftExtendsFromStableAnchor, test_MsgListViewSelection::ctrlMovesAndToggles                             |
| `Sidebar account menu`               | Several accounts      | ![Run][run]       | test_MainWindowShell::sidebarHeaderMenuActsOnItsAccount, test_MainWindowAccounts::oauthAccountsOfferSignIn                          |
| `Saved search folders`               | Saved searches        | ![Run][run]       | test_MainWindowAccounts::savedSearchesCanBeManaged, test_LiveImapSearch::showsSavedSearchesAsVirtualFolders                         |
| `Quick search field and its menu`    | Search and filters    | ![Run][run]       | scenario:search, test_LiveImapSearch::searchesWithQuerySyntax, test_SavedSearch::choosesWhereToSearch                               |
| `Search results panel`               | Search and filters    | ![Run][run]       | test_EmbeddedPanels::searchResultsAreListedAndSorted, test_LiveImapSearch::listsResultsInTheSearchResultsPanel                      |
| `Related messages panel menu`        | Embedded panels       | ![Run][run]       | test_LiveImapPanels::panelsFollowLiveMessages                                                                                       |
| `Attachments panel`                  | Attachments           | ![Run][run]       | test_AttachmentPanel::listsAttachmentsAndFollowsLateParts, scenario:reading                                                         |
| `Drag and drop onto the folder tree` | Triage                | ![Manual][manual] | manual:M14                                                                                                                          |
| `Drop onto the composer`             | Attachments           | ![Logic][logic]   | test_Composer_Submission::testBurlSubmissionAttachedWholeMessage, manual:M14                                                        |
| `Tray icon`                          | Desktop integration   | ![Run][run]       | scenario:tray, test_DesktopIntegration::trayToolTip                                                                                 |
| `Desktop notifications`              | New mail              | ![Run][run]       | scenario:notifications, test_LiveImapCompose::newMailRulesAndNotifications                                                          |
| `Task manager badge`                 | Desktop integration   | ![Run][run]       | test_MainWindowShell::taskManagerShowsTheUnreadCount, test_DesktopFeedback::badgeSendsOnlyChanges                                   |
| `Session end`                        | Desktop integration   | ![Logic][logic]   | test_MainWindowShell::sessionEndSavesUnsentMessages                                                                                 |

## Manual checks

Each check runs against the disposable Dovecot server of
`tools/dev-container/live-imap-accounts.sh` unless it says otherwise. Start the
application with a separate profile, `plasma-impresario --profile manual`, so
that the checks do not touch real accounts.

### M01

**Network access.** Choose **Application > Network Access > Offline**. The
status bar shows the account as offline and no connection is opened when a
folder is clicked. Choose **Expensive Connection**: folders open, but message
bodies are fetched only when opened. Choose **Free Access**: the account
reconnects and new mail is fetched.

### M02

**Diagnostics.** Open each item of **Application > Debugging**; each opens its
window without changing mail. Turn on **Log into…**, open a folder, and check
that the named file grows. Start with `--log-to-disk` and check that logging is
on from startup.

### M03

**Draft attachments.** Attach a file to a new message, save it as a draft,
then use **Edit Draft…** and check that its text and attachments come back.
`test_LiveImapCompose::responsesFromTheWindow` covers the rest of
**Edit Draft…** without an attachment.

### M04

**Zoom.** With a message open, the zoom shortcuts change and reset the text
size of the message, and the size is kept for the next message.

### M05

**Tags.** On a server that allows custom keywords, press <kbd>1</kbd> to
<kbd>9</kbd> on a message and check that the matching keyword is added on the
server and shown in the list.

### M06

**Menu bar and toolbar.** Hide the menu bar with
**View > Show Main Menu Bar** and bring it back with its shortcut. Hide and show
the toolbar. Restart and check that both choices are kept.

### M07

**Address book and Nextcloud browsing.** With an address-book plugin
installed, **Application > Address Book…** and `--addressbook` open the address
book; without one, the item explains why it is unavailable. With the server of
`tools/dev-container/live-nextcloud.sh`, **Mailbox > Browse Nextcloud…** lists
the user's folders with their permissions.

### M08

**Command line.** With no window running, start with each option in
[Command line](../FEATURES.md#command-line) and check the documented effect. Then
repeat the `--compose`, `--attach`, `--message-id` and `--nextcloud-share`
cases with a window of the same profile running, and check that the running
window handles them and comes to the front. `--version` prints the version and
exits; `--reset-appearance` restores Plasma's theme defaults before the window
opens.

### M09

**Quit.** With an unsent message in the composer, choose
**Application > Exit**. The unsent message is kept as a draft or in the
outbox and is offered on the next start.

### M10

**Subscribed folders.** Unsubscribe a folder on the server, turn on
**View > Show Only Subscribed Folders**, and check that the folder disappears
from the tree and the go-to-folder picker. Turn it off and check that it
returns.

### M11

**Tabs.** Turn on tabs in the settings. **View > New Tab** opens a tab for the
current folder, and the new tab keeps its own folder and selection.

### M12

**Folder items, Copy To and sorting.** Check each item of
**Mailbox > Go to Folder** other than **Inbox**, each folder of the
**Message > Copy To** submenu, and each column of **Mailbox > Sorting** in a
folder with threaded messages. Each acts on the current message or folder and
keeps the selection where the menu says.

### M13

**Rules and notifications from a folder or a search.** Run a search, choose
**Mailbox > Create Rule from Search…**, and check that the rule editor opens
with the search as its condition. Turn on **Notify About New Mail** for a
folder other than INBOX, deliver a message into it, and check that a
notification is sent.

### M14

**Drag and drop.** Drag a message from the list onto another folder in the
tree: without a modifier a menu asks whether to move or copy, <kbd>Shift</kbd>
moves and <kbd>Ctrl</kbd> copies. Dragging onto a folder of another account is
refused. Drag a file from
Dolphin and a message from the list onto an open composer: both are attached.

## Gaps

Entry points without a ![Run][run] check, in the order they are planned to be
closed in
[#143](https://github.com/mikepadiernos/plasma-impresario/issues/143):

1. **Drag and drop:** dropping a message on the composer is tested through
   the composer's model, but no test drags onto the folder tree or drops a
   file from another application.
2. **Folder items and Copy To:** of **Mailbox > Go to Folder**, only **Inbox**
   is run against live mail; the other items and the **Message > Copy To**
   submenu are checked for their state only.
3. **Tags, network access, debugging, menu bar and toolbar toggles,
   subscribed folders and tabs:** manual checks only.

[badge-issue]: https://img.shields.io/badge/%23144-Completed-2da44e
[badge-session]: https://img.shields.io/badge/Plasma_session-M14-6e7781
[badge-test]: https://img.shields.io/badge/Checked_by-test__WorkflowInventory-1d99f3
[logic]: https://img.shields.io/badge/Logic-0969da
[manual]: https://img.shields.io/badge/Manual-6e7781
[run]: https://img.shields.io/badge/Run-1a7f37
[state]: https://img.shields.io/badge/State-bc4c00
