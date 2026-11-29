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
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started

| Roadmap subsection                                             | Parent issue                                                        | Board               | Items        |
| -------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.10: Calendar and contacts](../ROADMAP.md#m13-refinements) | [#29](https://github.com/mikepadiernos/plasma-impresario/issues/29) | ![Backlog][backlog] | 5, none done |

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

No M13.10 work has started. The calendar and contact features that exist today:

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

Every issue below is open and in the board's Backlog.

| Refinement                                                                                             | Issue                                                                 |
| ------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------------- |
| Define refinement criteria for potential calendar, scheduling, contacts, and address-book workflows    | [#204](https://github.com/mikepadiernos/plasma-impresario/issues/204) |
| Define criteria for readable calendar views, time zones, reminders, and event conflict feedback        | [#205](https://github.com/mikepadiernos/plasma-impresario/issues/205) |
| Define criteria for contact search, recipient lookup, duplicate handling, and account-specific sources | [#206](https://github.com/mikepadiernos/plasma-impresario/issues/206) |
| Define privacy, permissions, and error expectations for provider-backed event and contact data         | [#207](https://github.com/mikepadiernos/plasma-impresario/issues/207) |
| Describe how potential mail-to-event and contact-to-compose workflows should preserve context          | [#208](https://github.com/mikepadiernos/plasma-impresario/issues/208) |

## Related caveats and issues

| Caveat                                                                                   | Issue                                                                 | Board               |
| ---------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Contacts from the address book](../CAVEATS.md#contacts-from-the-address-book)           | [#464](https://github.com/mikepadiernos/plasma-impresario/issues/464) | ![Backlog][backlog] |
| [My Day calendars and follow-up mail](../CAVEATS.md#my-day-calendars-and-follow-up-mail) | [#465](https://github.com/mikepadiernos/plasma-impresario/issues/465) | ![Backlog][backlog] |
| [Messages to calendar and notes](../CAVEATS.md#messages-to-calendar-and-notes)           | [#499](https://github.com/mikepadiernos/plasma-impresario/issues/499) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
