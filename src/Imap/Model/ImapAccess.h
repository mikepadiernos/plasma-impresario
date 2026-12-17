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

#ifndef IMPRESARIO_IMAPACCESS_H
#define IMPRESARIO_IMAPACCESS_H

#include <memory>

#include <QObject>
#include <QPointer>
#include <QSslError>

#include "Common/ConnectionMethod.h"
#include "Common/Logging.h"
#include "Imap/Model/AccountCapabilities.h"
#include "Imap/Model/NetworkPolicy.h"
#include "UiUtils/Formatting.h"
#include "UiUtils/PasswordWatcher.h"

class QModelIndex;
class QNetworkAccessManager;
class QSettings;

namespace LocalMail {
class Store;
}

namespace Plugins {
class PluginManager;
}

namespace Imap {

namespace Mailbox {
class HeaderBackfill;
class MailboxModel;
class Model;
class MsgListModel;
class NetworkWatcher;
class OneMessageModel;
class SearchIndexer;
class SubtreeModelOfMailboxModel;
class ThreadingMsgListModel;
class VisibleTasksModel;
}

class ImapAccess : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool isConfigured READ isConfigured NOTIFY modelsChanged)
    Q_PROPERTY(QObject *imapModel READ imapModel NOTIFY modelsChanged)
    Q_PROPERTY(QObject *mailboxModel READ mailboxModel NOTIFY modelsChanged)
    Q_PROPERTY(QObject *msgListModel READ msgListModel NOTIFY modelsChanged)
    Q_PROPERTY(QObject *threadingMsgListModel READ threadingMsgListModel NOTIFY modelsChanged)
    Q_PROPERTY(QObject *visibleTasksModel READ visibleTasksModel NOTIFY modelsChanged)
    Q_PROPERTY(QObject *oneMessageModel READ oneMessageModel NOTIFY modelsChanged)
    Q_PROPERTY(QObject *networkWatcher READ networkWatcher NOTIFY modelsChanged)
    Q_PROPERTY(QObject *msgQNAM READ msgQNAM NOTIFY modelsChanged)
    Q_PROPERTY(UiUtils::PasswordWatcher *passwordWatcher READ passwordWatcher NOTIFY modelsChanged)
    Q_PROPERTY(QString server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY portChanged)
    Q_PROPERTY(QString username READ username WRITE setUsername NOTIFY usernameChanged)
    Q_PROPERTY(QString sslMode READ sslMode WRITE setSslMode NOTIFY connMethodChanged)
    Q_PROPERTY(QString sslInfoTitle READ sslInfoTitle NOTIFY checkSslPolicy)
    Q_PROPERTY(QString sslInfoMessage READ sslInfoMessage NOTIFY checkSslPolicy)
    Q_PROPERTY(int numberRefreshInterval READ numberRefreshInterval WRITE setNumberRefreshInterval NOTIFY numberRefreshIntervalChanged)
    Q_ENUMS(Imap::ImapAccess::ConnectionMethod)

