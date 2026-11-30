/* Copyright (C) 2006 - 2014 Jan Kundrát <jkt@flaska.net>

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
#include <QtTest>
#include "data.h"
#include "test_Imap_BodyParts.h"
#include "Utils/FakeCapabilitiesInjector.h"
#include "Streams/FakeSocket.h"
#include "Imap/Model/ItemRoles.h"
#include "Imap/Model/MailboxTree.h"
#include "Imap/Network/FileDownloadManager.h"
#include "Imap/Network/MsgPartNetAccessManager.h"

struct Data {
    QString key;
    QString partId;
    QByteArray text;
    QString mimeType;

    typedef enum {INVALID_INDEX, NO_FETCHING, REGULAR} ItemType;
    ItemType itemType;

    Data(const QString &key, const QString &partId, const QByteArray &text, const QString &mimeType=QString()):
        key(key), partId(partId), text(text), mimeType(mimeType), itemType(REGULAR)
    {
    }

    Data(const QString &key, const ItemType itemType=INVALID_INDEX, const QString &mimeType=QString()):
        key(key), mimeType(mimeType), itemType(itemType)
    {
    }
};

Q_DECLARE_METATYPE(QList<Data>)

#if QT_VERSION < QT_VERSION_CHECK(5, 13, 0)
namespace QTest {
template <>
char *toString(const QModelIndex &index)
{
    QString buf;
    QDebug(&buf) << index;
    return qstrdup(buf.toUtf8().constData());
}
}
#endif

using namespace Imap::Mailbox;

/** @short Check that the part numbering works properly */
void BodyPartsTest::testPartIds()
{
    QFETCH(QByteArray, bodystructure);
    QFETCH(QList<Data>, mapping);

    // By default, there's a 50ms delay between the time we request a part download and the time it actually happens.
    // That's too long for a unit test.
    model->setProperty("impresario-imap-delayed-fetch-part", 0);

    helperSyncBNoMessages();
    cServer("* 1 EXISTS\r\n");
    cClient(t.mk("UID FETCH 1:* (FLAGS)\r\n"));
    cServer("* 1 FETCH (UID 333 FLAGS ())\r\n" + t.last("OK fetched\r\n"));

    QCOMPARE(model->rowCount(msgListB), 1);
    QModelIndex msg = msgListB.model()->index(0, 0, msgListB);
    QVERIFY(msg.isValid());
    QCOMPARE(model->rowCount(msg), 0);
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    cServer("* 1 FETCH (UID 333 BODYSTRUCTURE (" + bodystructure + "))\r\n" + t.last("OK fetched\r\n"));
    QVERIFY(model->rowCount(msg) > 0);

    const QString wherePrefix = QString::number(idxB.row()) + QLatin1Char('.') +
            QString::number(msgListB.row()) + QLatin1Char('.') + QString::number(msg.row()) + QLatin1Char('.');
    QCOMPARE(findIndexByPosition(model, wherePrefix.left(wherePrefix.size() - 1)), msg);

    for (auto it = mapping.constBegin(); it != mapping.constEnd(); ++it) {
        QModelIndex idx = findIndexByPosition(model, wherePrefix + it->key);
        if (it->itemType == Data::INVALID_INDEX) {
            if (idx.isValid()) {
                qDebug() << "Index " << it->key << " is valid";
                QFAIL("Unexpected valid index");
            }
            continue;
        }
        QVERIFY(idx.isValid());
        QString partId = idx.data(Imap::Mailbox::RolePartId).toString();
        QCOMPARE(partId, it->partId);

        QCOMPARE(idx.data(Imap::Mailbox::RolePartData).toString(), QString());

        if (it->itemType == Data::REGULAR) {
            cClient(t.mk("UID FETCH 333 (BODY.PEEK[") + partId.toUtf8() + "])\r\n");
            cServer("* 1 FETCH (UID 333 BODY[" + partId.toUtf8() + "] " + asLiteral(it->text) + ")\r\n"
                    + t.last("OK fetched\r\n"));
            QCOMPARE(idx.data(Imap::Mailbox::RolePartData).toByteArray(), it->text);
        } else if (it->itemType == Data::NO_FETCHING) {
            cEmpty();
            QCOMPARE(idx.data(Imap::Mailbox::RolePartData).toByteArray(), QByteArray());
        }

        if (!it->mimeType.isNull()) {
            QCOMPARE(idx.data(Imap::Mailbox::RolePartMimeType).toString(), it->mimeType);
        }
    }

    cEmpty();
    QVERIFY(errorSpy->isEmpty());
}


