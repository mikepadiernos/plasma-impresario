/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#ifndef TEST_IMAP_TASKS_KEEPMAILBOXOPEN_H
#define TEST_IMAP_TASKS_KEEPMAILBOXOPEN_H

#include "Utils/LibMailboxSync.h"

namespace Imap {
class Parser;
namespace Mailbox {
class KeepMailboxOpenTask;
}
}

/** @short How the task which keeps a mailbox open stops

A KeepMailboxOpenTask is told to stop in three ways: another mailbox replaces it on the connection, the user goes
offline, or the connection is lost and every task on it dies. Its timers and queued requests must not start work on
the connection after that, and the tasks waiting for it must not be stranded.
*/
class ImapKeepMailboxOpenTest : public LibMailboxSync
{
    Q_OBJECT

private slots:
    void init() override;
    void testEnvelopeRequestThenOffline();
    void testEnvelopeRequestThenDisconnect();
    void testNoopTimerAfterParserKilled();
    void testEnvelopeRequestThenParserKilled();
    void testReplacementThenParserKilled();
    void testOfflineWhileSelecting();
    void testRefusedSelectWithWaitingReplacement();

private:
    Imap::Mailbox::KeepMailboxOpenTask *keepTask() const;
    int liveParsers() const;
    Imap::Parser *parserOf(Imap::Mailbox::KeepMailboxOpenTask *task) const;
};

#endif