public:
    /**
     * @param settings account configuration
     * @param pluginManager password and other plugins
     * @param accountName name used for the cache folder and credential storage
     * @param appSettings application-wide settings read for options shared by all accounts;
     *        defaults to \p settings when null
     */
    ImapAccess(QObject *parent, QSettings *settings, Plugins::PluginManager *pluginManager, const QString &accountName,
               QSettings *appSettings = nullptr);

    bool isConfigured() const;
    /** The protocol of the account; POP3 and JMAP accounts read their mail from @ref localStore() */
    AccountProtocol protocol() const;
    /**
     * The mail kept on this computer for a POP3 or JMAP account, opened when first asked for; nullptr for IMAP
     * accounts or when it cannot be opened
     */
    std::shared_ptr<LocalMail::Store> localStore();
    /** The folder that holds the mail kept on this computer for the account @arg accountId */
    static QString localStoreFolder(const QString &accountId);
    QAbstractItemModel *imapModel() const;
    QAbstractItemModel *mailboxModel() const;
    QAbstractItemModel *msgListModel() const;
    QAbstractItemModel *visibleTasksModel() const;
    QObject *oneMessageModel() const;
    QObject *networkWatcher() const;
    QAbstractItemModel *threadingMsgListModel() const;
    QObject *msgQNAM() const;
    UiUtils::PasswordWatcher *passwordWatcher() const;
    /** @short The local search index of the account, or nullptr when it is not enabled */
    Imap::Mailbox::SearchIndexer *searchIndexer() const;
    /** @short Loads the headers of the open folder in the background, or nullptr for a local account */
    Imap::Mailbox::HeaderBackfill *headerBackfill() const;
    /** @short Pause or resume the local search index, and remember the choice for the account */
    void setSearchIndexPaused(bool paused);
    /** @short Keep @arg mailboxes out of the local search index, and remember the choice for the account */
    void setSearchIndexExcluded(const QStringList &mailboxes);
    /** @short Delete the local search index and turn it off for the account; @arg problem says what failed */
    bool deleteSearchIndex(QString *problem = nullptr);

    QString server() const;
    void setServer(const QString &server);
    int port() const;
    void setPort(const int port);
    QString username() const;
    void setUsername(const QString &username);
    QString password() const;
    void setPassword(const QString &password);
    QString sslMode() const;
    void setSslMode(const QString &sslMode);
    int numberRefreshInterval() const;
    void setNumberRefreshInterval(const int interval);
    /** @short Whether the next doConnect() reports the application's versions in its IMAP ID */
    void setRevealVersions(bool reveal);

    QString accountName() const;

    /** Return the account identifier used for credential storage. */
    QString credentialAccountId() const;

    QString accountIconName() const;
    void setAccountIconName(const QString &iconName);

    Common::ConnectionMethod connectionMethod() const;
    void setConnectionMethod(const Common::ConnectionMethod mode);

    Imap::Mailbox::NetworkPolicy preferredNetworkPolicy() const;

    Q_INVOKABLE void doConnect();

    QString sslInfoTitle() const;
    QString sslInfoMessage() const;
    UiUtils::Formatting::IconType sslInfoIcon() const;

    Q_INVOKABLE void openMessage(const QString &mailbox, const uint uid);
    Q_INVOKABLE void setSslPolicy(bool accept);
    Q_INVOKABLE void forgetSslCertificate();

    Q_INVOKABLE void nukeCache();

    /** @short The directory of this account's offline cache */
    QString cacheDirectory() const;

    Q_INVOKABLE QString mailboxListShortMailboxName() const;
    Q_INVOKABLE QString mailboxListMailboxName() const;

    Q_INVOKABLE QModelIndex deproxifiedIndex(const QModelIndex index);
    Q_INVOKABLE void markMessageDeleted(const QModelIndex &message, bool marked);
signals:
    void serverChanged();
    void portChanged();
    void usernameChanged();
    void connMethodChanged();
    void modelsChanged();
    void checkSslPolicy();
    void cacheError(const QString &message);
    void numberRefreshIntervalChanged();

public slots:
    void alertReceived(const QString &message);
    void imapError(const QString &message);
    void networkError(const QString &message);
    void onCacheError(const QString &message);
    void slotLogged(uint parserId, const Common::LogMessage &message);
    void slotSslErrors(const QList<QSslCertificate> &sslCertificateChain, const QList<QSslError> &sslErrors);
    void reloadConfiguration();

private slots:
    void onRequireStartTlsInFuture();
    void desiredNetworkPolicyChanged(const Imap::Mailbox::NetworkPolicy policy);

private:
    /** @short Remove the search index from the cache file while no cache uses it */
    bool dropSearchIndexFile(QString *problem);

    QSettings *m_settings;
    QSettings *m_appSettings;
    bool m_revealVersions = true;
    Imap::Mailbox::Model *m_imapModel;
    Imap::Mailbox::SearchIndexer *m_searchIndexer = nullptr;
    QPointer<Imap::Mailbox::HeaderBackfill> m_headerBackfill;
    Imap::Mailbox::MailboxModel *m_mailboxModel;
    Imap::Mailbox::SubtreeModelOfMailboxModel *m_mailboxSubtreeModel;
    Imap::Mailbox::MsgListModel *m_msgListModel;
    Imap::Mailbox::ThreadingMsgListModel *m_threadingMsgListModel;
    Imap::Mailbox::VisibleTasksModel *m_visibleTasksModel;
    Imap::Mailbox::OneMessageModel *m_oneMessageModel;
    Imap::Mailbox::NetworkWatcher *m_netWatcher;
    QNetworkAccessManager *m_msgQNAM;
    Plugins::PluginManager *m_pluginManager;
    UiUtils::PasswordWatcher *m_passwordWatcher;

    QString m_server;
    int m_port;
    QString m_username;
    QString m_password;
    Common::ConnectionMethod m_connectionMethod;

    QList<QSslCertificate> m_sslChain;
    QList<QSslError> m_sslErrors;
    QString m_sslInfoTitle;
    QString m_sslInfoMessage;
    UiUtils::Formatting::IconType m_sslInfoIcon;

    QString m_accountName;
    QString m_cacheDir;
    AccountProtocol m_protocol = AccountProtocol::Imap;
    std::shared_ptr<LocalMail::Store> m_localStore;
};

}

#endif // IMPRESARIO_IMAPACCESS_H