void BodyPartsTest::testPartIds_data()
{
    QTest::addColumn<QByteArray>("bodystructure");
    QTest::addColumn<QList<Data>>("mapping");

#define COLUMN_HEADER ("c" + QByteArray::number(Imap::Mailbox::TreeItem::OFFSET_HEADER))
#define COLUMN_TEXT ("c" + QByteArray::number(Imap::Mailbox::TreeItem::OFFSET_TEXT))
#define COLUMN_MIME ("c" + QByteArray::number(Imap::Mailbox::TreeItem::OFFSET_MIME))
#define COLUMN_RAW_CONTENTS ("c" + QByteArray::number(Imap::Mailbox::TreeItem::OFFSET_RAW_CONTENTS))

    QTest::newRow("plaintext")
        << bsPlaintext
        << (QList<Data>()
            // Part 1, a text/plain thing
            << Data(QStringLiteral("0"), QStringLiteral("1"), "blesmrt")
            // The MIME header of the whole message
            << Data(QString("0" + COLUMN_HEADER), QStringLiteral("HEADER"), "raw headers")
            // No other items
            << Data(QStringLiteral("0.1"))
            << Data(QStringLiteral("1"))
            );

    QTest::newRow("multipart-signed")
            << bsMultipartSignedTextPlain
            << (QList<Data>()
                //<< Data("0", "1", "blesmrt")
                << Data(QStringLiteral("0.0"), QStringLiteral("1"), "blesmrt")
                << Data(QStringLiteral("0.1"), QStringLiteral("2"), "signature")
                // No other parts shall be defined
                << Data(QStringLiteral("0.2"))
                << Data(QStringLiteral("0.0.0"))
                << Data(QStringLiteral("0.1.0"))
                << Data(QStringLiteral("1"))
                << Data(QStringLiteral("2"))
                );

    QTest::newRow("torture-test")
            << bsTortureTest
            << (QList<Data>()
                // Just a top-level child, the multipart/mixed one
                << Data(QStringLiteral("1"))
                // The root is a multipart/mixed item. It's not directly fetchable because it has no "part ID" in IMAP because
                // it's a "top-level multipart", i.e. a multipart which is a child of a message/rfc822.
                << Data(QStringLiteral("0"), Data::NO_FETCHING, QStringLiteral("multipart/mixed"))
                << Data(QString("0" + COLUMN_TEXT), QStringLiteral("TEXT"), "meh")
                << Data(QString("0" + COLUMN_HEADER), QStringLiteral("HEADER"), "meh")
                // There are no MIME or RAW modifier for the root message/rfc822
                << Data(QString("0" + COLUMN_MIME))
                << Data(QString("0" + COLUMN_RAW_CONTENTS))
                // The multipart/mixed is a top-level multipart, and as such it doesn't have the special children
                << Data(QString("0.0" + COLUMN_TEXT))
                << Data(QString("0.0" + COLUMN_HEADER))
                << Data(QString("0.0" + COLUMN_MIME))
                << Data(QString("0.0" + COLUMN_RAW_CONTENTS))
                << Data(QStringLiteral("0.0"), QStringLiteral("1"), "plaintext", QStringLiteral("text/plain"))
                << Data(QString("0.0.0" + COLUMN_MIME), QStringLiteral("1.MIME"), "Content-Type: blabla", QStringLiteral("text/plain"))
                // A text/plain part does not, however, support the TEXT and HEADER modifiers
                << Data(QString("0.0.0" + COLUMN_TEXT))
                << Data(QString("0.0.0" + COLUMN_HEADER))
                << Data(QStringLiteral("0.1.0.0"), QStringLiteral("2.1"), "plaintext another", QStringLiteral("text/plain"))
                << Data(QStringLiteral("0.1.0.1"), QStringLiteral("2.2"), "multipart mixed", QStringLiteral("multipart/mixed"))
                << Data(QStringLiteral("0.1.0.1.0"), QStringLiteral("2.2.1"), "text richtext", QStringLiteral("text/richtext"))
                << Data(QStringLiteral("0.1.0.2"), QStringLiteral("2.3"), "andrew thingy", QStringLiteral("application/andrew-inset"))
                );

    QTest::newRow("message-directly-within-message")
            << bsSignedInsideMessageInsideMessage
            << (QList<Data>()
                << Data(QStringLiteral("1"))
                << Data(QStringLiteral("0"), QStringLiteral("1"), "aaa", QStringLiteral("message/rfc822"))
                << Data(QStringLiteral("0.0"), Data::NO_FETCHING, QStringLiteral("multipart/signed"))
                << Data(QString("0.0" + COLUMN_TEXT), QStringLiteral("1.TEXT"), "meh")
                << Data(QStringLiteral("0.0.0"), QStringLiteral("1.1"), "bbb", QStringLiteral("text/plain"))
                << Data(QStringLiteral("0.0.1"), QStringLiteral("1.2"), "ccc", QStringLiteral("application/pgp-signature"))
                );
}

