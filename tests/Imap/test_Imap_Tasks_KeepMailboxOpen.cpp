/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QPointer>
#include <QTest>

#include "test_Imap_Tasks_KeepMailboxOpen.h"
#include "Streams/FakeSocket.h"
#include "Imap/Model/ItemRoles.h"
#include "Imap/Model/MailboxTree.h"
#include "Imap/Model/TaskPresentationModel.h"
#include "Imap/Tasks/KeepMailboxOpenTask.h"
#include "Imap/Tasks/ObtainSynchronizedMailboxTask.h"
#include "Utils/FakeCapabilitiesInjector.h"

using namespace Imap::Mailbox;

namespace {

void settle()
{
    for (int i = 0; i < 10; ++i)
        QCoreApplication::processEvents();
}

}

void ImapKeepMailboxOpenTest::init()
{
    m_fakeOpenTask = true;
    m_fakeListCommand = true;
    LibMailboxSync::init();
}

KeepMailboxOpenTask *ImapKeepMailboxOpenTest::keepTask() const
{
    const QModelIndex parser = model->taskModel()->index(0, 0);
    const QModelIndex first = model->taskModel()->index(0, 0, parser);
    return dynamic_cast<KeepMailboxOpenTask *>(static_cast<ImapTask *>(first.internalPointer()));
}

int ImapKeepMailboxOpenTest::liveParsers() const
{
    int count = 0;
    for (const auto &state : std::as_const(model->m_parsers)) {
        if (state.parser)
            ++count;
    }
    return count;
}

Imap::Parser *ImapKeepMailboxOpenTest::parserOf(KeepMailboxOpenTask *task) const
{
    return task->parser;
}

/** @short Going offline while envelopes are queued only logs out, and the queued messages become unavailable */
void ImapKeepMailboxOpenTest::testEnvelopeRequestThenOffline()
{
    initialMessages(3);
    cEmpty();
    QPointer<KeepMailboxOpenTask> keep = keepTask();
    QVERIFY(keep);
    const QPersistentModelIndex msg = model->index(0, 0, msgListA);
    msg.data(RoleMessageSubject);
    QCOMPARE(keep->requestedEnvelopes.size(), 3);
    QVERIFY(keep->fetchEnvelopeTimer->isActive());

    setModelNetworkPolicy(model, NETWORK_OFFLINE);
    if (keep) {
        QVERIFY(!keep->fetchEnvelopeTimer->isActive());
        QVERIFY(keep->requestedEnvelopes.isEmpty());
    }
    settle();
    cClient(t.mk("LOGOUT\r\n"));
    cEmpty();
    QVERIFY(msg.data(RoleIsUnavailable).toBool());
}

/** @short A lost connection leaves nothing behind which could write to it or open another one */
void ImapKeepMailboxOpenTest::testEnvelopeRequestThenDisconnect()
{
    initialMessages(3);
    cEmpty();
    QPointer<KeepMailboxOpenTask> keep = keepTask();
    QVERIFY(keep);
    const QPersistentModelIndex msg = model->index(0, 0, msgListA);
    msg.data(RoleMessageSubject);
    QVERIFY(keep->fetchEnvelopeTimer->isActive());

    SOCK->fakeDisconnect(QStringLiteral("Connection reset by peer"));
    settle();
    QCOMPARE(model->m_parsers.size(), 0);
    QVERIFY(!keep);
    QVERIFY(msg.data(RoleIsUnavailable).toBool());
}

/** @short A dead task does not send NOOP once the connection has been killed */
void ImapKeepMailboxOpenTest::testNoopTimerAfterParserKilled()
{
    model->setProperty("impresario-imap-noop-period", 10);
    initialMessages(3);
    QPointer<KeepMailboxOpenTask> keep = keepTask();
    QVERIFY(keep);
    QVERIFY(keep->noopTimer->isActive());

    model->killParser(parserOf(keep), Model::PARSER_KILL_HARD);
    QVERIFY(keep);
    QVERIFY(!keep->noopTimer->isActive());
    QTest::qWait(50);
    settle();
    cEmpty();
    if (keep) {
        const auto &active = model->m_parsers.value(parserOf(keep)).activeTasks;
        QCOMPARE(active.size(), 1);
        QCOMPARE(active.front(), keep.data());
    }
}

