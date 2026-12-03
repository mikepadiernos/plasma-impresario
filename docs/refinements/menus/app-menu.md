# Application menu tree

**[Documentation](../../README.md)** ·
**[Roadmap: M13](../../ROADMAP.md#m13-refinements)** ·
**[Refinements](../README.md)** ·
**[Menus](README.md)** ·
**[Toolbars](../toolbars/README.md)** ·
**[Interface design](../../philosophy/designs.md)**

This page specifies the proposed top-level menu bar for the
[M13.02 shell and interaction](../01-shell-and-interaction.md) work, and maps
each entry to the action that exists today, if any. The current menu was
checked against `src/Gui/Window.cpp` and `src/Gui/SettingsDialog.cpp` on
2026-11-29.

Legend: ![Exists][exists] in the current code on `main`, not checked in a real
Plasma session · ![Planned][planned] not implemented yet

## Contents

- [Purpose](#purpose)
- [Menu tree](#menu-tree)
- [Actions](#actions)
  - [File](#file)
  - [Edit](#edit)
  - [View](#view)
  - [Go](#go)
  - [Message](#message)
  - [Folder](#folder)
  - [Account](#account)
  - [Tools](#tools)
  - [Settings](#settings)
  - [Help](#help)
- [Current menu](#current-menu)
- [Design rules](#design-rules)

## Purpose

The menu bar is the complete, discoverable home for global commands. Every
toolbar button and common context-menu action should also be reachable here,
grouped by task, so keyboard and menu users never depend on a single surface.

## Menu tree

```text
└─ Application menu
   ├─ File
   │  ├─ New
   │  │  ├─ New message
   │  │  ├─ New draft
   │  │  ├─ New folder
   │  │  └─ New account
   │  ├─ Open
   │  │  ├─ Open message in new window
   │  │  ├─ Open selected attachment
   │  │  └─ Open folder in external file manager
   │  ├─ Save
   │  │  ├─ Save draft
   │  │  └─ Save attachment as
   │  ├─ Close
   │  │  ├─ Close current window
   │  │  └─ Close current message tab
   │  └─ Quit
   ├─ Edit
   │  ├─ Undo
   │  ├─ Redo
   │  ├─ Cut
   │  ├─ Copy
   │  ├─ Paste
   │  ├─ Select all
   │  ├─ Find in message
   │  ├─ Find in folder
   │  ├─ Preferences
   │  ├─ Account settings
   │  └─ Application settings
   ├─ View
   │  ├─ Show account sidebar
   │  ├─ Show folder tree
   │  ├─ Show message list
   │  ├─ Show message preview
   │  ├─ Toggle compact mode
   │  ├─ Toggle comfortable mode
   │  ├─ Toggle focus mode
   │  ├─ Sort order
   │  │  ├─ Date
   │  │  ├─ Subject
   │  │  ├─ Sender
   │  │  └─ Unread first
   │  ├─ Threading
   │  │  ├─ Group by conversation
   │  │  ├─ Show flat list
   │  │  ├─ Expand all threads
   │  │  └─ Collapse all threads
   │  ├─ Refresh current folder
   │  └─ Reload account
   ├─ Go
   │  ├─ Next unread message
   │  ├─ Previous unread message
   │  ├─ Next message
   │  ├─ Previous message
   │  ├─ Next folder
   │  ├─ Previous folder
   │  ├─ Jump to search
   │  ├─ Jump to drafts
   │  └─ Jump to sent
   ├─ Message
   │  ├─ Reply
   │  ├─ Reply all
   │  ├─ Forward
   │  ├─ Redirect
   │  ├─ Edit as new
   │  ├─ Mark as read
   │  ├─ Mark as unread
   │  ├─ Flag
   │  ├─ Unflag
   │  ├─ Move to folder
   │  ├─ Copy to folder
   │  ├─ Archive
   │  ├─ Delete
   │  ├─ Print
   │  ├─ View source
   │  └─ Open original link
   ├─ Folder
   │  ├─ Refresh folder
   │  ├─ New folder
   │  ├─ Rename folder
   │  ├─ Delete folder
   │  ├─ Subscribe
   │  ├─ Unsubscribe
   │  ├─ Move folder
   │  ├─ Empty trash
   │  └─ Folder properties
   ├─ Account
   │  ├─ Add account
   │  ├─ Remove account
   │  ├─ Edit account
   │  ├─ Account settings
   │  ├─ Synchronize now
   │  ├─ Pause sync
   │  ├─ Resume sync
   │  ├─ Reconnect
   │  └─ Export settings
   ├─ Tools
   │  ├─ Search messages
   │  ├─ Saved searches
   │  ├─ Rules
   │  ├─ Filters
   │  ├─ Attachment safety check
   │  ├─ Spam analysis
   │  ├─ Address book
   │  ├─ Calendar integration
   │  └─ Notes capture
   ├─ Settings
   │  ├─ Configure notifications
   │  ├─ Configure keyboard shortcuts
   │  ├─ Configure appearance
   │  ├─ Configure privacy and remote content
   │  ├─ Configure integrations
   │  └─ Configure workspaces
   └─ Help
      ├─ User guide
      ├─ Keyboard shortcuts
      ├─ Debug information
      ├─ Report bug
      ├─ Check for updates
      └─ About Plasma Impresario
```

## Actions

The Availability column names where an equivalent action exists today. Menu
paths such as **Application › Exit** refer to the
[current menu bar](#current-menu).

### File

| Action                               | Shortcut                          | Availability                                                              | Notes                                                                                                        |
| ------------------------------------ | --------------------------------- | ------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------ |
| New message                          | <kbd>Ctrl</kbd>+<kbd>N</kbd>      | ![Exists][exists] **Message › New Message…**, **Navigation** toolbar      |                                                                                                              |
| New draft                            | —                                 | ![Planned][planned]                                                       | **Message › Edit Draft…** opens a saved draft                                                                |
| New folder                           | —                                 | ![Exists][exists] Folder tree context menu                                | **Create Child Mailbox…** on a folder, **Create New Mailbox…** on empty space                                |
| New account                          | —                                 | ![Exists][exists] **Application › Add Account…**                          |                                                                                                              |
| Open message in new window           | <kbd>Ctrl</kbd>+<kbd>Return</kbd> | ![Exists][exists] **Message** menu; the shortcut acts in the message list | **Open message in New Window…**, enabled while the list's current row is a message                           |
| Open selected attachment             | —                                 | ![Exists][exists] Attachments panel                                       | **Open Attachment**                                                                                          |
| Open folder in external file manager | —                                 | ![Planned][planned]                                                       |                                                                                                              |
| Save draft                           | —                                 | ![Exists][exists] Composer                                                | Closing an unsent message asks **Save Draft?**                                                               |
| Save attachment as                   | —                                 | ![Exists][exists] Attachments panel, reader context menu                  | **Save Attachment As…**, **Save this message part…**                                                         |
| Close current window                 | —                                 | ![Exists][exists] Standalone message window                               | **Close Standalone Message Window** has no default shortcut                                                  |
| Close current message tab            | <kbd>Ctrl</kbd>+<kbd>W</kbd>      | ![Exists][exists] **View › Close Tab**                                    | Tabs are off by default; the tab actions stay hidden until tabs are turned on in **Application › Settings…** |
| Quit                                 | <kbd>Ctrl</kbd>+<kbd>Q</kbd>      | ![Exists][exists] **Application › Exit**                                  |                                                                                                              |

### Edit

| Action               | Shortcut                                      | Availability                                                                  | Notes                                                                                                                                      |
| -------------------- | --------------------------------------------- | ----------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------ |
| Undo                 | <kbd>Ctrl</kbd>+<kbd>Z</kbd>                  | ![Exists][exists] Composer editor context menu, **Message › Undo Move**       | Standard Qt text editing; in the main window, **Undo Move** answers while a move notice offers **Undo** and no text field has focus        |
| Redo                 | <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Z</kbd> | ![Exists][exists] Composer editor context menu                                | Standard Qt text editing                                                                                                                   |
| Cut                  | <kbd>Ctrl</kbd>+<kbd>X</kbd>                  | ![Exists][exists] Composer editor context menu                                | Standard Qt text editing                                                                                                                   |
| Copy                 | <kbd>Ctrl</kbd>+<kbd>C</kbd>                  | ![Exists][exists] Reader and composer context menus                           |                                                                                                                                            |
| Paste                | <kbd>Ctrl</kbd>+<kbd>V</kbd>                  | ![Exists][exists] Composer editor context menu                                | **Paste as Quoted Text** is also available                                                                                                 |
| Select all           | <kbd>Ctrl</kbd>+<kbd>A</kbd>                  | ![Exists][exists] Reader and composer context menus, **Message › Select All** | The Message menu entry selects all messages in the list                                                                                    |
| Find in message      | <kbd>Ctrl</kbd>+<kbd>F</kbd>                  | ![Exists][exists] **Mailbox › Find…**, reader context menu                    | **Find…** opens the find bar while the reader has focus and searches messages otherwise; the reader's **Search…** entry opens the find bar |
| Find in folder       | <kbd>/</kbd>                                  | ![Exists][exists] **Mailbox › Find…**, **Mailbox › Search Builder…**          | <kbd>/</kbd> is **Move Focus to Quick Search**; **Search Builder…** is <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd>                       |
| Preferences          | —                                             | ![Exists][exists] **Application › Settings…**                                 |                                                                                                                                            |
| Account settings     | —                                             | ![Exists][exists] **Application › Account Settings…**, account header menu    | Identities, IMAP, Offline and SMTP pages of the active account                                                                             |
| Application settings | —                                             | ![Exists][exists] **Application › Settings…**                                 | Groups: General, Accounts, Appearance, Theme, Reading, Composition, Privacy, Notifications, Search, Integrations, Workspaces and Keyboard  |

### View

| Action                  | Shortcut                     | Availability                                                                 | Notes                                                                                                                                                                                                         |
| ----------------------- | ---------------------------- | ---------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Show account sidebar    | —                            | ![Planned][planned]                                                          | With two or more accounts the folder sidebar shows a header per account; there is no toggle                                                                                                                   |
| Show folder tree        | —                            | ![Planned][planned]                                                          | **View › Folder Sidebar Position** moves it left or right                                                                                                                                                     |
| Show message list       | —                            | ![Planned][planned]                                                          |                                                                                                                                                                                                               |
| Show message preview    | —                            | ![Planned][planned]                                                          | **View › Layout › One At a Time** shows one pane at a time                                                                                                                                                    |
| Toggle compact mode     | —                            | ![Planned][planned]                                                          | **View › Layout**, **View › Row Density** and **View › Dense Processing Layout** cover part of this; the Appearance group of **Application › Settings…** offers Compact, Comfortable and Focus layout presets |
| Toggle comfortable mode | —                            | ![Planned][planned]                                                          | **View › Row Density › Comfortable** sets row spacing only                                                                                                                                                    |
| Toggle focus mode       | —                            | ![Planned][planned]                                                          | The Focus layout preset in **Application › Settings…** is a setting, not a toggle                                                                                                                             |
| Sort by date            | —                            | ![Exists][exists] **Mailbox › Sorting**                                      | **Date from Message Headers**; **Arrival** is also available                                                                                                                                                  |
| Sort by subject         | —                            | ![Exists][exists] **Mailbox › Sorting**                                      | **Subject**                                                                                                                                                                                                   |
| Sort by sender          | —                            | ![Exists][exists] **Mailbox › Sorting**                                      | **From Address**                                                                                                                                                                                              |
| Sort unread first       | —                            | ![Planned][planned]                                                          | **Hide Read Messages** filters instead of sorting; **View › Group By › Read State** groups by it                                                                                                              |
| Group by conversation   | —                            | ![Exists][exists] **Mailbox › Sorting**, **View › Group By**                 | **Show Messages in Threads** or **Group By › Conversation**                                                                                                                                                   |
| Show flat list          | —                            | ![Exists][exists] **Mailbox › Sorting**                                      | Clear **Show Messages in Threads**                                                                                                                                                                            |
| Expand all threads      | <kbd>Ctrl</kbd>+<kbd>.</kbd> | ![Exists][exists] **View › Group By**                                        | **Expand All Conversations**; **Expand All Groups** also exists                                                                                                                                               |
| Collapse all threads    | <kbd>Ctrl</kbd>+<kbd>,</kbd> | ![Exists][exists] **View › Group By**                                        | **Collapse All Conversations**; **Collapse All Groups** also exists                                                                                                                                           |
| Refresh current folder  | <kbd>F5</kbd>                | ![Exists][exists] **Mailbox › Check for New Mail**, folder tree context menu | **Check for New Messages** in the folder tree and **Application › Debugging**                                                                                                                                 |
| Reload account          | —                            | ![Exists][exists] Folder tree context menu, **Application › Debugging**      | **Reload Everything**                                                                                                                                                                                         |

### Go

| Action                  | Shortcut                                    | Availability                                             | Notes                                                                                       |
| ----------------------- | ------------------------------------------- | -------------------------------------------------------- | ------------------------------------------------------------------------------------------- |
| Next unread message     | <kbd>N</kbd>                                | ![Exists][exists] **Mailbox** menu                       | Present only in builds with the WebEngine reader                                            |
| Previous unread message | <kbd>P</kbd>                                | ![Exists][exists] **Mailbox** menu                       | Present only in builds with the WebEngine reader                                            |
| Next message            | <kbd>F</kbd>                                | ![Exists][exists] **Mailbox** menu                       | WebEngine builds only; **Next Message in Conversation** is <kbd>Alt</kbd>+<kbd>Down</kbd>   |
| Previous message        | <kbd>B</kbd>                                | ![Exists][exists] **Mailbox** menu                       | WebEngine builds only; **Previous Message in Conversation** is <kbd>Alt</kbd>+<kbd>Up</kbd> |
| Next folder             | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>N</kbd> | ![Exists][exists] **Mailbox › Go to Next Unread Folder** | Skips folders without unread mail                                                           |
| Previous folder         | —                                           | ![Planned][planned]                                      |                                                                                             |
| Jump to search          | <kbd>/</kbd>                                | ![Exists][exists] Shortcut only                          | The key sequence <kbd>:</kbd> <kbd>=</kbd> focuses it for a raw IMAP query                  |
| Jump to drafts          | —                                           | ![Exists][exists] **Mailbox › Go to Folder › Drafts**    | **Go to Folder…** (<kbd>Ctrl</kbd>+<kbd>J</kbd>) picks any folder                           |
| Jump to sent            | —                                           | ![Exists][exists] **Mailbox › Go to Folder › Sent**      |                                                                                             |

### Message

| Action             | Shortcut                                                     | Availability                                                                                   | Notes                                                                                                                                                            |
| ------------------ | ------------------------------------------------------------ | ---------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Reply              | <kbd>Ctrl</kbd>+<kbd>R</kbd>                                 | ![Exists][exists] **Message › Reply by Guess**, **Navigation** toolbar                         | The toolbar Reply button has a reply-mode drop-down; **Private Reply** is <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>A</kbd>                                          |
| Reply all          | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>R</kbd> | ![Exists][exists] **Message › Reply to All**, **Navigation** toolbar                           | **Reply to All but Me** uses <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>R</kbd>                                                                                       |
| Forward            | <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>F</kbd>                | ![Exists][exists] **Message › Forward**, **Navigation** toolbar                                | Forwards as an attachment                                                                                                                                        |
| Redirect           | —                                                            | ![Exists][exists] **Message › Resend…**                                                        |                                                                                                                                                                  |
| Edit as new        | —                                                            | ![Planned][planned]                                                                            |                                                                                                                                                                  |
| Mark as read       | <kbd>M</kbd>                                                 | ![Exists][exists] **Message** menu, **Navigation** toolbar, message list context menu          | **Mark as Read** is a toggle; **Mark as Read and Go to Next Unread** is <kbd>Shift</kbd>+<kbd>N</kbd>                                                            |
| Mark as unread     | <kbd>Shift</kbd>+<kbd>M</kbd>                                | ![Exists][exists] **Message › Mark as Unread**, message list context menu                      | Clearing the **Mark as Read** toggle also works                                                                                                                  |
| Flag               | <kbd>S</kbd>                                                 | ![Exists][exists] **Message** menu, **Navigation** toolbar, message list context menu          | **Mark as Flagged** is a toggle                                                                                                                                  |
| Unflag             | <kbd>S</kbd>                                                 | ![Exists][exists] **Message** menu, **Navigation** toolbar, message list context menu          | Clear the **Mark as Flagged** toggle                                                                                                                             |
| Move to folder     | <kbd>V</kbd>                                                 | ![Exists][exists] **Message › Move to Folder…**, **Message › Move To**, **Navigation** toolbar | **Move To** lists recent folders; drag and drop onto the folder tree also works                                                                                  |
| Copy to folder     | <kbd>Shift</kbd>+<kbd>V</kbd>                                | ![Exists][exists] **Message › Copy to Folder…**, **Message › Copy To**                         | Drag and drop with <kbd>Ctrl</kbd> also copies                                                                                                                   |
| Archive            | <kbd>A</kbd>                                                 | ![Exists][exists] **Message** menu, **Navigation** toolbar, message list context menu          | Moves to the account's archive folder                                                                                                                            |
| Delete             | <kbd>Delete</kbd>                                            | ![Exists][exists] **Message** menu, **Navigation** toolbar, message list context menu          | **Mark as Deleted**; **Delete Permanently…** is <kbd>Shift</kbd>+<kbd>Delete</kbd>; **Mailbox › Expunge** (<kbd>Ctrl</kbd>+<kbd>E</kbd>) removes marked messages |
| Print              | —                                                            | ![Planned][planned]                                                                            |                                                                                                                                                                  |
| View source        | —                                                            | ![Exists][exists] Message list context menu                                                    | **View Message Source…**                                                                                                                                         |
| Open original link | —                                                            | ![Planned][planned]                                                                            |                                                                                                                                                                  |

### Folder

| Action            | Shortcut | Availability                                                                    | Notes                                                                                                                           |
| ----------------- | -------- | ------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| Refresh folder    | —        | ![Exists][exists] Folder tree context menu                                      | **Check for New Messages**                                                                                                      |
| New folder        | —        | ![Exists][exists] Folder tree context menu                                      | **Create Child Mailbox…**                                                                                                       |
| Rename folder     | —        | ![Exists][exists] **Mailbox › Rename Folder…**, folder tree context menu        | Enabled when the folder can be renamed                                                                                          |
| Delete folder     | —        | ![Exists][exists] Folder tree context menu                                      | **Remove Mailbox** asks for confirmation                                                                                        |
| Subscribe         | —        | ![Exists][exists] Folder tree context menu                                      | **Subscribed** checkbox                                                                                                         |
| Unsubscribe       | —        | ![Exists][exists] Folder tree context menu                                      | Clear the **Subscribed** checkbox                                                                                               |
| Move folder       | —        | ![Planned][planned]                                                             |                                                                                                                                 |
| Empty trash       | —        | ![Exists][exists] **Mailbox › Empty Trash…**, folder tree context menu on Trash | **Empty Junk…** does the same for Junk; **Mailbox › Expunge** (<kbd>Ctrl</kbd>+<kbd>E</kbd>) removes messages marked as deleted |
| Folder properties | —        | ![Planned][planned]                                                             | **Mailbox › Notify About New Mail** sets one per-folder option                                                                  |

### Account

| Action           | Shortcut | Availability                                                               | Notes                                                                                                                         |
| ---------------- | -------- | -------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------- |
| Add account      | —        | ![Exists][exists] **Application › Add Account…**                           |                                                                                                                               |
| Remove account   | —        | ![Exists][exists] **Application › Remove Account…**, account header menu   | Asks for confirmation; needs at least two accounts; server mail is kept                                                       |
| Edit account     | —        | ![Exists][exists] **Application › Rename Account…**, **Account Settings…** | Rename changes the display name; Account Settings edits the active account                                                    |
| Account settings | —        | ![Exists][exists] **Application › Account Settings…**, account header menu | Identities, IMAP, Offline and SMTP pages; titled with the account name                                                        |
| Synchronize now  | —        | ![Exists][exists] Folder tree context menu, **Application › Debugging**    | **Reload Everything**                                                                                                         |
| Pause sync       | —        | ![Exists][exists] **Application › Network Access › Offline**               | Also in the toolbar network indicator                                                                                         |
| Resume sync      | —        | ![Exists][exists] **Application › Network Access**                         | **Free Access** or **Expensive Connection**                                                                                   |
| Reconnect        | —        | ![Planned][planned]                                                        | No dedicated action; **Network Access** controls the connection; OAuth accounts offer **Sign In…** in the account header menu |
| Export settings  | —        | ![Planned][planned]                                                        |                                                                                                                               |

### Tools

| Action                  | Shortcut     | Availability                                                                            | Notes                                                                                                                                          |
| ----------------------- | ------------ | --------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------- |
| Search messages         | <kbd>/</kbd> | ![Exists][exists] Quick search field, **Mailbox › Find…**                               | Searches subject, body, senders or recipients; **Application › Offline Search Index…** manages the local index                                 |
| Saved searches          | —            | ![Exists][exists] Quick search options menu                                             | Per account: **Save Current Search…**, then run, edit, rename or delete under **Saved Searches**                                               |
| Rules                   | —            | ![Exists][exists] **Application › Mail Rules…**, **Mailbox › Create Rule from Search…** |                                                                                                                                                |
| Filters                 | —            | ![Exists][exists] **View › Filter**                                                     | Quick Unread, Flagged and With Attachments filters, **Clear Search and Filters** and **Narrow Results**; saved rules are under **Mail Rules…** |
| Attachment safety check | —            | ![Planned][planned]                                                                     | No on-demand check; the Privacy group of **Application › Settings…** can scan an attachment with the local ClamAV daemon before it opens       |
| Spam analysis           | —            | ![Planned][planned]                                                                     | **Mark as Junk** and **Mark as Not junk** classify messages by hand                                                                            |
| Address book            | —            | ![Exists][exists] **Application › Address Book…**                                       |                                                                                                                                                |
| Calendar integration    | —            | ![Exists][exists] **Message › Add to Calendar…**                                        | Shown when it is turned on in the Integrations group of **Application › Settings…** and a calendar application is installed                    |
| Notes capture           | —            | ![Exists][exists] **Message › Save as Note**                                            | Shown when it is turned on in the Integrations group of **Application › Settings…** and the notes folder exists                                |

### Settings

| Action                               | Shortcut | Availability                                                 | Notes                                                                                                                                                                                 |
| ------------------------------------ | -------- | ------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Configure notifications              | —        | ![Exists][exists] **Application › Configure Notifications…** | The Notifications group of **Application › Settings…** holds the in-app options                                                                                                       |
| Configure keyboard shortcuts         | —        | ![Exists][exists] **Application › Configure Shortcuts…**     | The Keyboard group of **Application › Settings…** adds Vim mode and keymaps                                                                                                           |
| Configure appearance                 | —        | ![Exists][exists] **Application › Settings…**                | Appearance and Theme groups; layout, sidebar position, row density and message rows are also in **View**                                                                              |
| Configure privacy and remote content | —        | ![Planned][planned]                                          | The Privacy group of **Application › Settings…** covers sharing, attachment safety and passwords; remote content is allowed per message from the reader's **Load Remote Content** bar |
| Configure integrations               | —        | ![Exists][exists] **Application › Settings…**                | Integrations group: Calendar, Notes, Work Context and Nextcloud                                                                                                                       |
| Configure workspaces                 | —        | ![Exists][exists] **Application › Settings…**                | Workspaces group, including Plasma Activities                                                                                                                                         |

### Help

| Action                  | Shortcut     | Availability                                                 | Notes                                                  |
| ----------------------- | ------------ | ------------------------------------------------------------ | ------------------------------------------------------ |
| User guide              | —            | ![Planned][planned]                                          |                                                        |
| Keyboard shortcuts      | <kbd>?</kbd> | ![Exists][exists] **Help › Keyboard Shortcuts**              | Shows an overview; **Configure Shortcuts…** edits them |
| Debug information       | —            | ![Exists][exists] **Application › Debugging**                | Protocol log, task and MIME trees, server information  |
| Report bug              | —            | ![Planned][planned]                                          |                                                        |
| Check for updates       | —            | ![Planned][planned]                                          |                                                        |
| About Plasma Impresario | —            | ![Exists][exists] **Application › About Plasma Impresario…** |                                                        |

## Current menu

The menu bar is built in `MainWindow::createMenus()` in `src/Gui/Window.cpp`. It
is hidden by default; **View › Show Main Menu Bar**
(<kbd>Ctrl</kbd>+<kbd>M</kbd>) shows it. While it is hidden, the menu button at
the end of the **Navigation** toolbar opens the same five menus and **Show Main
Menu Bar**.

| Menu        | Entries                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 |
| ----------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Application | Address Book…, Network Access (Offline, Expensive Connection, Free Access), Debugging, Add Account…, Account Settings…, Offline Search Index…, Rename Account…, Remove Account…, Settings…, Configure Notifications…, Mail Rules…, Activity…, Configure Shortcuts…, About Plasma Impresario…, Exit                                                                                                                                                                                                                      |
| View        | Show Main Menu Bar, Show Toolbar, Show Header, Layout (Compact, Wide, One At a Time), Folder Sidebar Position (Left, Right), Row Density (Compact, Comfortable), Message Rows (Two Lines, Columns, Show Sender Initials), Embedded Panels, Dense Processing Layout, Unified Inbox, Unified Spam, Unified Accounts, Filter, Group By, Use This View for All Folders, Reset View for This Folder, Show Only Subscribed Folders, New Tab, Close Tab, Next Tab, Previous Tab                                                |
| Mailbox     | Go to Folder (Inbox, Drafts, Sent, Archive, Junk, Trash), Go to Folder…, Go to Next Unread Folder, Check for New Mail, Find…, Search Builder…, Find Saved Files…, Browse Nextcloud…, Create Rule from Search…, Sorting, Previous and Next Unread Message, Previous and Next Message, Previous and Next Message in Conversation, Expunge, Rename Folder…, Notify About New Mail, Empty Trash…, Empty Junk…                                                                                                               |
| Message     | New Message…, Edit Draft…, Open message in New Window…, Reply by Guess, Private Reply, Reply to All, Reply to All but Me, Reply to Mailing List, Forward, Resend…, Undo Move, Mark as Deleted, Delete Permanently…, Move Deleted Messages to Trash, Mark as Read, Mark as Unread, Mark as Read and Go to Next Unread, Mark as Flagged, Archive, Move To, Copy To, Move to Folder…, Copy to Folder…, Add to Calendar…, Save as Note, Select All, Select Thread, Invert Selection, Deselect, Select Similar, Show Related |
| Help        | Keyboard Shortcuts                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |

Some entries appear only under conditions:

- Previous and Next Message, Previous and Next Unread Message, **Mark as
  Read and Go to Next Unread** and **Open message in New Window…** appear only
  in builds with the WebEngine reader.
- New Tab, Close Tab, Next Tab and Previous Tab appear only when tabs are
  turned on in **Application › Settings…**.
- Add to Calendar… and Save as Note appear only when they are turned on in the
  Integrations group of **Application › Settings…** and their target is
  available.

<details><summary>Menu details and shortcut-only actions</summary>

**Application › Debugging** holds Show Full Tree Window, Show ImapTask tree,
Show MIME tree, Show protocol log, Log into …, IMAP Server Information…,
Reload Everything and Check for New Messages.

**View › Group By** offers None, Conversation, Date, Sender, Subject, Tag, Read
State and Mailing List, then Expand All Groups, Collapse All Groups, Expand All
Conversations (<kbd>Ctrl</kbd>+<kbd>.</kbd>) and Collapse All Conversations
(<kbd>Ctrl</kbd>+<kbd>,</kbd>). **View › Filter** offers Unread, Flagged, With
Attachments, Clear Filters, Clear Search and Filters
(<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Backspace</kbd>) and Narrow Results.
**View › Unified Inbox** uses <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>I</kbd>.

The tab actions use <kbd>Ctrl</kbd>+<kbd>T</kbd> (New Tab),
<kbd>Ctrl</kbd>+<kbd>W</kbd> (Close Tab), <kbd>Ctrl</kbd>+<kbd>PgDown</kbd> or
<kbd>Ctrl</kbd>+<kbd>Tab</kbd> (Next Tab) and <kbd>Ctrl</kbd>+<kbd>PgUp</kbd>
or <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Tab</kbd> (Previous Tab).

**Mailbox › Find…** uses <kbd>Ctrl</kbd>+<kbd>F</kbd> and **Mailbox › Search
Builder…** uses <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd>. **Mailbox ›
Sorting** offers No sorting, Sorted by Threading, Arrival, Cc (Carbon Copy),
Date from Message Headers, From Address, Size, Subject, To Address and
Relevance (enabled only with a search or Show Related), then Ascending,
Descending, Show Messages in Threads, Group By, Hide Read Messages, Use This
View for All Folders and Reset View for This Folder. The **Sort** button on the
message list opens the same menu.

**Message › Select Similar** offers Select All from This Sender, Select All
with This Subject, Select Unread and Select Flagged. **Message › Show Related**
offers Messages from This Sender, to This Recipient, with This Subject and from
This Mailing List.

Some actions have shortcuts but no menu entry:

- **Move Focus to Quick Search** (<kbd>/</kbd>)
- **Move Focus to Next Pane** (<kbd>F6</kbd>) and **Move Focus to Previous
  Pane** (<kbd>Shift</kbd>+<kbd>F6</kbd>)
- **Move Focus to Mailbox List**, **Message List** and **Message View**, with
  no default key
- **Switch to Next Account** (<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgDown</kbd>)
  and **Switch to Previous Account**
  (<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgUp</kbd>)
- **View Message Headers…** (<kbd>Ctrl</kbd>+<kbd>U</kbd>)
- **Tag with 1st tag** through **Tag with 9th tag** (<kbd>1</kbd>–<kbd>9</kbd>)
- **Navigate Back** (the platform Back key, <kbd>Alt</kbd>+<kbd>Left</kbd> on
  Plasma) in the One At a Time layout; <kbd>Esc</kbd> from the reader or a
  panel returns to the message list

</details>

## Design rules

- Global commands must remain in the app bar; account-scoped or message-scoped
  commands should stay in context menus.
- The most common actions for mail reading must be visible in both the menu and
  the message toolbar.
- Safety-critical actions such as delete, move, and send must be explicit and
  recoverable.
- The menu tree should stay stable as new mail features are added; new actions
  should fit into the correct grouping instead of creating a catch-all list.

[exists]: https://img.shields.io/badge/Exists-1a7f37
[planned]: https://img.shields.io/badge/Planned-6e7781