/** @short Check that we catch responses which refer to invalid data */
void BodyPartsTest::testInvalidPartFetch()
{
    QFETCH(QByteArray, bodystructure);
    QFETCH(QString, partId);

    // By default, there's a 50ms delay between the time we request a part download and the time it actually happens.
    // That's too long for a unit test.
    model->setProperty("impresario-imap-delayed-fetch-part", 0);

    helperSyncBNoMessages();
    cServer("* 1 EXISTS\r\n");
    cClient(t.mk("UID FETCH 1:* (FLAGS)\r\n"));
    cServer("* 1 FETCH (UID 333 FLAGS ())\r\n" + t.last("OK fetched\r\n"));

    QCOMPARE(model->rowCount(msgListB), 1);
    QModelIndex msg = msgListB.model()->index(0, 0, msgListB);
    QVERIFY(msg.isValid());
    QCOMPARE(model->rowCount(msg), 0);
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    cServer("* 1 FETCH (UID 333 BODYSTRUCTURE (" + bodystructure + "))\r\n" + t.last("OK fetched\r\n"));
    QVERIFY(model->rowCount(msg) > 0);

    {
        ExpectSingleErrorHere blocker(this);
        cServer("* 1 FETCH (UID 333 BODY[" + partId.toUtf8() + "] \"pwn\")\r\n");
    }
    QVERIFY(errorSpy->isEmpty());
}

void BodyPartsTest::testInvalidPartFetch_data()
{
    QTest::addColumn<QByteArray>("bodystructure");
    // QString allows us to use string literals
    QTest::addColumn<QString>("partId");

    QTest::newRow("extra-part-plaintext") << bsPlaintext << "2";
    QTest::newRow("extra-part-plaintext-child") << bsPlaintext << "1.1";
    QTest::newRow("extra-part-plaintext-zero") << bsPlaintext << "0";
    QTest::newRow("extra-part-signed-zero") << bsMultipartSignedTextPlain << "0";
    QTest::newRow("extra-part-signed-child-1") << bsMultipartSignedTextPlain << "1.0";
    QTest::newRow("extra-part-signed-child-2") << bsMultipartSignedTextPlain << "2.0";
    QTest::newRow("extra-part-signed-extra") << bsMultipartSignedTextPlain << "3";
    QTest::newRow("extra-part-signed-MIME") << bsMultipartSignedTextPlain << "MIME";
    QTest::newRow("extra-part-signed-1-TEXT") << bsMultipartSignedTextPlain << "1.TEXT";
    QTest::newRow("extra-part-signed-1-HEADER") << bsMultipartSignedTextPlain << "1.HEADER";
}

