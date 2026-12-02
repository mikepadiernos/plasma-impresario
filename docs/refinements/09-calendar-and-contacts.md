# Calendar and contacts refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous:
Desktop, services, and assets](08-desktop-services-and-assets.md)** ·
**[Next: Notes, journal, and workspaces](10-notes-journal-and-workspaces.md)**

This page is the source of truth for the M13.10 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-12-01.

Legend: ![Completed][completed] on the project board, criteria defined

| Roadmap subsection                                             | Parent issue                                                        | Board                   | Items               |
| -------------------------------------------------------------- | ------------------------------------------------------------------- | ----------------------- | ------------------- |
| [M13.10: Calendar and contacts](../ROADMAP.md#m13-refinements) | [#29](https://github.com/mikepadiernos/plasma-impresario/issues/29) | ![Completed][completed] | 5, criteria defined |

## Goal

Define refinement criteria for calendar, scheduling, contact and address-book
workflows, so that handoff between mail and those tools preserves context,
respects provider privacy and permissions, and stays lightweight.

## Acceptance criteria

- Calendar and contact handoff remains understandable and context-preserving.
- Provider-backed data has clear privacy and permission expectations.
- Contact lookup and recipient flow remain safe, consistent, and easy to recover
  from.
- Mail-to-calendar experiences remain lightweight and non-disruptive.

## Current baseline

No M13.10 implementation has started; the criteria below are defined. The calendar and contact features that exist today:

- **Contacts:** **Application › Address Book…**, the address-book plugins
  (`src/Plugins/AbookAddressbook` and `src/Plugins/AkonadiAddressbook`) and
  the contact panel (`ContactPanel`) with **Write Email**, **Copy Address**
  and **Open in Address Book**.
- **My Day:** the agenda panel (`AgendaPanel`) shows the day's calendar
  entries next to the mail.
- **Mail to calendar:** **Message › Add to Calendar…** hands a message to the
  desktop calendar app. It exists in WebEngine builds and shows only when the
  `Integrations/MailToCalendar` setting is on and an app for `text/calendar` is
  installed.

The app has no calendar view of its own. Nothing has been checked in a real
Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is in the board's Completed column with its criteria in
[Refinement criteria](#refinement-criteria) below; the issues are closed as
completed.

| Refinement                                                                                             | Issue                                                                 |
| ------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------------- |
| Define refinement criteria for potential calendar, scheduling, contacts, and address-book workflows    | [#204](https://github.com/mikepadiernos/plasma-impresario/issues/204) |
| Define criteria for readable calendar views, time zones, reminders, and event conflict feedback        | [#205](https://github.com/mikepadiernos/plasma-impresario/issues/205) |
| Define criteria for contact search, recipient lookup, duplicate handling, and account-specific sources | [#206](https://github.com/mikepadiernos/plasma-impresario/issues/206) |
| Define privacy, permissions, and error expectations for provider-backed event and contact data         | [#207](https://github.com/mikepadiernos/plasma-impresario/issues/207) |
| Describe how potential mail-to-event and contact-to-compose workflows should preserve context          | [#208](https://github.com/mikepadiernos/plasma-impresario/issues/208) |

## Refinement criteria

A refinement is complete when its criteria are written here and reviewed.
Shipping the criteria is later work, tracked in
[TODO](../TODO.md#m13-refinements-handoff). Items marked "baseline unverified"
need a check in the code before they are built.

### #204 Scope and principles

- Calendar and contact handoffs keep the message, account and recipient the user
  chose. Nothing is created, sent or changed without a user action.
- Mail stays fully usable when a calendar or address book is missing, slow or
  denied access.

### #205 Calendar views, time zones, reminders and conflicts

- The agenda lists events that overlap the day and tasks due on or before it, in
  start order (`src/UiUtils/Agenda.h`, `src/UiUtils/AkonadiAgendaSource.cpp`).
- Times show in the system time zone. A converted time is labeled with the zone
  name, so a user can tell it was converted. Baseline unverified.
- The agenda moves to the new day at local midnight, which the code already
  schedules (`src/UiUtils/Agenda.cpp`), and refreshes after a time zone change.
  The zone-change refresh is unverified.
- Reminders come only from the calendar provider and appear in the agenda entry.
  The app runs no reminder timer of its own.
- Overlapping events are marked with text, such as "Overlaps 10:00 to 11:00",
  not color alone. No overlap marker exists today.

### #206 Contact search, recipients, duplicates and account sources

- Lookup matches the display name and every email address of a contact, and each
  result names its address book.
- When one address appears in more than one source, the recipient list shows a
  row per source. Contacts are not merged silently.
- A source tied to one account is offered first when composing from that
  account. The baseline does not scope sources by account.
- Lookup runs off the interface thread. A slow source shows progress, and a typed
  address still works.

### #207 Privacy, permissions and errors for provider data

- The app reads events and contacts only to show them. Add to Calendar hands the
  message to the calendar app, where the user acts; the app changes no provider
  data itself.
- Event and contact text stays out of logs, notifications and mail headers.
- When a source is unavailable or access is denied, the panel names the source
  and what failed, and offers a retry or a link to Settings. Mail actions keep
  working.
- Any cached event or contact data is removed with its account or source.
- Data goes only to the provider that already holds it. The app adds no
  third-party service.

### #208 Mail-to-event and contact-to-compose context

- The calendar handoff keeps the message's subject, sender, date and account.
  Baseline unverified: check which fields the `text/calendar` handoff passes.
- Write Email from a contact opens compose with the address in To, sent from the
  account being read. It does not send.
- Cancelling either flow creates no event, draft or partial message.
- With no app for `text/calendar`, the action stays hidden, as today, and the
  agenda keeps working.

## Related caveats and issues

| Caveat                                                                                   | Issue                                                                 | Board               |
| ---------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Contacts from the address book](../CAVEATS.md#contacts-from-the-address-book)           | [#464](https://github.com/mikepadiernos/plasma-impresario/issues/464) | ![Backlog][backlog] |
| [My Day calendars and follow-up mail](../CAVEATS.md#my-day-calendars-and-follow-up-mail) | [#465](https://github.com/mikepadiernos/plasma-impresario/issues/465) | ![Backlog][backlog] |
| [Messages to calendar and notes](../CAVEATS.md#messages-to-calendar-and-notes)           | [#499](https://github.com/mikepadiernos/plasma-impresario/issues/499) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[completed]: https://img.shields.io/badge/Completed-2da44e
[defined]: https://img.shields.io/badge/Defined-57606a
