/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Common/MetaTypes.h"
#include "Common/Paths.h"
#include "Common/PrivateFiles.h"
#include "Common/SettingsNames.h"
#include "Composer/SenderIdentitiesModel.h"
#include "Gui/AttachmentPanel.h"
#include "Gui/CompleteMessageWidget.h"
#include "Gui/ComposeWidget.h"
#include "Gui/EmbeddedWebView.h"
#include "Gui/InlineNotificationBar.h"
#include "Gui/MailAutomation.h"
#include "Gui/MailBoxTreeView.h"
#include "Gui/MailboxPickerDialog.h"
#include "Gui/MessageDetailsPanel.h"
#include "Gui/MessageHeadersWidget.h"
#include "Gui/MessageSourceWidget.h"
#include "Gui/MsgListView.h"
#include "Gui/ReaderActionBar.h"
#include "IPC/MainWindowBridge.h"
#include "Gui/Window.h"
#include "Imap/Model/ItemRoles.h"
#include "Imap/Model/MsgListModel.h"
#include "Imap/Model/ImapAccess.h"
#include "Imap/Model/SystemNetworkWatcher.h"
#include "Imap/Model/Utils.h"
#include "UiUtils/ActivityLog.h"
#include "UiUtils/MailRules.h"
#include "UiUtils/NewMail.h"
#include "configure.cmake.h"
#ifdef IMPRESARIO_HAVE_WEBENGINE
#include "Gui/WebEngineMessageProfile.h"
#endif
#include "static_plugins.h"
#include "UiUtils/SettingsStore.h"

#include <KLocalizedString>
#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QMimeData>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QTextEdit>
#include <QTimer>
#include <QTreeView>
#include <QUrlQuery>
#include <QWebEnginePage>
#include <QWebEngineView>
#include <functional>
#include <memory>

namespace {

// Synthetic credentials for a disposable loopback server; never point this test at a real account.
const QString syntheticPassword = QStringLiteral("synthetic-test-only");
const QString userAddress = QStringLiteral("panels@example.test");

QModelIndex findMailbox(const QAbstractItemModel *model, const QString &name)
{
    if (!model || model->rowCount() == 0)
        return {};
    const QModelIndexList matches = model->match(model->index(0, 0), Imap::Mailbox::RoleMailboxName, name, 1, Qt::MatchExactly);
    return matches.isEmpty() ? QModelIndex() : QModelIndex(matches.first());
}

QModelIndex findMessage(Gui::MsgListView *view, const QString &subject)
{
    QAbstractItemModel *model = view->model();
    if (!model || model->rowCount() == 0)
        return {};
    const QModelIndexList matches = model->match(model->index(0, 0), Imap::Mailbox::RoleMessageSubject, subject, 1,
                                                 Qt::MatchExactly | Qt::MatchRecursive);
    return matches.isEmpty() ? QModelIndex() : QModelIndex(matches.first());
}

/** The number of messages which the server stores in a Maildir folder, such as ".Sent" */
int storedMessages(const QString &folder)
{
    const QDir maildir(qEnvironmentVariable("PLASMA_TEST_MAILDIR") + QLatin1Char('/') + folder);
    return int(QDir(maildir.filePath(QStringLiteral("cur"))).entryList(QDir::Files).size()
               + QDir(maildir.filePath(QStringLiteral("new"))).entryList(QDir::Files).size());
}

/** The Maildir flags, such as "FS", of the message in @p folder whose Message-ID is <@p messageId>, or a null string */
QString storedFlagsOfMessage(const QString &folder, const QByteArray &messageId)
{
    const QDir maildir(qEnvironmentVariable("PLASMA_TEST_MAILDIR") + QLatin1Char('/') + folder);
    const QByteArray wanted = "Message-ID: <" + messageId + '>';
    for (const QString &part : {QStringLiteral("cur"), QStringLiteral("new")}) {
        const QFileInfoList files = QDir(maildir.filePath(part)).entryInfoList(QDir::Files);
        for (const QFileInfo &info : files) {
            QFile file(info.filePath());
            if (!file.open(QIODevice::ReadOnly))
                continue;
            const QByteArray head = file.read(8192);
            bool found = false;
            for (const QByteArray &line : head.split('\n')) {
                if (line.trimmed().isEmpty())
                    break;
                if (line.trimmed() == wanted) {
                    found = true;
                    break;
                }
            }
            if (!found)
                continue;
            const QString name = info.fileName();
            const int flags = name.indexOf(QLatin1String(":2,"));
            return flags < 0 ? QStringLiteral("") : name.mid(flags + 3);
        }
    }
    return {};
}

/** The Maildir flags, such as "FS", of the stored message whose file name starts with @p base, or a null string */
QString storedFlags(const QString &folder, const QString &base)
{
    const QDir maildir(qEnvironmentVariable("PLASMA_TEST_MAILDIR") + QLatin1Char('/') + folder);
    for (const QString &part : {QStringLiteral("cur"), QStringLiteral("new")}) {
        const QStringList names = QDir(maildir.filePath(part)).entryList({base + QLatin1Char('*')}, QDir::Files);
        if (!names.isEmpty()) {
            const QString name = names.first();
            const int info = name.indexOf(QLatin1String(":2,"));
            return info < 0 ? QStringLiteral("") : name.mid(info + 3);
        }
    }
    return {};
}

/** Keeps the last new-mail notification instead of showing it on the desktop */
class RecordingNotifier : public Gui::MailAutomation::Notifier
{
public:
    void show(const QString &account, const UiUtils::NewMail::Text &text) override
    {
        accountId = account;
        last = text;
    }
    void close(const QString &) override
    {
        last = UiUtils::NewMail::Text();
    }
    QString accountId;
    UiUtils::NewMail::Text last;
};

QStringList autosavedDrafts()
{
    return QDir(Common::writablePath(Common::LOCATION_CACHE) + QLatin1String("Drafts/"))
        .entryList({QStringLiteral("*.draft")}, QDir::Files);
}

/** A profile with one account which files sent mail in "Sent" and sends through a script */
class Profile
{
public:
    Profile(QTemporaryDir &directory, int port)
        : m_directory(directory)
        , settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat)
    {
        settings.setValue(Common::SettingsNames::guiShowSystray, false);
        UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
        settings.setValue(Common::SettingsNames::passwordPlugin, QStringLiteral("cleartextpassword"));
        settings.setValue(QStringLiteral("accounts/ids"), QStringList{QStringLiteral("account-1")});
        settings.setValue(QStringLiteral("accounts/active"), QStringLiteral("account-1"));
        settings.setValue(QStringLiteral("accounts/next"), 2);
        settings.setValue(QStringLiteral("accounts/names/account-1"), QStringLiteral("Panels"));
        settings.setValue(QStringLiteral("accountPasswords/account-1/imap"), syntheticPassword);
        settings.sync();

        // The script refuses to send while the "fail" file exists, and keeps the last message it sent.
        const QString script = directory.filePath(QStringLiteral("sendmail.sh"));
        QFile file(script);
        if (file.open(QIODevice::WriteOnly)) {
            file.write("if [ -e '" + failFile().toUtf8() + "' ]; then echo 'synthetic refusal' >&2; exit 75; fi\n"
                       "printf '%s\\n' \"$@\" > '" + argumentsFile().toUtf8() + "'\n"
                       "cat > '" + sentFile().toUtf8() + "'\n");
        }
        file.close();

        QSettings account(directory.filePath(QStringLiteral("main-account-1.conf")), QSettings::IniFormat);
        account.setValue(Common::SettingsNames::imapMethodKey, Common::SettingsNames::methodSSL);
        account.setValue(Common::SettingsNames::imapHostKey, QStringLiteral("127.0.0.1"));
        account.setValue(Common::SettingsNames::imapPortKey, port);
        account.setValue(Common::SettingsNames::imapUserKey, userAddress);
        account.setValue(Common::SettingsNames::imapStartMode, Common::SettingsNames::netOnline);
        account.setValue(Common::SettingsNames::imapNeedsNetwork, false);
        account.setValue(Common::SettingsNames::imapUseSystemProxy, false);
        account.setValue(Common::SettingsNames::cacheOfflineKey, Common::SettingsNames::cacheOfflineNone);
        account.setValue(Common::SettingsNames::msaMethodKey, Common::SettingsNames::methodSENDMAIL);
        account.setValue(Common::SettingsNames::sendmailKey, QString(QStringLiteral("/bin/sh ") + script));
        account.setValue(Common::SettingsNames::composerSaveToImapKey, true);
        account.setValue(Common::SettingsNames::composerImapSentKey, QStringLiteral("Sent"));
        account.sync();
    }

    QString failFile() const { return m_directory.filePath(QStringLiteral("fail")); }
    QString sentFile() const { return m_directory.filePath(QStringLiteral("sent.eml")); }
    QString argumentsFile() const { return m_directory.filePath(QStringLiteral("sendmail.args")); }

    /** The command-line arguments of the last send, which end with the recipients */
    QStringList lastArguments() const
    {
        QFile file(argumentsFile());
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)
                                              : QStringList();
    }

    QByteArray lastSent() const
    {
        QFile file(sentFile());
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    void setFailing(bool failing) const
    {
        if (failing) {
            QFile file(failFile());
            QVERIFY(file.open(QIODevice::WriteOnly));
        } else {
            QFile::remove(failFile());
        }
    }

private:
    QTemporaryDir &m_directory;

public:
    QSettings settings;
};

/** Answers the dialogs which a test cannot click through itself */
class Dialogs : public QObject
{
public:
    QStringList errors;
    int passwordPrompts = 0;
    /** The button for "Save Draft?" */
    QMessageBox::StandardButton draftAnswer = QMessageBox::Discard;
    /** The file to choose in the next file dialog */
    QString nextFile;

    Dialogs()
    {
        connect(&m_timer, &QTimer::timeout, this, [this] { answer(); });
        m_timer.start(20);
    }

private:
    void answer()
    {
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (!widget->isVisible())
                continue;
            if (auto *message = qobject_cast<QMessageBox *>(widget)) {
                const auto buttons = message->standardButtons();
                if (buttons == (QMessageBox::Yes | QMessageBox::No)) {
                    // The certificate of the synthetic server
                    message->button(QMessageBox::Yes)->click();
                } else if (buttons & QMessageBox::Discard) {
                    message->button(draftAnswer)->click();
                } else {
                    errors << message->text();
                    message->reject();
                }
            } else if (auto *files = qobject_cast<QFileDialog *>(widget)) {
                if (nextFile.isEmpty()) {
                    files->reject();
                } else {
                    // Choose the folder, then type the name over the suggested one
                    const QFileInfo chosen(nextFile);
                    files->setDirectory(chosen.absolutePath());
                    auto *name = files->findChild<QLineEdit *>(QStringLiteral("fileNameEdit"));
                    if (name)
                        name->setText(chosen.fileName());
                    else
                        files->selectFile(nextFile);
                    nextFile.clear();
                    // QFileDialog::accept() is protected; it still runs through the QDialog interface
                    static_cast<QDialog *>(files)->accept();
                }
            } else if (auto *dialog = qobject_cast<QDialog *>(widget);
                       dialog && dialog->findChild<QLineEdit *>(QStringLiteral("passwordLineEdit"))) {
                ++passwordPrompts;
                dialog->reject();
            }
        }
    }

    QTimer m_timer;
};

/** Sends from @p composer. A message which still downloads is refused, so sending is tried again as a user would.
 * Returns why sending failed, or an empty string. */
QString sendFrom(QPointer<QWidget> composer, Dialogs &dialogs)
{
    for (int attempt = 0; composer && attempt < 40; ++attempt) {
        dialogs.errors.clear();
        if (!QMetaObject::invokeMethod(composer, "send"))
            return QStringLiteral("the composer cannot send");
        if (!QTest::qWaitFor([&]() { return !composer || !dialogs.errors.isEmpty(); }, 20000))
            return QStringLiteral("sending did not finish");
        if (composer) {
            if (!dialogs.errors.first().contains(QLatin1String("not available")))
                return dialogs.errors.join(QLatin1Char('\n'));
            QTest::qWait(250);
        }
    }
    return composer ? QStringLiteral("the message was never sent") : dialogs.errors.join(QLatin1Char('\n'));
}

