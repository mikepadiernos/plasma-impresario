/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "MSA/Sendmail.h"
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

/** @short Each message handed to a sendmail-compatible command ends in exactly one result */
class SendmailTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    /** @short A shell script with @p body, run as the sendmail command */
    QString script(const QByteArray &body)
    {
        const QString path = m_dir.filePath(QStringLiteral("sendmail.sh"));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return {};
        file.write(body);
        return path;
    }

    /** @short Larger than a pipe's buffer, so a command which does not read it cannot take it all */
    static QByteArray largeMessage()
    {
        return QByteArrayLiteral("Subject: test\r\n\r\n") + QByteArray(1024 * 1024, 'x') + QByteArrayLiteral("\r\n");
    }

    struct Result {
        int sent = 0;
        QStringList errors;
    };

    Result send(const QString &command, const QStringList &args, const QByteArray &message)
    {
        MSA::Sendmail sendmail(nullptr, command, args);
        QSignalSpy sent(&sendmail, &MSA::AbstractMSA::sent);
        QSignalSpy errors(&sendmail, &MSA::AbstractMSA::error);
        sendmail.sendMail(QByteArrayLiteral("from@example.test"), {QByteArrayLiteral("rcpt@example.test")}, message);
        [&]() { QTRY_VERIFY_WITH_TIMEOUT(!sent.isEmpty() || !errors.isEmpty(), 10000); }();
        // Anything reported late would arrive now
        QTest::qWait(300);
        Result result;
        result.sent = sent.size();
        for (const QList<QVariant> &error : std::as_const(errors))
            result.errors << error.first().toString();
        return result;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
    }

    void deliveryReportsSentOnce()
    {
        const QString delivered = m_dir.filePath(QStringLiteral("delivered"));
        const QString command = script("cat > '" + delivered.toUtf8() + "'\n");
        const QByteArray message = largeMessage();
        const Result result = send(QStringLiteral("/bin/sh"), {command}, message);
        QCOMPARE(result.sent, 1);
        QVERIFY2(result.errors.isEmpty(), qPrintable(result.errors.join(QLatin1Char('\n'))));
        QFile file(delivered);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), message);
    }

    void refusalBeforeReadingReportsOneError()
    {
        // The command refuses without reading the message, so writing it fails before the command exits
        const QString command = script("exec 0<&-; echo 'synthetic refusal' >&2; sleep 0.5; exit 75\n");
        const Result result = send(QStringLiteral("/bin/sh"), {command}, largeMessage());
        QCOMPARE(result.sent, 0);
        QVERIFY2(result.errors.size() == 1, qPrintable(result.errors.join(QLatin1Char('\n'))));
        QVERIFY2(result.errors.first().contains(QLatin1String("synthetic refusal")), qPrintable(result.errors.first()));
        QVERIFY2(result.errors.first().contains(QLatin1String("75")), qPrintable(result.errors.first()));
    }

    void successWithoutReadingIsNotSent()
    {
        // A command which ends successfully but never took the message has not delivered it
        const QString command = script("exit 0\n");
        const Result result = send(QStringLiteral("/bin/sh"), {command}, largeMessage());
        QCOMPARE(result.sent, 0);
        QVERIFY2(result.errors.size() == 1, qPrintable(result.errors.join(QLatin1Char('\n'))));
        QVERIFY2(result.errors.first().contains(QLatin1String("before reading the whole message")),
            qPrintable(result.errors.first()));
    }

    void crashReportsOneError()
    {
        const QString command = script("cat > /dev/null; kill -KILL $$\n");
        const Result result
            = send(QStringLiteral("/bin/sh"), {command}, QByteArrayLiteral("Subject: test\r\n\r\nbody\r\n"));
        QCOMPARE(result.sent, 0);
        QVERIFY2(result.errors.size() == 1, qPrintable(result.errors.join(QLatin1Char('\n'))));
        QVERIFY2(
            result.errors.first().contains(QLatin1String("stopped unexpectedly")), qPrintable(result.errors.first()));
    }

    void missingCommandReportsOneError()
    {
        const Result result = send(
            m_dir.filePath(QStringLiteral("no-such-sendmail")), {}, QByteArrayLiteral("Subject: test\r\n\r\nbody\r\n"));
        QCOMPARE(result.sent, 0);
        QVERIFY2(result.errors.size() == 1, qPrintable(result.errors.join(QLatin1Char('\n'))));
    }
};

QTEST_GUILESS_MAIN(SendmailTest)

#include "test_Sendmail.moc"
