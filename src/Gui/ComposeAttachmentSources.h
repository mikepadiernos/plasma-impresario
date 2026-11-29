/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <memory>

#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QUrl>

#include "Nextcloud/Files.h"

class QTextEdit;
class QWidget;

namespace Composer {
class MessageComposer;
}

namespace Gui
{

class InlineNotificationBar;
class MainWindow;
class RemoteAttachmentFetcher;

/** @short Adds the files a composer attaches from every source, and reports what could not be attached

The sources are files the user chooses, through KIO also on other computers; files dropped or pasted into the text;
files another application asks for in a mailto: URL or on the command line; and files in Nextcloud, attached as copies
or inserted as share links. Files on other computers and in Nextcloud are fetched in the background, and the message
is not sent before they are. @p handoffNotice reports the files requested by other applications, and @p fetchNotice
those chosen here and being fetched.
*/
class ComposeAttachmentSources : public QObject
{
    Q_OBJECT
public:
    /** @short Attach to @p composer, which may be null for composers that do not take attachments

    Dialogs open over @p window, which owns this object. @p mainWindow provides the Nextcloud accounts, and may be null.
    Share links are inserted into @p text.
    */
    ComposeAttachmentSources(QWidget *window, MainWindow *mainWindow, std::shared_ptr<Composer::MessageComposer> composer,
                             InlineNotificationBar *handoffNotice, InlineNotificationBar *fetchNotice, QTextEdit *text);
    ~ComposeAttachmentSources() override;

    /** @short Let the user choose files to attach, on this or other computers */
    void chooseFiles();
    /** @short Attach the files the user chose or dropped, reporting those which could not be attached */
    void attachFiles(const QList<QUrl> &urls);
    /** @short Choose files in Nextcloud, to attach them or to insert links to them */
    void chooseFromNextcloud();
    /** @short Attach the files another application asked for and list them, and those refused, in the notice */
    void attachRequestedFiles(const QStringList &fromUrl, const QStringList &fromCommandLine);
    /** @short Report that a link in a message asked to attach @p count files, which it may not */
    void refuseLinkRequest(int count);
    /** @short Why the message cannot be sent yet because attached files are still being fetched; empty when it can */
    QString unfinishedTransfers() const;

private:
    void attachNextcloudFiles(const QString &accountId, const QList<Nextcloud::Entry> &files);
    void insertNextcloudLinks(const QString &accountId, const QList<Nextcloud::Entry> &files);

    QWidget *m_window;
    QPointer<MainWindow> m_mainWindow;
    std::shared_ptr<Composer::MessageComposer> m_composer;
    QPointer<InlineNotificationBar> m_handoffNotice;
    QPointer<InlineNotificationBar> m_fetchNotice;
    QPointer<QTextEdit> m_text;
    QPointer<RemoteAttachmentFetcher> m_remoteFetcher;
    /** The private copies of the files still being downloaded from Nextcloud */
    QSet<QString> m_nextcloudCopies;
};

}