/** Delivers a synthetic message to the INBOX Maildir as the server would, with @p extraHeaders such as
 * "List-Post: ...\r\n" */
bool deliverMessage(const QString &base, const QByteArray &from, const QByteArray &subject,
    const QByteArray &extraHeaders = QByteArray())
{
    const QString now
        = QLocale::c().toString(QDateTime::currentDateTimeUtc(), QStringLiteral("ddd, dd MMM yyyy hh:mm:ss +0000"));
    QFile file(
        qEnvironmentVariable("PLASMA_TEST_MAILDIR") + QStringLiteral("/new/") + base + QStringLiteral(".synthetic"));
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write("From: " + from + "\r\nTo: Panels User <panels@example.test>\r\nSubject: " + subject
        + "\r\nDate: " + now.toLatin1() + "\r\nMessage-ID: <" + base.toLatin1() + "@example.test>\r\n" + extraHeaders
        + "\r\nSynthetic body.\r\n");
    file.close();
    return file.setPermissions(file.permissions() | QFileDevice::ReadOther | QFileDevice::ReadGroup);
}

/** The Message-ID of a message in a list, without angle brackets */
QByteArray messageIdOf(const QModelIndex &message)
{
    QByteArray id = message.data(Imap::Mailbox::RoleMessageMessageId).toByteArray();
    if (id.startsWith('<') && id.endsWith('>'))
        id = id.mid(1, id.size() - 2);
    return id;
}

/** The first message which @p view shows below @p from, or above it when @p down is false, and which @p accept takes */
QModelIndex shownMessage(
    QTreeView *view, const QModelIndex &from, bool down, const std::function<bool(const QModelIndex &)> &accept)
{
    for (QModelIndex index = down ? view->indexBelow(from) : view->indexAbove(from); index.isValid();
        index = down ? view->indexBelow(index) : view->indexAbove(index)) {
        if (!index.data(Imap::Mailbox::RoleIsGroupHeader).toBool() && accept(index))
            return index;
    }
    return {};
}

bool isUnread(const QModelIndex &message)
{
    return !message.data(Imap::Mailbox::RoleMessageIsMarkedRead).toBool();
}

/** The text which the web views below @p widget show; it arrives asynchronously, so ask until it is there */
QString shownText(QWidget *widget, const std::shared_ptr<QString> &text)
{
    for (auto *view : widget->findChildren<QWebEngineView *>()) {
        if (view->isVisible())
            view->page()->toPlainText([text](const QString &shown) { *text += shown; });
    }
    return *text;
}

/** The visible top-level window of type T, or nullptr */
template <typename T>
T *visibleWindow()
{
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (auto *found = qobject_cast<T *>(widget); found && found->isVisible())
            return found;
    }
    return nullptr;
}

QPointer<Gui::ComposeWidget> visibleComposer()
{
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (auto *composer = qobject_cast<Gui::ComposeWidget *>(widget); composer && composer->isVisible())
            return composer;
    }
    return {};
}

/** The kind of each address field of a composer, such as Composer::ADDRESS_BCC, from the top */
QList<int> recipientKinds(Gui::ComposeWidget *composer)
{
    QList<int> result;
    auto *envelope = composer->findChild<QFormLayout *>(QStringLiteral("envelopeLayout"));
    if (!envelope)
        return result;
    for (int row = 0; row < envelope->rowCount(); ++row) {
        QLayoutItem *item = envelope->itemAt(row, QFormLayout::LabelRole);
        auto *combo = item ? qobject_cast<QComboBox *>(item->widget()) : nullptr;
        if (combo && combo != composer->findChild<QComboBox *>(QStringLiteral("sender")))
            result << combo->currentData().toInt();
    }
    return result;
}

/** The address fields of a composer, from the top */
QList<QLineEdit *> recipientFields(Gui::ComposeWidget *composer)
{
    QList<QLineEdit *> result;
    auto *envelope = composer->findChild<QFormLayout *>(QStringLiteral("envelopeLayout"));
    if (!envelope)
        return result;
    for (int row = 0; row < envelope->rowCount(); ++row) {
        QLayoutItem *item = envelope->itemAt(row, QFormLayout::FieldRole);
        auto *edit = item ? qobject_cast<QLineEdit *>(item->widget()) : nullptr;
        if (edit && edit->objectName() != QLatin1String("subject"))
            result << edit;
    }
    return result;
}

bool addIdentity(Gui::MainWindow &window)
{
    return window.withAccount(QStringLiteral("account-1"), [&]() {
        if (window.senderIdentitiesModel()->rowCount() == 0)
            window.senderIdentitiesModel()->appendIdentity(
                Composer::ItemSenderIdentity(QStringLiteral("Panels User"), userAddress, QString(), QString()));
    });
}

/** The unfolded header field NAME of a message, such as "Cc: a@example.test, b@example.test" */
QString headerLine(const QByteArray &message, const QByteArray &name)
{
    QByteArray field;
    for (const QByteArray &line : message.split('\n')) {
        const QByteArray trimmed = line.trimmed();
        if (trimmed.isEmpty())
            break;
        if (!field.isEmpty()) {
            if (line.startsWith(' ') || line.startsWith('\t')) {
                field += ' ' + trimmed;
                continue;
            }
            break;
        }
        if (line.startsWith(QByteArray(name + ": ")))
            field = trimmed;
    }
    return QString::fromUtf8(field);
}

/** The message stored in a Maildir folder, such as ".Sent", whose unfolded Message-ID header line is @p messageIdLine,
 * such as "Message-ID: <a@example.test>", or an empty array. Matching by Message-ID rather than by modification time
 * keeps messages stored within the same second apart. */
QByteArray storedMessageWithId(const QString &folder, const QString &messageIdLine)
{
    const QDir maildir(qEnvironmentVariable("PLASMA_TEST_MAILDIR") + QLatin1Char('/') + folder);
    for (const QString &part : {QStringLiteral("cur"), QStringLiteral("new")}) {
        const QFileInfoList files = QDir(maildir.filePath(part)).entryInfoList(QDir::Files);
        for (const QFileInfo &info : files) {
            QFile file(info.filePath());
            if (!file.open(QIODevice::ReadOnly))
                continue;
            const QByteArray message = file.readAll();
            if (headerLine(message, "Message-ID") == messageIdLine)
                return message;
        }
    }
    return {};
}

/** A mailto: URL built the way KIO's KEMailClientLauncherJob hands files from a file manager to a mail client */
QUrl launcherUrl(const QString &query, const QStringList &attachments)
{
    QUrl url(QStringLiteral("mailto:carol@example.test"));
    QUrlQuery items(query);
    for (const QString &attachment : attachments) {
        const QString value = attachment.startsWith(QLatin1Char('/')) ? QUrl::fromLocalFile(attachment).toString() : attachment;
        items.addQueryItem(QStringLiteral("attach"), QString::fromUtf8(QUrl::toPercentEncoding(value)));
    }
    url.setQuery(items);
    return url;
}

/** The names of the files attached in a composer */
QStringList attachmentNames(Gui::ComposeWidget *composer)
{
    QStringList result;
    auto *view = composer->findChild<QAbstractItemView *>(QStringLiteral("attachmentsView"));
    if (!view || !view->model())
        return result;
    for (int row = 0; row < view->model()->rowCount(); ++row)
        result << view->model()->index(row, 0).data().toString();
    return result;
}

/** Serves files over HTTP on the loopback interface, standing in for a file server on another computer */
class FileServer : public QObject
{
public:
    /** The content of each path; others are not found */
    QHash<QByteArray, QByteArray> files;
    /** A path whose response starts and then stalls, so that fetching it can be cancelled */
    QByteArray stalledPath;
    /** The requested paths, in order */
    QList<QByteArray> requests;

    bool listen()
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this]() {
            while (QTcpSocket *socket = m_server.nextPendingConnection()) {
                socket->setParent(this);
                connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { handle(socket); });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
        return m_server.listen(QHostAddress::LocalHost);
    }

    QString url(const QString &userInfo, const QString &path) const
    {
        return QLatin1String("http://") + userInfo + QLatin1String("127.0.0.1:") + QString::number(m_server.serverPort()) + path;
    }

private:
    void handle(QTcpSocket *socket)
    {
        QByteArray &buffer = m_buffers[socket];
        buffer += socket->readAll();
        if (!buffer.contains("\r\n\r\n"))
            return;
        const QByteArray path = buffer.split(' ').value(1).split('?').value(0);
        m_buffers.remove(socket);
        requests << path;
        if (path == stalledPath) {
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: 1000000\r\n\r\nstarted");
            return;
        }
        const auto file = files.constFind(path);
        if (file == files.constEnd()) {
            socket->write("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        } else {
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: " + QByteArray::number(file->size())
                          + "\r\nConnection: close\r\n\r\n" + *file);
        }
        socket->disconnectFromHost();
    }

    QTcpServer m_server;
    QHash<QTcpSocket *, QByteArray> m_buffers;
};