/** @short Check how fetching the raw part data is handled */
void BodyPartsTest::testFetchingRawParts()
{
    FakeCapabilitiesInjector injector(model);
    injector.injectCapability(QStringLiteral("BINARY"));
    model->setProperty("impresario-imap-delayed-fetch-part", 0);
    helperSyncBNoMessages();
    cServer("* 1 EXISTS\r\n");
    cClient(t.mk("UID FETCH 1:* (FLAGS)\r\n"));
    cServer("* 1 FETCH (UID 333 FLAGS ())\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(model->rowCount(msgListB), 1);
    QModelIndex msg = msgListB.model()->index(0, 0, msgListB);
    QVERIFY(msg.isValid());
    QCOMPARE(model->rowCount(msg), 0);
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    cServer("* 1 FETCH (UID 333 BODYSTRUCTURE (" + bsManyPlaintexts + "))\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(model->rowCount(msg), 1);
    QModelIndex rootMultipart = msg.model()->index(0, 0, msg);
    QVERIFY(rootMultipart.isValid());
    QCOMPARE(model->rowCount(rootMultipart), 5);

    QSignalSpy dataChangedSpy(model, SIGNAL(dataChanged(QModelIndex,QModelIndex)));

#define CHECK_DATACHANGED(ROW, INDEX) \
    QCOMPARE(dataChangedSpy[ROW][0].toModelIndex(), INDEX); \
    QCOMPARE(dataChangedSpy[ROW][1].toModelIndex(), INDEX);

    QModelIndex part, rawPart;
    QByteArray fakePartData = "Canary 1";

    // First make sure that we can fetch the raw version of a simple part which has not been fetched before.
    part = rootMultipart.model()->index(0, 0, rootMultipart);
    QCOMPARE(part.data(RolePartId).toString(), QString("1"));
    rawPart = part.model()->index(0, TreeItem::OFFSET_RAW_CONTENTS, part);
    QVERIFY(rawPart.isValid());
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), QByteArray());
    cClient(t.mk("UID FETCH 333 (BODY.PEEK[1])\r\n"));
    cServer("* 1 FETCH (UID 333 BODY[1] \"" + fakePartData.toBase64() + "\")\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(dataChangedSpy.size(), 1);
    CHECK_DATACHANGED(0, rawPart);
    QVERIFY(!part.data(RoleIsFetched).toBool());
    QVERIFY(rawPart.data(RoleIsFetched).toBool());
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), fakePartData.toBase64());
    QVERIFY(model->cache()->messagePart("b", 333, "1").isNull());
    QCOMPARE(model->cache()->messagePart("b", 333, "1.X-RAW"), fakePartData.toBase64());
    cEmpty();
    dataChangedSpy.clear();

    // Check that the same fetch is repeated when a request for raw, unprocessed data is made again
    part = rootMultipart.model()->index(1, 0, rootMultipart);
    QCOMPARE(part.data(RolePartId).toString(), QString("2"));
    rawPart = part.model()->index(0, TreeItem::OFFSET_RAW_CONTENTS, part);
    QVERIFY(rawPart.isValid());
    QCOMPARE(part.data(RolePartData).toByteArray(), QByteArray());
    cClient(t.mk("UID FETCH 333 (BINARY.PEEK[2])\r\n"));
    cServer("* 1 FETCH (UID 333 BINARY[2] \"ahoj\")\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(dataChangedSpy.size(), 1);
    CHECK_DATACHANGED(0, part);
    dataChangedSpy.clear();
    QVERIFY(part.data(RoleIsFetched).toBool());
    QVERIFY(!rawPart.data(RoleIsFetched).toBool());
    QCOMPARE(part.data(RolePartData).toString(), QString("ahoj"));
    QCOMPARE(model->cache()->messagePart("b", 333, "2"), QByteArray("ahoj"));
    QCOMPARE(model->cache()->messagePart("b", 333, "2.X-RAW").isNull(), true);
    // Trigger fetching of the raw data.
    // Make sure that we do *not* overwrite the already decoded data needlessly.
    // If the server is broken and performs the CTE decoding in a wrong way, let's just silently ignore this.
    fakePartData = "Canary 2";
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), QByteArray());
    cClient(t.mk("UID FETCH 333 (BODY.PEEK[2])\r\n"));
    cServer("* 1 FETCH (UID 333 BODY[2] \"" + fakePartData.toBase64() + "\")\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(dataChangedSpy.size(), 1);
    CHECK_DATACHANGED(0, rawPart);
    QVERIFY(part.data(RoleIsFetched).toBool());
    QVERIFY(rawPart.data(RoleIsFetched).toBool());
    QCOMPARE(part.data(RolePartData).toString(), QString("ahoj"));
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), fakePartData.toBase64());
    QVERIFY(model->cache()->messagePart("b", 333, "2").isNull());
    QCOMPARE(model->cache()->messagePart("b", 333, "2.X-RAW"), fakePartData.toBase64());
    cEmpty();
    dataChangedSpy.clear();

    // Make sure that requests for part whose raw form was already loaded is accommodated locally
    fakePartData = "Canary 3";
    part = rootMultipart.model()->index(2, 0, rootMultipart);
    QCOMPARE(part.data(RolePartId).toString(), QString("3"));
    rawPart = part.model()->index(0, TreeItem::OFFSET_RAW_CONTENTS, part);
    QVERIFY(rawPart.isValid());
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), QByteArray());
    cClient(t.mk("UID FETCH 333 (BODY.PEEK[3])\r\n"));
    cServer("* 1 FETCH (UID 333 BODY[3] \"" + fakePartData.toBase64() + "\")\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(dataChangedSpy.size(), 1);
    CHECK_DATACHANGED(0, rawPart);
    QVERIFY(!part.data(RoleIsFetched).toBool());
    QVERIFY(rawPart.data(RoleIsFetched).toBool());
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), fakePartData.toBase64());
    QCOMPARE(model->cache()->messagePart("b", 333, "3").isNull(), true);
    QCOMPARE(model->cache()->messagePart("b", 333, "3.X-RAW"), fakePartData.toBase64());
    cEmpty();
    dataChangedSpy.clear();
    // Now the request for actual part data shall be accommodated from the cache.
    // As this is a first request ever, there's no need to emit dataChanged. The on-disk cache is not populated.
    QCOMPARE(part.data(RolePartData).toByteArray(), fakePartData);
    QVERIFY(part.data(RoleIsFetched).toBool());
    QCOMPARE(dataChangedSpy.size(), 0);
    QCOMPARE(model->cache()->messagePart("b", 333, "3").isNull(), true);

    // Make sure that requests for already processed part are accommodated from the cache if possible
    fakePartData = "Canary 4";
    part = rootMultipart.model()->index(3, 0, rootMultipart);
    QCOMPARE(part.data(RolePartId).toString(), QString("4"));
    rawPart = part.model()->index(0, TreeItem::OFFSET_RAW_CONTENTS, part);
    QVERIFY(rawPart.isValid());
    model->cache()->setMsgPart(QStringLiteral("b"), 333, "4.X-RAW", fakePartData.toBase64());
    QVERIFY(!part.data(RoleIsFetched).toBool());
    QVERIFY(!rawPart.data(RoleIsFetched).toBool());
    QCOMPARE(part.data(RolePartData).toByteArray(), fakePartData);
    QCOMPARE(dataChangedSpy.size(), 0);
    QCOMPARE(model->cache()->messagePart("b", 333, "4").isNull(), true);
    cEmpty();
    dataChangedSpy.clear();

    // Make sure that requests for already processed part and the raw data are merged if they happen close enough and in the correct order
    fakePartData = "Canary 5";
    part = rootMultipart.model()->index(4, 0, rootMultipart);
    QCOMPARE(part.data(RolePartId).toString(), QString("5"));
    rawPart = part.model()->index(0, TreeItem::OFFSET_RAW_CONTENTS, part);
    QVERIFY(rawPart.isValid());
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), QByteArray());
    QCOMPARE(part.data(RolePartData).toByteArray(), QByteArray());
    cClient(t.mk("UID FETCH 333 (BODY.PEEK[5])\r\n"));
    cServer("* 1 FETCH (UID 333 BODY[5] \"" + fakePartData.toBase64() + "\")\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(dataChangedSpy.size(), 2);
    CHECK_DATACHANGED(0, rawPart);
    CHECK_DATACHANGED(1, part);
    dataChangedSpy.clear();
    QVERIFY(part.data(RoleIsFetched).toBool());
    QVERIFY(rawPart.data(RoleIsFetched).toBool());
    QCOMPARE(part.data(RolePartData).toString(), QString(fakePartData));
    QCOMPARE(rawPart.data(RolePartData).toByteArray(), fakePartData.toBase64());
    QVERIFY(model->cache()->messagePart("b", 333, "5").isNull());
    QCOMPARE(model->cache()->messagePart("b", 333, "5.X-RAW"), fakePartData.toBase64());
    cEmpty();
}