/** @short A dead task with queued envelopes neither fetches them elsewhere nor leaves them loading for good

Before the fix, the queued timeout created a FetchMsgMetadataTask after the task had detached from its mailbox, and
that task opened a brand new connection.
*/
void ImapKeepMailboxOpenTest::testEnvelopeRequestThenParserKilled()
{
    initialMessages(3);
    cEmpty();
    QPointer<KeepMailboxOpenTask> keep = keepTask();
    QVERIFY(keep);
    const QPersistentModelIndex msg = model->index(0, 0, msgListA);
    msg.data(RoleMessageSubject);
    QVERIFY(keep->fetchEnvelopeTimer->isActive());

    model->killParser(parserOf(keep), Model::PARSER_KILL_HARD);
    QVERIFY(keep);
    QVERIFY(!keep->fetchEnvelopeTimer->isActive());
    QVERIFY(keep->requestedEnvelopes.isEmpty());
    settle();
    cEmpty();
    QCOMPARE(model->m_parsers.size(), 1);
    QCOMPARE(liveParsers(), 0);
    QVERIFY(msg.data(RoleIsUnavailable).toBool());

    // Asking again goes through a new connection
    QVERIFY(msg.data(RoleRetryIfUnavailable).toBool());
    settle();
    QCOMPARE(liveParsers(), 1);
}

/** @short A replacement which is waiting for a connection that dies is taken down too, so its mailbox can open again */
void ImapKeepMailboxOpenTest::testReplacementThenParserKilled()
{
    initialMessages(3);
    cEmpty();
    QPointer<KeepMailboxOpenTask> keep = keepTask();
    QVERIFY(keep);
    model->index(0, 0, msgListA).data(RoleMessageSubject);
    model->switchToMailbox(idxB);
    settle();
    // The replacement flushes the envelopes which were queued for the old mailbox first
    cClient(t.mk("UID FETCH 1:3 (ENVELOPE INTERNALDATE BODYSTRUCTURE RFC822.SIZE BODY.PEEK[HEADER.FIELDS (References "
                 "List-Post List-Id List-Unsubscribe List-Subscribe List-Help List-Archive List-Owner)])\r\n"));
    QVERIFY(keep->shouldExit);
    QCOMPARE(keep->waitingObtainTasks.size(), 1);
    QPointer<ObtainSynchronizedMailboxTask> obtain = keep->waitingObtainTasks.front();

    model->killParser(parserOf(keep), Model::PARSER_KILL_HARD);
    settle();
    QVERIFY(!obtain || obtain->isFinished());

    model->switchToMailbox(idxB);
    settle();
    QCOMPARE(liveParsers(), 1);
    // A new connection numbers its commands from the start
    t = TagGenerator();
    cClient(t.mk("SELECT b\r\n"));
}

/** @short Going offline before the mailbox is selected starts nothing once the SELECT completes */
void ImapKeepMailboxOpenTest::testOfflineWhileSelecting()
{
    model->setProperty("impresario-imap-noop-period", 10);
    QCOMPARE(model->rowCount(msgListB), 0);
    cClient(t.mk("SELECT b\r\n"));
    const QByteArray selectTag = t.last();
    setModelNetworkPolicy(model, NETWORK_OFFLINE);
    settle();
    cClient(t.mk("LOGOUT\r\n"));
    cServer(QByteArray("* 0 EXISTS\r\n* OK [UIDVALIDITY 1] .\r\n* OK [UIDNEXT 1] .\r\n") + selectTag
            + " OK selected\r\n");
    QTest::qWait(50);
    settle();
    cEmpty();
}

/** @short When the server refuses a SELECT, the switch which was queued behind it is not stranded */
void ImapKeepMailboxOpenTest::testRefusedSelectWithWaitingReplacement()
{
    initialMessages(3);
    model->switchToMailbox(idxB);
    cClient(t.mk("SELECT b\r\n"));
    const QByteArray selectB = t.last();
    model->switchToMailbox(idxC);
    settle();
    cEmpty();
    cServer(selectB + " NO [UNAVAILABLE] Mailbox is locked\r\n");
    settle();

    // The switch to C was killed along with B, so asking for C again starts afresh on the same connection
    model->switchToMailbox(idxC);
    settle();
    QCOMPARE(liveParsers(), 1);
    cClient(t.mk("SELECT c\r\n"));
}

void ImapKeepMailboxOpenTest::selectBWithThreeMessages()
{
    FakeCapabilitiesInjector injector(model);
    injector.injectCapability(QStringLiteral("UNSELECT"));
    QCOMPARE(model->rowCount(msgListB), 0);
    cClient(t.mk("SELECT b\r\n"));
    cServer(QByteArray("* 3 EXISTS\r\n* OK [UIDVALIDITY 1] .\r\n* OK [UIDNEXT 10] .\r\n") + t.last()
            + " OK selected\r\n");
    cClient(t.mk("UID SEARCH ALL\r\n"));
}

/** @short A failed UID SEARCH leaves the mailbox before the updates which the server keeps sending reach no handler

Before the fix, the mailbox stayed selected with no task maintaining it, and the next untagged EXISTS for it broke the
connection with an "unexpected response" error.
*/
void ImapKeepMailboxOpenTest::testFailedUidSearchLeavesMailbox()
{
    selectBWithThreeMessages();
    cServer(t.last() + " NO search failed\r\n");
    cClient(t.mk("UNSELECT\r\n"));
    const QByteArray unselect = t.last();
    cServer("* 4 EXISTS\r\n* 1 FETCH (FLAGS (\\Seen))\r\n");
    cServer(unselect + " OK closed\r\n");
    settle();
    QCOMPARE(liveParsers(), 1);
    QCOMPARE(model->m_parsers.begin()->connState, Imap::CONN_STATE_AUTHENTICATED);

    // Nothing is selected any more, so another mailbox opens without waiting for a [CLOSED] code
    model->switchToMailbox(idxC);
    settle();
    cClient(t.mk("SELECT c\r\n"));
}