/** The entries in the folder of files fetched to be attached */
QStringList fetchedCopies()
{
    return QDir(Common::PrivateFiles::fetchedAttachmentsFolder()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
}

bool writeFile(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

}

class LiveImapComposeTest : public QObject
{
    Q_OBJECT
private slots:
    /**
     * Expects a loopback IMAPS server on PLASMA_TEST_IMAPS_PORT with the user panels@example.test, using the synthetic
     * password, whose INBOX holds the messages of tools/dev-container/seed-panel-mail.py and which has a Sent folder.
     * PLASMA_TEST_MAILDIR is that user's Maildir. See tools/dev-container/live-imap-compose.sh.
     */
    void readingFlowToResponses()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;

        Gui::MainWindow window(&profile.settings);
        window.resize(1400, 900);
        window.show();
        QVERIFY(addIdentity(window));
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        auto *messages = window.findChild<Gui::MsgListView *>(QStringLiteral("messageListView"));
        auto *details = window.findChild<Gui::MessageDetailsPanel *>();
        auto *attachments = window.findChild<Gui::AttachmentPanel *>();
        auto *reader = window.findChild<Gui::CompleteMessageWidget *>();
        auto *bar = window.findChild<Gui::ReaderActionBar *>(QStringLiteral("readerActions"));
        QVERIFY(tree && messages && details && attachments && reader && bar);
        const int sentBefore = storedMessages(QStringLiteral(".Sent"));

        // Choose the folder and the message with the mouse, as a user would
        QModelIndex inbox;
        QTRY_VERIFY_WITH_TIMEOUT((inbox = findMailbox(tree->model(), QStringLiteral("INBOX"))).isValid(), 20000);
        tree->scrollTo(inbox);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, tree->visualRect(inbox).center());
        QModelIndex plan;
        QTRY_VERIFY_WITH_TIMEOUT((plan = findMessage(messages, QStringLiteral("Quarterly plan"))).isValid(), 20000);
        messages->expandAll();
        messages->scrollTo(plan);
        QTest::mouseClick(messages->viewport(), Qt::LeftButton, Qt::NoModifier,
                          messages->visualRect(plan).intersected(messages->viewport()->rect()).center());
        QTRY_COMPARE_WITH_TIMEOUT(details->message().data(Imap::Mailbox::RoleMessageSubject).toString(),
                                  QStringLiteral("Quarterly plan"), 10000);
        const QPersistentModelIndex original = Imap::deproxifiedIndex(details->message());
        QVERIFY(original.isValid());
        QVERIFY(!original.data(Imap::Mailbox::RoleMessageIsMarkedReplied).toBool());
        QVERIFY(!original.data(Imap::Mailbox::RoleMessageIsMarkedForwarded).toBool());

        // The reader shows the body, and the attachments panel lists both files
        const auto shownText = std::make_shared<QString>();
        const auto readShown = [&]() {
            for (auto *view : reader->findChildren<Gui::EmbeddedWebView *>()) {
                if (view->isVisible())
                    view->page()->toPlainText([shownText](const QString &text) { *shownText += text; });
            }
            return *shownText;
        };
        QTRY_VERIFY_WITH_TIMEOUT(readShown().contains(QLatin1String("The draft plan and the budget figures are attached")),
                                 15000);
        QTRY_COMPARE_WITH_TIMEOUT(attachments->attachmentCount(), 2, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(bar->attachmentCount(), 2, 15000);

        // Saving an attachment writes the decoded file
        auto *list = qobject_cast<QListWidget *>(attachments->listView());
        QVERIFY(list);
        const auto budget = list->findItems(QStringLiteral("budget.csv"), Qt::MatchContains);
        QCOMPARE(budget.size(), 1);
        list->setCurrentItem(budget.first());
        const QString saved = directory.filePath(QStringLiteral("budget.csv"));
        dialogs.nextFile = saved;
        attachments->saveCurrent();
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(saved).size() > 0, 15000);
        {
            QFile file(saved);
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), QByteArray("quarter,amount\nQ1,1200\nQ2,1350\nQ3,990\nQ4,1500\n"));
        }

        // Only after it was saved, the file can be shown in the file manager, which selects it in its folder
        auto *notice = window.findChild<Gui::InlineNotificationBar *>(QStringLiteral("messageNotificationBar"));
        QVERIFY(notice);
        QList<QUrl> shown;
        QString launchError;
        window.setFileManagerLauncher([&](const QUrl &url, const std::function<void(const QString &)> &failed) {
            shown << url;
            if (!launchError.isEmpty())
                failed(launchError);
        });
        const auto showInFolder = [notice]() -> QPushButton * {
            const auto buttons = notice->actionButtons();
            for (QPushButton *button : buttons) {
                if (button->objectName() == QLatin1String("showSavedFileInFolder") && button->isVisible())
                    return button;
            }
            return nullptr;
        };
        QTRY_VERIFY_WITH_TIMEOUT(notice->isVisible() && showInFolder(), 5000);
        QCOMPARE(notice->kind(), Gui::InlineNotificationBar::Kind::Info);
        QVERIFY2(notice->text().contains(QLatin1String("budget.csv")), qPrintable(notice->text()));
        QVERIFY(shown.isEmpty());
        showInFolder()->click();
        QCOMPARE(shown, QList<QUrl>{QUrl::fromLocalFile(QFileInfo(saved).absoluteFilePath())});

        // A file manager which cannot be reached is reported
        launchError = QStringLiteral("The name org.freedesktop.FileManager1 was not provided by any .service files");
        notice->dismiss();
        // Saved anew rather than over itself, which would ask to replace it
        QVERIFY(QFile::remove(saved));
        dialogs.nextFile = saved;
        attachments->saveCurrent();
        QTRY_VERIFY_WITH_TIMEOUT(notice->isVisible() && showInFolder(), 15000);
        showInFolder()->click();
        QCOMPARE(shown.size(), 2);
        QCOMPARE(notice->kind(), Gui::InlineNotificationBar::Kind::Error);
        QVERIFY2(notice->text().contains(QLatin1String("FileManager1")), qPrintable(notice->text()));

        // A file removed since is reported instead of being shown
        launchError.clear();
        notice->dismiss();
        // Saved anew rather than over itself, which would ask to replace it
        QVERIFY(QFile::remove(saved));
        dialogs.nextFile = saved;
        attachments->saveCurrent();
        QTRY_VERIFY_WITH_TIMEOUT(notice->isVisible() && showInFolder(), 15000);
        QVERIFY(QFile::remove(saved));
        showInFolder()->click();
        QCOMPARE(shown.size(), 2);
        QCOMPARE(notice->kind(), Gui::InlineNotificationBar::Kind::Error);
        QVERIFY2(notice->text().contains(QLatin1String("moved or deleted")), qPrintable(notice->text()));
        notice->dismiss();
        window.setFileManagerLauncher({});

        // Reply to all but me: the sender in To, the other recipient in Cc, the original quoted
        auto *replyAll = window.findChild<QAction *>(QStringLiteral("action_reply_all_but_me"));
        QVERIFY(replyAll);
        QTRY_VERIFY_WITH_TIMEOUT(replyAll->isEnabled(), 10000);
        replyAll->trigger();
        QPointer<Gui::ComposeWidget> composer;
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 15000);
        QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(), QStringLiteral("Re: Quarterly plan"));
        auto *body = composer->findChild<QTextEdit *>(QStringLiteral("mailText"));
        QVERIFY(body);
        QVERIFY2(body->toPlainText().contains(QLatin1String("> The draft plan")), qPrintable(body->toPlainText()));
        body->append(QStringLiteral("Synthetic reply to all."));
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY2_WITH_TIMEOUT(!composer, qPrintable(dialogs.errors.join(QLatin1Char('\n'))), 20000);
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        QByteArray sent = profile.lastSent();
        QVERIFY2(headerLine(sent, "From").contains(userAddress), sent.constData());
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("alice@example.test")), sent.constData());
        QVERIFY2(headerLine(sent, "Cc").contains(QLatin1String("bob@example.test")), sent.constData());
        QVERIFY2(!headerLine(sent, "Cc").contains(userAddress), sent.constData());
        QCOMPARE(headerLine(sent, "In-Reply-To"), QStringLiteral("In-Reply-To: <plan-1@example.test>"));
        QVERIFY2(sent.contains("Synthetic reply to all."), sent.constData());
        QTRY_VERIFY_WITH_TIMEOUT(original.data(Imap::Mailbox::RoleMessageIsMarkedReplied).toBool(), 10000);
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 1, 10000);

        // Forward the message, attachments included, as an attached message
        auto *forward = window.findChild<QAction *>(QStringLiteral("action_forward_attachment"));
        QVERIFY(forward && forward->isEnabled());
        forward->trigger();
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 15000);
        auto *attached = composer->findChild<QAbstractItemView *>(QStringLiteral("attachmentsView"));
        QVERIFY(attached && attached->model());
        QCOMPARE(attached->model()->rowCount(), 1);
        const QList<QLineEdit *> recipients = recipientFields(composer);
        QVERIFY(!recipients.isEmpty());
        recipients.first()->setText(QStringLiteral("Carol Example <carol@example.test>"));
        // The forwarded message downloads in the background, and sending before it arrives is refused; try again
        // as a user would. See CAVEATS.md.
        for (int attempt = 0; composer && attempt < 40; ++attempt) {
            dialogs.errors.clear();
            QVERIFY(QMetaObject::invokeMethod(composer, "send"));
            QTRY_VERIFY_WITH_TIMEOUT(!composer || !dialogs.errors.isEmpty(), 20000);
            if (composer) {
                QVERIFY2(dialogs.errors.first().contains(QLatin1String("not available")), qPrintable(dialogs.errors.first()));
                QTest::qWait(250);
            }
        }
        QVERIFY2(!composer, qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        sent = profile.lastSent();
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("carol@example.test")), sent.constData());
        QVERIFY2(headerLine(sent, "Subject").contains(QLatin1String("Quarterly plan")), sent.constData());
        QVERIFY2(sent.contains("message/rfc822"), sent.constData());
        QVERIFY2(sent.contains("Message-ID: <plan-1@example.test>"), sent.constData());
        QVERIFY2(sent.contains("filename=\"budget.csv\""), sent.constData());
        QTRY_VERIFY_WITH_TIMEOUT(original.data(Imap::Mailbox::RoleMessageIsMarkedForwarded).toBool(), 10000);
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 2, 10000);
        QCOMPARE(dialogs.passwordPrompts, 0);

        // Replying just before the window closes: the reader answers the pending quote while the window is
        // destroyed, after the message list is gone
        auto *reply = window.findChild<QAction *>(QStringLiteral("action_reply_private"));
        QVERIFY(reply && reply->isEnabled());
        reply->trigger();
    }

    void composeSendAndRecover()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;
        QVERIFY(autosavedDrafts().isEmpty());

        auto window = std::make_unique<Gui::MainWindow>(&profile.settings);
        window->resize(1400, 900);
        window->show();
        QVERIFY(addIdentity(*window));
        auto *tree = window->findChild<Gui::MailBoxTreeView *>();
        QVERIFY(tree);
        QTRY_VERIFY_WITH_TIMEOUT(findMailbox(tree->model(), QStringLiteral("INBOX")).isValid(), 20000);
        const int sentBefore = storedMessages(QStringLiteral(".Sent"));

        auto *compose = window->findChild<QAction *>(QStringLiteral("action_compose_mail"));
        QVERIFY(compose);
        const auto fill = [](Gui::ComposeWidget *composer, const QString &subject) {
            recipientFields(composer).first()->setText(QStringLiteral("Carol Example <carol@example.test>"));
            // Typed, because only edits by the user make an unsent message worth keeping
            QTest::keyClicks(composer->findChild<QLineEdit *>(QStringLiteral("subject")), subject);
            composer->findChild<QTextEdit *>(QStringLiteral("mailText"))->setPlainText(subject + QLatin1String(" body."));
        };

        // A new message which the outgoing server refuses keeps its composer open for another try
        compose->trigger();
        QPointer<Gui::ComposeWidget> composer;
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        QVERIFY(!recipientFields(composer).isEmpty());
        fill(composer, QStringLiteral("Synthetic new message"));
        auto *buttons = composer->findChild<QDialogButtonBox *>(QStringLiteral("buttonBox"));
        QVERIFY(buttons);
        profile.setFailing(true);
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY_WITH_TIMEOUT(!dialogs.errors.isEmpty(), 20000);
        QVERIFY2(dialogs.errors.size() == 1, qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        QVERIFY2(dialogs.errors.first().contains(QLatin1String("synthetic refusal")), qPrintable(dialogs.errors.first()));
        QVERIFY(composer);
        QTRY_VERIFY(buttons->isEnabled());
        QVERIFY(profile.lastSent().isEmpty());
        // Until it is sent, the message is kept as an automatic draft
        QCOMPARE(autosavedDrafts().size(), 1);
        // The copy for the Sent folder is stored before the outgoing server is asked; see CAVEATS.md
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 1, 10000);

        profile.setFailing(false);
        dialogs.errors.clear();
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY2_WITH_TIMEOUT(!composer, qPrintable(dialogs.errors.join(QLatin1Char('\n'))), 20000);
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        const QByteArray sent = profile.lastSent();
        QCOMPARE(headerLine(sent, "Subject"), QStringLiteral("Subject: Synthetic new message"));
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("carol@example.test")), sent.constData());
        QVERIFY2(sent.contains("Synthetic new message body."), sent.constData());
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 2, 10000);
        QVERIFY(autosavedDrafts().isEmpty());

        // Closing an unsent message offers to save it as a draft, which opens again later
        compose->trigger();
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        fill(composer, QStringLiteral("Synthetic saved draft"));
        const QString draft = directory.filePath(QStringLiteral("saved.draft"));
        // Cancel keeps the message open as it was, and so does closing the file dialog after Save
        for (const QMessageBox::StandardButton answer : {QMessageBox::Cancel, QMessageBox::Save}) {
            dialogs.draftAnswer = answer;
            dialogs.nextFile.clear();
            QVERIFY(!composer->close());
            QVERIFY(composer);
            QVERIFY(composer->isVisible());
            QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(),
                QStringLiteral("Synthetic saved draft"));
            QVERIFY(!QFile::exists(draft));
        }
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        dialogs.draftAnswer = QMessageBox::Save;
        dialogs.nextFile = draft;
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);
        QVERIFY(QFile::exists(draft));
        QVERIFY(autosavedDrafts().isEmpty());
        composer = Gui::ComposeWidget::createDraft(window.get(), draft);
        QVERIFY(composer);
        QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(), QStringLiteral("Synthetic saved draft"));
        QCOMPARE(recipientFields(composer).first()->text(), QStringLiteral("Carol Example <carol@example.test>"));
        QCOMPARE(composer->findChild<QTextEdit *>(QStringLiteral("mailText"))->toPlainText(),
                 QStringLiteral("Synthetic saved draft body."));
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);
        QVERIFY(QFile::exists(draft));

        // A message left open when the application ends unexpectedly opens again at the next start
        dialogs.draftAnswer = QMessageBox::Discard;
        compose->trigger();
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        fill(composer, QStringLiteral("Synthetic recovered message"));
        QVERIFY(QMetaObject::invokeMethod(composer, "autoSaveDraft"));
        QCOMPARE(autosavedDrafts().size(), 1);
        // Deleting skips the close event, like a crash would
        delete composer;
        window.reset();
        QCOMPARE(autosavedDrafts().size(), 1);

        window = std::make_unique<Gui::MainWindow>(&profile.settings);
        window->resize(1400, 900);
        window->show();
        QVERIFY(addIdentity(*window));
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 15000);
        QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(),
                 QStringLiteral("Synthetic recovered message"));
        QCOMPARE(recipientFields(composer).first()->text(), QStringLiteral("Carol Example <carol@example.test>"));
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY2_WITH_TIMEOUT(!composer, qPrintable(dialogs.errors.join(QLatin1Char('\n'))), 20000);
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        QCOMPARE(headerLine(profile.lastSent(), "Subject"), QStringLiteral("Subject: Synthetic recovered message"));
        QVERIFY(autosavedDrafts().isEmpty());
        QCOMPARE(dialogs.passwordPrompts, 0);
    }

    /** Bcc reaches its recipient and the Sent copy, never the other recipients, and a pasted line break cannot add a
     * header */
    void bccAndHeaderSafety()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;

        Gui::MainWindow window(&profile.settings);
        window.resize(1400, 900);
        window.show();
        QVERIFY(addIdentity(window));
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        QVERIFY(tree);
        QTRY_VERIFY_WITH_TIMEOUT(findMailbox(tree->model(), QStringLiteral("INBOX")).isValid(), 20000);
        const int sentBefore = storedMessages(QStringLiteral(".Sent"));

        // A link whose subject tries to add a Bcc header of its own
        const QUrl link(QStringLiteral("mailto:carol@example.test?bcc=dave@example.test"
                                       "&subject=Synthetic%20hidden%20copy%0D%0ABcc:%20eve@example.test"
                                       "&body=Synthetic%20hidden%20copy%20body."));
        QPointer<Gui::ComposeWidget> composer = Gui::ComposeWidget::createFromUrl(&window, link);
        QVERIFY(composer);
        const QString subject = QStringLiteral("Synthetic hidden copy Bcc: eve@example.test");
        QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(), subject);
        QVERIFY(recipientKinds(composer).contains(Composer::ADDRESS_BCC));

        // A draft keeps the Bcc recipient
        const QString draft = directory.filePath(QStringLiteral("hidden.draft"));
        dialogs.draftAnswer = QMessageBox::Save;
        dialogs.nextFile = draft;
        QVERIFY(QMetaObject::invokeMethod(composer, "setMessageUpdated"));
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);
        QVERIFY(QFile::exists(draft));
        composer = Gui::ComposeWidget::createDraft(&window, draft);
        QVERIFY(composer);
        const QList<QLineEdit *> fields = recipientFields(composer);
        const QList<int> kinds = recipientKinds(composer);
        QCOMPARE(kinds.size(), fields.size());
        bool draftHasBcc = false;
        for (int i = 0; i < fields.size(); ++i) {
            if (fields[i]->text().contains(QLatin1String("dave@example.test")))
                draftHasBcc = kinds[i] == Composer::ADDRESS_BCC;
        }
        QVERIFY(draftHasBcc);

        dialogs.draftAnswer = QMessageBox::Discard;
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY2_WITH_TIMEOUT(!composer, qPrintable(dialogs.errors.join(QLatin1Char('\n'))), 20000);
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));

        // The delivered message names no hidden recipient, but the outgoing server still sends to it
        const QByteArray sent = profile.lastSent();
        QCOMPARE(headerLine(sent, "Subject"), QStringLiteral("Subject: ") + subject);
        QVERIFY2(headerLine(sent, "Bcc").isEmpty(), sent.constData());
        QVERIFY2(!sent.contains("dave@example.test"), sent.constData());
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("carol@example.test")), sent.constData());
        const QStringList arguments = profile.lastArguments();
        QVERIFY2(arguments.contains(QLatin1String("dave@example.test")), qPrintable(arguments.join(QLatin1Char(' '))));
        QVERIFY2(!arguments.contains(QLatin1String("eve@example.test")), qPrintable(arguments.join(QLatin1Char(' '))));

        // The Sent copy lists it, and both copies share a Message-ID in the sender's domain
        const QString messageId = headerLine(sent, "Message-ID");
        QVERIFY2(messageId.endsWith(QLatin1String("@example.test>")), qPrintable(messageId));
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 1, 10000);
        const QByteArray stored = storedMessageWithId(QStringLiteral(".Sent"), messageId);
        QVERIFY2(!stored.isEmpty(), qPrintable(messageId));
        QVERIFY2(headerLine(stored, "Bcc").contains(QLatin1String("dave@example.test")), stored.constData());
        QCOMPARE(headerLine(stored, "Subject"), QStringLiteral("Subject: ") + subject);
        QCOMPARE(dialogs.passwordPrompts, 0);
    }

    /** Files which a file manager hands over, through a mailto: URL or the command line, are attached and named in a
     * notice; refused ones are listed, and a link in a message cannot attach any */
    void filesFromOtherApplications()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;
        // A composer left open by an earlier failure would be taken for the ones opened here
        while (QPointer<Gui::ComposeWidget> leftover = visibleComposer())
            delete leftover;

        Gui::MainWindow window(&profile.settings);
        window.resize(1400, 900);
        window.show();
        QVERIFY(addIdentity(window));
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        QVERIFY(tree);
        QTRY_VERIFY_WITH_TIMEOUT(findMailbox(tree->model(), QStringLiteral("INBOX")).isValid(), 20000);
        const int sentBefore = storedMessages(QStringLiteral(".Sent"));

        const QString notes = directory.filePath(QStringLiteral("files/handoff-notes.txt"));
        const QString spaced = directory.filePath(QStringLiteral("files/100% plan & budget.txt"));
        const QString chosen = directory.filePath(QStringLiteral("files/chosen-on-command-line.txt"));
        const QString hidden = directory.filePath(QStringLiteral("files/.hidden-secret"));
        QVERIFY(writeFile(notes, "Synthetic handoff notes\n"));
        QVERIFY(writeFile(spaced, "Synthetic plan and budget\n"));
        QVERIFY(writeFile(chosen, "Synthetic command line file\n"));
        QVERIFY(writeFile(hidden, "Synthetic secret\n"));
        const auto noticeOf = [](Gui::ComposeWidget *composer) {
            return composer->findChild<Gui::InlineNotificationBar *>(QStringLiteral("composerHandoffNotice"));
        };

        // A file manager's request: the files are attached, the hidden and remote ones refused and listed, and the
        // file also named on the command line attached once
        const QUrl request = launcherUrl(QStringLiteral("subject=Synthetic%20handoff&body=Files%20attached."),
                                         {notes, spaced, hidden, QStringLiteral("sftp://localhost/files/remote.txt"), chosen});
        window.composeMailFromOtherApplication(QUrl::fromEncoded(request.toEncoded()), {chosen});
        QPointer<Gui::ComposeWidget> composer;
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(), QStringLiteral("Synthetic handoff"));
        QCOMPARE(attachmentNames(composer),
                 (QStringList{QStringLiteral("chosen-on-command-line.txt"), QStringLiteral("handoff-notes.txt"),
                              QStringLiteral("100% plan & budget.txt")}));
        auto *notice = noticeOf(composer);
        QVERIFY(notice);
        QVERIFY(notice->isVisible());
        QCOMPARE(notice->kind(), Gui::InlineNotificationBar::Kind::Error);
        for (const QString &expected : {QStringLiteral(".hidden-secret"), QStringLiteral("sftp://localhost/files/remote.txt"),
                                        QStringLiteral("handoff-notes.txt"), QStringLiteral("chosen-on-command-line.txt")})
            QVERIFY2(notice->text().contains(expected), qPrintable(notice->text()));
        QVERIFY2(notice->text().contains(QLatin1String("2 requested files could not be attached")), qPrintable(notice->text()));
        // It stays until dismissed, for the files to be checked before sending
        QTest::qWait(500);
        QVERIFY(notice->isVisible());

        // The attached files are sent
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY2_WITH_TIMEOUT(!composer, qPrintable(dialogs.errors.join(QLatin1Char('\n'))), 20000);
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        const QByteArray sent = profile.lastSent();
        QCOMPARE(headerLine(sent, "Subject"), QStringLiteral("Subject: Synthetic handoff"));
        QVERIFY2(sent.contains("filename=handoff-notes.txt"), sent.constData());
        QVERIFY2(sent.contains("filename=chosen-on-command-line.txt"), sent.constData());
        QVERIFY2(sent.contains("filename*=utf-8''100%25%20plan%20%26%20budget.txt"), sent.constData());
        QVERIFY2(!sent.contains("hidden-secret"), sent.constData());
        QVERIFY2(!sent.contains("remote.txt"), sent.constData());
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 1, 10000);

        // Through D-Bus, as a second start of the application forwards it, everything requested is attached
        IPC::MainWindowBridge bridge(&window);
        bridge.composeMailWithFiles(QString::fromUtf8(launcherUrl(QString(), {notes}).toEncoded()), {chosen});
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        QCOMPARE(attachmentNames(composer),
                 (QStringList{QStringLiteral("chosen-on-command-line.txt"), QStringLiteral("handoff-notes.txt")}));
        notice = noticeOf(composer);
        QVERIFY(notice && notice->isVisible());
        QCOMPARE(notice->kind(), Gui::InlineNotificationBar::Kind::Info);
        QVERIFY2(notice->text().contains(QLatin1String("Attached 2 files")), qPrintable(notice->text()));
        QVERIFY2(notice->text().contains(QLatin1String("handoff-notes.txt")), qPrintable(notice->text()));
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);

        // Files alone open a blank message with them
        bridge.composeMailWithFiles(QString(), {notes});
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        QCOMPARE(attachmentNames(composer), QStringList{QStringLiteral("handoff-notes.txt")});
        QCOMPARE(noticeOf(composer)->kind(), Gui::InlineNotificationBar::Kind::Info);
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);

        // Nothing at all opens a blank message without a notice
        bridge.composeMailWithFiles(QString(), {});
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        QVERIFY(attachmentNames(composer).isEmpty());
        QVERIFY(!noticeOf(composer) || !noticeOf(composer)->isVisible());
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);

        // A link in a message may not pick files to send, whatever it asks
        composer = Gui::ComposeWidget::createFromUrl(&window, request);
        QVERIFY(composer);
        QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(), QStringLiteral("Synthetic handoff"));
        QVERIFY(attachmentNames(composer).isEmpty());
        notice = noticeOf(composer);
        QVERIFY(notice && notice->isVisible());
        QCOMPARE(notice->kind(), Gui::InlineNotificationBar::Kind::Error);
        QVERIFY2(notice->text().contains(QLatin1String("5 files")), qPrintable(notice->text()));
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);
        QCOMPARE(dialogs.passwordPrompts, 0);
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
    }

    /** Files on other computers are fetched through KIO into private copies, with progress and cancellation; failures
     * are reported and removed, credentials in their URLs are never shown, and the copies go with the composer */
    void remoteFiles()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;
        while (QPointer<Gui::ComposeWidget> leftover = visibleComposer())
            delete leftover;

        FileServer server;
        server.files.insert("/files/report.txt", "Synthetic remote report\n");
        server.stalledPath = "/files/stalled.bin";
        QVERIFY(server.listen());
        const QString credentials = QStringLiteral("alice:hunter2@");
        const auto showsCredentials = [](const QString &text) {
            return text.contains(QLatin1String("hunter2")) || text.contains(QLatin1String("alice"));
        };

        Gui::MainWindow window(&profile.settings);
        window.resize(1400, 900);
        window.show();
        QVERIFY(addIdentity(window));
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        QVERIFY(tree);
        QTRY_VERIFY_WITH_TIMEOUT(findMailbox(tree->model(), QStringLiteral("INBOX")).isValid(), 20000);
        QVERIFY(fetchedCopies().isEmpty());

        // Handed over on the command line, which may name this computer; it is fetched and named
        IPC::MainWindowBridge bridge(&window);
        bridge.composeMailWithFiles(QStringLiteral("mailto:carol@example.test?subject=Remote"),
                                    {server.url(credentials, QStringLiteral("/files/report.txt"))});
        QPointer<Gui::ComposeWidget> composer;
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        auto *handoff = composer->findChild<Gui::InlineNotificationBar *>(QStringLiteral("composerHandoffNotice"));
        auto *fetching = composer->findChild<Gui::InlineNotificationBar *>(QStringLiteral("composerFetchNotice"));
        QVERIFY(handoff);
        QVERIFY(fetching);
        QVERIFY2(handoff->text().contains(server.url(QString(), QStringLiteral("/files/report.txt"))), qPrintable(handoff->text()));
        QVERIFY2(!showsCredentials(handoff->text()), qPrintable(handoff->text()));
        QTRY_COMPARE_WITH_TIMEOUT(attachmentNames(composer), QStringList{QStringLiteral("report.txt")}, 20000);
        QTRY_COMPARE_WITH_TIMEOUT(fetching->kind(), Gui::InlineNotificationBar::Kind::Info, 5000);
        QVERIFY(fetching->isVisible());
        QVERIFY2(fetching->text().contains(QLatin1String("report.txt")), qPrintable(fetching->text()));
        QVERIFY2(fetching->text().contains(QLatin1String("127.0.0.1")), qPrintable(fetching->text()));
        QVERIFY2(!showsCredentials(fetching->text()), qPrintable(fetching->text()));
        auto *view = composer->findChild<QAbstractItemView *>(QStringLiteral("attachmentsView"));
        QVERIFY(view);
        const QString tooltip = view->model()->index(0, 0).data(Qt::ToolTipRole).toString();
        QVERIFY2(tooltip.contains(QLatin1String("127.0.0.1")), qPrintable(tooltip));
        QVERIFY2(!showsCredentials(tooltip), qPrintable(tooltip));
        QCOMPARE(fetchedCopies().size(), 1);

        // A web link pasted into the text stays a link
        auto *text = composer->findChild<QTextEdit *>(QStringLiteral("mailText"));
        QVERIFY(text);
        auto *link = new QMimeData;
        link->setUrls({QUrl(server.url(QString(), QStringLiteral("/files/page.html")))});
        link->setText(server.url(QString(), QStringLiteral("/files/page.html")));
        QApplication::clipboard()->setMimeData(link);
        text->paste();
        QVERIFY2(text->toPlainText().contains(QLatin1String("/files/page.html")), qPrintable(text->toPlainText()));
        QCOMPARE(attachmentNames(composer).size(), 1);

        // A missing file is reported and removed; the next one waits for it, then can be cancelled
        const QList<QUrl> more{QUrl(server.url(credentials, QStringLiteral("/files/missing.txt"))),
                               QUrl(server.url(QString(), QStringLiteral("/files/stalled.bin")))};
        QVERIFY(QMetaObject::invokeMethod(composer, "slotAttachFiles", Q_ARG(QList<QUrl>, more)));
        QTRY_VERIFY_WITH_TIMEOUT(fetching->isBusy() && fetching->text().contains(QLatin1String("stalled.bin")), 20000);
        QVERIFY2(fetching->text().contains(QLatin1String("2 of 2")), qPrintable(fetching->text()));
        QCOMPARE(server.requests.count("/files/missing.txt"), 1);
        QTRY_VERIFY_WITH_TIMEOUT(attachmentNames(composer).size() == 2, 5000);
        QVERIFY2(attachmentNames(composer).last().contains(QLatin1String("fetching")), qPrintable(attachmentNames(composer).join(u',')));

        // Not sent while a file is missing
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_COMPARE_WITH_TIMEOUT(dialogs.errors.size(), 1, 5000);
        QVERIFY2(dialogs.errors.first().contains(QLatin1String("fetched")), qPrintable(dialogs.errors.first()));
        dialogs.errors.clear();
        QVERIFY(composer);

        auto *cancel = fetching->findChild<QAbstractButton *>(QStringLiteral("cancelRemoteAttachments"));
        QVERIFY(cancel);
        cancel->click();
        QCOMPARE(attachmentNames(composer), QStringList{QStringLiteral("report.txt")});
        QCOMPARE(fetching->kind(), Gui::InlineNotificationBar::Kind::Error);
        for (const QString &expected : {QStringLiteral("missing.txt"), QStringLiteral("stalled.bin"), QStringLiteral("cancelled")})
            QVERIFY2(fetching->text().contains(expected), qPrintable(fetching->text()));
        QVERIFY2(!showsCredentials(fetching->text()), qPrintable(fetching->text()));
        QCOMPARE(fetchedCopies().size(), 1);

        // The fetched copy is sent, and goes with the composer
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY2_WITH_TIMEOUT(!composer, qPrintable(dialogs.errors.join(QLatin1Char('\n'))), 20000);
        const QByteArray sent = profile.lastSent();
        QVERIFY2(sent.contains("filename=report.txt"), sent.constData());
        QVERIFY2(sent.contains("Synthetic remote report") || sent.contains(QByteArray("Synthetic remote report\n").toBase64()),
                 sent.constData());
        QVERIFY2(!sent.contains("hunter2"), sent.constData());
        QVERIFY2(!sent.contains("stalled.bin"), sent.constData());
        QTRY_VERIFY_WITH_TIMEOUT(fetchedCopies().isEmpty(), 5000);
        QCOMPARE(dialogs.passwordPrompts, 0);
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
    }

    /**
     * A new user's first start, through the dialogs the application opens, to triage and a reply, mostly by keyboard.
     * Expects the server of readingFlowToResponses, with an empty Archive folder.
     */
    void firstStartToReply()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        // An empty profile; the container has no Secret Service, so the password is kept by the clear-text plugin
        QSettings settings(directory.filePath(QStringLiteral("main.ini")), QSettings::IniFormat);
        settings.setValue(Common::SettingsNames::guiShowSystray, false);
        UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
        settings.setValue(Common::SettingsNames::passwordPlugin, QStringLiteral("cleartextpassword"));
        settings.sync();
        const QString sentFile = directory.filePath(QStringLiteral("sent.eml"));
        const QString script = directory.filePath(QStringLiteral("sendmail.sh"));
        QVERIFY(writeFile(script, "cat > '" + sentFile.toUtf8() + "'\n"));

        // Fill in the account settings which open on the first start, as a user would
        QStringList errors;
        QStringList settingsTabs;
        int settingsShown = 0;
        int settingsTicks = 0;
        int passwordPrompts = 0;
        QTimer driver;
        connect(&driver, &QTimer::timeout, this, [&]() {
            for (QWidget *widget : QApplication::topLevelWidgets()) {
                if (!widget->isVisible())
                    continue;
                if (auto *message = qobject_cast<QMessageBox *>(widget)) {
                    if (message->standardButtons() == (QMessageBox::Yes | QMessageBox::No)) {
                        // The certificate of the synthetic server
                        message->button(QMessageBox::Yes)->click();
                    } else {
                        errors << message->text();
                        message->reject();
                    }
                } else if (auto *dialog = qobject_cast<QDialog *>(widget);
                    dialog && dialog->findChild<QLineEdit *>(QStringLiteral("passwordLineEdit"))) {
                    ++passwordPrompts;
                    dialog->reject();
                } else if (auto *dialog = qobject_cast<QDialog *>(widget);
                    dialog && dialog->findChild<QWidget *>(QStringLiteral("ImapPage")) && settingsShown == 0) {
                    // The dialog clears and reloads the stored passwords once it is shown; a person types only after
                    // that
                    auto *password = dialog->findChild<QLineEdit *>(QStringLiteral("imapPass"));
                    if (++settingsTicks < 5 || !password || !password->isEnabled())
                        continue;
                    ++settingsShown;
                    auto *tabs = dialog->findChild<QTabWidget *>();
                    for (int i = 0; tabs && i < tabs->count(); ++i)
                        settingsTabs << tabs->tabText(i).remove(QLatin1Char('&'));
                    // Identities: add one through its own dialog
                    auto *identities = dialog->findChild<QWidget *>(QStringLiteral("IdentitiesPage"));
                    auto *add = identities->findChild<QPushButton *>(QStringLiteral("addButton"));
                    add->click();
                    QDialog *identity = nullptr;
                    for (auto *candidate : identities->findChildren<QDialog *>()) {
                        if (candidate->isVisible()
                            && candidate->findChild<QLineEdit *>(QStringLiteral("emailLineEdit")))
                            identity = candidate;
                    }
                    if (!identity) {
                        errors << QStringLiteral("no identity dialog; the add button is %1")
                                      .arg(add->isEnabled() ? QStringLiteral("enabled") : QStringLiteral("disabled"));
                        dialog->reject();
                        return;
                    }
                    auto *email = identity->findChild<QLineEdit *>(QStringLiteral("emailLineEdit"));
                    identity->findChild<QLineEdit *>(QStringLiteral("realNameLineEdit"))
                        ->setText(QStringLiteral("Panels User"));
                    email->setText(userAddress);
                    identity->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->click();
                    // IMAP: the defaults are a network connection with TLS
                    auto *imap = dialog->findChild<QWidget *>(QStringLiteral("ImapPage"));
                    imap->findChild<QLineEdit *>(QStringLiteral("imapHost"))->setText(QStringLiteral("127.0.0.1"));
                    imap->findChild<QLineEdit *>(QStringLiteral("imapPort"))->setText(QString::number(port));
                    imap->findChild<QLineEdit *>(QStringLiteral("imapUser"))->setText(userAddress);
                    password->setText(syntheticPassword);
                    imap->findChild<QCheckBox *>(QStringLiteral("imapNeedsNetwork"))->setChecked(false);
                    imap->findChild<QCheckBox *>(QStringLiteral("imapUseSystemProxy"))->setChecked(false);
                    // Sending: a local sendmail-compatible command, with a copy kept in Sent
                    auto *outgoing = dialog->findChild<QWidget *>(QStringLiteral("OutgoingPage"));
                    auto *method = outgoing->findChild<QComboBox *>(QStringLiteral("method"));
                    method->setCurrentIndex(1);
                    // These two are kept when the field loses focus, as it does when a person moves on
                    auto *sendmail = outgoing->findChild<QLineEdit *>(QStringLiteral("sendmail"));
                    sendmail->setText(QStringLiteral("/bin/sh ") + script);
                    emit sendmail->editingFinished();
                    outgoing->findChild<QCheckBox *>(QStringLiteral("saveToImap"))->setChecked(true);
                    auto *sentFolder = outgoing->findChild<QLineEdit *>(QStringLiteral("saveFolderName"));
                    sentFolder->setText(QStringLiteral("Sent"));
                    emit sentFolder->editingFinished();
                    dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
                }
            }
        });
        driver.start(20);

        Gui::MainWindow window(&settings);
        window.resize(1400, 900);
        window.show();
        QTRY_COMPARE_WITH_TIMEOUT(settingsShown, 1, 10000);
        QCOMPARE(settingsTabs,
            (QStringList{QStringLiteral("Identities"), QStringLiteral("IMAP"), QStringLiteral("Offline"),
                QStringLiteral("SMTP")}));
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        auto *messages = window.findChild<Gui::MsgListView *>(QStringLiteral("messageListView"));
        auto *details = window.findChild<Gui::MessageDetailsPanel *>();
        auto *reader = window.findChild<Gui::CompleteMessageWidget *>();
        QVERIFY(tree && messages && details && reader);
        QModelIndex inbox;
        QTRY_VERIFY2_WITH_TIMEOUT((inbox = findMailbox(tree->model(), QStringLiteral("INBOX"))).isValid(),
            qPrintable(errors.join(QLatin1Char('\n'))), 20000);
        QVERIFY2(errors.isEmpty(), qPrintable(errors.join(QLatin1Char('\n'))));
        const int sentBefore = storedMessages(QStringLiteral(".Sent"));
        const int archivedBefore = storedMessages(QStringLiteral(".Archive"));

        // A reply quotes the body which is shown, so it has to be shown first
        const auto shown = std::make_shared<QString>();
        const auto bodyShown = [reader, shown](const QString &text) {
            for (auto *view : reader->findChildren<Gui::EmbeddedWebView *>()) {
                if (view->isVisible())
                    view->page()->toPlainText([shown](const QString &plain) { *shown += plain; });
            }
            return shown->contains(text);
        };
        const auto openMessage = [&](const QModelIndex &message) {
            shown->clear();
            messages->scrollTo(message);
            QTest::mouseClick(messages->viewport(), Qt::LeftButton, Qt::NoModifier,
                messages->visualRect(message).intersected(messages->viewport()->rect()).center());
        };

        // Read: open the inbox and an unread message
        tree->scrollTo(inbox);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, tree->visualRect(inbox).center());
        QModelIndex lunch;
        QTRY_VERIFY_WITH_TIMEOUT((lunch = findMessage(messages, QStringLiteral("Lunch on Friday"))).isValid(), 20000);
        QCOMPARE(storedFlags(QStringLiteral("."), QStringLiteral("5-lunch")).contains(QLatin1Char('S')), false);
        messages->setFocus();
        openMessage(lunch);
        QTRY_COMPARE_WITH_TIMEOUT(details->message().data(Imap::Mailbox::RoleMessageSubject).toString(),
            QStringLiteral("Lunch on Friday"), 10000);
        const QPersistentModelIndex original = Imap::deproxifiedIndex(details->message());
        QVERIFY(original.isValid());
        QTRY_VERIFY_WITH_TIMEOUT(bodyShown(QStringLiteral("Shall we try the new place")), 15000);
        QTRY_VERIFY_WITH_TIMEOUT(original.data(Imap::Mailbox::RoleMessageIsMarkedRead).toBool(), 15000);
        QTRY_VERIFY_WITH_TIMEOUT(
            storedFlags(QStringLiteral("."), QStringLiteral("5-lunch")).contains(QLatin1Char('S')), 10000);

        // Triage by keyboard: flag it with S; shortcuts work once the main window is active again after the settings
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        messages->setFocus();
        QTest::keyClick(messages, Qt::Key_S);
        QTRY_VERIFY_WITH_TIMEOUT(original.data(Imap::Mailbox::RoleMessageIsMarkedFlagged).toBool(), 10000);
        QTRY_VERIFY_WITH_TIMEOUT(
            storedFlags(QStringLiteral("."), QStringLiteral("5-lunch")).contains(QLatin1Char('F')), 10000);

        // ...and archive another with A
        QModelIndex news = findMessage(messages, QStringLiteral("Weekly news"));
        QVERIFY(news.isValid());
        openMessage(news);
        QTRY_COMPARE_WITH_TIMEOUT(details->message().data(Imap::Mailbox::RoleMessageSubject).toString(),
            QStringLiteral("Weekly news"), 10000);
        QTest::keyClick(messages, Qt::Key_A);
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Archive")), archivedBefore + 1, 15000);
        QTRY_VERIFY_WITH_TIMEOUT(!findMessage(messages, QStringLiteral("Weekly news")).isValid(), 15000);
        QVERIFY2(errors.isEmpty(), qPrintable(errors.join(QLatin1Char('\n'))));

        // Reply to the sender with Ctrl+Shift+A, from the identity added on the first start
        lunch = findMessage(messages, QStringLiteral("Lunch on Friday"));
        QVERIFY(lunch.isValid());
        messages->setFocus();
        openMessage(lunch);
        QTRY_COMPARE_WITH_TIMEOUT(details->message().data(Imap::Mailbox::RoleMessageSubject).toString(),
            QStringLiteral("Lunch on Friday"), 10000);
        QTRY_VERIFY_WITH_TIMEOUT(bodyShown(QStringLiteral("Shall we try the new place")), 15000);
        auto *reply = window.findChild<QAction *>(QStringLiteral("action_reply_private"));
        QVERIFY(reply);
        QTRY_VERIFY_WITH_TIMEOUT(reply->isEnabled(), 10000);
        QTest::keyClick(messages, Qt::Key_A, Qt::ControlModifier | Qt::ShiftModifier);
        QPointer<Gui::ComposeWidget> composer;
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 15000);
        QCOMPARE(
            composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(), QStringLiteral("Re: Lunch on Friday"));
        auto *body = composer->findChild<QTextEdit *>(QStringLiteral("mailText"));
        QVERIFY(body);
        QVERIFY2(body->toPlainText().contains(QLatin1String("> Shall we try the new place")),
            qPrintable(body->toPlainText()));
        body->append(QStringLiteral("Friday works."));
        QVERIFY(QMetaObject::invokeMethod(composer, "send"));
        QTRY_VERIFY2_WITH_TIMEOUT(!composer, qPrintable(errors.join(QLatin1Char('\n'))), 20000);
        QVERIFY2(errors.isEmpty(), qPrintable(errors.join(QLatin1Char('\n'))));
        QFile file(sentFile);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray sent = file.readAll();
        QVERIFY2(headerLine(sent, "From").contains(QLatin1String("Panels User")), sent.constData());
        QVERIFY2(headerLine(sent, "From").contains(userAddress), sent.constData());
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("alice@example.test")), sent.constData());
        QCOMPARE(headerLine(sent, "In-Reply-To"), QStringLiteral("In-Reply-To: <lunch@example.test>"));
        QVERIFY2(sent.contains("Friday works."), sent.constData());
        QTRY_VERIFY_WITH_TIMEOUT(original.data(Imap::Mailbox::RoleMessageIsMarkedReplied).toBool(), 10000);
        QTRY_VERIFY_WITH_TIMEOUT(
            storedFlags(QStringLiteral("."), QStringLiteral("5-lunch")).contains(QLatin1Char('R')), 10000);
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 1, 10000);
        QCOMPARE(passwordPrompts, 0);
    }

    /**
     * Mail delivered while the application runs: rules archive and flag it, a rule which moves mail waits for a
     * preview, and the new mail left in the INBOX is announced. Runs last, as it leaves new messages in the INBOX.
     */
    void newMailRulesAndNotifications()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;

        Gui::MainWindow window(&profile.settings);
        window.resize(1400, 900);
        window.show();
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        auto *messages = window.findChild<Gui::MsgListView *>(QStringLiteral("messageListView"));
        auto *automation = window.findChild<Gui::MailAutomation *>(QStringLiteral("mailAutomation"));
        QVERIFY(tree && messages && automation);
        QModelIndex inbox;
        QTRY_VERIFY_WITH_TIMEOUT((inbox = findMailbox(tree->model(), QStringLiteral("INBOX"))).isValid(), 20000);
        tree->scrollTo(inbox);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, tree->visualRect(inbox).center());
        QTRY_VERIFY_WITH_TIMEOUT(findMessage(messages, QStringLiteral("Lunch on Friday")).isValid(), 20000);

        // Notifications as on the desktop, recorded; the window is in the background, where new mail is announced
        auto notifier = std::make_unique<RecordingNotifier>();
        RecordingNotifier *shown = notifier.get();
        automation->setNotifier(std::move(notifier));
        automation->setWindowActive(false);
        UiUtils::NewMail::Settings announcements;
        automation->setNotificationSettings(announcements);

        using namespace UiUtils::MailRules;
        Rule invoices;
        invoices.id = QStringLiteral("archive-invoices");
        invoices.name = QStringLiteral("Invoices");
        invoices.conditions = {{Field::Subject, Comparison::Contains, QStringLiteral("Invoice")}};
        invoices.actions = {{ActionKind::Archive, QString()}};
        invoices.markReviewed();
        Rule alice;
        alice.id = QStringLiteral("flag-alice");
        alice.name = QStringLiteral("Alice");
        alice.conditions = {{Field::Sender, Comparison::Contains, QStringLiteral("alice@example.test")}};
        alice.actions = {{ActionKind::Flag, QString()}};
        // Moves mail and was never previewed, so it only asks for a preview
        Rule receipts;
        receipts.id = QStringLiteral("delete-receipts");
        receipts.name = QStringLiteral("Receipts");
        receipts.conditions = {{Field::Subject, Comparison::Contains, QStringLiteral("Receipt")}};
        receipts.actions = {{ActionKind::Delete, QString()}};
        QVERIFY(invoices.runsAutomatically() && alice.runsAutomatically() && receipts.needsReview());
        automation->setRules({invoices, alice, receipts});

        const int archivedBefore = storedMessages(QStringLiteral(".Archive"));
        const QString now
            = QLocale::c().toString(QDateTime::currentDateTimeUtc(), QStringLiteral("ddd, dd MMM yyyy hh:mm:ss +0000"));
        const auto deliver = [&](const QString &base, const QByteArray &from, const QByteArray &subject) {
            QFile file(qEnvironmentVariable("PLASMA_TEST_MAILDIR") + QStringLiteral("/new/") + base
                + QStringLiteral(".synthetic"));
            if (!file.open(QIODevice::WriteOnly))
                return false;
            file.write("From: " + from + "\r\nTo: Panels User <panels@example.test>\r\nSubject: " + subject
                + "\r\nDate: " + now.toLatin1() + "\r\nMessage-ID: <" + base.toLatin1()
                + "@example.test>\r\n\r\nSynthetic body.\r\n");
            file.close();
            return file.setPermissions(file.permissions() | QFileDevice::ReadOther | QFileDevice::ReadGroup);
        };
        QVERIFY(deliver(QStringLiteral("new-invoice"), "Billing <billing@example.test>", "Invoice 42"));
        QVERIFY(deliver(QStringLiteral("new-picnic"), "Alice Example <alice@example.test>", "Picnic plans"));
        QVERIFY(deliver(QStringLiteral("new-receipt"), "Shop <shop@example.test>", "Receipt for your order"));
        auto *checkMail = window.findChild<QAction *>(QStringLiteral("action_check_mail"));
        QVERIFY(checkMail);
        checkMail->trigger();

        // The rules acted on the server: the invoice is archived, Alice's message flagged, the receipt left alone
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Archive")), archivedBefore + 1, 20000);
        QVERIFY(storedMessageWithId(QStringLiteral(".Archive"), QStringLiteral("Message-ID: <new-invoice@example.test>"))
                    .contains("Subject: Invoice 42"));
        QTRY_VERIFY_WITH_TIMEOUT(
            storedFlags(QStringLiteral("."), QStringLiteral("new-picnic")).contains(QLatin1Char('F')), 15000);
        QTRY_VERIFY_WITH_TIMEOUT(!findMessage(messages, QStringLiteral("Invoice 42")).isValid(), 15000);
        QVERIFY(findMessage(messages, QStringLiteral("Receipt for your order")).isValid());
        QCOMPARE(storedFlags(QStringLiteral("."), QStringLiteral("new-receipt")).contains(QLatin1Char('T')), false);
        const int waiting = automation->activity()->find(QStringLiteral("rule-review:delete-receipts"));
        QVERIFY(waiting >= 0);
        QCOMPARE(automation->activity()->entry(waiting).state, UiUtils::ActivityLog::State::Waiting);

        // What stayed in the INBOX is announced; the archived invoice is not news
        QTRY_COMPARE_WITH_TIMEOUT(shown->last.count, 2, 15000);
        QCOMPARE(shown->accountId, QStringLiteral("account-1"));
        QVERIFY2(shown->last.body.contains(QLatin1String("Picnic plans")), qPrintable(shown->last.body));
        QVERIFY2(shown->last.body.contains(QLatin1String("Receipt for your order")), qPrintable(shown->last.body));
        QVERIFY2(!shown->last.body.contains(QLatin1String("Invoice")), qPrintable(shown->last.body));
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));

        // Rules are kept in the configuration shared by the tests of this process
        automation->setRules({});
    }

    /**
     * Reply to All, Reply by Guess, Reply to Mailing List, Edit Draft and Resend, each started from the window and
     * sent. Runs after the slots above, because it delivers a mailing-list message and adds to the Sent folder.
     */
    void responsesFromTheWindow()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;

        Gui::MainWindow window(&profile.settings);
        window.resize(1400, 900);
        window.show();
        QVERIFY(addIdentity(window));
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        auto *messages = window.findChild<Gui::MsgListView *>(QStringLiteral("messageListView"));
        auto *details = window.findChild<Gui::MessageDetailsPanel *>();
        QVERIFY(tree && messages && details);
        const auto action = [&window](const QString &name) { return window.findChild<QAction *>(name); };
        QModelIndex inbox;
        QTRY_VERIFY_WITH_TIMEOUT((inbox = findMailbox(tree->model(), QStringLiteral("INBOX"))).isValid(), 20000);
        tree->scrollTo(inbox);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, tree->visualRect(inbox).center());

        // A mailing-list message arrives while the window runs
        QVERIFY(
            deliverMessage(QStringLiteral("list-release"), "Carol Example <carol@example.test>", "[team] Release train",
                "List-Id: Team <team.lists.example.test>\r\nList-Post: "
                "<mailto:team@lists.example.test>\r\n"));
        QVERIFY(action(QStringLiteral("action_check_mail")));
        action(QStringLiteral("action_check_mail"))->trigger();

        const auto open = [&](const QString &subject) {
            QModelIndex message;
            QTRY_VERIFY_WITH_TIMEOUT((message = findMessage(messages, subject)).isValid(), 20000);
            messages->expandAll();
            messages->scrollTo(message);
            QTest::mouseClick(messages->viewport(), Qt::LeftButton, Qt::NoModifier,
                messages->visualRect(message).intersected(messages->viewport()->rect()).center());
            QTRY_COMPARE_WITH_TIMEOUT(
                details->message().data(Imap::Mailbox::RoleMessageSubject).toString(), subject, 10000);
        };
        const auto respond = [&](const QString &name, QPointer<Gui::ComposeWidget> &composer) {
            QAction *response = action(name);
            QVERIFY2(response, qPrintable(name));
            QTRY_VERIFY2_WITH_TIMEOUT(response->isEnabled(), qPrintable(name), 10000);
            response->trigger();
            QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 15000);
        };
        const int sentBefore = storedMessages(QStringLiteral(".Sent"));
        QPointer<Gui::ComposeWidget> composer;
        QByteArray sent;

        // Reply to All keeps every address, mine included; the Reply-To joins the copies
        open(QStringLiteral("Re: Quarterly plan"));
        respond(QStringLiteral("action_reply_all"), composer);
        QCOMPARE(
            composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(), QStringLiteral("Re: Quarterly plan"));
        composer->findChild<QTextEdit *>(QStringLiteral("mailText"))
            ->append(QStringLiteral("Synthetic reply to everyone."));
        QString failure = sendFrom(composer.data(), dialogs);
        QVERIFY2(failure.isEmpty(), qPrintable(failure));
        sent = profile.lastSent();
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("bob@example.test")), sent.constData());
        for (const QString &copy :
            {QStringLiteral("alice@example.test"), QStringLiteral("bob-replies@example.test"), userAddress})
            QVERIFY2(headerLine(sent, "Cc").contains(copy), sent.constData());
        QCOMPARE(headerLine(sent, "In-Reply-To"), QStringLiteral("In-Reply-To: <plan-2@example.test>"));
        QVERIFY2(sent.contains("Synthetic reply to everyone."), sent.constData());
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Sent")), sentBefore + 1, 10000);

        // Without a mailing list, Reply by Guess replies to all but me
        respond(QStringLiteral("action_reply_guess"), composer);
        failure = sendFrom(composer.data(), dialogs);
        QVERIFY2(failure.isEmpty(), qPrintable(failure));
        sent = profile.lastSent();
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("bob@example.test")), sent.constData());
        QVERIFY2(headerLine(sent, "Cc").contains(QLatin1String("alice@example.test")), sent.constData());
        QVERIFY2(!headerLine(sent, "Cc").contains(userAddress) && !headerLine(sent, "To").contains(userAddress),
            sent.constData());

        // On a mailing-list message, Reply by Guess picks the list
        open(QStringLiteral("[team] Release train"));
        respond(QStringLiteral("action_reply_guess"), composer);
        QList<QLineEdit *> recipients = recipientFields(composer);
        QVERIFY(!recipients.isEmpty());
        QVERIFY2(recipients.first()->text().contains(QLatin1String("team@lists.example.test")),
            qPrintable(recipients.first()->text()));
        // Not edited, so it closes without asking
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);

        // Reply to Mailing List goes to the List-Post address only
        respond(QStringLiteral("action_reply_list"), composer);
        failure = sendFrom(composer.data(), dialogs);
        QVERIFY2(failure.isEmpty(), qPrintable(failure));
        sent = profile.lastSent();
        QVERIFY2(headerLine(sent, "To").contains(QLatin1String("team@lists.example.test")), sent.constData());
        QVERIFY2(!headerLine(sent, "To").contains(QLatin1String("carol@example.test")), sent.constData());
        QCOMPARE(headerLine(sent, "Subject"), QStringLiteral("Subject: Re: [team] Release train"));
        QCOMPARE(headerLine(sent, "In-Reply-To"), QStringLiteral("In-Reply-To: <list-release@example.test>"));

        // Edit Draft opens a draft saved earlier, chosen in the file dialog, which is removed once sent
        action(QStringLiteral("action_compose_mail"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        recipientFields(composer).first()->setText(QStringLiteral("Carol Example <carol@example.test>"));
        // Typed, because only edits by the user make an unsent message worth keeping
        QTest::keyClicks(
            composer->findChild<QLineEdit *>(QStringLiteral("subject")), QStringLiteral("Synthetic edited draft"));
        const QString draft = directory.filePath(QStringLiteral("edited.draft"));
        dialogs.draftAnswer = QMessageBox::Save;
        dialogs.nextFile = draft;
        composer->close();
        QTRY_VERIFY_WITH_TIMEOUT(!composer, 10000);
        dialogs.draftAnswer = QMessageBox::Discard;
        QVERIFY(QFile::exists(draft));
        dialogs.nextFile = draft;
        action(QStringLiteral("action_compose_draft"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT((composer = visibleComposer()), 10000);
        QCOMPARE(composer->findChild<QLineEdit *>(QStringLiteral("subject"))->text(),
            QStringLiteral("Synthetic edited draft"));
        failure = sendFrom(composer.data(), dialogs);
        QVERIFY2(failure.isEmpty(), qPrintable(failure));
        QCOMPARE(headerLine(profile.lastSent(), "Subject"), QStringLiteral("Subject: Synthetic edited draft"));
        QVERIFY(!QFile::exists(draft));

        // Resend passes the original message on unchanged, with Resent- headers for the new recipients
        open(QStringLiteral("Quarterly plan"));
        respond(QStringLiteral("action_resend"), composer);
        recipients = recipientFields(composer);
        QVERIFY(!recipients.isEmpty());
        recipients.first()->setText(QStringLiteral("Carol Example <carol@example.test>"));
        failure = sendFrom(composer.data(), dialogs);
        QVERIFY2(failure.isEmpty(), qPrintable(failure));
        sent = profile.lastSent();
        QVERIFY2(headerLine(sent, "Resent-To").contains(QLatin1String("carol@example.test")), sent.constData());
        QVERIFY2(headerLine(sent, "Resent-From").contains(userAddress), sent.constData());
        QCOMPARE(headerLine(sent, "Message-ID"), QStringLiteral("Message-ID: <plan-1@example.test>"));
        QCOMPARE(headerLine(sent, "Subject"), QStringLiteral("Subject: Quarterly plan"));
        QVERIFY2(sent.contains("budget.csv"), sent.constData());
        QCOMPARE(dialogs.passwordPrompts, 0);
    }

    /**
     * Message source, headers, saving, the message window, moving through the list, the read state, copying, moving,
     * going to folders, the quick search, and going back in the one-at-a-time layout. Runs last, because it moves mail.
     */
    void readerExtrasAndNavigation()
    {
        bool ok = false;
        const int port = qEnvironmentVariableIntValue("PLASMA_TEST_IMAPS_PORT", &ok);
        QVERIFY(ok && port > 0 && port <= 65535);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Profile profile(directory, port);
        Dialogs dialogs;

        Gui::MainWindow window(&profile.settings);
        window.resize(1400, 900);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *tree = window.findChild<Gui::MailBoxTreeView *>();
        auto *messages = window.findChild<Gui::MsgListView *>(QStringLiteral("messageListView"));
        auto *details = window.findChild<Gui::MessageDetailsPanel *>();
        QVERIFY(tree && messages && details);
        const auto action = [&window](const QString &name) {
            QAction *found = window.findChild<QAction *>(name);
            if (!found)
                qWarning() << "No action" << name;
            return found;
        };
        const auto currentMailbox = [&window]() {
            auto *list = qobject_cast<Imap::Mailbox::MsgListModel *>(window.imapAccess()->msgListModel());
            return list ? list->currentMailbox().data(Imap::Mailbox::RoleMailboxName).toString() : QString();
        };
        QModelIndex inbox;
        QTRY_VERIFY_WITH_TIMEOUT((inbox = findMailbox(tree->model(), QStringLiteral("INBOX"))).isValid(), 20000);
        tree->scrollTo(inbox);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, tree->visualRect(inbox).center());
        for (const QString &name : {QStringLiteral("one"), QStringLiteral("two"), QStringLiteral("three")}) {
            QVERIFY(deliverMessage(QStringLiteral("navigation-") + name, "Erin Example <erin@example.test>",
                "Navigation " + name.toLatin1()));
        }
        action(QStringLiteral("action_check_mail"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(findMessage(messages, QStringLiteral("Navigation one")).isValid()
                && findMessage(messages, QStringLiteral("Navigation two")).isValid()
                && findMessage(messages, QStringLiteral("Navigation three")).isValid(),
            20000);

        const auto click = [&](const QModelIndex &message) {
            QVERIFY(message.isValid());
            messages->scrollTo(message);
            QTest::mouseClick(messages->viewport(), Qt::LeftButton, Qt::NoModifier,
                messages->visualRect(message).intersected(messages->viewport()->rect()).center());
            QTRY_COMPARE_WITH_TIMEOUT(messageIdOf(details->message()), messageIdOf(message), 10000);
        };
        const auto shows = [&](const QModelIndex &message) {
            return messageIdOf(messages->currentIndex()) == messageIdOf(message)
                && messageIdOf(details->message()) == messageIdOf(message);
        };
        messages->expandAll();
        QModelIndex plan = findMessage(messages, QStringLiteral("Quarterly plan"));
        click(plan);

        // View Source shows the message as stored, and closes with its own action
        action(QStringLiteral("action_view_message_source"))->trigger();
        QPointer<Gui::MessageSourceWidget> source;
        QTRY_VERIFY_WITH_TIMEOUT((source = visibleWindow<Gui::MessageSourceWidget>()), 10000);
        QVERIFY2(source->windowTitle().contains(QLatin1String("INBOX")), qPrintable(source->windowTitle()));
        auto text = std::make_shared<QString>();
        QTRY_VERIFY_WITH_TIMEOUT(
            shownText(source, text).contains(QLatin1String("Message-ID: <plan-1@example.test>")), 15000);
        QVERIFY(text->contains(QLatin1String("filename=\"budget.csv\"")));
        const auto closeWithShortcut = [](QWidget *widget) {
            for (QAction *close : widget->actions()) {
                if (close->shortcut() == QKeySequence(QStringLiteral("Ctrl+W"))) {
                    close->trigger();
                    return true;
                }
            }
            return false;
        };
        QVERIFY(closeWithShortcut(source));
        QTRY_VERIFY(!source);

        // View Headers shows the header of the message
        action(QStringLiteral("action_view_message_headers"))->trigger();
        QPointer<Gui::MessageHeadersWidget> headers;
        QTRY_VERIFY_WITH_TIMEOUT((headers = visibleWindow<Gui::MessageHeadersWidget>()), 10000);
        text = std::make_shared<QString>();
        QTRY_VERIFY_WITH_TIMEOUT(shownText(headers, text).contains(QLatin1String("plan-1@example.test")), 15000);
        QVERIFY(text->contains(QLatin1String("Quarterly plan")));
        QVERIFY(closeWithShortcut(headers));
        QTRY_VERIFY(!headers);

        // Save Message writes the whole message to the chosen file
        const QString saved = directory.filePath(QStringLiteral("plan.eml"));
        dialogs.nextFile = saved;
        action(QStringLiteral("action_save_message_as"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(saved).size() > 0, 15000);
        {
            QFile file(saved);
            QVERIFY(file.open(QIODevice::ReadOnly));
            const QByteArray message = file.readAll();
            QCOMPARE(headerLine(message, "Message-ID"), QStringLiteral("Message-ID: <plan-1@example.test>"));
            QVERIFY(message.contains("filename=\"budget.csv\""));
        }

        // The message opens in a window of its own, which closes with its own action
        action(QStringLiteral("action_open_messagewindow"))->trigger();
        QPointer<Gui::CompleteMessageWidget> messageWindow;
        QTRY_VERIFY_WITH_TIMEOUT((messageWindow = visibleWindow<Gui::CompleteMessageWidget>()), 10000);
        QCOMPARE(messageWindow->windowTitle(), QStringLiteral("Quarterly plan"));
        text = std::make_shared<QString>();
        QTRY_VERIFY_WITH_TIMEOUT(shownText(messageWindow, text)
                                     .contains(QLatin1String("The draft plan and the budget figures are attached")),
            15000);
        auto *closeWindow = messageWindow->findChild<QAction *>(QStringLiteral("action_messagewindow_close"));
        QVERIFY(closeWindow);
        closeWindow->trigger();
        QTRY_VERIFY(!messageWindow);

        // Next and Previous Message follow the list as shown
        QModelIndex top = messages->model()->index(0, 0);
        while (top.isValid() && top.data(Imap::Mailbox::RoleIsGroupHeader).toBool())
            top = messages->indexBelow(top);
        click(top);
        const QPersistentModelIndex start = messages->currentIndex();
        const QModelIndex below = shownMessage(messages, start, true, [](const QModelIndex &) { return true; });
        QVERIFY(below.isValid());
        action(QStringLiteral("action_go_to_next_message"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(shows(below), 10000);
        action(QStringLiteral("action_go_to_previous_message"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(shows(start), 10000);

        // Next Unread Message skips read messages
        const QPersistentModelIndex unread = shownMessage(messages, start, true, isUnread);
        QVERIFY(unread.isValid());
        const QByteArray unreadId = messageIdOf(unread);
        action(QStringLiteral("action_go_to_next_unread"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(shows(unread), 10000);

        // Mark as Read and Go to Next Unread stores the read state and moves on
        const QPersistentModelIndex nextUnread = shownMessage(messages, unread, true,
            [&](const QModelIndex &message) { return isUnread(message) && messageIdOf(message) != unreadId; });
        QVERIFY(nextUnread.isValid());
        action(QStringLiteral("action_mark_read_go_to_next_unread"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(shows(nextUnread), 10000);
        QTRY_VERIFY_WITH_TIMEOUT(storedFlagsOfMessage(QStringLiteral("."), unreadId).contains(QLatin1Char('S')), 15000);

        // Mark as Unread stores the unread state
        click(unread);
        action(QStringLiteral("action_mark_as_unread"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(
            !storedFlagsOfMessage(QStringLiteral("."), unreadId).contains(QLatin1Char('S')), 15000);
        QVERIFY(!storedFlagsOfMessage(QStringLiteral("."), unreadId).isNull());

        // Previous Unread Message goes back to the nearest unread message above; the one marked unread is above
        click(nextUnread);
        const QPersistentModelIndex unreadAbove = shownMessage(messages, nextUnread, false, isUnread);
        QVERIFY(unreadAbove.isValid());
        action(QStringLiteral("action_go_to_previous_unread"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(shows(unreadAbove), 10000);
        click(unread);

        // Copy to Folder copies the message and keeps it here
        const int archivedBefore = storedMessages(QStringLiteral(".Archive"));
        action(QStringLiteral("action_copy_to_folder"))->trigger();
        QPointer<Gui::MailboxPickerDialog> picker;
        QTRY_VERIFY_WITH_TIMEOUT(
            (picker = window.findChild<Gui::MailboxPickerDialog *>(QStringLiteral("copyToFolderDialog"))), 5000);
        picker->setCurrentMailbox(QStringLiteral("Archive"));
        QCOMPARE(picker->selectedMailbox(), QStringLiteral("Archive"));
        picker->accept();
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Archive")), archivedBefore + 1, 15000);
        QVERIFY(!storedMessageWithId(
            QStringLiteral(".Archive"), QLatin1String("Message-ID: <") + QString::fromUtf8(unreadId) + QLatin1Char('>'))
                .isEmpty());
        QVERIFY(!storedFlagsOfMessage(QStringLiteral("."), unreadId).isNull());

        // Move to Folder moves it away
        click(findMessage(messages, QStringLiteral("Navigation three")));
        action(QStringLiteral("action_move_to_folder"))->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(
            (picker = window.findChild<Gui::MailboxPickerDialog *>(QStringLiteral("moveToFolderDialog"))), 5000);
        picker->setCurrentMailbox(QStringLiteral("Archive"));
        picker->accept();
        QTRY_COMPARE_WITH_TIMEOUT(storedMessages(QStringLiteral(".Archive")), archivedBefore + 2, 15000);
        QVERIFY(!storedMessageWithId(
            QStringLiteral(".Archive"), QStringLiteral("Message-ID: <navigation-three@example.test>"))
                .isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(
            storedFlagsOfMessage(QStringLiteral("."), "navigation-three@example.test").isNull(), 15000);

        // Go to Folder opens the chosen folder; Go to Folder > Inbox returns
        action(QStringLiteral("action_go_to_folder"))->trigger();
        QPointer<Gui::MailboxPickerDialog> goTo;
        QTRY_VERIFY_WITH_TIMEOUT(
            (goTo = window.findChild<Gui::MailboxPickerDialog *>(QStringLiteral("goToFolderDialog"))), 5000);
        goTo->setCurrentMailbox(QStringLiteral("Archive"));
        goTo->accept();
        QTRY_COMPARE_WITH_TIMEOUT(currentMailbox(), QStringLiteral("Archive"), 15000);
        QTRY_VERIFY_WITH_TIMEOUT(findMessage(messages, QStringLiteral("Navigation three")).isValid(), 15000);
        QAction *goToInbox = action(QStringLiteral("action_go_to_inbox"));
        QVERIFY(goToInbox);
        QTRY_VERIFY_WITH_TIMEOUT(goToInbox->isEnabled(), 10000);
        goToInbox->trigger();
        QTRY_COMPARE_WITH_TIMEOUT(currentMailbox(), QStringLiteral("INBOX"), 15000);
        QTRY_VERIFY_WITH_TIMEOUT(findMessage(messages, QStringLiteral("Navigation one")).isValid(), 15000);

        // The quick search takes the focus from the keyboard action
        auto *search = window.findChild<QLineEdit *>(QStringLiteral("quickSearch"));
        QVERIFY(search);
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        messages->setFocus();
        QVERIFY(!search->hasFocus());
        action(QStringLiteral("action_focus_quick_search"))->trigger();
        QTRY_VERIFY(search->hasFocus());

        // One at a time: folders, then the list, then the message; Back returns one step at a time
        const QString layout = UiUtils::SettingsStore::appValue(QStringLiteral("Appearance/Layout")).toString();
        QVERIFY(QMetaObject::invokeMethod(&window, "slotLayoutOneAtTime"));
        QAction *back = action(QStringLiteral("action_oneattime_go_back"));
        QVERIFY(back);
        QTRY_VERIFY(tree->isVisible() && !messages->isVisible());
        inbox = findMailbox(tree->model(), QStringLiteral("INBOX"));
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, tree->visualRect(inbox).center());
        QTRY_VERIFY(messages->isVisible() && !tree->isVisible());
        QVERIFY(back->isEnabled());
        plan = findMessage(messages, QStringLiteral("Quarterly plan"));
        QVERIFY(plan.isValid());
        messages->scrollTo(plan);
        QTest::mouseClick(messages->viewport(), Qt::LeftButton, Qt::NoModifier,
            messages->visualRect(plan).intersected(messages->viewport()->rect()).center());
        QTRY_VERIFY(!messages->isVisible());
        QTRY_COMPARE_WITH_TIMEOUT(messageIdOf(details->message()), QByteArray("plan-1@example.test"), 10000);
        back->trigger();
        QTRY_VERIFY(messages->isVisible());
        back->trigger();
        QTRY_VERIFY(tree->isVisible() && !messages->isVisible());
        QVERIFY(!back->isEnabled());
        QVERIFY(QMetaObject::invokeMethod(&window,
            layout == Common::SettingsNames::guiMainWindowLayoutWide ? "slotLayoutWide" : "slotLayoutCompact"));
        QVERIFY2(dialogs.errors.isEmpty(), qPrintable(dialogs.errors.join(QLatin1Char('\n'))));
        QCOMPARE(dialogs.passwordPrompts, 0);
    }
};

int main(int argc, char **argv)
{
    QTemporaryDir home;
    if (!home.isValid())
        return 1;
    const QString homePath = home.path();
    qputenv("HOME", homePath.toUtf8());
    qputenv("XDG_CONFIG_HOME", (homePath + QStringLiteral("/config")).toUtf8());
    qputenv("XDG_DATA_HOME", (homePath + QStringLiteral("/data")).toUtf8());
    qputenv("XDG_CACHE_HOME", (homePath + QStringLiteral("/cache")).toUtf8());
    qputenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent/plasma-impresario-live-test");
    qunsetenv("PLASMA_IMPRESARIO_PROFILE");
    QStandardPaths::setTestModeEnabled(true);
#ifdef IMPRESARIO_HAVE_WEBENGINE
    Gui::WebEngineMessageProfile::registerScheme();
#endif
    Common::registerMetaTypes();
    QApplication app(argc, argv);
    for (auto location : {QStandardPaths::GenericConfigLocation, QStandardPaths::AppDataLocation, QStandardPaths::CacheLocation}) {
        if (!QStandardPaths::writableLocation(location).startsWith(homePath + QLatin1Char('/')))
            return 1;
    }
    Q_INIT_RESOURCE(icons);
    Q_INIT_RESOURCE(license);
    KLocalizedString::setApplicationDomain("plasma-impresario");
    if (!Imap::Mailbox::SystemNetworkWatcher::init())
        return 1;
    LiveImapComposeTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_LiveImapCompose.moc"