void BodyPartsTest::testFilenameExtraction()
{
    QFETCH(QByteArray, bodystructure);
    QFETCH(QString, partId);
    QFETCH(QString, filename);

    model->setProperty("impresario-imap-delayed-fetch-part", 0);
    helperSyncBNoMessages();
    cServer("* 1 EXISTS\r\n");
    cClient(t.mk("UID FETCH 1:* (FLAGS)\r\n"));
    cServer("* 1 FETCH (UID 333 FLAGS ())\r\n" + t.last("OK fetched\r\n"));

    QCOMPARE(model->rowCount(msgListB), 1);
    QModelIndex msg = msgListB.model()->index(0, 0, msgListB);
    QVERIFY(msg.isValid());
    QCOMPARE(model->rowCount(msg), 0);
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    cServer("* 1 FETCH (UID 333 BODYSTRUCTURE (" + bodystructure + "))\r\n" + t.last("OK fetched\r\n"));
    QVERIFY(model->rowCount(msg) > 0);

    const QString wherePrefix = QString::number(idxB.row()) + QLatin1Char('.') +
            QString::number(msgListB.row()) + QLatin1Char('.') + QString::number(msg.row()) + QLatin1Char('.');
    QCOMPARE(findIndexByPosition(model, wherePrefix.left(wherePrefix.size() - 1)), msg);

    QModelIndex idx = findIndexByPosition(model, wherePrefix + partId);
    QVERIFY(idx.isValid());
    QCOMPARE(idx.data(Imap::Mailbox::RolePartFileName).toString(), filename);
    QVERIFY(errorSpy->isEmpty());
    cEmpty();
}

void BodyPartsTest::testFilenameExtraction_data()
{
    QTest::addColumn<QByteArray>("bodystructure");
    QTest::addColumn<QString>("partId");
    QTest::addColumn<QString>("filename");


    QTest::newRow("evernote-plaintext-0") << bsEvernote << QStringLiteral("0") << QString(); // multipart/mixed
    QTest::newRow("evernote-plaintext-0.0") << bsEvernote << QStringLiteral("0.0") << QString(); // multipart/alternative
    QTest::newRow("evernote-plaintext-0.0.0") << bsEvernote << QStringLiteral("0.0.0") << QString(); // text/plain
    QTest::newRow("evernote-plaintext-0.0.1") << bsEvernote << QStringLiteral("0.0.1") << QString(); // text/html
    QTest::newRow("evernote-plaintext-0.1") << bsEvernote << QStringLiteral("0.1") << QStringLiteral("CAN0000009221(1)"); // application/octet-stream

    QTest::newRow("plaintext-just-filename") << bsPlaintextWithFilenameAsFilename << QStringLiteral("0") << QStringLiteral("pwn.txt");
    QTest::newRow("plaintext-just-obsolete-name") << bsPlaintextWithFilenameAsName << QStringLiteral("0") << QStringLiteral("pwn.txt");
    QTest::newRow("plaintext-filename-preferred-over-name") << bsPlaintextWithFilenameAsBoth << QStringLiteral("0") << QStringLiteral("pwn.txt");
    QTest::newRow("name-overwrites-empty-filename") << bsPlaintextEmptyFilename << QStringLiteral("0") << QStringLiteral("actual");
}