/** @short A failed FETCH FLAGS leaves the mailbox, which can then be opened again */
void ImapKeepMailboxOpenTest::testFailedFlagsLeavesMailbox()
{
    selectBWithThreeMessages();
    cServer(QByteArray("* SEARCH 4 5 6\r\n") + t.last() + " OK search\r\n");
    cClient(t.mk("FETCH 1:3 (FLAGS)\r\n"));
    cServer(t.last() + " NO flags failed\r\n");
    cClient(t.mk("UNSELECT\r\n"));
    cServer(t.last() + " OK closed\r\n");
    settle();
    cEmpty();

    model->switchToMailbox(idxB);
    settle();
    cClient(t.mk("SELECT b\r\n"));
}

/** @short A mailbox which disappears while its sync waits for the previous mailbox is not synced */
void ImapKeepMailboxOpenTest::testMailboxGoneWhileWaiting()
{
    initialMessages(3);
    cEmpty();
    model->index(0, 0, msgListA).data(RoleMessageSubject);
    model->switchToMailbox(idxB);
    settle();
    // The replacement flushes the envelopes which were queued for the old mailbox first
    cClient(t.mk("UID FETCH 1:3 (ENVELOPE INTERNALDATE BODYSTRUCTURE RFC822.SIZE BODY.PEEK[HEADER.FIELDS (References "
                 "List-Post List-Id List-Unsubscribe List-Subscribe List-Help List-Archive List-Owner)])\r\n"));
    const QByteArray fetch = t.last();

    QStringList without = taskFactoryUnsafe->fakeListChildMailboxesMap[QString()];
    without.removeAll(QStringLiteral("b"));
    taskFactoryUnsafe->fakeListChildMailboxesMap[QString()] = without;
    model->reloadMailboxList();
    settle();
    QVERIFY(!idxB.isValid());

    cServer(fetch + " OK fetched\r\n");
    settle();
    // Nobody selects the vanished mailbox; the connection only leaves the old one
    const QByteArray written = SOCK->writtenStuff();
    QVERIFY2(written.startsWith(t.mk("EXAMINE \"trojita non existing ")), written.constData());
    QVERIFY(!written.contains("SELECT b"));
    cServer(t.last() + " NO no such mailbox\r\n");
    settle();
    cEmpty();
    QCOMPARE(liveParsers(), 1);

    const QModelIndex freshC = model->index(2, 0, QModelIndex());
    QCOMPARE(freshC.data(Qt::DisplayRole).toString(), QStringLiteral("c"));
    model->switchToMailbox(freshC);
    settle();
    cClient(t.mk("SELECT c\r\n"));
}

/** @short A request which needs no mailbox and arrives while the old mailbox is about to be left is still sent

Before the fix, the switch queued the hand-over to the replacement, and the request which arrived in the meantime made
the queued hand-over fail an assertion, or, without assertions, wait forever.
*/
void ImapKeepMailboxOpenTest::testRequestWhileReplacementIsQueued()
{
    initialMessages(3);
    cEmpty();
    QPointer<KeepMailboxOpenTask> keep = keepTask();
    QVERIFY(keep);
    model->switchToMailbox(idxB);
    // Before the event loop runs the queued hand-over
    model->createMailbox(QStringLiteral("d"));
    QVERIFY(keep->shouldExit);
    QCOMPARE(keep->dependingTasksNoMailbox.size(), 1);
    settle();
    cClient(t.mk("CREATE d\r\n"));
    cServer(t.last() + " OK created\r\n");
    settle();
    // The new mailbox is listed, and the old one is left for the switch once the request is done
    const QByteArray list = t.mk("LIST \"\" d\r\n");
    cClient(list + t.mk("SELECT b\r\n"));
    QVERIFY(!keep || keep->isFinished());
}

/** @short Going offline closes the socket when the server never answers the LOGOUT

Before the fix, the close was scheduled after the return statement in Parser::logout(), so it never happened.
*/
void ImapKeepMailboxOpenTest::testLogoutWithoutReply()
{
    initialMessages(3);
    cEmpty();
    setModelNetworkPolicy(model, NETWORK_OFFLINE);
    settle();
    cClient(t.mk("LOGOUT\r\n"));
    QTest::qWait(1200);
    cClient("[*** close ***]");
}

QTEST_GUILESS_MAIN(ImapKeepMailboxOpenTest)
