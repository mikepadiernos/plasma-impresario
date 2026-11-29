/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Gui/ComposeAttachmentSources.h"

#include <KLocalizedString>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLocale>
#include <QTextEdit>

#include "Composer/AttachmentRequests.h"
#include "Composer/MessageComposer.h"
#include "Gui/FileChooser.h"
#include "Gui/InlineNotificationBar.h"
#include "Gui/NextcloudBrowserDialog.h"
#include "Gui/NextcloudHub.h"
#include "Gui/NextcloudTransfers.h"
#include "Gui/RemoteAttachmentFetcher.h"
#include "Gui/Window.h"
#include "Nextcloud/Account.h"
#include "UiUtils/IconLoader.h"

namespace
{

/** The context of the strings which moved here from the composer, so that their translations still apply */
constexpr const char *composerContext = "Gui::ComposeWidget";

/** A requested file as it may be shown: URLs of other computers lose their user name, password and query */
QString shownRequest(const QString &requested)
{
    const QUrl url(requested);
    if (url.isValid() && url.scheme().size() > 1 && !url.isLocalFile())
        return Composer::AttachmentRequests::displayUrl(url);
    return requested;
}

}

namespace Gui
{

ComposeAttachmentSources::ComposeAttachmentSources(QWidget *window, MainWindow *mainWindow,
                                                   std::shared_ptr<Composer::MessageComposer> composer,
                                                   InlineNotificationBar *handoffNotice,
                                                   InlineNotificationBar *fetchNotice, QTextEdit *text)
    : QObject(window)
    , m_window(window)
    , m_mainWindow(mainWindow)
    , m_composer(std::move(composer))
    , m_handoffNotice(handoffNotice)
    , m_fetchNotice(fetchNotice)
    , m_text(text)
{
    if (!m_composer)
        return;
    m_remoteFetcher = new RemoteAttachmentFetcher(m_composer.get(), m_fetchNotice, m_window);
    connect(m_composer.get(), &Composer::MessageComposer::remoteFileAttachmentRemoved, this,
            [this](const QString &copy) { m_nextcloudCopies.remove(copy); });
}

ComposeAttachmentSources::~ComposeAttachmentSources() = default;

void ComposeAttachmentSources::chooseFiles()
{
    // Shared by all composers, so that the next one starts where files were last chosen
    static QUrl directory = QUrl::fromLocalFile(QDir::homePath());
    // KDE's file dialog also browses other computers through KIO; their files are fetched once chosen
    FileChooser::Request request;
    request.title = QCoreApplication::translate(composerContext, "Attach File...");
    request.mode = FileChooser::Mode::Files;
    request.folder = directory;
    request.fallbackOptions = QFileDialog::DontResolveSymlinks;
    const QList<QUrl> urls = FileChooser::choose(m_window, request);
    if (urls.isEmpty())
        return;
    directory = urls.constFirst().adjusted(QUrl::RemoveFilename);
    attachFiles(urls);
}

void ComposeAttachmentSources::attachFiles(const QList<QUrl> &urls)
{
    using namespace Composer::AttachmentRequests;
    if (!m_composer)
        return;
    QStringList refused;
    for (const QUrl &url : urls) {
        // The user chose these, like files named on the command line
        const Request request = resolve(url.toString(QUrl::FullyEncoded), Source::CommandLine);
        QString problem = request.problem;
        if (request.accepted() && !request.remote.isEmpty()) {
            QString error;
            if (m_composer->addRemoteFileAttachment(request.remote, &error).isEmpty())
                problem = error;
        } else if (request.accepted() && !m_composer->addFileAttachment(request.path)) {
            problem = i18nc("@info", "It cannot be read.");
        }
        if (!problem.isEmpty())
            refused << i18nc("@item %1 is a file, %2 why it was not attached", "%1: %2", displayUrl(url), problem);
    }
    if (!refused.isEmpty() && m_remoteFetcher)
        m_remoteFetcher->reportRefused(refused);
}

void ComposeAttachmentSources::chooseFromNextcloud()
{
    if (!m_mainWindow)
        return;
    auto *browser = m_mainWindow->createNextcloudBrowser(int(NextcloudBrowserDialog::Mode::ChooseFiles), m_window);
    browser->setWindowTitle(i18nc("@title:window", "Attach from Nextcloud"));
    connect(browser, &NextcloudBrowserDialog::filesChosen, this, &ComposeAttachmentSources::attachNextcloudFiles);
    browser->addChooseButton(UiUtils::SymbolicIcon::fromTheme(QStringLiteral("insert-link")),
                             i18nc("@action:button", "Insert &Links"),
                             [this](const QString &accountId, const QList<Nextcloud::Entry> &files) {
                                 insertNextcloudLinks(accountId, files);
                             });
    browser->open();
}

void ComposeAttachmentSources::attachNextcloudFiles(const QString &accountId, const QList<Nextcloud::Entry> &files)
{
    NextcloudTransfers *transfers = m_mainWindow ? m_mainWindow->nextcloudTransfers() : nullptr;
    if (!m_composer || !transfers)
        return;
    const Nextcloud::Account account = m_mainWindow->nextcloud()->account(accountId);
    QStringList refused;
    for (const Nextcloud::Entry &file : files) {
        QString error;
        // The copy shows in the list as being fetched, and is not sent before it is complete
        const QString copy = m_composer->addRemoteFileAttachment(account.fileUrl(file.path), &error, false);
        if (copy.isEmpty()) {
            refused << i18nc("@info %1 is a file name, %2 the reason", "%1: %2", file.name, error);
            continue;
        }
        m_nextcloudCopies.insert(copy);
        const QString name = file.name;
        auto fail = [this, copy, name](const QString &message) {
            m_composer->removeRemoteFileAttachment(copy);
            if (m_fetchNotice)
                m_fetchNotice->showError(
                    i18nc("@info %1 is a file name, %2 an error message", "Could not attach \"%1\" from Nextcloud: %2",
                          name, message));
        };
        transfers->fetch(
            accountId, file, this,
            [this, copy, fail](const QByteArray &data) {
                // Removed from the attachments meanwhile
                if (!m_nextcloudCopies.remove(copy))
                    return;
                QFile out(copy);
                if (!out.open(QIODevice::WriteOnly | QIODevice::ExistingOnly) || out.write(data) != data.size()) {
                    fail(out.errorString());
                    return;
                }
                out.close();
                m_composer->setRemoteFileFetched(copy);
            },
            [this, copy, fail](const QString &message) {
                if (!m_nextcloudCopies.remove(copy))
                    return;
                fail(message);
            });
    }
    if (!refused.isEmpty() && m_fetchNotice)
        m_fetchNotice->showError(i18nc("@info %1 is a list of files with reasons", "Could not attach from Nextcloud: %1",
                                       refused.join(QLatin1String("; "))));
}

void ComposeAttachmentSources::insertNextcloudLinks(const QString &accountId, const QList<Nextcloud::Entry> &files)
{
    NextcloudTransfers *transfers = m_mainWindow ? m_mainWindow->nextcloudTransfers() : nullptr;
    if (!transfers)
        return;
    transfers->linkShares(accountId, files, this, [this](const QList<NextcloudTransfers::Link> &links) {
        QStringList urls;
        QStringList unshared;
        QStringList failed;
        for (const NextcloudTransfers::Link &link : links) {
            if (!link.url.isEmpty())
                urls << link.url.toString();
            else if (link.error.isEmpty())
                unshared << link.file.name;
            else
                failed << i18nc("@info %1 is a file name, %2 the reason", "%1: %2", link.file.name, link.error);
        }
        if (!urls.isEmpty() && m_text) {
            m_text->insertPlainText(urls.join(QLatin1Char('\n')) + QLatin1Char('\n'));
            m_text->setFocus();
        }
        QStringList problems;
        if (!unshared.isEmpty()) {
            // Sharing stays a decision made in Nextcloud, where its audience and expiry are set
            problems << i18ncp("@info %2 is a list of file names",
                               "%2 has no public link, and none was created. Share it in Nextcloud first, then insert "
                               "its link again.",
                               "These files have no public link, and none was created: %2. Share them in Nextcloud "
                               "first, then insert their links again.",
                               unshared.size(), unshared.join(QLatin1String(", ")));
        }
        if (!failed.isEmpty())
            problems << i18nc("@info %1 is a list of files with reasons", "Could not read the shares of %1",
                              failed.join(QLatin1String("; ")));
        if (!problems.isEmpty() && m_fetchNotice)
            m_fetchNotice->showWarning(problems.join(QLatin1Char(' ')));
    });
}

void ComposeAttachmentSources::attachRequestedFiles(const QStringList &fromUrl, const QStringList &fromCommandLine)
{
    using namespace Composer::AttachmentRequests;
    if (!m_composer)
        return;
    const QList<Request> requests = resolveAll(fromCommandLine, Source::CommandLine)
            + resolveAll(fromUrl, Source::MailtoUrl);
    QStringList attached;
    QStringList refused;
    QSet<QString> seen;
    for (const Request &request : requests) {
        if (request.accepted() && !request.remote.isEmpty()) {
            // Both sources are resolved separately, so the same file may be requested twice
            const QString key = request.remote.adjusted(QUrl::NormalizePathSegments).toString();
            if (seen.contains(key))
                continue;
            seen.insert(key);
            QString error;
            if (!m_composer->addRemoteFileAttachment(request.remote, &error).isEmpty()) {
                attached << displayUrl(request.remote);
                continue;
            }
            refused << i18nc("@item %1 is a requested file, %2 why it was not attached", "%1: %2",
                             displayUrl(request.remote), error);
        } else if (request.accepted()) {
            const QString key = QFileInfo(request.path).canonicalFilePath();
            if (seen.contains(key))
                continue;
            seen.insert(key);
            if (m_composer->addFileAttachment(request.path)) {
                attached << QFileInfo(request.path).fileName();
                continue;
            }
            refused << i18nc("@item %1 is a requested file, %2 why it was not attached", "%1: %2", request.requested,
                             i18nc("@info", "It cannot be read."));
        } else {
            refused << i18nc("@item %1 is a requested file, %2 why it was not attached", "%1: %2",
                             shownRequest(request.requested), request.problem);
        }
    }

    if (!m_handoffNotice)
        return;
    // The files were chosen elsewhere, so they are named here to be checked before sending
    const QString done = attached.isEmpty() ? QString()
            : i18ncp("@info %2 is a list of file names", "Attached %2 at another application's request; check it before sending.",
                     "Attached %1 files at another application's request: %2. Check them before sending.", attached.size(),
                     QLocale().createSeparatedList(attached));
    if (refused.isEmpty()) {
        m_handoffNotice->showInfo(done);
        return;
    }
    QString text = i18ncp("@info", "A requested file could not be attached:", "%1 requested files could not be attached:",
                          refused.size());
    for (const QString &line : std::as_const(refused))
        text += QLatin1Char('\n') + line;
    if (!done.isEmpty())
        text += QLatin1Char('\n') + done;
    m_handoffNotice->showError(text);
}

void ComposeAttachmentSources::refuseLinkRequest(int count)
{
    if (!m_handoffNotice || count <= 0)
        return;
    // A link in a message could otherwise pick any file of the user's to send
    m_handoffNotice->showError(
        i18ncp("@info", "The link asked to attach a file, which links in messages may not do. Use Attach to add it yourself.",
               "The link asked to attach %1 files, which links in messages may not do. Use Attach to add them yourself.",
               count));
}

QString ComposeAttachmentSources::unfinishedTransfers() const
{
    if (m_remoteFetcher && m_remoteFetcher->pendingCount() > 0) {
        return QCoreApplication::translate(composerContext,
                                           "Some attached files are still being fetched from other computers. Send "
                                           "the message once they are fetched, or cancel fetching them.");
    }
    if (!m_nextcloudCopies.isEmpty()) {
        return i18nc("@info", "Some attached files are still being downloaded from Nextcloud. Send the message once "
                              "they are, or remove them from the attachments.");
    }
    return QString();
}

}