/** @short Ensure that an [UNKNOWN-CTE] with BINARY results in a fallback to regular FETCH */
void BodyPartsTest::testBinaryFallback()
{
    FakeCapabilitiesInjector injector(model);
    injector.injectCapability(QStringLiteral("BINARY"));
    model->setProperty("impresario-imap-delayed-fetch-part", 10);
    helperSyncBNoMessages();
    cServer("* 1 EXISTS\r\n");
    cClient(t.mk("UID FETCH 1:* (FLAGS)\r\n"));
    cServer("* 1 FETCH (UID 333 FLAGS ())\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(model->rowCount(msgListB), 1);
    QModelIndex msg = msgListB.model()->index(0, 0, msgListB);
    QVERIFY(msg.isValid());
    QCOMPARE(model->rowCount(msg), 0);
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    cServer("* 1 FETCH (UID 333 BODYSTRUCTURE (" + bsManyPlaintexts + "))\r\n" + t.last("OK fetched\r\n"));
    QCOMPARE(model->rowCount(msg), 1);
    QModelIndex rootMultipart = msg.model()->index(0, 0, msg);
    QVERIFY(rootMultipart.isValid());
    QCOMPARE(model->rowCount(rootMultipart), 5);

    QSignalSpy dataChangedSpy(model, SIGNAL(dataChanged(QModelIndex,QModelIndex)));

    {
        // One BINARY item fails, the other one is successfully retrieved
        auto part1 = rootMultipart.model()->index(0, 0, rootMultipart);
        auto part2 = rootMultipart.model()->index(1, 0, rootMultipart);
        QCOMPARE(part1.data(RolePartId).toString(), QString("1"));
        QCOMPARE(part1.data(RolePartData).toByteArray(), QByteArray());
        QCOMPARE(part2.data(RolePartId).toString(), QString("2"));
        QCOMPARE(part2.data(RolePartData).toByteArray(), QByteArray());
        QTest::qWait(15);
        cClientRegExp(t.mk("UID FETCH 333 \\((BINARY\\.PEEK\\[(2|1)\\] ?){2}\\)"));
        cServer("* 1 FETCH (UID 333 BINARY[2] \"ahoj\")\r\n");
        cServer(t.last("OK [UNKNOWN-CTE] some items failed to fetch\r\n"));
        QCOMPARE(dataChangedSpy.size(), 1);
        CHECK_DATACHANGED(0, part2);
        QVERIFY(!part1.data(RoleIsFetched).toBool());
        QVERIFY(!part1.data(RoleIsUnavailable).toBool());
        QVERIFY(part2.data(RoleIsFetched).toBool());
        QVERIFY(model->cache()->messagePart("b", 333, "1").isNull());
        QCOMPARE(model->cache()->messagePart("b", 333, "2"), QByteArray("ahoj"));
        dataChangedSpy.clear();
        // check that a retry worked
        QTest::qWait(15);
        cClient(t.mk("UID FETCH 333 (BODY.PEEK[1])\r\n"));
        cServer("* 1 FETCH (UID 333 BODY[1] \"" + QByteArray("recovered").toBase64() + "\")\r\n");
        cServer(t.last("OK fetched this time\r\n"));
        QCOMPARE(dataChangedSpy.size(), 1);
        CHECK_DATACHANGED(0, part1);
        QVERIFY(part1.data(RoleIsFetched).toBool());
        QCOMPARE(model->cache()->messagePart("b", 333, "1"), QByteArray("recovered"));
        dataChangedSpy.clear();
        cEmpty();
    }

    {
        // A retry of a failed BINARY fails with a NO [UNKNOWN-CTE], too.
        // A real server shouldn't do that, but we shouldn't enter an infinite loop, either.
        auto part3 = rootMultipart.model()->index(2, 0, rootMultipart);
        QCOMPARE(part3.data(RolePartId).toString(), QString("3"));
        QCOMPARE(part3.data(RolePartData).toByteArray(), QByteArray());
        QTest::qWait(15);
        cClient(t.mk("UID FETCH 333 (BINARY.PEEK[3])\r\n"));
        cServer(t.last("NO [UNKNOWN-CTE] some items failed to fetch\r\n"));
        QCOMPARE(dataChangedSpy.size(), 0);
        QVERIFY(!part3.data(RoleIsFetched).toBool());
        QVERIFY(!part3.data(RoleIsUnavailable).toBool());
        QTest::qWait(15);
        cClient(t.mk("UID FETCH 333 (BODY.PEEK[3])\r\n"));
        cServer(t.last("NO [UNKNOWN-CTE] pwned\r\n"));
        QCOMPARE(dataChangedSpy.size(), 1);
        CHECK_DATACHANGED(0, part3);
        QVERIFY(!part3.data(RoleIsFetched).toBool());
        QVERIFY(part3.data(RoleIsUnavailable).toBool());
        QVERIFY(model->cache()->messagePart("b", 333, "3").isNull());
        dataChangedSpy.clear();
        QTest::qWait(15);
        cEmpty();
    }

    {
        // A retry of a failed BINARY fails with a regular NO, but without any [UNKNOWN-CTE] this time.
        auto part4 = rootMultipart.model()->index(3, 0, rootMultipart);
        QCOMPARE(part4.data(RolePartId).toString(), QString("4"));
        QCOMPARE(part4.data(RolePartData).toByteArray(), QByteArray());
        QTest::qWait(15);
        cClient(t.mk("UID FETCH 333 (BINARY.PEEK[4])\r\n"));
        cServer(t.last("NO [UNKNOWN-CTE] some items failed to fetch\r\n"));
        QCOMPARE(dataChangedSpy.size(), 0);
        QVERIFY(!part4.data(RoleIsFetched).toBool());
        QVERIFY(!part4.data(RoleIsUnavailable).toBool());
        QTest::qWait(15);
        cClient(t.mk("UID FETCH 333 (BODY.PEEK[4])\r\n"));
        cServer(t.last("NO just go away\r\n"));
        QCOMPARE(dataChangedSpy.size(), 1);
        CHECK_DATACHANGED(0, part4);
        QVERIFY(!part4.data(RoleIsFetched).toBool());
        QVERIFY(part4.data(RoleIsUnavailable).toBool());
        QVERIFY(model->cache()->messagePart("b", 333, "4").isNull());
        dataChangedSpy.clear();
        QTest::qWait(15);
        cEmpty();

        // Asking again resets the unavailable part and fetches it once more
        QVERIFY(part4.data(RoleRetryIfUnavailable).toBool());
        QVERIFY(!part4.data(RoleIsUnavailable).toBool());
        QTest::qWait(15);
        cClient(t.mk("UID FETCH 333 (BODY.PEEK[4])\r\n"));
        cServer("* 1 FETCH (UID 333 BODY[4] \"" + QByteArray("retried").toBase64() + "\")\r\n");
        cServer(t.last("OK fetched after a retry\r\n"));
        QCOMPARE(dataChangedSpy.size(), 1);
        CHECK_DATACHANGED(0, part4);
        QVERIFY(part4.data(RoleIsFetched).toBool());
        QCOMPARE(model->cache()->messagePart("b", 333, "4"), QByteArray("retried"));
        dataChangedSpy.clear();

        // A part which is available already is left alone
        QVERIFY(part4.data(RoleRetryIfUnavailable).toBool());
        QTest::qWait(15);
        cEmpty();
    }
}

/** @short A server which refuses the metadata, or answers without it, leaves the message unavailable, not loading */
void BodyPartsTest::testRefusedMetadataFetch()
{
    helperSyncBNoMessages();
    cServer("* 1 EXISTS\r\n");
    cClient(t.mk("UID FETCH 1:* (FLAGS)\r\n"));
    cServer("* 1 FETCH (UID 333 FLAGS ())\r\n" + t.last("OK fetched\r\n"));
    QPersistentModelIndex msg = msgListB.model()->index(0, 0, msgListB);
    QVERIFY(msg.isValid());
    QSignalSpy dataChangedSpy(model, &QAbstractItemModel::dataChanged);
    const auto changedMessage = [&dataChangedSpy, &msg]() {
        return std::any_of(dataChangedSpy.cbegin(), dataChangedSpy.cend(),
                           [&msg](const QList<QVariant> &args) { return args[0].toModelIndex() == msg; });
    };

    QCOMPARE(model->rowCount(msg), 0);
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    QVERIFY(!msg.data(RoleIsUnavailable).toBool());
    dataChangedSpy.clear();
    cServer(t.last("NO refused\r\n"));
    QVERIFY(msg.data(RoleIsUnavailable).toBool());
    QVERIFY(!msg.data(RoleIsFetched).toBool());
    QVERIFY(changedMessage());
    // Looking at it again does not ask again
    QCOMPARE(model->rowCount(msg), 0);
    cEmpty();

    // A retry asks again; a reply without the data leaves it unavailable, too
    QVERIFY(msg.data(RoleRetryIfUnavailable).toBool());
    QVERIFY(!msg.data(RoleIsUnavailable).toBool());
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    dataChangedSpy.clear();
    cServer(t.last("OK nothing to see\r\n"));
    QVERIFY(msg.data(RoleIsUnavailable).toBool());
    QVERIFY(changedMessage());
    cEmpty();

    // Another retry loads it
    QVERIFY(msg.data(RoleRetryIfUnavailable).toBool());
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    cServer("* 1 FETCH (UID 333 ENVELOPE (NIL \"subject\" NIL NIL NIL NIL NIL NIL NIL NIL) "
            "INTERNALDATE \"17-Jul-1996 02:44:25 -0700\" RFC822.SIZE 89 BODYSTRUCTURE (" + bsPlaintext + "))\r\n"
            + t.last("OK fetched\r\n"));
    QVERIFY(msg.data(RoleIsFetched).toBool());
    QVERIFY(!msg.data(RoleIsUnavailable).toBool());
    QCOMPARE(model->rowCount(msg), 1);
    cEmpty();
}

/** @short Offline, saving a part which was never downloaded fails before a file name is asked for; a cached part
 * can be saved, and cancelling the file name or picking a place which cannot be written leaves no file */
void BodyPartsTest::testDownloadOffline()
{
    helperSyncBNoMessages();
    cServer("* 1 EXISTS\r\n");
    cClient(t.mk("UID FETCH 1:* (FLAGS)\r\n"));
    cServer("* 1 FETCH (UID 333 FLAGS ())\r\n" + t.last("OK fetched\r\n"));
    QPersistentModelIndex msg = msgListB.model()->index(0, 0, msgListB);
    QCOMPARE(model->rowCount(msg), 0);
    cClient(t.mk("UID FETCH 333 (" FETCH_METADATA_ITEMS ")\r\n"));
    cServer("* 1 FETCH (UID 333 BODYSTRUCTURE (" + bsManyPlaintexts + "))\r\n" + t.last("OK fetched\r\n"));
    const QModelIndex rootMultipart = msg.model()->index(0, 0, msg);
    const QPersistentModelIndex part1 = rootMultipart.model()->index(0, 0, rootMultipart);
    const QPersistentModelIndex part2 = rootMultipart.model()->index(1, 0, rootMultipart);
    QVERIFY(part1.isValid());
    QVERIFY(part2.isValid());

    LibMailboxSync::setModelNetworkPolicy(model, NETWORK_OFFLINE);
    cClient(t.mk("LOGOUT\r\n"));
    cServer(t.last("OK logged out\r\n") + "* BYE see ya\r\n");

    // Part 2 was looked for while offline, and arrives in the cache later, for example from another window
    part2.data(RolePartData);
    QVERIFY(part2.data(RoleIsUnavailable).toBool());
    model->cache()->setMsgPart(QStringLiteral("b"), 333, "2", "cached text");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Imap::Network::MsgPartNetAccessManager netAccess;
    netAccess.setModelMessage(msg);

    {
        Imap::Network::FileDownloadManager download(nullptr, &netAccess, part1);
        QSignalSpy nameSpy(&download, &Imap::Network::FileDownloadManager::fileNameRequested);
        QSignalSpy failSpy(&download, &Imap::Network::FileDownloadManager::transferError);
        download.downloadPart();
        QCOMPARE(nameSpy.size(), 0);
        QCOMPARE(failSpy.size(), 1);
        QVERIFY(!failSpy[0][0].toString().isEmpty());
        QVERIFY(part1.data(RoleIsUnavailable).toBool());
    }

    {
        Imap::Network::FileDownloadManager download(nullptr, &netAccess, part2);
        const QString target = dir.filePath(QStringLiteral("part2.txt"));
        connect(&download, &Imap::Network::FileDownloadManager::fileNameRequested, this,
                [&target](QString *fileName) { *fileName = target; });
        QSignalSpy failSpy(&download, &Imap::Network::FileDownloadManager::transferError);
        QSignalSpy savedSpy(&download, &Imap::Network::FileDownloadManager::succeeded);
        download.downloadPart();
        QVERIFY(part2.data(RoleIsFetched).toBool());
        QVERIFY(savedSpy.wait(1000));
        QCOMPARE(failSpy.size(), 0);
        QFile saved(target);
        QVERIFY(saved.open(QIODevice::ReadOnly));
        QCOMPARE(saved.readAll(), QByteArray("cached text"));
    }

    {
        // The user closes the file dialog
        Imap::Network::FileDownloadManager download(nullptr, &netAccess, part2);
        connect(&download, &Imap::Network::FileDownloadManager::fileNameRequested, this,
            [](QString *fileName) { fileName->clear(); });
        QSignalSpy cancelSpy(&download, &Imap::Network::FileDownloadManager::cancelled);
        QSignalSpy failSpy(&download, &Imap::Network::FileDownloadManager::transferError);
        QSignalSpy savedSpy(&download, &Imap::Network::FileDownloadManager::succeeded);
        download.downloadPart();
        QCOMPARE(cancelSpy.size(), 1);
        QTest::qWait(50);
        QCOMPARE(failSpy.size(), 0);
        QCOMPARE(savedSpy.size(), 0);
    }

    // A folder which does not exist, and a name which is taken by a folder; permissions would not stop root in a
    // container
    QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("taken")));
    for (const QString &name : {QStringLiteral("missing/part2.txt"), QStringLiteral("taken")}) {
        Imap::Network::FileDownloadManager download(nullptr, &netAccess, part2);
        const QString target = dir.filePath(name);
        connect(&download, &Imap::Network::FileDownloadManager::fileNameRequested, this,
            [&target](QString *fileName) { *fileName = target; });
        QSignalSpy failSpy(&download, &Imap::Network::FileDownloadManager::transferError);
        QSignalSpy savedSpy(&download, &Imap::Network::FileDownloadManager::succeeded);
        download.downloadPart();
        QTRY_COMPARE_WITH_TIMEOUT(failSpy.size(), 1, 1000);
        QVERIFY2(!failSpy[0][0].toString().isEmpty(), qPrintable(name));
        QTest::qWait(50);
        QCOMPARE(failSpy.size(), 1);
        QCOMPARE(savedSpy.size(), 0);
        QVERIFY(!QFileInfo(target).isFile());
    }
}

QTEST_GUILESS_MAIN(BodyPartsTest)
