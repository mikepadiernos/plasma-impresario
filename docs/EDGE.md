# Mail workflow edge cases

**[Documentation](README.md)** · **[Roadmap](ROADMAP.md)** ·
**[Pending tasks](TODO.md)** · **[Bugs](BUGS.md)** ·
**[Caveats](CAVEATS.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page is the source of truth for boundary and failure scenarios that still
need validation, and for the test that covers each one. Coverage is as of
2026-11-28. Record a reproduced and confirmed defect in [bugs](BUGS.md) and a
known limitation in [caveats](CAVEATS.md); keep unconfirmed scenarios here.
Sections follow the areas of [caveats](CAVEATS.md#current-limitations), and
each one links the caveat it belongs to.

Legend: ![Verified][verified] against a synthetic live server ·
![Offscreen tests][offscreen] covered only by offscreen tests ·
![Limitation][limitation] known limitation, see [caveats](CAVEATS.md) ·
![Not validated][not-validated] no automated or live check yet ·
![Not covered][not-covered] no automated test covers the described behavior

> [!NOTE]
>
> No scenario below has been checked in a real Plasma session. Live checks use
> the synthetic Dovecot servers described in the
> [M02 handoff](TODO.md#m02-shell-and-account-foundation); real-session checks
> are planned in [M14](ROADMAP.md#m14-real-plasma-session-verification).

```mermaid
flowchart TD
    A[Scenario noticed] --> B{Reproduced?}
    B -- No --> C[Keep it here as Not validated]
    B -- Yes, a defect --> D[Report it in BUGS.md]
    B -- Yes, by design --> E[Record it in CAVEATS.md]
    C --> F[Add an offscreen or live test]
    F --> G[Name the test in the Coverage column]
```

## Contents

- [Accounts and sign-in](#accounts-and-sign-in)
  - [Multiple accounts](#multiple-accounts)
  - [OAuth sign-in](#oauth-sign-in)
  - [Server settings discovery](#server-settings-discovery)
  - [Provider setup and Gmail](#provider-setup-and-gmail)
  - [POP3 accounts](#pop3-accounts)
  - [JMAP accounts](#jmap-accounts)
  - [Microsoft accounts and Exchange](#microsoft-accounts-and-exchange)
  - [System sleep and account notifications](#system-sleep-and-account-notifications)
- [Reading messages](#reading-messages)
  - [Message content and attachments](#message-content-and-attachments)
  - [Reading privacy](#reading-privacy)
  - [Loading on demand](#loading-on-demand)
  - [Reader actions](#reader-actions)
  - [Message security](#message-security)
  - [Conversations](#conversations)
  - [Related messages and message details panels](#related-messages-and-message-details-panels)
- [Folders, search and rules](#folders-search-and-rules)
  - [Mailboxes and synchronization](#mailboxes-and-synchronization)
  - [Background header loading](#background-header-loading)
  - [Mail operations](#mail-operations)
  - [Search](#search)
  - [Rules, notifications and activity](#rules-notifications-and-activity)
- [Composing, sending and files](#composing-sending-and-files)
  - [Sending](#sending)
  - [Files handed over by file managers](#files-handed-over-by-file-managers)
  - [Files fetched from other computers](#files-fetched-from-other-computers)
  - [Saved files in the file manager](#saved-files-in-the-file-manager)
  - [Saving unsent messages at session end](#saving-unsent-messages-at-session-end)
  - [Portal file chooser](#portal-file-chooser)
- [Plasma and desktop services](#plasma-and-desktop-services)
  - [Desktop integration](#desktop-integration)
  - [Window activation for requests](#window-activation-for-requests)
  - [Unread count on the task manager](#unread-count-on-the-task-manager)
  - [Plasma Search mail](#plasma-search-mail)
  - [Plasma widgets](#plasma-widgets)
  - [Contacts from the address book](#contacts-from-the-address-book)
  - [My Day calendars and follow-up mail](#my-day-calendars-and-follow-up-mail)
  - [Messages to calendar and notes](#messages-to-calendar-and-notes)
  - [Nextcloud files and share links](#nextcloud-files-and-share-links)
- [Interface, settings and appearance](#interface-settings-and-appearance)
  - [Interface and embedded panels](#interface-and-embedded-panels)
  - [Accessibility and theming](#accessibility-and-theming)
  - [Settings, tabs and keyboard](#settings-tabs-and-keyboard)
- [Privacy and data safety](#privacy-and-data-safety)
  - [Local data and opened attachments](#local-data-and-opened-attachments)
  - [Junk and attachment safety](#junk-and-attachment-safety)
  - [External services and outbound calls](#external-services-and-outbound-calls)
- [Validation checklist](#validation-checklist)

## Accounts and sign-in

### Multiple accounts

Caveat: [Multiple accounts](CAVEATS.md#multiple-accounts).

| Scenario                                                                                                  | Coverage                                                                                                                                                                                                    |
| --------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Two accounts on the same server and user                                                                  | ![Not validated][not-validated]                                                                                                                                                                             |
| Two accounts on a server with an untrusted certificate                                                    | ![Offscreen tests][offscreen] `test_TrustedCertificates`: a key accepted for the host is trusted for the whole profile                                                                                      |
| A shared server presents a different key                                                                  | ![Offscreen tests][offscreen] `test_TrustedCertificates`: the user is asked again                                                                                                                           |
| Removing the active account                                                                               | ![Not validated][not-validated] Offscreen tests remove an inactive account                                                                                                                                  |
| Removing an account deletes its offline cache                                                             | ![Offscreen tests][offscreen] `test_AccountCache` and `test_MainWindowAccounts`                                                                                                                             |
| Removing the migrated first account, whose cache shares the cache root                                    | ![Offscreen tests][offscreen] `test_AccountCache`: drafts and other accounts' caches are kept                                                                                                               |
| A background account with a rejected password                                                             | ![Verified][verified] `test_LiveImapAccounts`                                                                                                                                                               |
| A background account fails repeatedly before reconnecting                                                 | ![Offscreen tests][offscreen] `test_AccountStatus`: one notification until it connects again                                                                                                                |
| The background-account notification in a Plasma session                                                   | ![Not validated][not-validated] [#315](https://github.com/mikepadiernos/plasma-impresario/issues/315) in M14                                                                                                |
| Switching accounts during synchronization                                                                 | ![Not validated][not-validated]                                                                                                                                                                             |
| Saved searches and folder counts after switching                                                          | ![Verified][verified] `test_LiveImapAccounts`                                                                                                                                                               |
| Mailbox and message selection after switching                                                             | ![Verified][verified] `test_LiveImapAccounts`                                                                                                                                                               |
| Folder expansion after switching                                                                          | ![Offscreen tests][offscreen] `test_MainWindowAccounts`                                                                                                                                                     |
| Sender identities after switching                                                                         | ![Offscreen tests][offscreen] `test_MainWindowAccounts`                                                                                                                                                     |
| An account without identities opens a composer                                                            | ![Not validated][not-validated]                                                                                                                                                                             |
| An account set to **No identity** replies to a message                                                    | ![Offscreen tests][offscreen] `test_Composer_responses`; **Reply to All but Me** leaves out the login address, fixed in [#376](BUGS.md#bug-reply-to-all-but-me-keeps-the-users-address-without-an-identity) |
| Switching accounts with a composer open                                                                   | ![Offscreen tests][offscreen] `test_MainWindowAccounts`: sends with the composer's own account ([#262](CAVEATS.md#multiple-accounts))                                                                       |
| Removing the composer's account before sending                                                            | ![Offscreen tests][offscreen] `test_MainWindowAccounts`: sending is refused and the composer stays open                                                                                                     |
| Replying in the Unified Inbox to a background account's message                                           | ![Verified][verified] `test_LiveImapAccounts`: the reader names the account, and the reply is sent from it and its identity and marks the message answered                                                  |
| Switching a reply to another account before sending                                                       | ![Verified][verified] `test_LiveImapAccounts`: sent from the other account's identity; the original is still marked answered on its own account                                                             |
| Choosing an account without an outgoing server in the composer                                            | ![Offscreen tests][offscreen] `test_MainWindowAccounts`: a warning, and sending is refused with the reason                                                                                                  |
| Typing an identity of another account into **From**                                                       | ![Offscreen tests][offscreen] `test_MainWindowAccounts`: the composer warns which account it belongs to                                                                                                     |
| A failed send, then reopening its draft from another active account                                       | ![Offscreen tests][offscreen] `test_MainWindowAccounts`: the composer stays open and the draft reopens with its own account                                                                                 |
| Reopening a draft whose account was removed                                                               | ![Offscreen tests][offscreen] `test_MainWindowAccounts`: it opens with the active account and says so                                                                                                       |
| Renaming or removing an account while a composer is open                                                  | ![Offscreen tests][offscreen] `test_MainWindowAccounts`: the composer's account list follows, and it warns at once when its own account is removed                                                          |
| One account: the sidebar shows no account headers                                                         | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                                                        |
| Collapsing an account's folders, then switching accounts                                                  | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                                                        |
| Removing an account while its sidebar header has focus                                                    | ![Not validated][not-validated]                                                                                                                                                                             |
| Renaming an account while its sidebar header is shown                                                     | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                                                        |
| An account named with an ampersand, such as R&D, in its sidebar header                                    | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                                                        |
| Sidebar section headers with and without an icon, collapsed and expanded, left to right and right to left | ![Offscreen tests][offscreen] `test_SectionHeader`, `test_MainWindowShell`                                                                                                                                  |
| Settings, rename and remove from an account header's menu                                                 | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                                                        |
| A POP3 account hides folder, move, junk and tag actions                                                   | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                                                        |
| An action hidden for another reason stays hidden after switching                                          | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                                                        |

### OAuth sign-in

Caveat: [OAuth sign-in](CAVEATS.md#oauth-sign-in).

| Scenario                                                       | Coverage                                                                                                                                                             |
| -------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Consent denied, cancelled or timed out in the browser          | ![Offscreen tests][offscreen] `test_OAuth`                                                                                                                           |
| No browser available to open the sign-in page                  | ![Offscreen tests][offscreen] `test_OAuth`                                                                                                                           |
| A refresh token rotated or rejected by the provider            | ![Offscreen tests][offscreen] `test_OAuth`                                                                                                                           |
| No secure credential store                                     | ![Offscreen tests][offscreen] `test_OAuth`                                                                                                                           |
| Two OAuth accounts at the same provider                        | ![Offscreen tests][offscreen] `test_OAuth`                                                                                                                           |
| SMTP rejects the first access token                            | ![Offscreen tests][offscreen] `test_OAuth`                                                                                                                           |
| A server that does not offer the OAuth mechanism to SMTP       | ![Offscreen tests][offscreen] `test_OAuth`                                                                                                                           |
| Signing out or removing the account                            | ![Offscreen tests][offscreen] `test_OAuth` revokes at the provider, reports an unreachable endpoint and always deletes the local grant                               |
| Signing out twice before the stored grant is read              | ![Offscreen tests][offscreen] `test_OAuth`: revoked once ([review](quality/static-analysis.md#fixes))                                                                |
| Signing in again while a cancelled sign-in reads its secret    | ![Offscreen tests][offscreen] `test_OAuth`: the cancelled sign-in exchanges no code ([review](quality/static-analysis.md#fixes))                                     |
| A provider without a revocation endpoint (Microsoft)           | ![Offscreen tests][offscreen] `test_OAuth`; ![Limitation][limitation] points to the provider's access page ([#362](CAVEATS.md#oauth-sign-in))                        |
| Removing an account that shares its grant with another account | ![Limitation][limitation] Removal keeps the grant, but signing out in Account Settings revokes it ([#362](CAVEATS.md#oauth-sign-in)); ![Not covered][not-covered]    |
| A client secret saved in the settings by an earlier build      | ![Offscreen tests][offscreen] `test_OAuth` moves it into the grant; ![Offscreen tests][offscreen] `test_AccountSettingsDialog` keeps new secrets out of the settings |
| Signing in again after the grant is missing or revoked         | ![Offscreen tests][offscreen] `test_MainWindowAccounts` offers Sign In in the status bar and the account menu                                                        |
| Cancelling Account Settings after signing in                   | ![Limitation][limitation] The new grant is revoked; a replaced grant is lost ([#362](CAVEATS.md#oauth-sign-in)); ![Not covered][not-covered]                         |
| A grant revoked at the provider while the app is open          | ![Not validated][not-validated]                                                                                                                                      |
| Signing in against a real Google or Microsoft account          | ![Not validated][not-validated]                                                                                                                                      |

### Server settings discovery

Add Account lookups. Caveat: [Server settings
discovery](CAVEATS.md#server-settings-discovery).

| Scenario                                                                                                                                               | Coverage                                                                           |
| ------------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------- |
| Built-in providers without network access, then autoconfig, ISPDB, SRV, MX and guessed host names in order, each falling through when it finds nothing | ![Offscreen tests][offscreen] `test_ServerDiscovery`                               |
| Autoconfig documents with servers without encryption, OAuth-only servers, user-name patterns, help links and other XML documents                       | ![Offscreen tests][offscreen] `test_ServerDiscovery`                               |
| Addresses with surrounding spaces, upper case, a trailing dot, international domains (IDNA) and invalid forms                                          | ![Offscreen tests][offscreen] `test_ServerDiscovery`                               |
| SRV records declaring a service unavailable, unsigned SRV or MX servers outside the mail domain, and MX hosts of known providers                       | ![Offscreen tests][offscreen] `test_ServerDiscovery`                               |
| Stop, a new lookup while one runs, and answers from the earlier lookup ignored                                                                         | ![Offscreen tests][offscreen] `test_ServerDiscovery`, `test_AddAccountDialog`      |
| Nothing found, confirmation of unverified servers, OAuth required or optional, and editing the address after a lookup                                  | ![Offscreen tests][offscreen] `test_AddAccountDialog`                              |
| Saving the found settings and an identity when adding an account from the window                                                                       | ![Offscreen tests][offscreen] `test_ServerDiscovery`, `test_AccountSettingsDialog` |
| Real providers, DNSSEC-validating resolvers, `co.uk`-style MX domains and servers with certificate errors                                              | ![Not validated][not-validated] ([caveat](CAVEATS.md#server-settings-discovery))   |

### Provider setup and Gmail

Caveat: [Provider setup and Gmail](CAVEATS.md#provider-setup-and-gmail).

| Scenario                                                                                                                                             | Coverage                                                                                                                                                        |
| ---------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Gmail **Archive** with **Archive Folder Name** empty moving to **All Mail**, a stored name winning, and no `\All` folder                             | ![Offscreen tests][offscreen] `test_SpecialFolder`; not tried on real Gmail ([caveat](CAVEATS.md#provider-setup-and-gmail))                                     |
| Sending through `smtp.gmail.com` or `smtp.googlemail.com` skipping the **Sent Mail** upload, with the stored choice kept for other servers           | ![Offscreen tests][offscreen] `test_ServerDiscovery`, `test_AccountSettingsDialog` ([caveat](CAVEATS.md#provider-setup-and-gmail))                              |
| Gmail labels: none, system labels such as `\Inbox`, quoted, literal and modified UTF-7 names, either item order, and no request without `X-GM-EXT-1` | ![Offscreen tests][offscreen] `test_Imap_Parser_parse`, `test_Imap_CopyAndFlagOperations`, `test_TagListWidget` ([caveat](CAVEATS.md#provider-setup-and-gmail)) |
| Gmail, Outlook.com, Microsoft 365, Yahoo, iCloud, AOL, GMX, WEB.DE and Posteo signing in with a real account, by password, app password or OAuth     | ![Not validated][not-validated] ([caveat](CAVEATS.md#provider-setup-and-gmail))                                                                                 |

### POP3 accounts

Caveat: [POP3 accounts](CAVEATS.md#pop3-accounts).

| Scenario                                                              | Coverage                                                                                                                |
| --------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| A server without UIDL                                                 | ![Offscreen tests][offscreen] `test_Pop3Fetch`: messages are known by a digest of their headers                         |
| A server without UIDL or TOP                                          | ![Offscreen tests][offscreen] `test_Pop3Fetch`: the check fails instead of downloading everything again                 |
| The connection drops in the middle of a download                      | ![Offscreen tests][offscreen] `test_Pop3Fetch`: stored messages are kept, nothing is removed and the next check resumes |
| STLS chosen but not offered                                           | ![Offscreen tests][offscreen] `test_Pop3Fetch`: no password is sent                                                     |
| A mailbox locked by another client                                    | ![Offscreen tests][offscreen] `test_Pop3Fetch`                                                                          |
| A self-signed certificate                                             | ![Verified][verified] `test_LivePop3`: refused, then accepted once trusted                                              |
| Checking twice in a row                                               | ![Verified][verified] `test_LivePop3`: nothing is downloaded the second time                                            |
| Removing mail once downloaded                                         | ![Verified][verified] `test_LivePop3`: the server's maildir is empty afterwards                                         |
| A wrong password                                                      | ![Verified][verified] `test_LivePop3`; ![Offscreen tests][offscreen] `test_Pop3Fetch`                                   |
| Removing a POP3 account                                               | ![Not validated][not-validated] Its local mail is deleted with it                                                       |
| A message removed from the server, then sent again with the same UIDL | ![Offscreen tests][offscreen] `test_Pop3Fetch`: it is downloaded again                                                  |
| Real providers' POP3 servers                                          | ![Not validated][not-validated]                                                                                         |

### JMAP accounts

Caveat: [JMAP accounts](CAVEATS.md#jmap-accounts).

| Scenario                                                  | Coverage                                                                                                                                                      |
| --------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| First synchronization, then a second one without changes  | ![Verified][verified] `test_LiveJmap`: special folders map by role and nothing is downloaded the second time                                                  |
| Flags, a new folder, a copy and a folder rename made here | ![Verified][verified] `test_LiveJmap`: the server shows the keywords, both mailboxes and the new name                                                         |
| Mail delivered between two synchronizations               | ![Verified][verified] `test_LiveJmap`: only the new message is downloaded                                                                                     |
| Sending through JMAP to another account                   | ![Verified][verified] `test_LiveJmap`: the recipient receives it and Sent keeps the copy; ![Offscreen tests][offscreen] `test_JmapSubmission` covers refusals |
| Moving to Trash, then removing it there                   | ![Verified][verified] `test_LiveJmap`: moved, then destroyed on the server                                                                                    |
| A wrong password                                          | ![Verified][verified] `test_LiveJmap`; ![Offscreen tests][offscreen] `test_AccountSettingsDialog`                                                             |
| A server whose `Email/changes` cannot answer              | ![Offscreen tests][offscreen] `test_JmapSync`: everything is compared again                                                                                   |
| A changed folder or message refused by the server         | ![Offscreen tests][offscreen] `test_JmapSync`: reported as a warning and tried again next time                                                                |
| No sending identity for the sender's address              | ![Limitation][limitation] Sending is refused with a message naming the address ([#488](CAVEATS.md#jmap-accounts)); ![Not covered][not-covered]                |
| A change made while a synchronization runs                | ![Limitation][limitation] It goes up with the next synchronization ([#488](CAVEATS.md#jmap-accounts)); ![Not covered][not-covered]                            |
| A local folder made before the first synchronization      | ![Limitation][limitation] It stays local; moving into it removes the message from the server ([#488](CAVEATS.md#jmap-accounts)); ![Not covered][not-covered]  |
| Hosted JMAP providers such as Fastmail                    | ![Not validated][not-validated]                                                                                                                               |

### Microsoft accounts and Exchange

Planned in [M15](ROADMAP.md#m15-microsoft-accounts-and-exchange), which is
blocked ([handoff](TODO.md#m15-microsoft-milestone)); see the [Microsoft
guide](integrations/microsoft.md). There is no caveat yet, so every scenario is
![Not validated][not-validated].

| Scenario                                                                            | Coverage                        |
| ----------------------------------------------------------------------------------- | ------------------------------- |
| A tenant that requires admin consent or blocks sign-in through Conditional Access   | ![Not validated][not-validated] |
| IMAP or SMTP AUTH turned off for the mailbox or tenant                              | ![Not validated][not-validated] |
| Graph throttling with `Retry-After`, and a delta token the server no longer accepts | ![Not validated][not-validated] |
| The same message changed through IMAP and Graph at once                             | ![Not validated][not-validated] |
| An Autodiscover redirect to a host outside the mail domain                          | ![Not validated][not-validated] |
| A hybrid mailbox moved between Exchange Server and Exchange Online                  | ![Not validated][not-validated] |
| A shared mailbox without Send As or Send on Behalf permission                       | ![Not validated][not-validated] |
| Protected (`.rpmsg`) messages, archive mailboxes and public folders                 | ![Not validated][not-validated] |
| An event in a Windows time zone with no single IANA match                           | ![Not validated][not-validated] |
| The same calendar reached through Akonadi and Graph                                 | ![Not validated][not-validated] |

### System sleep and account notifications

Caveat: [System sleep and account
notifications](CAVEATS.md#system-sleep-and-account-notifications).

| Scenario                                                                                                                                                                                                  | Coverage                                                                                                                                        |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------- |
| **Sleep and wake:** Sleep and wake with the network policy kept; sleeping while set to **Offline** staying offline on wake; a repeated sleep or wake signal; a policy change during sleep applied on wake | ![Offscreen tests][offscreen] `test_Imap_Offline`, `test_SleepMonitor` over a peer-to-peer D-Bus connection                                     |
| **Sleep and wake:** Every account, including one added during sleep, following the sleep state                                                                                                            | ![Offscreen tests][offscreen] `test_MainWindowAccounts`                                                                                         |
| **Sleep and wake:** Sleep closing a live connection and wake reconnecting it                                                                                                                              | ![Verified][verified] `test_LiveImapAccounts`                                                                                                   |
| **Sleep and wake:** Waking before the network is back; no logind or no system bus; `LOGOUT` cut short by sleep                                                                                            | ![Limitation][limitation] Recovers through time-outs ([caveat](CAVEATS.md#system-sleep-and-account-notifications)); ![Not covered][not-covered] |
| **Account notices:** One notice per account, replaced by a later failure; closed when the account connects again, is opened or is removed                                                                 | ![Offscreen tests][offscreen] `test_AccountNotices`, `test_MainWindowAccounts`                                                                  |
| **Account notices:** Notifications in Plasma's notification center, after the application quits, and **Open Account** on a removed account's notification                                                 | ![Not validated][not-validated] ([caveat](CAVEATS.md#system-sleep-and-account-notifications))                                                   |

## Reading messages

### Message content and attachments

Malformed content, reader colors, search highlighting and readability. Reader
colors belong to [Themes and appearance](CAVEATS.md#themes-and-appearance).

| Scenario                                                                                                                     | Coverage                                                                                            |
| ---------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| **Message content:** Malformed MIME, missing bodies, invalid dates and unusual encodings                                     | ![Not validated][not-validated]                                                                     |
| **Attachments:** Large files, missing downloads and unsafe types                                                             | ![Not validated][not-validated]                                                                     |
| **Attachments:** Related parts with a `start` parameter                                                                      | ![Limitation][limitation] The attachments panel assumes the first part; ![Not covered][not-covered] |
| **Reader colors:** Plain text, HTML with and without its own background, and forced black on white in dark and light schemes | ![Offscreen tests][offscreen] `test_WebEngineMessageProfile`; message scripts never run             |
| **Reader colors:** HTML that sets only a light text color on the body, or dark backgrounds only on inner tables              | ![Not validated][not-validated] Shown on a white page in a dark scheme                              |
| **Reader colors:** Switching the Plasma color scheme with a message open                                                     | ![Not validated][not-validated] M14                                                                 |
| **Search highlight:** A body search on a live server: the term is found in the reader, the focus stays in the list           | ![Verified][verified] `test_LiveImapPanels`                                                         |
| **Search highlight:** Sender, recipient, list and raw searches without a body key highlight nothing                          | ![Offscreen tests][offscreen] `test_Relevance`                                                      |
| **Search highlight:** The term only in an HTML part's hidden text, in a nested message, or split by markup                   | ![Not validated][not-validated]                                                                     |
| **Readability:** Plain text wraps at about 90 characters of its font in a wide reader                                        | ![Offscreen tests][offscreen] `test_WebEngineMessageProfile`                                        |
| **Readability:** Wide preformatted text, tables drawn with characters, and right-to-left plain text                          | ![Not validated][not-validated]                                                                     |

Reading and attachment scenarios with their own caveat are in [Reading
privacy](#reading-privacy), [Loading on demand](#loading-on-demand), [Reader
actions](#reader-actions), [Saved files in the file
manager](#saved-files-in-the-file-manager) and [Local data and opened
attachments](#local-data-and-opened-attachments).

### Reading privacy

Caveat: [Reading privacy](CAVEATS.md#reading-privacy).

| Scenario                                                                                                                                          | Coverage                                                                                                 |
| ------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------- |
| Link text on another site, user info, IP and punycode hosts, look-alike subdomains                                                                | ![Offscreen tests][offscreen] `test_LinkSafety`                                                          |
| Link text reaches the confirmation from an isolated script; message scripts stay disabled                                                         | ![Offscreen tests][offscreen] `test_WebEngineMessageProfile`                                             |
| Blocked remote image names its server; a deceptive link asks and Cancel keeps it closed; consent ends with the message                            | ![Verified][verified] `test_LiveImapPanels`                                                              |
| The hover tooltip and link menu: full encoded target, user names and passwords, both forms of punycode hosts, mailto: text naming another address | ![Offscreen tests][offscreen] `test_LinkTarget`, `test_LinkSafety`                                       |
| Hovering a link before clicking it finds the text of the link pointed at, also when another link has the same target                              | ![Offscreen tests][offscreen] `test_WebEngineMessageProfile`                                             |
| Hovering a deceptive link and right-clicking it in a live message                                                                                 | ![Verified][verified] `test_LiveImapPanels`: the tooltip and the menu name the target and the shown site |
| Links activated from the keyboard, and links in attached messages                                                                                 | ![Not validated][not-validated]                                                                          |

### Loading on demand

Caveat: [Loading on demand](CAVEATS.md#loading-on-demand).

| Scenario                                                                                                                                               | Coverage                                            |
| ------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------- |
| Retrying a part after the server refused it fetches it again                                                                                           | ![Offscreen tests][offscreen] `test_Imap_BodyParts` |
| A refused or ignored metadata FETCH marks the message unavailable; saving an attachment never downloaded offline fails before a file name is asked for | ![Offscreen tests][offscreen] `test_Imap_BodyParts` |
| A body never downloaded is reported offline and loads on its own when the network returns                                                              | ![Verified][verified] `test_LiveImapPanels`         |
| A message whose structure cannot be fetched shows the unavailable page, tries once more on its own, then offers Try Again                              | ![Offscreen tests][offscreen] `test_MessageView`    |
| A server that refuses a part while online: the part is tried once more on its own, then the bar offers Try Again                                       | ![Offscreen tests][offscreen] `test_MessageView`    |
| A connection lost while a part loads                                                                                                                   | ![Not validated][not-validated]                     |

### Reader actions

Includes triage with <kbd>Space</kbd>. Caveat: [Reader
actions](CAVEATS.md#reader-actions).

| Scenario                                                                                                                                                                    | Coverage                                                           |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| **Reader actions:** Buttons follow the marks, the Trash mode and a removed message; requests carry the button state                                                         | ![Offscreen tests][offscreen] `test_ReaderActionBar`               |
| **Reader actions:** Flag and Read change the open message, not the list selection; the chip shows a hidden Attachments panel; zoom and Prefer Plain Text reload the message | ![Verified][verified] `test_LiveImapPanels`                        |
| **Reader actions:** Archive or Trash, and Undo, for a message opened from Related Messages in another folder                                                                | ![Not validated][not-validated] Undo uses the message's own folder |
| **Triage:** Space at the end of a message opens the next unread one in the list                                                                                             | ![Verified][verified] `test_LiveImapPanels`                        |
| **Triage:** Space before a long body has loaded, or after the last unread message                                                                                           | ![Not validated][not-validated]                                    |

### Message security

Caveat: [Message security](CAVEATS.md#message-security).

| Scenario                                                                       | Coverage                                                                                                                                                 |
| ------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Good, bad and unknown-key signatures and encrypted messages in Message Details | ![Offscreen tests][offscreen] `test_Cryptography_PGP` against GpgME, `test_MessageSecurity` without it                                                   |
| Verification or decryption finishing after the message is shown                | ![Offscreen tests][offscreen] `test_Cryptography_PGP`, `test_EmbeddedPanels`                                                                             |
| Decrypted parts inserted into the message                                      | ![Offscreen tests][offscreen] `test_Cryptography_MessageModel`: views are told of exactly the rows inserted ([review](quality/static-analysis.md#fixes)) |
| A signed message's parts unavailable offline                                   | ![Offscreen tests][offscreen] `test_Cryptography_PGP`: shown as could not be verified or decryption failed                                               |
| A signed message from a live server                                            | ![Verified][verified] `test_LiveImapPanels`: never shown as verified without a key                                                                       |
| A malformed or stripped signature, such as from a mailing list                 | ![Offscreen tests][offscreen] `test_Cryptography_PGP`                                                                                                    |
| Inline PGP armor in loaded text, in an attachment or quoted mid-line           | ![Offscreen tests][offscreen] `test_MessageSecurity`; ![Limitation][limitation] not verified ([#442](CAVEATS.md#message-security))                       |
| A signature inside an attached message or a second signed part                 | ![Limitation][limitation] only the outermost result ([#442](CAVEATS.md#message-security)); ![Not covered][not-covered]                                   |
| An expired or revoked signing key, or an S/MIME certificate chain              | ![Not validated][not-validated]                                                                                                                          |
| A screen reader announcing the Security row                                    | ![Not validated][not-validated] M14                                                                                                                      |

### Conversations

Conversation steps and related-message matching. Caveat:
[Conversations](CAVEATS.md#conversations).

| Scenario                                                                                                       | Coverage                                                                                                                       |
| -------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------ |
| <kbd>Alt</kbd>+<kbd>Down</kbd> and <kbd>Alt</kbd>+<kbd>Up</kbd> through a collapsed thread, oldest to newest   | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedMessages`                              |
| Conversation steps in a flat list, through a reply under another subject linked by Message-ID                  | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedMessages`                              |
| Conversation steps in a thread whose first message is missing or in a grouped list                             | ![Offscreen tests][offscreen] `test_RelatedMessages`                                                                           |
| Conversation steps in a flat list under the Flagged filter reach and then re-hide unflagged replies            | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedMessages`, `test_PrettyMsgListFilters` |
| Turning a filter on or switching between threaded and flat lists keeps the current message current and visible | ![Verified][verified] `test_LiveImapPanels`                                                                                    |
| A quick search in a threaded list splits a thread whose replies don't match                                    | ![Not validated][not-validated] ([caveat](CAVEATS.md#conversations))                                                           |
| Conversation steps in the Unified Inbox do nothing                                                             | ![Not validated][not-validated]                                                                                                |
| Two unrelated "Hello" messages without reply prefixes stay apart in threads and Related Messages               | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedMessages`                              |
| Replies without links ("AW: [team] Status", "Re[2]: Status") join the thread of their subject within 30 days   | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedMessages`                              |
| A reply without links more than 30 days from the rest of its subject stays apart                               | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedMessages`                              |
| A message whose References name two conversations merges them                                                  | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedMessages`                              |
| A threaded list merges a conversation once the envelopes scrolled into view load                               | ![Not validated][not-validated] ([caveat](CAVEATS.md#conversations))                                                           |
| Subject prefixes in other scripts (回复:, Отв:, ΑΠ:) and full-width colons                                     | ![Offscreen tests][offscreen] `test_RelatedMessages`                                                                           |

### Related messages and message details panels

Caveat: [Related messages and message details
panels](CAVEATS.md#related-messages-and-message-details-panels).

| Scenario                                                                                                                                                         | Coverage                                                                                                                 |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------ |
| **Related messages:** Server search finds the conversation and the sender's mail in another folder, labelled with the folder, and the list stays on its folder   | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedSearch`                          |
| **Related messages:** Server results that duplicate loaded messages, and a sender match from a different address that only contains the sender's                 | ![Verified][verified] `test_LiveImapPanels`, ![Offscreen tests][offscreen] `test_RelatedSearch`                          |
| **Related messages:** Opening a result from another folder whose UID is also used in the shown folder                                                            | ![Verified][verified] `test_LiveImapPanels`                                                                              |
| **Related messages:** Chosen folders that include a folder deleted on the server                                                                                 | ![Verified][verified] `test_LiveImapPanels` (the failure is named, other results stay)                                   |
| **Related messages:** Changing the message while a server search runs                                                                                            | ![Verified][verified] `test_LiveImapPanels` (old results are never shown)                                                |
| **Related messages:** An account with more than 20 folders or a folder with more than 50 matches                                                                 | ![Not validated][not-validated] ([caveat](CAVEATS.md#related-messages-and-message-details-panels))                       |
| **Related messages:** A server search requested while a **Search In** search of the same account runs                                                            | ![Not validated][not-validated] The panel waits and starts when that search ends                                         |
| **Embedded panels:** The message model destroyed while a panel shows a message                                                                                   | ![Offscreen tests][offscreen] `test_EmbeddedPanels`, `test_AttachmentPanel`                                              |
| **Embedded panels:** A message without a Reply-To header (IMAP reports the sender as Reply-To)                                                                   | ![Verified][verified] `test_LiveImapPanels`; the duplicate contact is fixed                                              |
| **Embedded panels:** A sender name, subject or signature status that looks like HTML, such as `<b>` or `<img>`, in a panel tooltip or the reader's status banner | ![Offscreen tests][offscreen] `test_EmbeddedPanels`: shown as text ([review](quality/security-review.md#residual-risks)) |

## Folders, search and rules

### Mailboxes and synchronization

Caveats: [Read state and unread
counts](CAVEATS.md#read-state-and-unread-counts), [Performance and resource
use](CAVEATS.md#performance-and-resource-use).

| Scenario                                                                                                                                                                                   | Coverage                                                                                                                                                                        |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Mailboxes:** Empty folders, sparse folders and very large folders                                                                                                                        | ![Not validated][not-validated]                                                                                                                                                 |
| **Mailboxes:** A 50,000-message folder opened, filtered, marked read and a fifth of it removed by another client                                                                           | ![Verified][verified] `test_LiveImapWorkloads` ([measurements](quality/performance.md#live-server)); the removal takes about 0.1 s since [#18](quality/performance.md#removals) |
| **Account structure:** Special folders, provider labels and duplicate folder names                                                                                                         | ![Not validated][not-validated]                                                                                                                                                 |
| **Synchronization:** Offline retries, expired sessions and partial server responses                                                                                                        | ![Not validated][not-validated]                                                                                                                                                 |
| **Server responses:** `MODIFIED`, `URLMECH`, `ANNOTATIONS` and `METADATA` codes, malformed codes, and a `REFERRAL` URL containing `*`                                                      | ![Offscreen tests][offscreen] `test_Imap_Parser_parse`                                                                                                                          |
| **Server responses:** A folder name ending after `&` or inside a modified base64 run, and a literal size of 2^31 or more or larger than the data                                           | ![Offscreen tests][offscreen] `test_rfccodecs`, `test_Imap_LowLevelParser`: nothing is read past the input ([review](quality/security-review.md#bundled-code))                  |
| **Server responses:** `EXISTS`, `EXPUNGE` or `FETCH` message numbers above `INT_MAX`                                                                                                       | ![Offscreen tests][offscreen] `test_Imap_Parser_parse`: a parse error, not negative rows ([review](quality/static-analysis.md#fixes))                                           |
| **Server responses:** The text of a parse error read after the parser rethrows it                                                                                                          | ![Offscreen tests][offscreen] `test_Imap_LowLevelParser`: `what()` stays valid ([review](quality/static-analysis.md#fixes))                                                     |
| **Server responses:** Random or mutated server data fed to the parser and the codecs                                                                                                       | ![Not validated][not-validated] no fuzzing yet ([review](quality/security-review.md#residual-risks))                                                                            |
| **Background work:** Cancellation, retry, overlapping sync and process restarts                                                                                                            | ![Not validated][not-validated]                                                                                                                                                 |
| **Startup:** Cold and warm starts to the first responding window, then the settings opened twice, with an offline account                                                                  | ![Offscreen tests][offscreen] `test_StartupBenchmark` ([measurements](quality/performance.md#startup), [limitation](CAVEATS.md#performance-and-resource-use))                   |
| **Startup:** From an emptied disk cache, with many accounts and a large cache, or in a Plasma session                                                                                      | ![Not validated][not-validated]                                                                                                                                                 |
| **Mailbox lifecycle:** Switching mailboxes, going offline or losing the connection while envelopes, parts or another mailbox are queued; a refused `SELECT` with a switch queued behind it | ![Offscreen tests][offscreen] `test_Imap_Tasks_KeepMailboxOpen`                                                                                                                 |
| **Mailbox lifecycle:** A sync failing after `SELECT`, a mailbox removed while its sync waits, and a server which never answers `LOGOUT`                                                    | ![Offscreen tests][offscreen] `test_Imap_Tasks_KeepMailboxOpen`                                                                                                                 |

Header loading in the background is in [Background header
loading](#background-header-loading).

### Background header loading

Caveat: [Background header loading](CAVEATS.md#background-header-loading).

| Scenario                                                                                                                    | Coverage                                                                                                                                                                                                                                  |
| --------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| A large folder is opened: the recent headers load first, then older ones, while the user reads and flags messages           | ![Offscreen tests][offscreen] `test_Imap_HeaderBackfill`, `test_Imap_Workloads` ([measurements](quality/performance.md#background-header-loading), [caveat](CAVEATS.md#background-header-loading))                                        |
| Header loading while a queued message is due, on an expensive network, after going offline or when another folder is opened | ![Offscreen tests][offscreen] `test_Imap_HeaderBackfill`: it waits, pauses, stops or moves to the new folder                                                                                                                              |
| Cached recent headers with a low limit still allow the configured number of server-fetched headers                          | ![Offscreen tests][offscreen] `test_Imap_HeaderBackfill::testCachedHeadersDoNotUseTheLimit`                                                                                                                                               |
| The server refuses the recent-message search, or leaves messages out of a header answer                                     | ![Offscreen tests][offscreen] `test_Imap_HeaderBackfill::testFailedSearchLoadsNewestFirst` and `test_Imap_HeaderBackfill::testRetriesMissingMetadataOnce`; repeated omissions remain a [limitation](CAVEATS.md#background-header-loading) |
| Background header loading against a real server with a slow or metered connection                                           | ![Not validated][not-validated]                                                                                                                                                                                                           |

### Mail operations

Caveat: [Mail operations](CAVEATS.md#mail-operations). Conversation steps are in
[Conversations](#conversations).

Each item names an area, its coverage and the scenarios to validate. Results in
parentheses are the expected behavior.

- **Special folders:** ![Not validated][not-validated]. Localized names without
  SPECIAL-USE (e.g. Gesendet), several folders of one kind by name or attribute,
  a server that marks INBOX or a `\Noselect` container as special, a configured
  archive folder that is missing or renamed (applied on reconnect), an
  `INBOX.Sent` listed after a top-level `Sent`, Go to Folder into a collapsed or
  unlisted branch, in the one-panel layout, or with folders hidden by Show Only
  Subscribed, and switching accounts while the folder picker is open.
- **Folder operations:** ![Not validated][not-validated]. Renaming INBOX, a
  `\Noselect` container or a namespace root, a new name containing the separator
  or matching an existing folder, renaming the open folder or its parent,
  renaming the archive or Sent folder (settings keep the old name), renaming
  while offline, and emptying an empty Trash, a Junk folder with an unknown
  count or a very large folder.
- **Renaming a busy open folder:** ![Verified][verified]
  `test_LiveImapOperations` against Dovecot 2.4.5 and ![Offscreen
  tests][offscreen] `test_Imap_Tasks_RenameMailbox`. The RENAME waits until the
  command running on the folder, such as background header loading, is
  answered; otherwise Dovecot ends the session
  ([gate](quality/stabilization-gate.md#found-while-running-the-gate)).
- **A refused removal after a move:** ![Offscreen tests][offscreen]
  `test_Imap_Reliability`. The server copies the messages but refuses STORE
  `\Deleted`: the move reports the refusal, the originals are not shown as
  deleted, and Retry only removes them, without a second copy
  ([outcomes](quality/operations-coverage.md#fixed-while-testing)).
- **Deleting:** ![Not validated][not-validated]. No Trash folder, deleting
  inside Trash, Move Deleted Messages to Trash turned off for one account only,
  a server without UIDPLUS for Delete Permanently (messages stay marked until
  Expunge), Delete Permanently on a selection that changes while the question is
  open, and Shift+Delete while the reader or quick search has focus.
- **Undo:** ![Not validated][not-validated]. A server without COPYUID (no Undo,
  Open Trash instead), Undo after the source folder was renamed or removed, Undo
  after switching accounts or going offline, Undo of a large move, and the open
  folder being reselected after Undo or Empty.
- **Undo from the keyboard:** ![Verified][verified] `test_LiveImapOperations`
  against Dovecot and ![Offscreen tests][offscreen]
  `test_MainWindowAccounts::undoMoveFromTheKeyboard`. **Message › Undo Move**
  (<kbd>Ctrl</kbd>+<kbd>Z</kbd>) is enabled only while the move notice offers
  **Undo**; a text field with focus keeps <kbd>Ctrl</kbd>+<kbd>Z</kbd>.
  ![Not validated][not-validated]: Ctrl+Z with focus in the reader, after the
  notice hid itself (nothing to undo), and a second move before the first was
  undone (only the latest is offered)
  ([friction review](quality/workflow-friction.md)).
- **Replying from the list:** ![Verified][verified] `test_LiveImapPanels`.
  The context menu of the row open in the reader starts with Reply by Guess,
  Reply to All and Forward. ![Not validated][not-validated]: a right-click on
  another row (not offered, as they act on the reader's message,
  [#168](https://github.com/mikepadiernos/plasma-impresario/issues/168)), a
  multi-row selection that includes the open message, and a build without
  WebEngine (never offered).
- **Opening a message window from the menus:** ![Verified][verified]
  `test_LiveImapPanels` against Dovecot and ![Offscreen tests][offscreen]
  `test_MainWindowAccounts::openMessageWindowFromTheMenu`.
  **Open message in New Window…** is in the **Message** menu and the row's
  context menu, enabled while the list's current row is a message, and opens
  that message in one window. ![Not validated][not-validated]: a group header
  or an empty list as the current row (disabled), the row being expunged while
  its window is open, several windows of the same message, and the window's
  placement and focus under KWin
  ([#20](https://github.com/mikepadiernos/plasma-impresario/issues/20)).
- **Confirmations:** ![Not validated][not-validated]. Do not ask again ticked
  and then cancelled (must still ask), the Confirmations group edited by hand,
  Expunge with flags not yet loaded (no count), and a folder or account switch
  while a confirmation is open.
- **Quick actions:** ![Not validated][not-validated]. A recent destination
  deleted or renamed on the server (dropped when a menu opens) or below an
  unloaded branch (kept), names with `&` or commas, the open folder (not
  offered), Move or Copy offline or after the selection changed while the picker
  was open, a server without COPYUID (Open Folder instead of Undo), a failed
  copy, switching accounts during a move, and a configured archive folder beside
  a server `\Archive` folder.
- **Fast processing:** ![Not validated][not-validated]. Show Related on a
  message whose envelope is not loaded yet (actions disabled), a sender or
  subject with quotes or leading spaces, a subject that is only a list tag (tag
  kept) or only prefixes, a message without a `mailto:` List-Post (no list
  action) or with only a List-Id, typed text that starts with `to:` or `from:`
  and is now a field search, a subject with spaces while the server threads with
  THREAD SEARCH, the current message not matching the filter, Select Similar
  with unloaded envelopes (skipped) or no match, Shift+N on the last unread
  message or with Unread hiding read messages, F and B on collapsed threads and
  placeholder rows, and Dense Processing Layout after changing density or panels
  while it is on, across restarts, or with all panels already hidden.
- **Message lists:** ![Not validated][not-validated]. Unread or Flagged filters
  before flags load (hidden) and With Attachments before the structure loads
  (shown), the current message stops matching (kept until another message is
  current) or the current row is hidden by a filter after reselection, a thread
  where only a reply matches, filters combined with quick search, switching
  accounts with different filters, an account without its own filters (former
  Hide Read Messages), Ctrl+A in the reader or search field, Invert Selection
  with collapsed threads, counts not yet known, and bulk marking offline or
  while the selection changes.
- **Selection:** ![Not validated][not-validated]. Removing a selection that ends
  the list (previous message), the whole list (nothing selected), a selection
  the server expunges one message at a time, an expunge by another client of the
  current message inside a multi-selection, a removed current message hidden by
  a filter or inside a collapsed thread, Shift+Page Down from the last row,
  Ctrl+Space with a single selected message, and letters typed while several
  messages are selected (no jump).
- **Grouping:** ![Not validated][not-validated]. Date groups around midnight or
  a week or month boundary while the list stays open (they move only on the next
  regroup), a message dated in the future, a message with several tags or only
  system flags, a favourite tag renamed or removed, the Loading group of
  envelopes which have not arrived, Read State grouping when reading a message
  moves it to Read, Select All or a removal with collapsed groups, a group
  emptied by an expunge, a flagged or tagged message inside a collapsed group,
  sorting by sender while grouped by date, and switching accounts between a
  grouped and a threaded account.
- **Relevance sort:** ![Not validated][not-validated]. Search words found only
  in unloaded messages or only in the body, Show Related by mailing list (no
  words to score), clearing the search while sorting by relevance (previous sort
  returns), a server without SORT (relevance disabled), relevance while
  grouping, and a message which loads after the list was ranked.
- **Folder views:** ![Not validated][not-validated]. A folder renamed or deleted
  on the server or by another client while it keeps a view or a position
  (dropped on the next folder change), a UIDVALIDITY change (position not
  restored), the current message expunged while away (nothing selected, list at
  the newest end), more than 200 folders with their own view (least recently
  used dropped), Use This View for All Folders with the question open while
  switching accounts or folders, a server without SORT or THREAD (stored sort or
  threading refused), relevance sort active when leaving (not stored), a resync
  that replaces every row, new mail at the top of a descending list while
  scrolled down, the current message inside a collapsed group or thread, and
  several accounts sharing the global default.
- **Batch feedback:** ![Not validated][not-validated]. A move or flag change of
  thousands of messages, a task that finishes just after the 400 ms delay, a
  failure after a newer result was shown (newer result stays), switching
  accounts while a busy message is shown, going offline during a batch (reported
  as a failure), and partial failure reported by the server for part of a batch.
- **Message rows:** ![Offscreen tests][offscreen] `test_MessageRows`,
  `test_MainWindowAccounts`; ![Not validated][not-validated] RTL and themes in
  Plasma. Two Lines with a very narrow list (sender, subject and date elided,
  indicators kept), a long sender without spaces, a sender that is only an
  address, symbols or a non-Latin script (initials), a right-to-left locale
  (mirrored row), threads nested deeply enough to squeeze the row, Sent and
  Drafts without recipients (sender shown), clicking the unread dot or flag of a
  message whose flags are not loaded (no toggle), a tag color on a selected row,
  switching to Columns with a saved header layout (restored), the dense
  processing layout turned off after choosing Columns meanwhile (Columns kept),
  and high-contrast or dark themes.
- **Folder sync:** ![Offscreen tests][offscreen] `test_UnreadFolders`,
  `test_MainWindowShell`, `test_MainWindowAccounts`; ![Verified][verified]
  `test_LiveImapAccounts` for background-account counts and Check for New Mail.
  Check for New Mail with every account offline (reported, nothing sent), with a
  background account whose INBOX is not open (count updated), while the open
  folder is still loading, and repeatedly in quick succession; account headers
  before the folder list arrives (name only), with an INBOX that cannot be
  selected, after an account is removed (count forgotten) and with a single
  account (headers hidden); Go to Next Unread Folder with no other unread
  folder, from a folder of another account, past `\Noselect` containers, into
  unlisted branches (skipped) and with counts still loading (skipped).
- **Unified Inbox and Unified Spam:** ![Offscreen tests][offscreen]
  `test_UnifiedMsgListModel`, `test_MainWindowAccounts` (including
  `unifiedInboxOffline`, which covers
  [#532](BUGS.md#bug-threading-options-are-unavailable-in-some-message-list-configurations));
  ![Not validated][not-validated] live server. An account without an INBOX or
  without a Junk/Spam folder, or whose folders have not been listed yet (no rows
  until they are), switching between Unified Inbox and Unified Spam, an account
  added, renamed or removed while shown, every account left out but one (last
  one cannot be unchecked), offline and failed accounts (cached rows kept, named
  in the status line), a selection spanning accounts for Move To or Copy To
  (refused) and for flagging or deleting (split per account), Delete Permanently
  across accounts (one confirmation), Undo after switching accounts, sorting by
  a column while shown, Group By sender and subject while changing row density
  and message-row layout, Conversation group disabled there, filters set in a
  folder (applied), and restarting while shown.
- **Shortcuts:** ![Not validated][not-validated]. The <kbd>?</kbd> shortcut on
  keyboard layouts where it needs Shift or AltGr, shortcuts changed in the
  settings while the overview is open, actions of the standalone message window
  or composer that do not exist yet, two actions given the same shortcut, and
  searching by shortcut text in a translated interface.

### Search

Caveat: [Search](CAVEATS.md#search).

| Scenario                                                                                                                                                                                                                                                                                                                       | Coverage                                                                                                                                    |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------- |
| **Date ranges:** A custom range narrows the folder, alone and with a text search, on a live server                                                                                                                                                                                                                             | ![Verified][verified] `test_LiveImapAccounts`                                                                                               |
| **Date ranges:** Presets, custom ranges with open ends, raw and `from:`-style queries, saved searches and cancelling the range dialog                                                                                                                                                                                          | ![Offscreen tests][offscreen] `test_SavedSearch` and `test_SearchScope`                                                                     |
| **Date ranges:** A message sent near midnight in another time zone, at a range boundary                                                                                                                                                                                                                                        | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Date ranges:** A Today or Past Week search left open past midnight moves on to the new day                                                                                                                                                                                                                                   | ![Not validated][not-validated] Covered only by the timer being active                                                                      |
| **Date ranges:** A message without a Date header, and servers other than Dovecot                                                                                                                                                                                                                                               | ![Not validated][not-validated]                                                                                                             |
| **Places:** The shown folder, a whole account, all accounts, chosen folders of two accounts and the Unified Inbox, with a rejected password and a missing folder, on a live server                                                                                                                                             | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Progress:** A slow server while the others answer, Stop with late answers afterwards, a connection lost mid-search and Retry once it is back, on a live server                                                                                                                                                               | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Progress:** Retry after a rejected password is corrected in the account settings, and Stop during a single-folder search                                                                                                                                                                                                     | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Places:** Search In choices, saved places and chosen folders, clearing a search and the folder chooser                                                                                                                                                                                                                       | ![Offscreen tests][offscreen] `test_SavedSearch` and `test_SearchScope`                                                                     |
| **Places:** Results labelled with account and folder, merged by date as each folder finishes                                                                                                                                                                                                                                   | ![Offscreen tests][offscreen] `test_SearchResultsModel` and `test_UnifiedMsgListModel`                                                      |
| **Places:** Changing folder or account while a search runs, and new mail arriving in a searched folder                                                                                                                                                                                                                         | ![Not validated][not-validated]                                                                                                             |
| **Support:** Field, raw and refused raw searches, an unadvertised `FUZZY` key and accented text, on Dovecot with and without ESEARCH                                                                                                                                                                                           | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Support:** Each refusal code, the capability check before sending, and searching again after a failure                                                                                                                                                                                                                       | ![Offscreen tests][offscreen] `test_SearchSupport` and `test_Imap_Threading`                                                                |
| **Support:** A server that advertises `SEARCH=FUZZY`, and servers other than Dovecot                                                                                                                                                                                                                                           | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Places:** A folder that cannot be selected, thousands of results, and servers other than Dovecot                                                                                                                                                                                                                             | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Query:** Fields, negation, OR, grouping, flags, a `$label1` keyword, `has:attachment`, `list:`, date and size comparisons, quoted phrases and refused queries, on Dovecot with and without ESEARCH                                                                                                                           | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Query:** Every operator, precedence, quoting and escapes, error positions, date and size limits, keywords sent as atoms, relevance with negated terms and saving an invalid query                                                                                                                                            | ![Offscreen tests][offscreen] `test_SearchQuery`, `test_Relevance`, `test_SavedSearch` and `test_Imap_Threading`                            |
| **Query:** An attachment inside a signed, encrypted or `multipart/related` message, and a `multipart/mixed` message without one                                                                                                                                                                                                | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Query:** A query typed in a non-English locale, a web address or `name:value` text without quotes, and very long or deeply nested queries                                                                                                                                                                                    | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Query:** The Plasma Opus field names `content:`, `contents:` and `tags:` read as `body:` and `tag:` and written with the mail names                                                                                                                                                                                          | ![Offscreen tests][offscreen] `test_SearchQuery`                                                                                            |
| **Query:** Every search run without Plasma Opus installed, in the development image                                                                                                                                                                                                                                            | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Query:** The same query typed in Plasma Opus and in Plasma Impresario, and `-` before a parenthesis in each                                                                                                                                                                                                                  | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Builder:** A match-any query of a sender and a size built in the dialog and run, on Dovecot                                                                                                                                                                                                                                  | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Builder:** Every field's comparisons, values with spaces, reopening the current search, negated comparisons turned around, nested groups and raw queries explained, the disabled Search button and focus on an added row                                                                                                     | ![Offscreen tests][offscreen] `test_SearchBuilder` and `test_SavedSearch`                                                                   |
| **Builder:** Many rows in a small window, <kbd>Tab</kbd> order through the rows, a translated interface and screen readers announcing each row                                                                                                                                                                                 | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Clear All:** A search within the Unread filter, then a result opened among the results, then a search of the whole account, each cleared in one step with the selection back, on Dovecot                                                                                                                                     | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Clear All:** The summary's parts and separators, the enabled state of the action, the context menu entry and clearing filters with an empty search                                                                                                                                                                           | ![Offscreen tests][offscreen] `test_SavedSearch` and `test_MainWindowAccounts`                                                              |
| **Clear All:** Clearing a search and searching again before the server confirms the end of the first search's updates, threaded and not                                                                                                                                                                                        | ![Verified][verified] `test_LiveImapSearch` and `test_Imap_Threading`                                                                       |
| **Clear All:** The Unified Inbox, filters kept from an earlier session, a result opened in another folder, and a summary longer than the list is wide                                                                                                                                                                          | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **History:** Remembering, reordering and the limit of 20, invalid queries and searches applied for other reasons left out, per-profile history across restarts, clearing it and turning it off                                                                                                                                 | ![Offscreen tests][offscreen] `test_SearchSuggestions` and `test_SavedSearch`                                                               |
| **Suggestions:** Recent searches, `tag:`, contact and folder suggestions for the word being typed, late contact answers, <kbd>Enter</kbd>, <kbd>Esc</kbd> and <kbd>Down</kbd>, and turning suggestions off                                                                                                                     | ![Offscreen tests][offscreen] `test_SearchSuggestions` and `test_SavedSearch`                                                               |
| **Suggestions:** A real address book, folders of other accounts or not yet listed, input methods, screen readers and a real Plasma session                                                                                                                                                                                     | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Virtual folders:** A search of all accounts and a search of another account's shown folder chosen in the sidebar, counts recounted as a found message is read and unread, choosing a folder, and counts kept, on Dovecot                                                                                                     | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Virtual folders:** Searches of every account sorted by name, those of removed accounts kept with a warning, stored counts, switching accounts, typing another search, a search deleted meanwhile and the empty section hidden                                                                                                | ![Offscreen tests][offscreen] `test_SavedSearches`, `test_SavedSearch` and `test_MainWindowAccounts`                                        |
| **Managing:** A chosen folder the server does not list reported and left out, then the search edited with a preview and saved, on Dovecot                                                                                                                                                                                      | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Managing:** Edit, save, cancel and close, an invalid edit kept open, rename with empty and duplicate names, order across accounts, keys of the list, moving to an account and name clashes, and a removed account's search                                                                                                   | ![Offscreen tests][offscreen] `test_SavedSearches`, `test_SavedSearch` and `test_MainWindowAccounts`                                        |
| **Managing:** Dragging rows with a mouse, a folder in a subfolder not yet listed, an edit left by choosing a folder, a screen reader on a marked search and a real Plasma session                                                                                                                                              | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Virtual folders:** Many saved searches, duplicate names across accounts, mail arriving in a virtual folder's places while it is not shown, a stopped search, and a real Plasma session                                                                                                                                       | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Mailing lists:** A list offered from the loaded messages, its messages shown, the view pinned once as a search of every account, and an unsubscribe link followed only after confirming, on Dovecot                                                                                                                          | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Mailing lists:** Folded, repeated, encoded and quoted `List-*` headers, lists without an ID or a name, unusable links left out, grouping, cancelling a confirmation, name clashes when pinning, and the header cache upgrade                                                                                                 | ![Offscreen tests][offscreen] `test_MailingLists`, `test_EnvelopeView`, `test_SavedSearch`, `test_GroupingMsgListModel` and `test_SqlCache` |
| **Mailing lists:** Overlapping list IDs, a list whose messages are not loaded, a `mailto:` action with a subject or body, a large folder after the cache upgrade and a real Plasma session                                                                                                                                     | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Offline index:** Headers indexed as they arrive, the text of the rest downloaded after asking, then text, header, flag and negated searches answered offline from the index, the status dialog confirming INBOX, and a paused index marking offline results as possibly incomplete, on Dovecot                               | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Offline index:** The FTS5 trigram check, every search key translated or refused, case folding of non-ASCII text, short terms, HTML text, text arriving later, flags, removed messages and folders, a new UIDVALIDITY, a replaced cache, and turning the index off and on                                                     | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Offline index:** Folder coverage from not on this computer to indexed, progress through a pass, pausing and resuming, pausing during a pass, rebuilding during a pass and while paused, and emptying the index                                                                                                               | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Offline index:** A folder skipped while its UIDVALIDITY, HIGHESTMODSEQ, UIDNEXT and counts are unchanged; a changed flag and new mail looked at; downloaded text reported by the message list and recorded at once; a change during the folder's own scan; messages missing from the index; folder records of an older index | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Offline index:** A damaged index found by counting when it opens, and by a failing search, rebuilt from the cache and passing the full FTS5 integrity check; disk use; 50,000 messages built, searched, updated and checked within budgets ([measurements](quality/performance.md#search-index))                             | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Offline index:** Incremental passes against a live CONDSTORE and QRESYNC server, a cache file damaged on disk, and an index damaged while the application runs                                                                                                                                                               | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Offline index:** Online, a search of every folder answered from the index first, then **Search Server** adding the server's messages without listing any twice; a message missing from a paused index found only on the server, with the results marked as possibly incomplete, on Dovecot                                   | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Offline index:** A folder renumbered on the server (a new UIDVALIDITY) dropping its indexed matches and named in the tooltip, then found again with **Search Server**, on Dovecot                                                                                                                                            | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Offline index:** A folder list answered from the cache first and then replaced by the server's list while an indexed search runs, on Dovecot                                                                                                                                                                                 | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Offline index:** A reconnect during an indexed online search, **Search Server** on an account with thousands of folders, and a real Plasma session                                                                                                                                                                           | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Offline index:** The status dialog without an index, folders to index against those confirmed, the warning, pausing and resuming, a rebuild asked first, and the index replaced while shown                                                                                                                                  | ![Offscreen tests][offscreen] `test_SearchIndexDialog`                                                                                      |
| **Offline index:** The option off by default, following the cache mode, saved for one account only and starting the index                                                                                                                                                                                                      | ![Offscreen tests][offscreen] `test_AccountSettingsDialog`                                                                                  |
| **Offline index:** Excluding folders, also while paused, removing their text and skipping them; decrypted text added only when chosen, deduplicated, kept across a pass and removed when turned off                                                                                                                            | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Offline index:** The text and HTML parts below a decrypted part handed to the index, attachments and a failed decryption left out, and deleting the index while the cache is reading                                                                                                                                         | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Offline index:** Unchecked folders saved as excluded, and **Delete Index…** asked first                                                                                                                                                                                                                                      | ![Offscreen tests][offscreen] `test_SearchIndexDialog`                                                                                      |
| **Offline index:** The decrypted-text option kept per account, exclusions applied at start, and **Don't use cache** leaving no index tables                                                                                                                                                                                    | ![Offscreen tests][offscreen] `test_AccountSettingsDialog`                                                                                  |
| **Offline index:** A real OpenPGP or S/MIME message decrypted in the reader, inline PGP, deleting the index of a large cache, and a real Plasma session                                                                                                                                                                        | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Offline index:** A downloaded attachment read for the index once the option is on, after waiting as not downloaded, on Dovecot                                                                                                                                                                                               | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Offline index:** Attached PDF, Word, text, HTML and generically typed files read; media, keys and unreadable formats left out and reported; limits by declared and decoded size; a file read once downloaded; a changed limit and turning the option off; a real PDF through KFileMetaData                                   | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Offline index:** The attachment counts and the warning about formats without an extractor in the index dialog, and the option and limit kept per account                                                                                                                                                                     | ![Offscreen tests][offscreen] `test_SearchIndexDialog` and `test_AccountSettingsDialog`                                                     |
| **Offline index:** Office and e-book formats through real extractors, a corrupt or very large document, a build without KFileMetaData, and attachments inside encrypted messages                                                                                                                                               | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Offline index:** Tens of thousands of messages, SQLite without FTS5 or older than 3.34, Turkish and other locale-specific case, an attached message's text, a cache cleared while indexing, a pause remembered across restarts, the dialog during a long update, and a real Plasma session                                   | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Results:** An offline result of a search across folders showing a snippet with its match, and sorting it by relevance, on Dovecot                                                                                                                                                                                            | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Results:** Snippets cut around the first match, short text kept whole, every match marked whatever its case, the words of a phrase, overlapping matches, text without a match, empty text, and text parts read without attachments                                                                                           | ![Offscreen tests][offscreen] `test_SearchSnippets`, `test_SearchIndex` and `test_SearchResultsModel`                                       |
| **Results:** Results across folders sorted by relevance, then by date, the snippet line during a search, and the remembered relevance choice reset by another sort                                                                                                                                                             | ![Offscreen tests][offscreen] `test_UnifiedMsgListModel` and `test_MainWindowAccounts`                                                      |
| **Results:** Snippets painted with Plasma's fonts and colors, right-to-left text on screen, replies in a conversation whose snippets arrive later, and thousands of results                                                                                                                                                    | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Results:** Results across accounts narrowed by account, then by folder with counts among Beta's results, a chip removed, **Clear Facets**, and other places clearing the facets, on Dovecot                                                                                                                                  | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Results:** Facet values, date buckets around the start of the week, tags without system flags, unloaded messages and placeholders, alternatives within a kind, kinds combined, counts among the other kinds and their order                                                                                                  | ![Offscreen tests][offscreen] `test_SearchFacets`                                                                                           |
| **Results:** Facets in a threaded folder and in the Unified Inbox with the quick filters, the menu's counts, `&` in names, the note for more than 25 values, chips and their focus, and clearing on a new search                                                                                                               | ![Offscreen tests][offscreen] `test_PrettyMsgListFilters`, `test_UnifiedMsgListModel`, `test_SavedSearch` and `test_MainWindowAccounts`     |
| **Results:** Facets over thousands of results, many chips wrapping in a narrow list, screen readers announcing the chips, and the menu in a real Plasma session                                                                                                                                                                | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Results:** Results of all accounts listed in the Search Results panel while the list keeps INBOX, a result of another account opened in the reader, **Show in Folder** switching to Beta, the results moved to the message list and back, **Show in Folder** from the list, and the placeholder after clearing, on Dovecot   | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Results:** The Search Results panel off by default, its placeholder, relevance with equal matches newest first, date order kept for the next session, a search without text, the status and its tooltip, **Stop**, **Retry** and **Search Server**, and opening and revealing a result                                       | ![Offscreen tests][offscreen] `test_EmbeddedPanels`                                                                                         |
| **Results:** The Search Results panel in the footer or below the reader, thousands of results, list actions while a result of another folder is open, and a real Plasma session                                                                                                                                                | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Keyboard:** Find from the list moving to the quick search with its query selected, <kbd>Esc</kbd> back to the list, <kbd>Shift</kbd>+<kbd>F6</kbd> from the list stopping at the search, and Find in the reader opening its find bar, on Dovecot                                                                             | ![Verified][verified] `test_LiveImapPanels`                                                                                                 |
| **Keyboard:** One action of the window answering Find, the reader's key handed over, the **Mailbox** menu entry, Find again in the search, a reader without a message, and <kbd>F6</kbd> through the search between the folders and the list                                                                                   | ![Offscreen tests][offscreen] `test_MainWindowAccounts`                                                                                     |
| **Keyboard:** Find and <kbd>F6</kbd> in One At a Time, with a user-defined Find key, with a screen reader, and in a real Plasma session                                                                                                                                                                                        | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |
| **Message-ID:** IDs with and without brackets, bare and percent-encoded `mid:` URLs with a Content-ID part, spaces, control characters, a missing `@`, IDs longer than 998 bytes, UTF-8 IDs, the IMAP search built, and a lookup without accounts                                                                              | ![Offscreen tests][offscreen] `test_MessageId`                                                                                              |
| **Message-ID:** Index entries found with and without brackets, not by a shorter ID, and in several folders                                                                                                                                                                                                                     | ![Offscreen tests][offscreen] `test_SearchIndex`                                                                                            |
| **Message-ID:** Invalid IDs explained, a listed message selected, an indexed one found, the question before the server search from a `mid:` URL, a match in another account, switching back to a listed message, **Stop**, and an ID found nowhere                                                                             | ![Verified][verified] `test_LiveImapSearch`                                                                                                 |
| **Message-ID:** Stopping the updates of a search the server has not answered while leaving the folder, with the server answering `NO` to `CANCELUPDATE`                                                                                                                                                                        | ![Offscreen tests][offscreen] `test_Imap_Threading`                                                                                         |
| **Message-ID:** A desktop `mid:` link and `--message-id` reaching a running window over D-Bus, the Plasma Opus `.eml` preview, many copies, very large accounts, and a deleted message still in the index                                                                                                                      | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                                               |

Saved files found through File Search are in [Saved files in the file
manager](#saved-files-in-the-file-manager), and KRunner matches in [Plasma
Search mail](#plasma-search-mail).

### Rules, notifications and activity

#### Mail rules

Caveat: [Mail rules](CAVEATS.md#mail-rules).

| Scenario                                                                                                                                               | Coverage                                                              |
| ------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------------- |
| Each field and comparison, all or any conditions, junk and attachments                                                                                 | ![Offscreen tests][offscreen] `test_MailRules`                        |
| Disabled rules, rules for another account or folder, and **Skip the rules after this one**                                                             | ![Offscreen tests][offscreen] `test_MailRules`                        |
| Flags, tags and marks from several rules add up until the first rule that moves the message                                                            | ![Offscreen tests][offscreen] `test_MailRules`                        |
| A moving rule waits for a preview; a rule that only marks does not                                                                                     | ![Offscreen tests][offscreen] `test_MailRules`, `test_MailAutomation` |
| A search with AND, OR and NOT becomes a rule; body text, dates and nested groups are refused                                                           | ![Offscreen tests][offscreen] `test_MailRules`                        |
| The rule list's order and switches, the editor refusing an incomplete rule, a preview marking the rule reviewed, and **Apply to Folder…** asking first | ![Offscreen tests][offscreen] `test_RulesDialog`                      |
| Rules and notification settings saved and read back, unreadable entries dropped, an account removed and a folder renamed                               | ![Offscreen tests][offscreen] `test_AutomationSettings`               |
| A move or tag refused by a real server, and rules on a live account                                                                                    | ![Not validated][not-validated] ([#491](CAVEATS.md#mail-rules))       |

#### New-mail notifications and activity

Caveat: [New-mail notifications and
activity](CAVEATS.md#new-mail-notifications-and-activity).

| Scenario                                                                                                                                                                                                                             | Coverage                                                                                                                                                             |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **New mail:** Read mail, mail older than the last check, the conversation being read, and folders not announced are skipped                                                                                                          | ![Offscreen tests][offscreen] `test_NewMail`                                                                                                                         |
| **New mail:** One entry per message, the newest few listed and the rest counted, and summaries spaced out                                                                                                                            | ![Offscreen tests][offscreen] `test_NewMail`                                                                                                                         |
| **New mail:** The first look records what is there; a new UIDVALIDITY starts over; mail that came while the application was closed is reported                                                                                       | ![Offscreen tests][offscreen] `test_NewMailWatcher`                                                                                                                  |
| **New mail:** Mail in sight is not announced; mail read elsewhere leaves the notification; **Mark as Read** from the notification                                                                                                    | ![Offscreen tests][offscreen] `test_MailAutomation`                                                                                                                  |
| **New mail:** The notification, its actions and Do Not Disturb in a Plasma 6 session                                                                                                                                                 | ![Not validated][not-validated] ([#492](CAVEATS.md#new-mail-notifications-and-activity))                                                                             |
| **Activity:** Newest first, entries with the same key merged, old finished entries dropped before failures, and clearing keeping failures                                                                                            | ![Offscreen tests][offscreen] `test_ActivityLog`, `test_ActivityDialog`                                                                                              |
| **Activity:** Where each event is reported, with progress never reaching the desktop                                                                                                                                                 | ![Offscreen tests][offscreen] `test_OutputSurfaces`                                                                                                                  |
| **Activity:** Connection state, offline text downloads and attachment scans appear in the log                                                                                                                                        | ![Offscreen tests][offscreen] `test_MainWindowShell`, `test_MailSafetyPrompt`                                                                                        |
| **Activity:** **Check Mail** while no account is online keeps a warning in the window's notification bar with **Go Online** and **Show Activity…**                                                                                   | ![Offscreen tests][offscreen] `test_MainWindowAccounts::checkMailOfflineOffersToGoOnline`                                                                            |
| **Activity:** The details pane shows the selected entry's title, state, time, account, kind, error and the server's or system's own reply, read-only and selectable, and empties without a selection                                 | ![Offscreen tests][offscreen] `test_ActivityLog::detailsTextSaysEverythingKnown`, `test_ActivityDialog::detailsPaneShowsTheError`                                    |
| **Activity:** **Copy Details** and Ctrl+C on the list copy the selected entry's details as plain text; the button is disabled without a selection                                                                                    | ![Offscreen tests][offscreen] `test_ActivityDialog::copyDetails`                                                                                                     |
| **Activity:** The Account column names each entry's account, or **Application**; the account filter lists every account in the log, keeps its choice as entries arrive and returns to **All accounts** when its account's entries go | ![Offscreen tests][offscreen] `test_ActivityLog::accountsAreNamedAndFiltered`, `test_ActivityDialog::accountColumnAndFilter`                                         |
| **Activity:** A note says the history lasts for this session only and how many entries are kept                                                                                                                                      | ![Offscreen tests][offscreen] `test_ActivityDialog::sessionNote`                                                                                                     |
| **Activity:** Clipboard, Ctrl+C and the details pane's accessible name with a screen reader in a Plasma 6 session                                                                                                                    | ![Not validated][not-validated] M14                                                                                                                                  |
| **Activity:** A failed or unavailable virus scan keeps clamd's reply, the socket it tried, the unreadable file or the timeout                                                                                                        | ![Offscreen tests][offscreen] `test_ClamdScanner`, `test_MailSafetyPrompt::unreachableScannerAsksFirst`                                                              |
| **Activity:** Every action a rule's server refuses is listed, and the failed entry itself offers **Open Settings**                                                                                                                   | ![Offscreen tests][offscreen] `test_MailAutomation::refusedRuleActionsAreReported`                                                                                   |
| **Activity:** An IMAP protocol error stays in the log for its account with the server's message after the message box is closed                                                                                                      | ![Offscreen tests][offscreen] `test_MainWindowShell::protocolErrorStaysInTheActivityLog`                                                                             |
| **Activity:** Messages whose text for offline search could not be downloaded leave a failure saying why, with **Retry** for that folder                                                                                              | ![Not validated][not-validated] No window test; the confirmation is a modal message box                                                                              |
| **Configure Notifications:** An account's own **Senders and subjects** choice replaces the one for every account, is saved in its subgroup, and inheriting again removes it                                                          | ![Offscreen tests][offscreen] `test_NewMail::accountContentOverridesTheGeneralChoice`, `test_AutomationSettings`, `test_NotificationsDialog::accountContentOverride` |
| **Configure Notifications:** Hidden senders and subjects leave only the count and folder in the notification text                                                                                                                    | ![Offscreen tests][offscreen] `test_NewMail::previewFollowsThePrivacyChoice`                                                                                         |
| **Configure Notifications:** The preview follows the account, the selected folder, the mode and both content choices as they change, and says when nothing is announced                                                              | ![Offscreen tests][offscreen] `test_NotificationsDialog::previewFollowsTheChoices`                                                                                   |
| **Configure Notifications:** Folders are checked in the account's folder list, without the INBOX or folders that hold only folders; a saved folder the account no longer has stays listed and checked                                | ![Offscreen tests][offscreen] `test_NotificationsDialog::knownFoldersAreChecked`                                                                                     |
| **Configure Notifications:** An account that has not connected lists its saved folders and adds others by name; Enter adds the name rather than closing the dialog                                                                   | ![Offscreen tests][offscreen] `test_NotificationsDialog::editsPerAccount`, `test_NotificationsDialog::knownFoldersAreChecked`                                        |
| **Configure Notifications:** POP3 and JMAP accounts are listed with their choices disabled and a note saying why; what is stored for them is kept                                                                                    | ![Offscreen tests][offscreen] `test_NotificationsDialog::localStoreAccountsCannotBeChanged`, `test_MainWindowShell::mailAutomationFollowsTheWindow`                  |
| **Notify About New Mail:** Disabled with a tooltip and status tip saying why (unified list, POP3 or JMAP account, not connected, no folder, a folder that holds only folders, announcements off), cleared once it is available       | ![Offscreen tests][offscreen] `test_MainWindowShell::mailAutomationFollowsTheWindow` (POP3 and IMAP accounts)                                                        |
| **Configure Notifications:** The preview against a real Plasma notification, and the disabled action's tooltip in a Plasma menu                                                                                                      | ![Not validated][not-validated] ([#492](CAVEATS.md#new-mail-notifications-and-activity)), [M14](ROADMAP.md#m14-real-plasma-session-verification)                     |
| **Notifications page:** Its notes name only what Configure Notifications offers; summaries of 1 to 1440 minutes, as stored                                                                                                           | ![Offscreen tests][offscreen] `test_SettingsDialog::notificationsPointToPlasmaSettings`, `test_NotificationsDialog::summaryIntervalMatchesTheStoredRange`            |
| **Notifications page:** **Plasma Notification Settings…** opens `kcm_notifications` on this application's events; without `kcmshell6` it is disabled with the reason                                                                 | ![Offscreen tests][offscreen] `test_SettingsDialog::notificationsPointToPlasmaSettings` (the launcher is replaced; no process starts)                                |
| **Notifications page:** `kcmshell6 kcm_notifications --args "--notifyrc plasma-impresario"` selecting this application in a Plasma 6 session                                                                                         | ![Not validated][not-validated] ([#492](CAVEATS.md#new-mail-notifications-and-activity))                                                                             |

## Composing, sending and files

### Sending

#### Composing and sending

Caveat: [Composing and sending](CAVEATS.md#composing-and-sending).

| Scenario                                                                                                               | Coverage                                                                                                                                                                    |
| ---------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| The SMTP server refuses the connection                                                                                 | ![Offscreen tests][offscreen] `test_SmtpClient`, fixed in [#364](BUGS.md#bug-sending-hangs-when-the-smtp-connection-fails)                                                  |
| The SMTP server drops the connection during the transaction                                                            | ![Offscreen tests][offscreen] `test_SmtpClient`                                                                                                                             |
| An implicit TLS connection to a plain-text server                                                                      | ![Offscreen tests][offscreen] `test_SmtpClient`                                                                                                                             |
| An untrusted SMTP certificate, accepted or rejected                                                                    | ![Offscreen tests][offscreen] `test_SmtpClient`, fixed in [#366](BUGS.md#bug-an-untrusted-smtp-certificate-cannot-be-accepted)                                              |
| An SMTP certificate whose key changed since it was accepted                                                            | ![Offscreen tests][offscreen] `test_SmtpClient`                                                                                                                             |
| Cancelling sending while the certificate prompt is open                                                                | ![Offscreen tests][offscreen] `test_SmtpClient`                                                                                                                             |
| Answering the composer's certificate prompt against a real server                                                      | ![Not validated][not-validated]                                                                                                                                             |
| The server closes the connection right after `QUIT`                                                                    | ![Offscreen tests][offscreen] `test_SmtpClient`                                                                                                                             |
| From the list to a response: open a message, save an attachment, reply to all but me, then forward it as an attachment | ![Verified][verified] `test_LiveImapCompose`: the answered and forwarded flags are set and each copy is filed in Sent                                                       |
| The outgoing server refuses a new message, then accepts it on Send again                                               | ![Verified][verified] `test_LiveImapCompose`: the composer and its autosaved draft are kept; each attempt files a copy in Sent ([caveat](CAVEATS.md#composing-and-sending)) |
| Sending a forward before the forwarded message has downloaded                                                          | ![Limitation][limitation] Refused until it arrives; Send again ([caveat](CAVEATS.md#composing-and-sending)); ![Not covered][not-covered]                                    |
| Closing an unsent message, saving it as a draft, and opening the draft again                                           | ![Verified][verified] `test_LiveImapCompose`: recipients, subject and text are kept; attachments are not                                                                    |
| The application ends with a composer open                                                                              | ![Verified][verified] `test_LiveImapCompose`: the next start reopens the autosaved message, and sending it removes the autosave                                             |
| Delivery through a real SMTP server                                                                                    | ![Not validated][not-validated] The live test sends through a local sendmail script                                                                                         |
| The sendmail command refuses a message, crashes, or ends without reading all of it                                     | ![Offscreen tests][offscreen] `test_Sendmail`: one error with the command's reason; an exit without the whole message is not sent                                           |
| Message-IDs for an internationalized domain, a missing domain or an IP address literal                                 | ![Offscreen tests][offscreen] `test_Composer_HeaderSafety`: a UUID at the ACE domain, else `localhost`, never the host name                                                 |

#### Outgoing headers and Bcc

Caveat: [Outgoing headers and Bcc](CAVEATS.md#outgoing-headers-and-bcc).

| Scenario                                                                                                | Coverage                                                                                                                                                                                            |
| ------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| A subject, name, address or attachment name with pasted line breaks or control characters               | ![Offscreen tests][offscreen] `test_Composer_HeaderSafety`, `test_Composer_Existing`: no header can be added ([caveat](CAVEATS.md#outgoing-headers-and-bcc))                                        |
| Pasting line breaks into the subject, sender, a recipient, or an identity's name, email or organization | ![Offscreen tests][offscreen] `test_HeaderInputGuard`, `test_MainWindowShell`: the field shows spaces at once and a note names the field ([caveat](CAVEATS.md#outgoing-headers-and-bcc))            |
| A message with Bcc recipients sent through sendmail                                                     | ![Verified][verified] `test_LiveImapCompose`: the delivered data has no Bcc, every recipient is on the envelope, and the Sent copy lists Bcc                                                        |
| Bcc with Send with BURL                                                                                 | ![Offscreen tests][offscreen] `test_Composer_Submission`: BURL is skipped, the message is sent whole without Bcc, and the Sent copy lists Bcc ([caveat](CAVEATS.md#outgoing-headers-and-bcc))       |
| Bcc with the IMAP SENDMAIL Extension                                                                    | ![Offscreen tests][offscreen] `test_Composer_Submission`: after delivery a copy listing Bcc is filed and only the delivered copy is expunged by UID ([caveat](CAVEATS.md#outgoing-headers-and-bcc)) |
| Filing the copy listing Bcc fails after IMAP SENDMAIL delivery                                          | ![Offscreen tests][offscreen] `test_Composer_Submission`: the delivered copy stays in Sent, the reason is logged, and the message counts as sent                                                    |

#### Persistent outbox

Caveat: [Persistent outbox](CAVEATS.md#persistent-outbox).

| Scenario                                                                                          | Coverage                                                                                                                                                                                          |
| ------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Sending while the account is offline, then restarting before it comes online                      | ![Offscreen tests][offscreen] `test_MainWindowAccounts`, `test_Composer_Outbox`: the message waits in the outbox and survives the restart ([caveat](CAVEATS.md#persistent-outbox))                |
| A queued reply or forward accepted by the server                                                  | ![Offscreen tests][offscreen] `test_Composer_Outbox::testMarksFollowUpAfterSend`: the outbox publishes the saved follow-up target and asks IMAP to add `\Answered` or `$Forwarded` once delivered |
| The server accepts a message but filing the Sent copy fails, or the application ends while filing | ![Offscreen tests][offscreen] `test_Composer_Outbox`: only filing is retried; the message is never submitted again                                                                                |
| The application ends, or the server stops answering, while a queued message is being sent         | ![Offscreen tests][offscreen] `test_Composer_Outbox`, `test_OutboxDialog`: the message waits as Interrupted, and Send Again asks first                                                            |
| The server permanently refuses a queued message, such as an unknown recipient                     | ![Offscreen tests][offscreen] `test_Composer_Outbox`, `test_OutboxDialog`: it becomes a draft with the server's reason; without a writable drafts folder it stays as Refused                      |
| A queued message fails with a temporary error, or no password is stored                           | ![Offscreen tests][offscreen] `test_Composer_Outbox`: retried with a growing delay of up to 30 minutes, and at once when the account comes online                                                 |
| Several queued messages for one account                                                           | ![Offscreen tests][offscreen] `test_Composer_Outbox`: sent one at a time, oldest first                                                                                                            |
| Sending from the outbox through a real SMTP server and filing in a real Sent folder               | ![Not validated][not-validated]                                                                                                                                                                   |

### Files handed over by file managers

Caveat: [Files handed over by file
managers](CAVEATS.md#files-handed-over-by-file-managers).

| Scenario                                                                                                                                                               | Coverage                                                                                             |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------- |
| Files handed over in a `mailto:` URL built like KDE's e-mail launcher, with spaces, `%`, `&`, `#` and non-ASCII names, `attach` and `attachment` items, and duplicates | ![Offscreen tests][offscreen] `test_Composer_AttachmentRequests`                                     |
| Missing, folder, dangling link, device, unreadable, relative, hidden and system files, also through links, from a URL and from the command line                        | ![Offscreen tests][offscreen] `test_Composer_AttachmentRequests` (unreadable files skipped as root)  |
| A handoff attaching some files and listing refused ones, sending them, the D-Bus call with and without a URL, and a link in a message that may not attach files        | ![Verified][verified] `test_LiveImapCompose`                                                         |
| A second start with `--attach` and a `mailto:` handing a file to the running window, which sends it                                                                    | ![Verified][verified] `integrations` [desktop scenario](quality/e2e-coverage.md#scenarios), plain Qt |
| Sharing by e-mail from Dolphin and Plasma Opus, the XDG Email portal, a second start with `--attach`, and cancelling the draft                                         | ![Not validated][not-validated] ([caveat](CAVEATS.md#files-handed-over-by-file-managers))            |

### Files fetched from other computers

Caveat: [Files fetched from other
computers](CAVEATS.md#files-fetched-from-other-computers).

| Scenario                                                                                                                                                                        | Coverage                                                                                  |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------- |
| Remote URLs from the command line and a `mailto:` URL, loopback hosts, `trash:` and unknown protocols, non-file URLs, duplicates, and credentials stripped from shown addresses | ![Offscreen tests][offscreen] `test_Composer_AttachmentRequests`                          |
| A fetched file's private copy, its caption and tooltip while fetching, sending it once fetched, and removing the copy with its attachment, its composer or after a crash        | ![Offscreen tests][offscreen] `test_Composer_AttachmentRequests`, `test_PrivateFiles`     |
| Fetching over HTTP with credentials in the URL, a missing file, a stalled file cancelled, sending refused while fetching, and a web link pasted as text                         | ![Verified][verified] `test_LiveImapCompose` (loopback HTTP server)                       |
| SFTP, SMB and WebDAV, password prompts, and drags of remote files from Dolphin or Plasma Opus                                                                                   | ![Not validated][not-validated] ([caveat](CAVEATS.md#files-fetched-from-other-computers)) |

### Saved files in the file manager

**Show in Folder** and File Search. Caveat: [Saved files in the file
manager](CAVEATS.md#saved-files-in-the-file-manager).

| Scenario                                                                                                                                                                                                                                                                                                                                 | Coverage                                                                                                          |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------- |
| **Attachments:** **Show in Folder** after saving an attachment, the file URL handed to the file manager, an unreachable file manager and a file removed since                                                                                                                                                                            | ![Verified][verified] `test_LiveImapCompose` (file manager replaced)                                              |
| **Attachments:** **Show in Folder** with Dolphin and Plasma Opus, without the FileManager1 service, and from a separate message window                                                                                                                                                                                                   | ![Not validated][not-validated] ([caveat](CAVEATS.md#saved-files-in-the-file-manager))                            |
| **Saved files:** File Search not installed or turned off, the home folder by default, the closest included or excluded folder deciding with an exclusion winning a tie, hidden folders with and without indexing them, names-only indexing, `~` in paths, both search URLs with `&`, `+`, `#` and quotes, and the remembered save folder | ![Offscreen tests][offscreen] `test_FileSearch`                                                                   |
| **Saved files:** An indexed folder inside a folder that is not indexed or is excluded, an excluded one inside it, and a folder whose name only starts like it                                                                                                                                                                            | ![Offscreen tests][offscreen] `test_FileSearch`                                                                   |
| **Saved files:** The wording of what File Search is set to index, and an indexed folder inside offering **Search Index** with **Live Search** as the default                                                                                                                                                                             | ![Offscreen tests][offscreen] `test_SavedFilesSearchDialog`                                                       |
| **Saved files:** Each coverage notice, **Live Search** becoming **Open Folder** without the `filenamesearch` worker, the notice refreshing when the dialog is activated, the URLs opened, **Find Saved Copies…** in the attachment panel and **Find Saved Files…** in the **Mailbox** menu                                               | ![Offscreen tests][offscreen] `test_SavedFilesSearchDialog`, `test_AttachmentPanel` and `test_MainWindowAccounts` |
| **Saved files:** The `baloosearch:` URL compared with Baloo's `Query::toSearchUrl()` and read back by `Query::fromSearchUrl()`                                                                                                                                                                                                           | ![Verified][verified] one-off check against Baloo 6 in the dev container; ![Not covered][not-covered]             |
| **Saved files:** Dolphin and Plasma Opus opening both URLs, files saved minutes before the search, exclude filters, removable and network folders, and a real Plasma session                                                                                                                                                             | ![Not validated][not-validated] ([caveat](CAVEATS.md#search))                                                     |

### Saving unsent messages at session end

Caveat: [Saving unsent messages at session
end](CAVEATS.md#saving-unsent-messages-at-session-end).

| Scenario                                                                                                     | Coverage                                                                                     |
| ------------------------------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------- |
| Only edited, unsent composers saved, without asking; nothing written again until the message changes         | ![Offscreen tests][offscreen] `test_MainWindowShell`                                         |
| A message saved at session end reopens with its subject from the cache                                       | ![Offscreen tests][offscreen] `test_MainWindowShell`                                         |
| Deleting a focused composer while the application follows focus                                              | ![Offscreen tests][offscreen] `test_MainWindowShell`                                         |
| X11 session manager save request, `SIGTERM`, a Wayland logout with a composer open, and a message being sent | ![Not validated][not-validated] ([caveat](CAVEATS.md#saving-unsent-messages-at-session-end)) |

### Portal file chooser

Caveat: [Portal file chooser](CAVEATS.md#portal-file-chooser).

| Scenario                                                                                                                                                                          | Coverage                                                                   |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------- |
| Portal options for one file, several files and a folder, with filters and a local starting folder; remote starting folders not passed on                                          | ![Offscreen tests][offscreen] `test_FileChooser`                           |
| Chosen, cancelled and other responses; relative URIs dropped; the window disabled until the answer, and a window disabled before staying so                                       | ![Offscreen tests][offscreen] `test_FileChooser`                           |
| No portal on the bus, no bus at all, an older portal asked for a folder, and the KDE dialog's filter string                                                                       | ![Offscreen tests][offscreen] `test_FileChooser`                           |
| Plasma's and Plasma Opus's portals on Wayland and X11, the parent window handle, closing the request when the app quits, kio-fuse paths and a second app window during the dialog | ![Not validated][not-validated] ([caveat](CAVEATS.md#portal-file-chooser)) |

## Plasma and desktop services

### Desktop integration

Running in the background, starting after login and architecture boundaries.
Caveat: [Desktop integration](CAVEATS.md#desktop-integration).

| Scenario                                                                                                                                                    | Coverage                                                                               |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------- |
| **Background:** Closing the window quits by default, also while the tray icon is shown                                                                      | ![Offscreen tests][offscreen] `test_MainWindowShell`                                   |
| **Background:** Closing hides the window while running in the background, and the application keeps running                                                 | ![Offscreen tests][offscreen] `test_MainWindowShell`                                   |
| **Background:** Starting the application again while its window is hidden shows the running window                                                          | ![Not validated][not-validated]                                                        |
| **Background:** Running in the background with the tray icon off, or no system tray available                                                               | ![Not validated][not-validated] ([caveat](CAVEATS.md#desktop-integration))             |
| **Background:** A close notice dismissed before running in the background existed                                                                           | ![Not validated][not-validated] ([caveat](CAVEATS.md#desktop-integration))             |
| **Login:** **Start after login** stays off and disabled until running in the background is on, and turns off with it                                        | ![Offscreen tests][offscreen] `test_AccountSettingsDialog`                             |
| **Login:** The autostart entry quotes a program path with spaces, quotes and `%`, and carries the profile                                                   | ![Offscreen tests][offscreen] `test_BackgroundRunning`                                 |
| **Login:** Turning it off keeps an autostart entry of the same name written by someone else                                                                 | ![Offscreen tests][offscreen] `test_BackgroundRunning`                                 |
| **Login:** An autostart folder that cannot be written                                                                                                       | ![Offscreen tests][offscreen] `test_BackgroundRunning`; the warning dialog is not      |
| **Login:** `--background` from an entry left after running in the background was turned off shows the window                                                | ![Offscreen tests][offscreen] `test_BackgroundRunning`                                 |
| **Login:** Two profiles that both turn on starting after login                                                                                              | ![Not validated][not-validated] ([caveat](CAVEATS.md#desktop-integration))             |
| **Login:** A Flatpak or Snap sandbox, with the portal accepting, refusing or missing                                                                        | ![Not validated][not-validated] Request options only: `test_BackgroundRunning`         |
| **Login:** Logging in to a real Plasma session with the entry in place                                                                                      | ![Not validated][not-validated] [M14](ROADMAP.md#m14-real-plasma-session-verification) |
| **Boundaries:** The mail core includes and links no KDE desktop service; KItemModels and KFileMetaData are allowed                                          | ![Offscreen tests][offscreen] `test_ArchitectureBoundaries`                            |
| **Boundaries:** Files built into `DesktopServices` and plugins exempt; KConfig includes and KConfig, D-Bus and `DesktopServices` links in the core reported | ![Offscreen tests][offscreen] `test_ArchitectureBoundaries_*` fixtures                 |

Other desktop services have their own sections: [window
activation](#window-activation-for-requests), [session
end](#saving-unsent-messages-at-session-end), [portal file
chooser](#portal-file-chooser), [task manager
count](#unread-count-on-the-task-manager), [Plasma Search](#plasma-search-mail),
[widgets](#plasma-widgets), [file
handover](#files-handed-over-by-file-managers), [remote
files](#files-fetched-from-other-computers), [sleep and
notices](#system-sleep-and-account-notifications), [junk and
scanning](#junk-and-attachment-safety) and [outbound
calls](#external-services-and-outbound-calls).

### Window activation for requests

Caveat: [Window activation for
requests](CAVEATS.md#window-activation-for-requests).

| Scenario                                                                                                                  | Coverage                                                                              |
| ------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------- |
| Tokens from `XDG_ACTIVATION_TOKEN` or `DESKTOP_STARTUP_ID`; empty, overlong and space or control-character tokens ignored | ![Offscreen tests][offscreen] `test_ActivationToken`                                  |
| A token used once, replaced by a newer one, dropped after 20 seconds, and dropped when the clock is set back              | ![Offscreen tests][offscreen] `test_ActivationToken`                                  |
| Plasma Search's token handed over before `Run`, directly and over a peer-to-peer D-Bus connection                         | ![Offscreen tests][offscreen] `test_KRunnerBridge`                                    |
| A hidden main window shown for a request, and the composer shown for a `mailto:` request, each using up the token         | ![Offscreen tests][offscreen] `test_MainWindowShell`                                  |
| Second launches over the session bus, notification tokens, Wayland and X11, and windows on other desktops or Activities   | ![Not validated][not-validated] ([caveat](CAVEATS.md#window-activation-for-requests)) |

### Unread count on the task manager

Caveat: [Unread count on the task
manager](CAVEATS.md#unread-count-on-the-task-manager).

| Scenario                                                                                                         | Coverage                                                                                |
| ---------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------- |
| Unknown counts skipped, the total capped instead of wrapping, and nothing unread hiding the count                | ![Offscreen tests][offscreen] `test_DesktopFeedback`                                    |
| Only the count and its visibility sent; sent only on change; the first count always sent                         | ![Offscreen tests][offscreen] `test_DesktopFeedback`                                    |
| The signal received with its properties over a peer-to-peer D-Bus connection; the setting on by default and kept | ![Offscreen tests][offscreen] `test_DesktopFeedback`                                    |
| A window with an offline account clearing the count at start                                                     | ![Offscreen tests][offscreen] `test_MainWindowShell`                                    |
| Two accounts with 2 and 1 unread in their inboxes showing 3                                                      | ![Verified][verified] `test_LiveImapAccounts`                                           |
| Plasma's task manager on Wayland and X11, an uninstalled build, and the count after quitting                     | ![Not validated][not-validated] ([caveat](CAVEATS.md#unread-count-on-the-task-manager)) |

### Plasma Search mail

Caveat: [Plasma Search mail](CAVEATS.md#plasma-search-mail).

| Scenario                                                                                                                                                               | Coverage                                                                  |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------- |
| Words under three letters, repeated words in any case, words counted in characters, and at most eight words                                                            | ![Offscreen tests][offscreen] `test_PlasmaSearch`                         |
| Match IDs with slashes, spaces, `%` and non-ASCII names round-tripping; malformed, non-canonical, zero and out-of-range IDs refused                                    | ![Offscreen tests][offscreen] `test_PlasmaSearch`                         |
| Subject and sender matched but not message text, every word required, newest first across accounts, undated last, the limit, and folders without a UIDVALIDITY skipped | ![Offscreen tests][offscreen] `test_SearchIndex`, `test_PlasmaSearch`     |
| The `org.kde.krunner1` signatures, matches, no actions, opening only with the default action, over a peer-to-peer D-Bus connection                                     | ![Offscreen tests][offscreen] `test_KRunnerBridge`                        |
| Off by default and saved from **Settings › General**; no matches while off                                                                                             | ![Offscreen tests][offscreen] `test_AccountSettingsDialog`                |
| Matches from the indexed account only, the sender and date on the second line, nothing for body words, and choosing a match opening the message                        | ![Verified][verified] `test_LiveImapSearch`                               |
| KRunner reading the plugin, a named profile, the app not running, and Wayland raising the window                                                                       | ![Not validated][not-validated] ([caveat](CAVEATS.md#plasma-search-mail)) |

### Plasma widgets

Caveat: [Plasma widgets](CAVEATS.md#plasma-widgets).

| Scenario                                                                                                                                                                                                              | Coverage                                                              |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Counts shared by default; nothing, senders and subjects saved and read back; an unknown stored value sharing nothing; subjects left out, not empty, while only senders are shared                                     | ![Offscreen tests][offscreen] `test_MailStatus`                       |
| The newest unread mail across two indexed accounts, read and deleted mail left out, undated last, INBOX in any case, other folders by exact name, account filters, the limit, and an account without an index skipped | ![Offscreen tests][offscreen] `test_MailStatus`                       |
| The `aa{sv}` replies, missing handlers answering empty, bursts of changes sent as one `Changed`, over a peer-to-peer D-Bus connection                                                                                 | ![Offscreen tests][offscreen] `test_MailStatusBridge`                 |
| The application not running, starting and stopping; filters and the message limit; failed and late answers; a changed service; actions carrying the activation token                                                  | ![Offscreen tests][offscreen] `test_MailStatusClient`                 |
| Notices for a stopped, silent or non-sharing application; messages, counts when no message can be shown, an empty subject; Left, Right, Enter and Space; paging and pausing                                           | ![Offscreen tests][offscreen] `test_PlasmaWidgetViews`                |
| Two accounts, the INBOX count matching the folder list, the unread rows of the INBOX as the newest unread mail, account and folder filters, the limit, and opening a message from its ID, on a live server            | ![Verified][verified] `test_LiveImapSearch`                           |
| Both widgets on a panel and the desktop in Plasma 6, reduced motion, small panels, starting the application from a widget, and a second profile                                                                       | ![Not validated][not-validated] ([caveat](CAVEATS.md#plasma-widgets)) |

### Contacts from the address book

The Contacts panel. Caveat: [Contacts from the address
book](CAVEATS.md#contacts-from-the-address-book).

| Scenario                                                                                                                                                | Coverage                                                                              |
| ------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------- |
| Known and unknown addresses with the address book's name, organization and photo, accessible descriptions, and open or add for the current contact      | ![Offscreen tests][offscreen] `test_ContactPanelAddressBook`                          |
| Changing the message while lookups run, answers for the previous message ignored even for the same address, and a changed address book looked up again  | ![Offscreen tests][offscreen] `test_ContactPanelAddressBook`                          |
| No address book, one without contact details, and one that cannot add contacts                                                                          | ![Offscreen tests][offscreen] `test_ContactPanelAddressBook`, `test_EmbeddedPanels`   |
| abook addresses in any case, a second address of a contact, photos next to the address book or at a local path, and photos given as a URL or over 2 MiB | ![Offscreen tests][offscreen] `test_ContactPanelAddressBook`                          |
| Akonadi lookups, the contact viewer and the add dialog against an Akonadi server                                                                        | ![Not validated][not-validated] ([caveat](CAVEATS.md#contacts-from-the-address-book)) |

### My Day calendars and follow-up mail

Caveat: [My Day calendars and follow-up
mail](CAVEATS.md#my-day-calendars-and-follow-up-mail).

| Scenario                                                                                                                                                                                  | Coverage                                                                                   |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------ |
| Events, tasks and messages in time order, overdue tasks, the event now or next, and counts in the condensed footer                                                                        | ![Offscreen tests][offscreen] `test_Agenda`, `test_AgendaPanel`                            |
| Days with a daylight-saving change (Berlin and Santiago) and the day changing at midnight while the panel is shown                                                                        | ![Offscreen tests][offscreen] `test_Agenda`, `test_AgendaPanel`                            |
| Meeting links in a location or description: in sentences, parentheses or angle brackets, in upper case, without a host and with other schemes                                             | ![Offscreen tests][offscreen] `test_Agenda`                                                |
| Flagged and `$TODO` mail from a real search index, deleted mail, flags changed in the shown folder, the same folder name in another account, and a shown folder whose UIDVALIDITY changed | ![Offscreen tests][offscreen] `test_Agenda`, `test_SearchIndex`                            |
| No calendars, calendars still loading, keyboard actions, Join and accessible names                                                                                                        | ![Offscreen tests][offscreen] `test_AgendaPanel`                                           |
| Opening a follow-up message from another folder or account, and one deleted on the server                                                                                                 | ![Not validated][not-validated] ([caveat](CAVEATS.md#my-day-calendars-and-follow-up-mail)) |
| Akonadi events, recurring events and tasks, meeting links in conference data or the event URL, and the KOrganizer or Merkuro hand-off                                                     | ![Not validated][not-validated] ([caveat](CAVEATS.md#my-day-calendars-and-follow-up-mail)) |

### Messages to calendar and notes

Caveat: [Messages to calendar and
notes](CAVEATS.md#messages-to-calendar-and-notes).

| Scenario                                                                                                        | Coverage                                                                            |
| --------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------- |
| Events are valid iCalendar starting on the next hour; notes are new Markdown files; old event files are removed | ![Offscreen tests][offscreen] `test_MailToProductivity`                             |
| **Save as Note** is offered only with a notes folder                                                            | ![Offscreen tests][offscreen] `test_MainWindowShell`                                |
| The calendar application and Marknote opening what was handed over                                              | ![Not validated][not-validated] ([#499](CAVEATS.md#messages-to-calendar-and-notes)) |

### Nextcloud files and share links

Caveat: [Nextcloud files and share
links](CAVEATS.md#nextcloud-files-and-share-links).

| Scenario                                                                                    | Coverage                                                                                                                                                                          |
| ------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Signing in with an app password, then the user's name and free storage                      | ![Verified][verified] `test_LiveNextcloud` against Nextcloud 34; ![Offscreen tests][offscreen] `test_NextcloudDialogs` covers Login Flow v2                                       |
| A folder shared with the user for reading only                                              | ![Verified][verified] `test_LiveNextcloud`: listed as shared and not writable; saving there is refused with **Retry**                                                             |
| Saving an attachment whose name exists, or whose name holds `../`                           | ![Verified][verified] `test_LiveNextcloud`: the first file is kept, the copy gets a numbered name, and the file stays in the chosen folder                                        |
| Saving the attachment of a local-account message, as POP3 and JMAP keep them                | ![Verified][verified] `test_LiveNextcloud`: read through the mail model, saved and fetched back unchanged                                                                         |
| Storage full, or a file removed on the server                                               | ![Verified][verified] `test_LiveNextcloud`: each has its own message                                                                                                              |
| Links with a password and expiry, without either, and one shared by another user            | ![Verified][verified] `test_LiveNextcloud`: described as the user's own or as unknown                                                                                             |
| The server unreachable, as when offline                                                     | ![Verified][verified] `test_LiveNextcloud`: transfers say the server could not be reached and the links could not be checked ([#515](CAVEATS.md#nextcloud-files-and-share-links)) |
| An app password revoked on the server                                                       | ![Verified][verified] `test_LiveNextcloud`: refused, and the account asks to connect again                                                                                        |
| A window closed while its transfer runs                                                     | ![Offscreen tests][offscreen] `test_NextcloudDialogs`: the activity entry shows it stopped                                                                                        |
| A large file, or a server that limits upload size                                           | ![Limitation][limitation] The whole file is held in memory ([#515](CAVEATS.md#nextcloud-files-and-share-links)); upload limits not validated; ![Not covered][not-covered]         |
| A KDE Online Accounts Nextcloud account whose login name differs from its user ID           | ![Limitation][limitation] Compile-verified only ([#515](CAVEATS.md#nextcloud-files-and-share-links)); ![Not covered][not-covered]                                                 |
| Hosted Nextcloud providers, and a share link handed over by Plasma Opus in a Plasma session | ![Not validated][not-validated] M14                                                                                                                                               |

## Interface, settings and appearance

### Interface and embedded panels

Window layout, <kbd>F6</kbd> navigation and panel placement.

| Scenario                                                                                                                                                                                                                            | Coverage                                                                                                                                                                           |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Interface:** Narrow windows, display scaling, RTL locales and high-contrast modes                                                                                                                                                 | ![Not validated][not-validated]                                                                                                                                                    |
| **Interface:** The reader shows a horizontal scroll bar and clips the right end of the header, such as the date, at 1066 and 1560 pixels wide; its width allowance for the scroll area may not match the style's frames and margins | ![Not validated][not-validated] seen in the [scenario screenshots](quality/e2e-coverage.md#found-while-running-the-scenarios) with plain Qt; check with Breeze in a Plasma session |
| **Interface:** The main window returns to its earlier size when the first message opens after a resize                                                                                                                              | ![Not validated][not-validated] seen under Xvfb and Openbox in the [scenarios](quality/e2e-coverage.md#found-while-running-the-scenarios); check in a Plasma Wayland session       |
| **Interface:** Upgrading with pane sizes saved before the shell, including a folder tree on the right                                                                                                                               | ![Offscreen tests][offscreen] `test_MainWindowShell` (compact and wide layouts)                                                                                                    |
| **Navigation:** <kbd>F6</kbd> focus cycling with hidden or collapsed panes                                                                                                                                                          | ![Offscreen tests][offscreen] `test_MainWindowAccounts`                                                                                                                            |
| **Navigation:** <kbd>F6</kbd> focus cycling with the header region shown                                                                                                                                                            | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                               |
| **Navigation:** <kbd>F6</kbd> order with the folder tree on the right and in right-to-left layouts                                                                                                                                  | ![Offscreen tests][offscreen] `test_MainWindowAccounts`                                                                                                                            |
| **Navigation:** <kbd>F6</kbd> order with panels in the right column and the footer                                                                                                                                                  | ![Verified][verified] `test_LiveImapPanels`                                                                                                                                        |
| **Navigation:** <kbd>Escape</kbd> from the reader or a panel back to the message list                                                                                                                                               | ![Offscreen tests][offscreen] `test_MainWindowAccounts`, ![Verified][verified] `test_LiveImapPanels`                                                                               |
| **Navigation:** The Menu key and single-key triage in the message list                                                                                                                                                              | ![Verified][verified] `test_LiveImapPanels` (the Menu key's context event is sent directly offscreen)                                                                              |
| **Embedded panels:** Swapping sidebar sides with panels in both columns                                                                                                                                                             | ![Not validated][not-validated]                                                                                                                                                    |
| **Embedded panels:** One-panel layout with side-column panels                                                                                                                                                                       | ![Not validated][not-validated]                                                                                                                                                    |
| **Embedded panels:** Moving a hidden panel                                                                                                                                                                                          | ![Not validated][not-validated]                                                                                                                                                    |
| **Embedded panels:** Empty side columns or footer                                                                                                                                                                                   | ![Offscreen tests][offscreen] `test_MainWindowDensity`                                                                                                                             |
| **Embedded panels:** A short window with several panels in one column                                                                                                                                                               | ![Not validated][not-validated]                                                                                                                                                    |
| **Embedded panels:** A panel dragged past two thirds of its column (capped when the region is next fitted)                                                                                                                          | ![Not validated][not-validated]                                                                                                                                                    |

Panel contents have their own sections: [Server settings
discovery](#server-settings-discovery), [Related messages and message details
panels](#related-messages-and-message-details-panels),
[Conversations](#conversations), [Contacts from the address
book](#contacts-from-the-address-book), [My Day calendars and follow-up
mail](#my-day-calendars-and-follow-up-mail) and [Accessibility and
theming](#accessibility-and-theming).

### Accessibility and theming

Caveat: [Accessibility and theming](CAVEATS.md#accessibility-and-theming).

| Scenario                                                                                                                                                             | Coverage                                                                                                                                                                         |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| A theme's `-symbolic` icon chosen first, the theme winning over a bundled copy, a bundled copy filling a gap and the fallback when nothing matches                   | ![Offscreen tests][offscreen] `test_Accessibility`                                                                                                                               |
| Positive, neutral and negative field and text colors from the color scheme, and the warning style sheet                                                              | ![Offscreen tests][offscreen] `test_Accessibility`                                                                                                                               |
| Contrast ratios, readable text on light and dark fills, and selected tag text that stays readable on any tag color                                                   | ![Offscreen tests][offscreen] `test_Color`, `test_Accessibility`                                                                                                                 |
| The address expander reached with Tab, opened with Return and Enter, showing its focus and named for its state; address links taking the keyboard                    | ![Offscreen tests][offscreen] `test_Accessibility`                                                                                                                               |
| Every visible focusable button, field, list and spin box in the main window having an accessible name                                                                | ![Offscreen tests][offscreen] `test_MainWindowShell`                                                                                                                             |
| The audit at scale factors 1, 1.25, 1.5, 1.75, 2 and 3 and right to left; group collapse with the mirrored arrow keys                                                | ![Offscreen tests][offscreen] `test_AccessibilityAudit -reverse`, `test_MainWindowAccounts::groupingAndRelevanceOffline` ([environments](quality/environments.md#accessibility)) |
| Account settings of an IMAP, a POP3 and a JMAP account each showing its server page with every control named, even when the account asks for a password as it starts | ![Offscreen tests][offscreen] `test_AccessibilityAudit::dialogControlsHaveNames`                                                                                                 |
| No two actions sharing a window-wide sequence, including actions disabled until a folder is open or a message is selected                                            | ![Offscreen tests][offscreen] `test_AccessibilityAudit::shortcutsOfDisabledActionsAreDistinct`                                                                                   |
| The reader with a live message open, every panel filled and spread over the columns and footer, and the connected account's settings, with every control named       | ![Verified][verified] `test_LiveImapPanels`                                                                                                                                      |
| A protocol log source label holding markup shown as text                                                                                                             | ![Offscreen tests][offscreen] `test_Accessibility::protocolLogShowsSourceLabelsAsText`                                                                                           |
| Every pane readable at device pixel ratios 1.25, 1.5 and 2                                                                                                           | ![Offscreen tests][offscreen] `test_LayoutReadabilityScaled125`, `test_LayoutReadabilityScaled150`, `test_LayoutReadabilityScaled`                                               |
| A build without Qt WebEngine linking, its suite passing, and next or previous unread and message working from the list alone                                         | ![Offscreen tests][offscreen] every optional feature off ([environments](quality/environments.md#optional-dependencies))                                                         |
| Orca, keyboard-only use, high-contrast schemes, compositor scaling, right-to-left translations and loaded translations in Plasma                                     | ![Not validated][not-validated] ([caveat](CAVEATS.md#accessibility-and-theming))                                                                                                 |

### Settings, tabs and keyboard

#### Settings and workspaces

Caveat: [Settings and workspaces](CAVEATS.md#settings-and-workspaces).

| Scenario                                                                                                                                                                                                                                                                                                                                 | Coverage                                                                                                                                                                                                                                              |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| A folder value wins over its account, an account value over the application, and settings skip layers they do not allow or values of the wrong type                                                                                                                                                                                      | ![Offscreen tests][offscreen] `test_SettingsSchema`                                                                                                                                                                                                   |
| Optional features are off by default and preferences keep their schema defaults                                                                                                                                                                                                                                                          | ![Offscreen tests][offscreen] `test_SettingsSchema`, `test_SettingsStore`                                                                                                                                                                             |
| Profile preferences move to KConfig once: an empty profile, values already in KConfig, invalid values, a reset after the move and the profile left unchanged                                                                                                                                                                             | ![Offscreen tests][offscreen] `test_SettingsStore`                                                                                                                                                                                                    |
| An upgrade with several profiles, each with different values for the same preference                                                                                                                                                                                                                                                     | ![Not validated][not-validated] ([#496](CAVEATS.md#settings-and-workspaces))                                                                                                                                                                          |
| Account and folder overrides persist, stay apart between accounts, follow folder renames and are removed when the last folder value is cleared                                                                                                                                                                                           | ![Offscreen tests][offscreen] `test_SettingsStore`, `test_SettingsDialog`                                                                                                                                                                             |
| An override row's note tells a value set for this account or folder from one inherited from the account, the application settings or the application default; its number editor takes its range and unit from the schema                                                                                                                 | ![Offscreen tests][offscreen] `test_SettingsSchema`, `test_SettingsDialog`                                                                                                                                                                            |
| The Reading page counts the saved overrides of existing accounts and their folders ("Replaced for 2 accounts and 1 folder"), recounts when shown again, and **Show Overrides…** opens the Accounts page; overrides not saved yet are not counted                                                                                         | ![Offscreen tests][offscreen] `test_SettingsStore`, `test_SettingsSchema`, `test_SettingsDialog`, `test_AccountSettingsDialog_showOverridesOpensTheAccountsGroup`                                                                                     |
| An account that is not connected lists only the folders that already have settings, and the Accounts page says to connect it; the page points to Configure Notifications for per-account and per-folder announcements                                                                                                                    | ![Offscreen tests][offscreen] `test_SettingsDialog`                                                                                                                                                                                                   |
| Account Settings names its account above the tabs, with an accessible name, and points to Application › Settings… for the whole application; the application's dialog has no such note                                                                                                                                                   | ![Offscreen tests][offscreen] `test_AccountSettingsDialog_accountSettingsSayWhichAccountTheyApplyTo`                                                                                                                                                  |
| An unavailable calendar, notes folder or Activity Manager disables its settings with the reason and keeps their values; saving notes to the workspace's folder and a workspace's activity list say why too                                                                                                                               | ![Offscreen tests][offscreen] `test_SettingsDialog`, `test_SettingsStore`                                                                                                                                                                             |
| The settings search finds a group by the text of its options (labels, buttons, section titles, choices, hints), ignoring case, accents, accelerators and punctuation; several words must all match                                                                                                                                       | ![Offscreen tests][offscreen] `test_SettingsSearch`, `test_SettingsDialog`, `test_AccountSettingsDialog_settingsSearchFindsOptionsOnTheirGroups`                                                                                                      |
| A search without matches hides every group and says so with the words searched; clearing it lists every group again                                                                                                                                                                                                                      | ![Offscreen tests][offscreen] `test_SettingsDialog`, `test_AccountSettingsDialog_settingsSearchFindsOptionsOnTheirGroups`                                                                                                                             |
| A drop-down list with more than ten choices narrows to the choices that contain the typed text, ignoring case, and a typed name that matches no choice reverts to the previous choice on Return or when the box is left                                                                                                                  | ![Offscreen tests][offscreen] `test_SettingsDialog` (`typingNarrowsLongChoiceLists`)                                                                                                                                                                  |
| A long account list and its folder names stay responsive: the dialog keeps up with changes of account and with typing in the settings search                                                                                                                                                                                             | ![Offscreen tests][offscreen] `test_SettingsDialog` (`largeAccountListsStayResponsive`)                                                                                                                                                               |
| A setting changed in the dialog is in KConfig and in a new dialog after Save, and unchanged in both after Cancel                                                                                                                                                                                                                         | ![Offscreen tests][offscreen] `test_SettingsStore`, `test_AccountSettingsDialog_applicationSettingsAreSavedOrCancelled`                                                                                                                               |
| Apply saves every page and keeps the dialog open with its buttons and pages enabled again; a later Cancel drops only what changed after Apply; Save, Apply and Cancel say so in their tooltips, and Account Settings offers Save and Cancel without Apply                                                                                | ![Offscreen tests][offscreen] `test_SettingsDialog` (`applySavesWithoutClosingAndCancelKeepsIt`, `accountSettingsSaveAndCancelExplainThemselves`)                                                                                                     |
| A live Themes preview goes back to the saved appearance on Cancel or when the page closes unsaved; after Apply, Cancel keeps the applied appearance and drops only the later preview                                                                                                                                                     | ![Offscreen tests][offscreen] `test_SettingsDialog` (`cancelledThemePreviewGoesBack`, `cancelRestoresThePreviewedAppearanceButKeepsApplied`)                                                                                                          |
| Configure Notifications, Plasma Notification Settings, Clear Search History, Manage Index, Nextcloud Connect and Disconnect, and keymap Import and Undo Import each have a note, read with the control, that Cancel does not undo them; controls which wait for Save have none                                                           | ![Offscreen tests][offscreen] `test_SettingsDialog` (`immediateControlsSayCancelKeepsThem`)                                                                                                                                                           |
| Save or Apply when the settings file cannot be written, such as a read-only file, a folder with the file's name, a file in the way of its folder or an unreadable format, keeps the dialog open and names the file and reason in a notice above the buttons; the rejected values stay pending until Cancel or Reload and are not on disk | ![Offscreen tests][offscreen] `test_SettingsSaving`, `test_SettingsDialog` (`saveFailureKeepsTheDialogOpenAndSaysWhy`)                                                                                                                                |
| A settings file changed by another program while the dialog is open shows a notice with **Reload** and **Keep My Changes**; Reload shows the saved values, Keep My Changes keeps the edits and the next Save replaces the outside values; a change this dialog saved itself is not reported                                              | ![Offscreen tests][offscreen] `test_SettingsDialog` (`changeOutsideTheDialogOffersReloadAndKeep`, `changeOutsideTheDialogReloadsTheSavedValues`), `test_SettingsSaving` (`externalChangeIsReportedButOwnWriteIsNot`, `ownWriteIsNotAnExternalChange`) |
| An account whose IMAP or SMTP host is empty marks the field with a warning until a host is typed, and the tooltip names the missing hostname; typing clears the mark                                                                                                                                                                     | ![Offscreen tests][offscreen] `test_SettingsDialog` (`accountSettingsMarksAnEmptyHostUntilTyped`, `fieldProblemMarkClearsWhenTyped`)                                                                                                                  |
| Controls disabled by another setting say what turns them on in their tooltip: Vim mode and key hints, a workspace that is not selected, or a notification or Nextcloud action that the session does not offer                                                                                                                            | ![Not validated][not-validated] No test reads these tooltips yet; the text is in `SettingsGroups.cpp`                                                                                                                                                 |
| A problem on a page other than the one shown: the dialog switches to that page and shows the marked field                                                                                                                                                                                                                                | ![Not validated][not-validated] The group-switch branch of `showProblemPage` is not covered by a test                                                                                                                                                 |
| Unticking **Preview changes in the window** still previews the appearance rather than reverting it; Cancel reverts it                                                                                                                                                                                                                    | ![Not validated][not-validated] Known; the checkbox does not yet stop the live preview                                                                                                                                                                |
| The external-change notice, the save-failure notice and the warning mark on a field in a Plasma 6 session, including the screen reader's reading of them                                                                                                                                                                                 | ![Not validated][not-validated] [M14](ROADMAP.md#m14-real-plasma-session-verification)                                                                                                                                                                |
| A page that is not valid on Apply keeps the dialog open on that page                                                                                                                                                                                                                                                                     | ![Not validated][not-validated] No application page can be invalid yet; Apply shares Save's check                                                                                                                                                     |
| The Apply, Save and Cancel tooltips, the focus after Apply and the screen reader's reading of the at-once notes in a Plasma 6 session                                                                                                                                                                                                    | ![Not validated][not-validated] [M14](ROADMAP.md#m14-real-plasma-session-verification)                                                                                                                                                                |
| Reset Search Settings restores the search defaults and keeps the search history, the index and the other groups' values                                                                                                                                                                                                                  | ![Offscreen tests][offscreen] `test_SettingsStore`, `test_SettingsDialog`                                                                                                                                                                             |
| Placement of the settings search field and the screen reader's reading of its no-match note in a Plasma 6 session                                                                                                                                                                                                                        | ![Not validated][not-validated] ([#496](CAVEATS.md#settings-and-workspaces))                                                                                                                                                                          |
| Workspaces are added, edited and saved; removed accounts leave them                                                                                                                                                                                                                                                                      | ![Offscreen tests][offscreen] `test_SettingsDialog`, `test_SettingsStore`                                                                                                                                                                             |
| Theme values from Plasma, the global profile, a workspace's profile, its overrides and the stylesheet name their source, and each reset reveals the layer below                                                                                                                                                                          | ![Offscreen tests][offscreen] `test_Theme`, `test_SettingsDialog`                                                                                                                                                                                     |
| A reset on the Themes page survives the Workspaces group's save; a whole profile's value is reset only after a confirmation                                                                                                                                                                                                              | ![Offscreen tests][offscreen] `test_SettingsDialog`                                                                                                                                                                                                   |
| Reset and clear actions on the settings pages ask before they change anything and stay pending until Save; Cancel brings back the saved keys or workspace overrides, and the passwords note states that no reset changes saved passwords                                                                                                 | ![Offscreen tests][offscreen] `test_SettingsDialog`                                                                                                                                                                                                   |
| A theme profile exported for Plasma Opus is read by Plasma Opus's own code, re-exported there and imported back with every shared value; ten malformed files are refused or warned about alike by both apps                                                                                                                              | ![Offscreen tests][offscreen] `test_PlasmaOpusInterop` ([cross-repository checks](integrations/plasma-opus-design-system.md#cross-repository-checks))                                                                                                 |
| A followed theme file is applied on start and after each save, including atomic saves; a deleted or invalid file keeps the appearance                                                                                                                                                                                                    | ![Offscreen tests][offscreen] `test_FollowedThemeWatcher`                                                                                                                                                                                             |
| A followed theme file missing at start, or deleted and then recreated, is not followed later                                                                                                                                                                                                                                             | ![Not validated][not-validated] ([TODO](TODO.md#487-followed-theme-file-limits))                                                                                                                                                                      |
| Options suspended by high contrast say so beside their editors                                                                                                                                                                                                                                                                           | ![Offscreen tests][offscreen] `test_SettingsDialog`                                                                                                                                                                                                   |
| Plasma Activities switching the shown account in a Plasma 6 session                                                                                                                                                                                                                                                                      | ![Not validated][not-validated] ([#496](CAVEATS.md#settings-and-workspaces))                                                                                                                                                                          |

#### Mail tabs

Caveat: [Mail tabs](CAVEATS.md#mail-tabs).

| Scenario                                                                                                                               | Coverage                                                             |
| -------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------- |
| Tabs are off by default; turning them on does not open a tab; tab shapes open towards the content in every region                      | ![Offscreen tests][offscreen] `test_MainWindowTabs`                  |
| Tabs come back in their region; tabs of removed accounts are dropped, renamed folders followed and subjects kept out of the state file | ![Offscreen tests][offscreen] `test_MailTabs`, `test_MainWindowTabs` |

#### Vim mode and shared shortcuts

Caveat: [Vim mode and shared
shortcuts](CAVEATS.md#vim-mode-and-shared-shortcuts).

| Scenario                                                                                                                                                                                                                   | Coverage                                                                                                                                                                                                                                                           |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **Navigation:** Vim mode keys typed in the composer, search or address fields                                                                                                                                              | ![Not validated][not-validated]                                                                                                                                                                                                                                    |
| **Navigation:** A Plasma Opus keymap that conflicts with the single-key mail shortcuts                                                                                                                                     | ![Not validated][not-validated]                                                                                                                                                                                                                                    |
| **Vim mode:** Off by default; single keys and sequences run commands; incomplete sequences time out; Escape cancels                                                                                                        | ![Offscreen tests][offscreen] `test_VimMode`, `test_Keymap`                                                                                                                                                                                                        |
| **Vim mode:** Text fields keep their keys; Vim commands win over single-key window shortcuts; keys sent by the application are not commands                                                                                | ![Offscreen tests][offscreen] `test_VimMode`                                                                                                                                                                                                                       |
| **Vim mode:** Conflicting and shadowing bindings are reported; `gt` and `gT` switch tabs from the message list                                                                                                             | ![Offscreen tests][offscreen] `test_Keymap`, `test_MainWindowTabs`                                                                                                                                                                                                 |
| **Keymap:** A profile round-trips, invalid profiles are refused with the reason, unknown commands are ignored, and an import is previewed and can be undone                                                                | ![Offscreen tests][offscreen] `test_Keymap`, `test_SettingsStore`, `test_SettingsDialog`                                                                                                                                                                           |
| **Keymap:** A keymap file exported by Plasma Opus (`plasma-opus-keymap`) is imported and followed, with a timeout of 0 and unmapped actions and settings named; **Export for Plasma Opus…** writes one Plasma Opus accepts | ![Offscreen tests][offscreen] `test_Keymap`, `test_SettingsStore`, `test_SettingsDialog`; Plasma Opus's own keymap code reads the export in `test_PlasmaOpusInterop`; a running Plasma Opus importing it is [M14](ROADMAP.md#m14-real-plasma-session-verification) |
| **Keymap:** Following a Plasma Opus profile as it changes, with Plasma Opus installed                                                                                                                                      | ![Not validated][not-validated] ([#498](CAVEATS.md#vim-mode-and-shared-shortcuts))                                                                                                                                                                                 |

## Privacy and data safety

### Local data and opened attachments

Caveat: [Local data and opened
attachments](CAVEATS.md#local-data-and-opened-attachments).

| Scenario                                                                                                                      | Coverage                                                                                 |
| ----------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| **Attachments:** Opened copies are user-only, never executable, inside their own folder in the cache, and removed after a day | ![Offscreen tests][offscreen] `test_PrivateFiles`                                        |
| **Attachments:** Names with folder parts, `..`, control characters, a right-to-left override or more than 255 bytes           | ![Offscreen tests][offscreen] `test_PrivateFiles`                                        |
| **Attachments:** A copy still open in another application after a day, or one that wrote lock files beside it                 | ![Not validated][not-validated] ([caveat](CAVEATS.md#local-data-and-opened-attachments)) |
| **Local data:** A cache from before, with folders 0755 and files 0644, and links to files outside it                          | ![Offscreen tests][offscreen] `test_PrivateFiles` (links are left alone)                 |
| **Local data:** A profile's cache inside the application's cache, which holds the other profiles                              | ![Not validated][not-validated]                                                          |

### Junk and attachment safety

Caveat: [Junk and attachment safety](CAVEATS.md#junk-and-attachment-safety).

| Scenario                                                                                                                                                                               | Coverage                                                                                                 |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------- |
| `$Junk`, `Junk`, `$NotJunk`, `NotJunk` and `NonJunk` in any case, together and with other keywords; not junk always wins                                                               | ![Offscreen tests][offscreen] `test_MailSafety`                                                          |
| Infected, failed, unavailable, clean and not-scanned results for junk and other mail: blocked, asked first or opened                                                                   | ![Offscreen tests][offscreen] `test_MailSafety`, `test_MailSafetyPrompt`                                 |
| Opening an attachment of junk mail from the panel: Cancel downloads nothing, and the question names the file                                                                           | ![Offscreen tests][offscreen] `test_AttachmentPanel`, `test_MailSafetyPrompt`                            |
| The junk mark in list rows and its screen reader text; the reader's warning banner style                                                                                               | ![Offscreen tests][offscreen] `test_MessageRows`, `test_InlineNotificationBar`                           |
| Marking live mail as junk shows the banner and asks before an attachment opens; **Not Junk** clears both on the server                                                                 | ![Verified][verified] `test_LiveImapPanels`                                                              |
| A server spam filter setting `$Junk`, or filing mail into the Junk folder without a keyword                                                                                            | ![Not validated][not-validated] ([caveat](CAVEATS.md#junk-and-attachment-safety))                        |
| ClamAV INSTREAM framing; clean, found, error and size-limit replies; a closed connection, a missing socket, an unreadable file, a silent scanner and a scanner destroyed during a scan | ![Offscreen tests][offscreen] `test_ClamdScanner`                                                        |
| Scanning off opens at once; an unreachable `clamd` asks first; a found threat blocks opening and is named                                                                              | ![Offscreen tests][offscreen] `test_MailSafetyPrompt`                                                    |
| A real `clamd` finds a test signature split across chunks, passes clean data and refuses a stream over its size limit                                                                  | ![Verified][verified] `test_ClamdScanner` through `live-clamd.sh` (ClamAV 1.4.7)                         |
| With moving on, **Mark as Junk** moves live mail to Junk with its mark, and **Mark as Not Junk** there moves it back to INBOX                                                          | ![Verified][verified] `test_LiveImapOperations`                                                          |
| The reader banner's **Not Junk**, mail selected from several folders, an account without a Junk folder, a `clamd` over TCP                                                             | ![Limitation][limitation] ([caveat](CAVEATS.md#junk-and-attachment-safety)); ![Not covered][not-covered] |
| ClamAV's own signatures and the busy cursor in a Plasma session                                                                                                                        | ![Not validated][not-validated] ([caveat](CAVEATS.md#junk-and-attachment-safety))                        |

### External services and outbound calls

Caveat: [External services and outbound
calls](CAVEATS.md#external-services-and-outbound-calls).

| Scenario                                                                                                                      | Coverage                                                                                                           |
| ----------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------ |
| A source file that sends something out without a register entry, a stale entry, outbound calls only in comments, bundled code | ![Offscreen tests][offscreen] `test_ExternalExposure` and its fixture tests                                        |
| A new outbound call in a file already in the register, or one made through QML or a library                                   | ![Limitation][limitation] ([caveat](CAVEATS.md#external-services-and-outbound-calls)); ![Not covered][not-covered] |
| GnuPG with `auto-key-retrieve` fetching a signer's key while a message is verified                                            | ![Not validated][not-validated] ([caveat](CAVEATS.md#external-services-and-outbound-calls))                        |

## Validation checklist

- [ ] Confirm the UI remains usable with little or no content.
- [ ] Verify behavior under realistic message and attachment volumes.
- [ ] Check network, credential and authentication recovery.
- [ ] Ensure notifications and threading remain understandable.
- [ ] Isolate test data and record the exact environment for each result.

[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[not-covered]: https://img.shields.io/badge/Not_covered-6e7781
[not-validated]: https://img.shields.io/badge/Not_validated-6e7781
[offscreen]: https://img.shields.io/badge/Offscreen_tests-0969da
[verified]: https://img.shields.io/badge/Verified-1a7f37
