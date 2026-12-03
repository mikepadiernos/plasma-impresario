/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QDialog>
#include <QHash>
#include <QPair>

#include "UiUtils/NewMail.h"

class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QSpinBox;
class QToolButton;

namespace Gui {

/** @short How new mail is announced: per account, per folder, and while the window is in use

Each account is announced one message at a time in a single notification which is updated as mail arrives, in a
summary at most every few minutes, or not at all. Its INBOX is announced unless turned off; other folders are checked
in a list of the account's folders. Whether senders and subjects are shown is chosen for every account, and each
account may choose otherwise. A preview shows what a notification of the selected folder reveals. The dialog edits a
copy of the settings; the window saves them when it is accepted.
*/
class NotificationsDialog : public QDialog
{
    Q_OBJECT
public:
    using Accounts = QList<QPair<QString, QString>>;

    NotificationsDialog(const Accounts &accounts, const UiUtils::NewMail::Settings &settings,
                        QWidget *parent = nullptr);

    /** The settings as edited so far */
    UiUtils::NewMail::Settings settings() const;
    /** Show the settings of @arg accountId */
    void selectAccount(const QString &accountId);
    /** @short The folders of @arg accountId which can be checked

    Without them, as for an account which has not connected yet, the folders announced so far are listed and others
    can be added by name.
    */
    void setFolders(const QString &accountId, const QStringList &folders);
    /** @short Accounts whose mail is kept in a local store, as for POP3 and JMAP, where new mail is not watched

    Their choices are shown but cannot be changed, with a note saying why, and are kept as they are.
    */
    void setLocalStoreAccounts(const QStringList &accountIds);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void storeAccount() const;
    void loadAccount();
    void updateEnabled();
    void updateInheritedContent();
    void updatePreview();
    void addTypedFolder();
    void addFolderItem(const QString &folder, bool checked, const QString &toolTip = QString());
    bool isLocalStore() const;

    Accounts m_accounts;
    mutable UiUtils::NewMail::Settings m_settings;
    QHash<QString, QStringList> m_knownFolders;
    QStringList m_localStoreAccounts;
    QString m_shownAccount;
    QFormLayout *m_accountForm;
    QComboBox *m_account;
    QComboBox *m_mode;
    QComboBox *m_content;
    QCheckBox *m_inbox;
    QListWidget *m_folders;
    QWidget *m_addFolderRow;
    QLineEdit *m_addFolder;
    QToolButton *m_addFolderButton;
    QLabel *m_foldersNote;
    QLabel *m_localStoreNote;
    QLabel *m_preview;
    QSpinBox *m_summaryMinutes;
    QCheckBox *m_quietWhileActive;
    QCheckBox *m_showContent;
};

}
