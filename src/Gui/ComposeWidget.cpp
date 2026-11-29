/* Copyright (C) 2006 - 2014 Jan Kundrát <jkt@flaska.net>
   Copyright (C) 2012 Peter Amidon <peter@picnicpark.org>
   Copyright (C) 2013 - 2014 Pali Rohár <pali.rohar@gmail.com>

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
#include <KLocalizedString>
#include <QAbstractProxyModel>
#include <QActionGroup>
#include <QBuffer>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPropertyAnimation>
#include <QRegularExpression>
#include <QSettings>
#include <QScreen>
#include <QSet>
#include <QSignalBlocker>
#include <QSslKey>
#include <QTimer>
#include <QToolButton>
#include <QUrlQuery>

#include "configure.cmake.h"
#include "ui_ComposeWidget.h"
#include "Composer/AccountIdentities.h"
#include "Composer/AttachmentRequests.h"
#include "Composer/ExistingMessageComposer.h"
#include "Composer/MessageComposer.h"
#include "Composer/ReplaceSignature.h"
#include "Composer/Mailto.h"
#include "Composer/SenderIdentitiesModel.h"
#include "Composer/Submission.h"
#include "Common/InvokeMethod.h"
#include "Common/Paths.h"
#include "Common/PrivateFiles.h"
#include "Common/SettingsNames.h"
#include "Common/TrustedCertificates.h"
#include "Gui/AppearanceManager.h"
#include "Gui/CompleteMessageWidget.h"
#include "Gui/ComposeWidget.h"
#include "Gui/FileChooser.h"
#include "Gui/FromAddressProxyModel.h"
#include "Gui/HeaderInputGuard.h"
#include "Gui/InlineNotificationBar.h"
#include "Gui/LineEdit.h"
#include "Gui/MessageView.h"
#include "Gui/NextcloudBrowserDialog.h"
#include "Gui/NextcloudHub.h"
#include "Gui/NextcloudTransfers.h"
#include "Nextcloud/Shares.h"
#include "Gui/OverlayWidget.h"
#include "Gui/PasswordDialog.h"
#include "Gui/RemoteAttachmentFetcher.h"
#include "Gui/ProgressPopUp.h"
#include "Gui/StateColors.h"
#include "Gui/Util.h"
#include "Gui/Window.h"
#include "Imap/Model/ImapAccess.h"
#include "Imap/Model/ItemRoles.h"
#include "Composer/Outbox.h"
#include "Imap/Model/Model.h"
#include "Imap/Parser/MailAddress.h"
#include "MSA/AbstractMSA.h"
#include "Plugins/AddressbookPlugin.h"
#include "Plugins/PluginManager.h"
#include "ShortcutHandler/ShortcutHandler.h"
#include "UiUtils/Formatting.h"
#include "JmapSyncer.h"
#include "UiUtils/IconLoader.h"
#include "UiUtils/ServerDiscovery.h"

namespace
{
enum { OFFSET_OF_FIRST_ADDRESSEE = 1, MIN_MAX_VISIBLE_RECIPIENTS = 4 };

static constexpr QLatin1StringView impresario_opacityAnimation("impresario_opacityAnimation");
}

namespace Gui
{

/** @short Keep track of whether the document has been updated since the last save */
class ComposerSaveState
{
public:
    explicit ComposerSaveState(ComposeWidget* w)
        : composer(w)
        , messageUpdated(false)
        , messageEverEdited(false)
    {
    }

    void setMessageUpdated(bool updated)
    {
        if (updated == messageUpdated)
            return;
        messageUpdated = updated;
        updateText();

    }

    void setMessageEverEdited(bool everEdited)
    {
        if (everEdited == messageEverEdited)
            return;
        messageEverEdited = everEdited;
        updateText();
    }

    bool everEdited() {return messageEverEdited;}
    bool updated() {return messageUpdated;}
private:
    ComposeWidget* composer;
    /** @short Has it been updated since the last time we auto-saved it? */
    bool messageUpdated;
    /** @short Was this message ever editted by human?

    We have to track both of these. Simply changing the sender (and hence the signature) without any text being written
    shall not trigger automatic saving, but on the other hand changing the sender after something was already written
    is an important change.
    */
    bool messageEverEdited;
    void updateText()
    {
        composer->cancelButton->setText((messageUpdated || messageEverEdited) ? QWidget::tr("Cancel...") : QWidget::tr("Cancel"));
    }
};

/** @short Ignore dirtying events while we're preparing the widget's contents

Under the normal course of operation, there's plenty of events (user typing some text, etc) which lead to the composer widget
"remembering" that the human being has made some changes, and that these changes are probably worth a prompt for saving them
upon a close.

This guard object makes sure (via RAII) that these dirtifying events are ignored during its lifetime.
*/
class InhibitComposerDirtying
{
public:
    explicit InhibitComposerDirtying(ComposeWidget *w): w(w), wasEverEdited(w->m_saveState->everEdited()), wasEverUpdated(w->m_saveState->updated()) {}
    ~InhibitComposerDirtying()
    {
        w->m_saveState->setMessageEverEdited(wasEverEdited);
        w->m_saveState->setMessageUpdated(wasEverUpdated);
    }
private:
    ComposeWidget *w;
    bool wasEverEdited, wasEverUpdated;
};

ComposeWidget::ComposeWidget(MainWindow *mainWindow, std::shared_ptr<Composer::AbstractComposer> messageComposer, MSA::MSAFactory *msaFactory)
    : QWidget(nullptr, Qt::Window)
    , ui(new Ui::ComposeWidget)
    , m_maxVisibleRecipients(MIN_MAX_VISIBLE_RECIPIENTS)
    , m_sentMail(false)
    , m_explicitDraft(false)
    , m_appendUidReceived(false)
    , m_appendUidValidity(0)
    , m_appendUid(0)
    , m_genUrlAuthReceived(false)
    , m_mainWindow(mainWindow)
    , m_settings(mainWindow->settings())
    , m_accountId(mainWindow->composerAccountId())
    , m_accountSettings(mainWindow->accountSettings())
    , m_imapAccess(mainWindow->imapAccess())
    , m_senderIdentities(mainWindow->senderIdentitiesModel())
    , m_msaFactory(msaFactory)
    , m_sourceModel(mainWindow->imapModel())
    , m_account(nullptr)
    , m_accountWarning(nullptr)
    , m_handoffNotice(nullptr)
    , m_composer(messageComposer)
    , m_submission(nullptr)
    , m_completionPopup(nullptr)
    , m_completionReceiver(nullptr)
{
    setAttribute(Qt::WA_DeleteOnClose, true);

    QIcon winIcon;
    winIcon.addFile(QStringLiteral(":/icons/trojita-edit-big.svg"), QSize(128, 128));
    winIcon.addFile(QStringLiteral(":/icons/trojita-edit-small.svg"), QSize(22, 22));
    setWindowIcon(winIcon);

    Q_ASSERT(m_mainWindow);
    m_mainWindow->registerComposeWindow(this);
    createSubmission(m_mainWindow->imapModel(), m_mainWindow->imapAccess()->credentialAccountId());
    ui->setupUi(this);

    // The account to send from shares the From row with its identities
    m_account = new QComboBox(ui->envelopeWidget);
    m_account->setObjectName(QStringLiteral("composerAccount"));
    m_account->setAccessibleName(i18nc("@label:listbox", "Send from account"));
    m_account->setToolTip(i18nc("@info:tooltip", "The account which sends this message and files it in its Sent folder"));
    m_account->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    {
        const QFormLayout::TakeRowResult from = ui->envelopeLayout->takeRow(0);
        auto *fromRow = new QHBoxLayout;
        fromRow->setContentsMargins(0, 0, 0, 0);
        fromRow->addWidget(m_account);
        fromRow->addWidget(ui->sender, 1);
        ui->envelopeLayout->insertRow(0, from.labelItem->widget(), fromRow);
        delete from.labelItem;
        delete from.fieldItem;
    }
    setTabOrder(ui->sender->previousInFocusChain(), m_account);
    setTabOrder(m_account, ui->sender);
    connect(m_account, &QComboBox::activated, this, [this](int index) {
        setAccount(m_account->itemData(index).toString());
    });

    m_accountWarning = new QLabel(this);
    m_accountWarning->setObjectName(QStringLiteral("composerAccountWarning"));
    m_accountWarning->setWordWrap(true);
    m_accountWarning->setTextFormat(Qt::PlainText);
    m_accountWarning->setStyleSheet(Gui::Util::cssWarningBorder());
    m_accountWarning->hide();
    ui->verticalLayout_2->insertWidget(0, m_accountWarning);

    m_handoffNotice = new InlineNotificationBar(this);
    m_handoffNotice->setObjectName(QStringLiteral("composerHandoffNotice"));
    // Stays until dismissed, so that the requested files are checked before sending
    m_handoffNotice->setAutoHideTimeout(0);
    ui->verticalLayout_2->insertWidget(0, m_handoffNotice);

    m_fetchNotice = new InlineNotificationBar(this);
    m_fetchNotice->setObjectName(QStringLiteral("composerFetchNotice"));
    // Names what was fetched and what failed, which is checked before sending
    m_fetchNotice->setAutoHideTimeout(0);
    ui->verticalLayout_2->insertWidget(1, m_fetchNotice);

    m_headerNotice = new InlineNotificationBar(this);
    m_headerNotice->setObjectName(QStringLiteral("composerHeaderNotice"));
    ui->verticalLayout_2->insertWidget(2, m_headerNotice);
    m_headerGuard = new HeaderInputGuard(this);
    connect(m_headerGuard, &HeaderInputGuard::cleaned, m_headerNotice,
            [this](QLineEdit *, const QString &notice) { m_headerNotice->showInfo(notice); });

    if (interactiveComposer()) {
        interactiveComposer()->setReportImpresarioVersions(m_settings->value(Common::SettingsNames::interopRevealVersions, true).toBool());
        ui->attachmentsView->setComposer(interactiveComposer());
        m_remoteFetcher = new RemoteAttachmentFetcher(interactiveComposer().get(), m_fetchNotice, this);
    }

    sendButton = ui->buttonBox->addButton(tr("Send"), QDialogButtonBox::AcceptRole);
    sendButton->setIcon(UiUtils::loadIcon(QStringLiteral("mail-send")));
    connect(sendButton, &QAbstractButton::clicked, this, &ComposeWidget::send);
    cancelButton = ui->buttonBox->addButton(QDialogButtonBox::Cancel);
    cancelButton->setIcon(UiUtils::loadIcon(QStringLiteral("dialog-cancel")));
    connect(cancelButton, &QAbstractButton::clicked, this, &QWidget::close);
    connect(ui->attachButton, &QAbstractButton::clicked, this, &ComposeWidget::slotAskForFileAttachment);
    if (interactiveComposer()) {
        m_nextcloudButton = new QPushButton(UiUtils::SymbolicIcon::fromTheme(QStringLiteral("folder-cloud")),
                                            i18nc("@action:button", "From &Nextcloud…"), this);
        m_nextcloudButton->setObjectName(QStringLiteral("composerFromNextcloud"));
        m_nextcloudButton->setToolTip(i18nc("@info:tooltip", "Attach files from Nextcloud, or insert links to files "
                                                             "already shared there"));
        ui->verticalLayout->insertWidget(1, m_nextcloudButton);
        connect(m_nextcloudButton, &QAbstractButton::clicked, this, &ComposeWidget::attachFromNextcloud);
        connect(interactiveComposer().get(), &Composer::MessageComposer::remoteFileAttachmentRemoved, this,
                [this](const QString &copy) { m_nextcloudCopies.remove(copy); });
    }

    m_saveState = std::unique_ptr<ComposerSaveState>(new ComposerSaveState(this));

    m_completionPopup = new QMenu(this);
    m_completionPopup->installEventFilter(this);
    connect(m_completionPopup, &QMenu::triggered, this, &ComposeWidget::completeRecipient);

    // TODO: make this configurable?
    m_completionCount = 8;

    m_recipientListUpdateTimer = new QTimer(this);
    m_recipientListUpdateTimer->setSingleShot(true);
    m_recipientListUpdateTimer->setInterval(250);
    connect(m_recipientListUpdateTimer, &QTimer::timeout, this, &ComposeWidget::updateRecipientList);

    connect(ui->verticalSplitter, &QSplitter::splitterMoved, this, &ComposeWidget::calculateMaxVisibleRecipients);
    calculateMaxVisibleRecipients();

    connect(ui->recipientSlider, &QAbstractSlider::valueChanged, this, &ComposeWidget::scrollRecipients);
    connect(qApp, &QApplication::focusChanged, this, &ComposeWidget::handleFocusChange);
    ui->recipientSlider->setMinimum(0);
    ui->recipientSlider->setMaximum(0);
    ui->recipientSlider->setVisible(false);
    ui->envelopeWidget->installEventFilter(this);

    m_markButton = new QToolButton(ui->buttonBox);
    m_markButton->setPopupMode(QToolButton::MenuButtonPopup);
    m_markButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_markAsReply = new QActionGroup(m_markButton);
    m_markAsReply->setExclusive(true);
    auto *asReplyMenu = new QMenu(m_markButton);
    m_markButton->setMenu(asReplyMenu);
    m_actionStandalone = asReplyMenu->addAction(UiUtils::loadIcon(QStringLiteral("format-justify-fill")), tr("New Thread"));
    m_actionStandalone->setActionGroup(m_markAsReply);
    m_actionStandalone->setCheckable(true);
    m_actionStandalone->setToolTip(tr("This mail will be sent as a standalone message.<hr/>Change to preserve the reply hierarchy."));
    m_actionInReplyTo = asReplyMenu->addAction(UiUtils::loadIcon(QStringLiteral("format-justify-right")), tr("Threaded"));
    m_actionInReplyTo->setActionGroup(m_markAsReply);
    m_actionInReplyTo->setCheckable(true);

    // This is a "quick shortcut action". It shows the UI bits of the current option, but when the user clicks it,
    // the *other* action is triggered.
    m_actionToggleMarking = new QAction(m_markButton);
    connect(m_actionToggleMarking, &QAction::triggered, this, &ComposeWidget::toggleReplyMarking);
    m_markButton->setDefaultAction(m_actionToggleMarking);

    // Unfortunately, there's no signal for toggled(QAction*), so we'll have to call QAction::trigger() to have this working
    connect(m_markAsReply, &QActionGroup::triggered, this, &ComposeWidget::updateReplyMarkingAction);
    m_actionStandalone->trigger();

    m_replyModeButton = new QToolButton(ui->buttonBox);
    m_replyModeButton->setPopupMode(QToolButton::InstantPopup);
    m_replyModeButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QMenu *replyModeMenu = new QMenu(m_replyModeButton);
    m_replyModeButton->setMenu(replyModeMenu);

    m_replyModeActions = new QActionGroup(m_replyModeButton);
    m_replyModeActions->setExclusive(true);

    m_actionHandPickedRecipients = new QAction(UiUtils::loadIcon(QStringLiteral("document-edit")) ,QStringLiteral("Hand Picked Recipients"), this);
    replyModeMenu->addAction(m_actionHandPickedRecipients);
    m_actionHandPickedRecipients->setActionGroup(m_replyModeActions);
    m_actionHandPickedRecipients->setCheckable(true);

    replyModeMenu->addSeparator();

    QAction *placeHolderAction = ShortcutHandler::instance()->action(QStringLiteral("action_reply_private"));
    m_actionReplyModePrivate = replyModeMenu->addAction(placeHolderAction->icon(), placeHolderAction->text());
    m_actionReplyModePrivate->setActionGroup(m_replyModeActions);
    m_actionReplyModePrivate->setCheckable(true);

    placeHolderAction = ShortcutHandler::instance()->action(QStringLiteral("action_reply_all_but_me"));
    m_actionReplyModeAllButMe = replyModeMenu->addAction(placeHolderAction->icon(), placeHolderAction->text());
    m_actionReplyModeAllButMe->setActionGroup(m_replyModeActions);
    m_actionReplyModeAllButMe->setCheckable(true);

    placeHolderAction = ShortcutHandler::instance()->action(QStringLiteral("action_reply_all"));
    m_actionReplyModeAll = replyModeMenu->addAction(placeHolderAction->icon(), placeHolderAction->text());
    m_actionReplyModeAll->setActionGroup(m_replyModeActions);
    m_actionReplyModeAll->setCheckable(true);

    placeHolderAction = ShortcutHandler::instance()->action(QStringLiteral("action_reply_list"));
    m_actionReplyModeList = replyModeMenu->addAction(placeHolderAction->icon(), placeHolderAction->text());
    m_actionReplyModeList->setActionGroup(m_replyModeActions);
    m_actionReplyModeList->setCheckable(true);

    connect(m_replyModeActions, &QActionGroup::triggered, this, &ComposeWidget::updateReplyMode);

    // We want to have the button aligned to the left; the only "portable" way of this is the ResetRole
    // (thanks to TL for mentioning this, and for the Qt's doc for providing pretty pictures on different platforms)
    ui->buttonBox->addButton(m_markButton, QDialogButtonBox::ResetRole);
    // Using ResetRole for reasons same as with m_markButton. We want this button to be second from the left.
    ui->buttonBox->addButton(m_replyModeButton, QDialogButtonBox::ResetRole);

    m_markButton->hide();
    m_replyModeButton->hide();

    if (auto spellchecker = m_mainWindow->pluginManager()->spellchecker()) {
        spellchecker->actOnEditor(ui->mailText);
    }

    ui->mailText->setAccessibleName(i18nc("@label accessible name", "Message text"));
    ui->attachmentsView->setAccessibleName(i18nc("@label accessible name", "Attachments"));
    connect(ui->mailText, &ComposerTextEdit::urlsAdded, this, &ComposeWidget::slotAttachFiles);
    connect(ui->mailText, &ComposerTextEdit::sendRequest, this, &ComposeWidget::send);
    connect(ui->mailText, &QTextEdit::textChanged, this, &ComposeWidget::setMessageUpdated);
    m_headerGuard->watch(ui->subject, i18nc("@label the field name in a notice", "Subject"));
    connect(ui->subject, &QLineEdit::textChanged, this, &ComposeWidget::updateWindowTitle);
    connect(ui->subject, &QLineEdit::textChanged, this, &ComposeWidget::setMessageUpdated);
    connect(ui->subject, &QLineEdit::returnPressed, this, [this]() { ui->mailText->setFocus(); });
    updateWindowTitle();

    FromAddressProxyModel *proxy = new FromAddressProxyModel(this);
    proxy->setSourceModel(m_senderIdentities);
    ui->sender->setModel(proxy);

    connect(ui->sender, static_cast<void (QComboBox::*)(const int)>(&QComboBox::currentIndexChanged), this, &ComposeWidget::slotUpdateSignature);
    connect(ui->sender, &QComboBox::editTextChanged, this, &ComposeWidget::setMessageUpdated);
    m_headerGuard->watch(ui->sender->lineEdit(), i18nc("@label the field name in a notice", "From"));
    connect(ui->sender->lineEdit(), &QLineEdit::textChanged, this, &ComposeWidget::slotCheckAddressOfSender);
    connect(ui->sender, &QComboBox::editTextChanged, this, &ComposeWidget::updateAccountWarning);
    populateAccounts();
    connect(m_mainWindow, &MainWindow::accountsChanged, this, [this]() {
        populateAccounts();
        updateAccountWarning();
    });

    QTimer *autoSaveTimer = new QTimer(this);
    connect(autoSaveTimer, &QTimer::timeout, this, &ComposeWidget::autoSaveDraft);
    autoSaveTimer->start(30*1000);

    // these are for the automatically saved drafts, i.e. no i18n for the dir name
    m_autoSavePath = QString(Common::writablePath(Common::LOCATION_CACHE) + QLatin1String("Drafts/"));
    Common::PrivateFiles::makeFolder(m_autoSavePath);

    m_autoSavePath += QString::number(QDateTime::currentMSecsSinceEpoch()) + QLatin1String(".draft");

    // Add a blank recipient row to start with
    addRecipient(m_recipients.count(), interactiveComposer() ? Composer::ADDRESS_TO : Composer::ADDRESS_RESENT_TO, QString());
    ui->envelopeLayout->itemAt(OFFSET_OF_FIRST_ADDRESSEE, QFormLayout::FieldRole)->widget()->setFocus();

    slotUpdateSignature();
    updateAccountWarning();

    // default size
    int sz = ui->mailText->idealWidth();
    ui->mailText->setMinimumSize(sz, 1000*sz/1618); // golden mean editor
    adjustSize();
    ui->mailText->setMinimumSize(0, 0);
    resize(size().boundedTo(QGuiApplication::primaryScreen()->availableGeometry().size()));
}

ComposeWidget::~ComposeWidget()
{
    // The child widgets are destroyed after this destructor; a focused one moves the application focus then
    disconnect(qApp, &QApplication::focusChanged, this, &ComposeWidget::handleFocusChange);
    delete ui;
}

void ComposeWidget::createSubmission(Imap::Mailbox::Model *model, const QString &credentialAccountId)
{
    if (m_submission) {
        m_submission->disconnect(this);
        m_submission->deleteLater();
    }
    m_submission = new Composer::Submission(this, m_composer, model, m_msaFactory.get(), credentialAccountId);
    // Replies, forwards and attachments refer to messages of the account the composer opened for
    m_submission->setForeignSource(model != m_sourceModel);
    connect(m_submission, &Composer::Submission::succeeded, this, &ComposeWidget::sent);
    connect(m_submission, &Composer::Submission::failed, this, &ComposeWidget::submissionFailed);
    connect(m_submission, &Composer::Submission::failed, this, [this](const QString& message) {
        emit logged(Common::LogKind::LOG_SUBMISSION, QStringLiteral("ComposeWidget"), message);
    });
    connect(m_submission, &Composer::Submission::logged, this, &ComposeWidget::logged);
    connect(m_submission, &Composer::Submission::passwordRequested, this, &ComposeWidget::passwordRequested, Qt::QueuedConnection);
    connect(m_submission, &Composer::Submission::certificateCheckRequested, this,
            &ComposeWidget::certificateCheckRequested, Qt::QueuedConnection);
}

void ComposeWidget::populateAccounts()
{
    const QSignalBlocker blocker(m_account);
    m_account->clear();
    const QStringList accounts = m_mainWindow->accountIds();
    for (const QString &accountId : accounts)
        m_account->addItem(m_mainWindow->accountName(accountId), accountId);
    m_account->setCurrentIndex(m_account->findData(m_accountId));
    // With one account, there is nothing to choose, unless the composer's own account was removed
    m_account->setVisible(accounts.size() > 1 || m_account->currentIndex() == -1);
}

QString ComposeWidget::accountId() const
{
    return m_accountId;
}

bool ComposeWidget::setAccount(const QString &accountId)
{
    if (accountId == m_accountId && m_accountSettings && m_imapAccess)
        return true;
    QSettings *settings = nullptr;
    Imap::ImapAccess *access = nullptr;
    Composer::SenderIdentitiesModel *identities = nullptr;
    Imap::Mailbox::Model *model = nullptr;
    MSA::MSAFactory *factory = nullptr;
    const bool available = m_mainWindow->withAccount(accountId, [&]() {
        settings = m_mainWindow->accountSettings();
        access = m_mainWindow->imapAccess();
        identities = m_mainWindow->senderIdentitiesModel();
        model = m_mainWindow->imapModel();
        factory = m_mainWindow->msaFactory();
    });
    if (!available) {
        const QSignalBlocker blocker(m_account);
        m_account->setCurrentIndex(m_account->findData(m_accountId));
        return false;
    }

    const QString previousSender = ui->sender->currentText();
    m_accountId = accountId;
    m_accountSettings = settings;
    m_imapAccess = access;
    m_senderIdentities = identities;
    m_msaFactory.reset(factory);
    m_accountProblem.clear();
    createSubmission(model, access->credentialAccountId());
    {
        const QSignalBlocker blocker(m_account);
        m_account->setCurrentIndex(m_account->findData(accountId));
    }

    // Offer the identities of the new account: the one a reply calls for, the same one, or its first one
    qobject_cast<QAbstractProxyModel *>(ui->sender->model())->setSourceModel(identities);
    int row = -1;
    if (!m_replyingToMessage.isValid() || !Composer::Util::chooseSenderIdentityForReply(identities, m_replyingToMessage, row))
        row = ui->sender->findText(previousSender);
    if (row == -1 && identities->rowCount() > 0)
        row = 0;
    if (row >= 0)
        ui->sender->setCurrentIndex(row);
    else
        ui->sender->setEditText(previousSender);
    slotUpdateSignature();
    updateAccountWarning();
    setMessageUpdated();
    return true;
}

QString ComposeWidget::noOutgoingServerText() const
{
    return i18nc("@info", "%1 has no outgoing mail server set up, so it cannot send this message. "
                 "Set one up in the account's settings, or choose another account.", m_mainWindow->accountName(m_accountId));
}

QString ComposeWidget::removedAccountText() const
{
    return i18nc("@info", "The account this message was written from has been removed, so it cannot be sent. "
                 "Choose another account to send it from.");
}

/** @short Why the chosen sender does not suit the sending account, or an empty string */
QString ComposeWidget::senderProblem() const
{
    Imap::Message::MailAddress sender;
    if (!m_senderIdentities || !Imap::Message::MailAddress::fromPrettyString(sender, ui->sender->currentText()))
        return QString();
    const QString address = sender.mailbox + QLatin1Char('@') + sender.host;
    auto hasAddress = [&address](const Composer::SenderIdentitiesModel *identities) {
        for (int row = 0; row < identities->rowCount(); ++row) {
            if (identities->index(row, Composer::SenderIdentitiesModel::COLUMN_EMAIL).data().toString()
                    .compare(address, Qt::CaseInsensitive) == 0)
                return true;
        }
        return false;
    };
    if (hasAddress(m_senderIdentities))
        return QString();
    const QString name = m_mainWindow->accountName(m_accountId);
    const QStringList accounts = m_mainWindow->accountIds();
    for (const QString &other : accounts) {
        if (other == m_accountId)
            continue;
        bool belongs = false;
        m_mainWindow->withAccount(other, [&]() { belongs = hasAddress(m_mainWindow->senderIdentitiesModel()); });
        if (belongs) {
            return i18nc("@info", "%1 is an identity of %2, but this message is sent from %3.",
                         address, m_mainWindow->accountName(other), name);
        }
    }
    if (!m_draftSender.isEmpty() && ui->sender->currentText() == m_draftSender && m_senderIdentities->rowCount() > 0)
        return i18nc("@info", "%1, which this draft was saved with, is no longer an identity of %2.", address, name);
    return QString();
}

void ComposeWidget::updateAccountWarning()
{
    if (!m_accountWarning)
        return;
    QStringList problems;
    if (!m_refusalProblem.isEmpty())
        problems << m_refusalProblem;
    if (!m_accountProblem.isEmpty())
        problems << m_accountProblem;
    if (!m_accountSettings || !m_imapAccess)
        problems << removedAccountText();
    else if (!m_msaFactory)
        problems << noOutgoingServerText();
    const QString sender = senderProblem();
    if (!sender.isEmpty())
        problems << sender;
    m_accountWarning->setText(problems.join(QLatin1Char('\n')));
    m_accountWarning->setVisible(!problems.isEmpty());
}

std::shared_ptr<Composer::MessageComposer> ComposeWidget::interactiveComposer()
{
    return std::dynamic_pointer_cast<Composer::MessageComposer>(m_composer);
}

/** @short Throw a warning at an attempt to create a Compose Widget while the MSA is not configured */
ComposeWidget *ComposeWidget::warnIfMsaNotConfigured(ComposeWidget *widget, MainWindow *mainWindow)
{
    if (!widget)
        QMessageBox::critical(mainWindow, tr("Error"), tr("Please set appropriate settings for outgoing messages."));
    return widget;
}

/** @short Find a nice position near the mid of the main window, try to not fully occlude another sibling */
void ComposeWidget::placeOnMainWindow()
{
    QRect area = m_mainWindow->geometry();
    QRect origin(0, 0, width(), height());
    origin.moveTo(area.x() + (area.width() - width()) / 2,
                  area.y() + (area.height() - height()) / 2);
    QRect target = origin;

    QWidgetList siblings;
    foreach(const QWidget *w, QApplication::topLevelWidgets()) {
        if (w == this)
            continue; // I'm not a sibling of myself
        if (!qobject_cast<const ComposeWidget*>(w))
            continue; // random other stuff
        siblings << const_cast<QWidget*>(w);
    }
    int dx = 20, dy = 20;
    int i = 0;
    // look for a position where the window would not fully cover another composer
    // (we don't want to mass open 10 composers stashing each other)
    // if such composer blocks our desired geometry, the new desired geometry is
    // tested at positions shifted by 20px circling around the original one.
    // if we're already more than 100px off the center (what implies the user
    // has > 20 composers open ...) we give up to not shift the window
    // too far away, maybe even off-screen.
    // Notice that it may still happen that some composers *together* stash a 3rd one
    while (i < siblings.count()) {
        if (target.contains(siblings.at(i)->geometry())) {
            target = origin.translated(dx, dy);
            if (dx < 0 && dy < 0) {
                dx = dy = -dx + 20;
                if (dx >= 120) // give up
                    break;
            } else if (dx < 0 || dy < 0) {
                dx = -dx;
                if (dy > 0)
                    dy = -dy;
            } else {
                dx = -dx;
            }
            i = 0;
        } else {
            ++i;
        }
    }
    setGeometry(target);
}

/** @short Create a blank composer window */
ComposeWidget *ComposeWidget::createBlank(MainWindow *mainWindow)
{
    MSA::MSAFactory *msaFactory = mainWindow->msaFactory();
    if (!msaFactory)
        return nullptr;

    auto composer = std::make_shared<Composer::MessageComposer>(mainWindow->imapModel());
    ComposeWidget *w = new ComposeWidget(mainWindow, composer, msaFactory);
    w->placeOnMainWindow();
    w->show();
    return w;
}

/** @short Load a draft in composer window */
ComposeWidget *ComposeWidget::createDraft(MainWindow *mainWindow, const QString &path)
{
    ComposeWidget *w = nullptr;
    auto create = [mainWindow, &w]() {
        MSA::MSAFactory *msaFactory = mainWindow->msaFactory();
        if (!msaFactory)
            return;
        auto composer = std::make_shared<Composer::MessageComposer>(mainWindow->imapModel());
        w = new ComposeWidget(mainWindow, composer, msaFactory);
    };
    // A draft goes on with the account it was written from; loadDraft() reports when that one is gone
    // or cannot send, so the draft still opens from the active account then
    const QString accountId = draftAccountId(path);
    if (!accountId.isEmpty())
        mainWindow->withAccount(accountId, create);
    if (!w)
        create();
    if (!w)
        return nullptr;
    w->loadDraft(path);
    w->placeOnMainWindow();
    w->show();
    return w;
}

/** @short Create a composer window with data from a URL */
ComposeWidget *ComposeWidget::createFromUrl(MainWindow *mainWindow, const QUrl &url, const UrlOrigin origin,
                                            const QStringList &files)
{
    MSA::MSAFactory *msaFactory = mainWindow->msaFactory();
    if (!msaFactory)
        return nullptr;

    auto composer = std::make_shared<Composer::MessageComposer>(mainWindow->imapModel());
    ComposeWidget *w = new ComposeWidget(mainWindow, composer, msaFactory);
    InhibitComposerDirtying inhibitor(w);
    QString subject;
    QString body;
    QList<QPair<Composer::RecipientKind,QString> > recipients;
    QList<QByteArray> inReplyTo;
    QList<QByteArray> references;
    const QUrlQuery q(url);

    if (!q.queryItemValue(QStringLiteral("X-Trojita-DisplayName")).isEmpty()) {
        // There should be only single email address created by Imap::Message::MailAddress::asUrl()
        Imap::Message::MailAddress addr;
        if (Imap::Message::MailAddress::fromUrl(addr, url, QStringLiteral("mailto")))
            recipients << qMakePair(Composer::ADDRESS_TO, addr.asPrettyString());
    } else {
        // This should be real RFC 6068 mailto:
        Composer::parseRFC6068Mailto(url, subject, body, recipients, inReplyTo, references);
    }

    // NOTE: we need inReplyTo and references parameters without angle brackets, so remove them
    for (int i = 0; i < inReplyTo.size(); ++i) {
        if (inReplyTo[i].startsWith('<') && inReplyTo[i].endsWith('>')) {
            inReplyTo[i] = inReplyTo[i].mid(1, inReplyTo[i].size()-2);
        }
    }
    for (int i = 0; i < references.size(); ++i) {
        if (references[i].startsWith('<') && references[i].endsWith('>')) {
            references[i] = references[i].mid(1, references[i].size()-2);
        }
    }

    w->setResponseData(recipients, subject, body, inReplyTo, references, QModelIndex());
    if (!inReplyTo.isEmpty() || !references.isEmpty()) {
      // We don't need to expose any UI here, but we want the in-reply-to and references information to be carried with this message
      w->m_actionInReplyTo->setChecked(true);
    }

    const QStringList requested = Composer::AttachmentRequests::fromMailto(url);
    if (origin == UrlOrigin::OtherApplication) {
        if (!requested.isEmpty() || !files.isEmpty())
            w->attachRequestedFiles(requested, files);
    } else if (!requested.isEmpty()) {
        // A link in a message could otherwise pick any file of the user's to send
        w->m_handoffNotice->showError(
            i18ncp("@info", "The link asked to attach a file, which links in messages may not do. Use Attach to add it yourself.",
                   "The link asked to attach %1 files, which links in messages may not do. Use Attach to add them yourself.",
                   requested.size()));
    }
    w->placeOnMainWindow();
    w->show();
    return w;
}

/** A requested file as it may be shown: URLs of other computers lose their user name, password and query */
static QString shownRequest(const QString &requested)
{
    const QUrl url(requested);
    if (url.isValid() && url.scheme().size() > 1 && !url.isLocalFile())
        return Composer::AttachmentRequests::displayUrl(url);
    return requested;
}

void ComposeWidget::attachRequestedFiles(const QStringList &fromUrl, const QStringList &fromCommandLine)
{
    using namespace Composer::AttachmentRequests;
    auto composer = interactiveComposer();
    if (!composer)
        return;
    InhibitComposerDirtying inhibitor(this);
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
            if (!composer->addRemoteFileAttachment(request.remote, &error).isEmpty()) {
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
            if (composer->addFileAttachment(request.path)) {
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

/** @short Create a composer window for a reply */
ComposeWidget *ComposeWidget::createReply(MainWindow *mainWindow, const Composer::ReplyMode &mode, const QModelIndex &replyingToMessage,
                                          const QList<QPair<Composer::RecipientKind, QString> > &recipients, const QString &subject,
                                          const QString &body, const QList<QByteArray> &inReplyTo, const QList<QByteArray> &references)
{
    MSA::MSAFactory *msaFactory = mainWindow->msaFactory();
    if (!msaFactory)
        return nullptr;

    auto composer = std::make_shared<Composer::MessageComposer>(mainWindow->imapModel());
    ComposeWidget *w = new ComposeWidget(mainWindow, composer, msaFactory);
    InhibitComposerDirtying inhibitor(w);
    w->setResponseData(recipients, subject, body, inReplyTo, references, replyingToMessage);
    bool ok = w->setReplyMode(mode);
    if (!ok) {
        QString err;
        switch (mode) {
        case Composer::REPLY_ALL:
        case Composer::REPLY_ALL_BUT_ME:
            // do nothing
            break;
        case Composer::REPLY_LIST:
            err = tr("It doesn't look like this is a message to the mailing list. Please fill in the recipients manually.");
            break;
        case Composer::REPLY_PRIVATE:
            err = tr("Plasma Impresario was unable to safely determine the real e-mail address of the author of the message. "
                         "You might want to use the \"Reply All\" function and trim the list of addresses manually.");
            break;
        }
        if (!err.isEmpty()) {
            Gui::Util::messageBoxWarning(w, tr("Cannot Determine Recipients"), err);
        }
    }
    w->placeOnMainWindow();
    w->show();
    return w;
}

/** @short Create a composer window for a mail-forward action */
ComposeWidget *ComposeWidget::createForward(MainWindow *mainWindow, const Composer::ForwardMode mode, const QModelIndex &forwardingMessage,
                                    const QString &subject, const QList<QByteArray> &inReplyTo, const QList<QByteArray> &references)
{
    MSA::MSAFactory *msaFactory = mainWindow->msaFactory();
    if (!msaFactory)
        return nullptr;

    auto composer = std::make_shared<Composer::MessageComposer>(mainWindow->imapModel());
    ComposeWidget *w = new ComposeWidget(mainWindow, composer, msaFactory);
    InhibitComposerDirtying inhibitor(w);
    w->setResponseData(QList<QPair<Composer::RecipientKind, QString>>(), subject, QString(), inReplyTo, references, QModelIndex());
    // We don't need to expose any UI here, but we want the in-reply-to and references information to be carried with this message
    w->m_actionInReplyTo->setChecked(true);

    // Prepare the message to be forwarded and add it to the attachments view
    w->interactiveComposer()->prepareForwarding(forwardingMessage, mode);

    w->placeOnMainWindow();
    w->show();
    return w;
}

ComposeWidget *ComposeWidget::createFromReadOnly(MainWindow *mainWindow, const QModelIndex &messageRoot,
                                                 const QList<QPair<Composer::RecipientKind, QString>>& recipients)
{
    MSA::MSAFactory *msaFactory = mainWindow->msaFactory();
    if (!msaFactory)
        return nullptr;

    auto composer = std::make_shared<Composer::ExistingMessageComposer>(messageRoot);
    ComposeWidget *w = new ComposeWidget(mainWindow, composer, msaFactory);

    for (int i = 0; i < recipients.size(); ++i) {
        w->addRecipient(i, recipients[i].first, recipients[i].second);
    }
    w->updateRecipientList();

    // Disable what needs to be nuked
    w->ui->fromLabel->setText(tr("Sender"));
    w->ui->subject->hide();
    w->ui->subjectLabel->hide();
    w->ui->attachmentBox->hide();
    w->ui->mailText->hide();
    auto subject = messageRoot.data(Imap::Mailbox::RoleMessageSubject).toString();
    w->setWindowTitle(tr("Resend Mail: %1").arg(subject.isEmpty() ? tr("(no subject)") : subject));

#ifdef IMPRESARIO_HAVE_WEBENGINE
    // Show the full content of that e-mail as the "main body" within this widget
    CompleteMessageWidget *messageWidget = new CompleteMessageWidget(w, mainWindow->settings(), mainWindow->pluginManager(), mainWindow->favoriteTagsModel());
    messageWidget->messageView->setMessage(messageRoot);
    messageWidget->messageView->setNetworkWatcher(qobject_cast<Imap::Mailbox::NetworkWatcher*>(mainWindow->imapAccess()->networkWatcher()));
    messageWidget->setFocusPolicy(Qt::StrongFocus);
    w->ui->verticalSplitter->insertWidget(1, messageWidget);
    w->ui->verticalSplitter->setStretchFactor(1, 100);
#endif

    QStringList warnings;
    if (subject.isEmpty()) {
        warnings << tr("Message has no subject");
    }
    if (messageRoot.data(Imap::Mailbox::RoleMessageMessageId).toByteArray().isEmpty()) {
        warnings << tr("The Message-ID header is missing");
    }
    if (!messageRoot.data(Imap::Mailbox::RoleMessageDate).toDateTime().isValid()) {
        warnings << tr("Message has no date");
    }
    if (messageRoot.data(Imap::Mailbox::RoleMessageFrom).toList().isEmpty()) {
        warnings << tr("Nothing in the From field");
    }
    if (messageRoot.data(Imap::Mailbox::RoleMessageTo).toList().isEmpty()) {
        warnings << tr("No recipients in the To field");
    }
    if (!warnings.isEmpty()) {
        auto lbl = new QLabel(tr("<b>This message appears to be malformed, please be careful before sending it.</b>")
                              + QStringLiteral("<ul><li>") + warnings.join(QStringLiteral("</li><li>")) + QStringLiteral("</li></ul>"),
                              w);
        lbl->setStyleSheet(Gui::Util::cssWarningBorder());
        w->ui->verticalSplitter->insertWidget(1, lbl);
    }

    w->placeOnMainWindow();
    w->show();
    return w;
}

void ComposeWidget::updateReplyMode()
{
    bool replyModeSet = false;
    if (m_actionReplyModePrivate->isChecked()) {
        replyModeSet = setReplyMode(Composer::REPLY_PRIVATE);
    } else if (m_actionReplyModeAllButMe->isChecked()) {
        replyModeSet = setReplyMode(Composer::REPLY_ALL_BUT_ME);
    } else if (m_actionReplyModeAll->isChecked()) {
        replyModeSet = setReplyMode(Composer::REPLY_ALL);
    } else if (m_actionReplyModeList->isChecked()) {
        replyModeSet = setReplyMode(Composer::REPLY_LIST);
    }

    if (!replyModeSet) {
        // This is for now by design going in one direction only, from enabled to disabled.
        // The index to the message cannot become valid again, and simply marking the buttons as disabled does the trick quite neatly.
        m_replyModeButton->setEnabled(m_actionHandPickedRecipients->isChecked());
        markReplyModeHandpicked();
    }
}

void ComposeWidget::markReplyModeHandpicked()
{
    m_actionHandPickedRecipients->setChecked(true);
    m_replyModeButton->setText(m_actionHandPickedRecipients->text());
    m_replyModeButton->setIcon(m_actionHandPickedRecipients->icon());
}

void ComposeWidget::passwordRequested(const QString &user, const QString &host)
{
    if (!m_accountSettings || !m_imapAccess) {
        m_submission->cancelPassword();
        return;
    }
    const bool jmap = JmapSyncer::sendsThroughJmap(*m_accountSettings);
    if (!jmap && m_accountSettings->value(Common::SettingsNames::smtpAuthReuseImapCredsKey, false).toBool()) {
        auto password = qobject_cast<const Imap::Mailbox::Model*>(m_imapAccess->imapModel())->imapPassword();
        if (password.isNull()) {
            // This can happen for example when we've always been offline since the last profile change,
            // and the IMAP password is therefore not already cached in the IMAP model.

            // FIXME: it would be nice to "just" call out to MainWindow::authenticationRequested() in that case,
            // but there's no async callback when the password is available. Just some food for thought when
            // that part gets refactored :), eventually...
            askPassword(user, host);
        } else {
            m_submission->setPassword(password);
        }
        return;
    }

    Plugins::PasswordPlugin *password = m_mainWindow->pluginManager()->password();
    if (!password) {
        askPassword(user, host);
        return;
    }

    Plugins::PasswordJob *job = password->requestPassword(m_submission->accountId(),
                                                          jmap ? JmapSyncer::passwordType() : QStringLiteral("smtp"));
    if (!job) {
        askPassword(user, host);
        return;
    }

    connect(job, &Plugins::PasswordJob::passwordAvailable, m_submission, &Composer::Submission::setPassword);
    connect(job, &Plugins::PasswordJob::error, this, &ComposeWidget::passwordError);

    job->setAutoDelete(true);
    job->setProperty("user", user);
    job->setProperty("host", host);
    job->start();
}

void ComposeWidget::passwordError()
{
    Plugins::PasswordJob *job = static_cast<Plugins::PasswordJob *>(sender());
    const QString &user = job->property("user").toString();
    const QString &host = job->property("host").toString();
    askPassword(user, host);
}

void ComposeWidget::certificateCheckRequested(const QList<QSslCertificate> &chain, const QList<QSslError> &errors)
{
    // A JMAP account sending through its server has no SMTP host; its key is kept with the trusted certificates only
    const bool jmap = m_accountSettings && JmapSyncer::sendsThroughJmap(*m_accountSettings);
    QSettings *pinned = jmap ? nullptr : m_accountSettings.data();
    const QString host = !m_accountSettings ? QString()
        : jmap ? Jmap::Settings::fromSettings(*m_accountSettings).host()
               : m_accountSettings->value(Common::SettingsNames::smtpHostKey).toString();
    QSettings *profile = m_mainWindow ? m_mainWindow->settings() : nullptr;
    if (profile && !chain.isEmpty() && Common::TrustedCertificates::isTrusted(*profile, host, chain.first())) {
        // Another account, or this host's IMAP service, already got the user's approval for this key
        if (pinned)
            pinned->setValue(Common::SettingsNames::smtpSslPemPubKey, chain.first().publicKey().toPem());
        m_submission->setCertificateAccepted(true);
        return;
    }
    const QByteArray oldPubKey = pinned ? pinned->value(Common::SettingsNames::smtpSslPemPubKey).toByteArray()
                                        : QByteArray();
    QString title, message;
    UiUtils::Formatting::IconType icon;
    UiUtils::Formatting::formatSslState(chain, oldPubKey, errors, &title, &message, &icon,
                                        jmap ? UiUtils::Formatting::ServerKind::Jmap
                                             : UiUtils::Formatting::ServerKind::Smtp);
    QPointer<ComposeWidget> guard(this);
    const bool accepted = QMessageBox(static_cast<QMessageBox::Icon>(icon), title, message,
                                      QMessageBox::Yes | QMessageBox::No, this).exec() == QMessageBox::Yes;
    if (!guard)
        return;
    if (accepted && pinned && m_accountSettings && !chain.isEmpty())
        pinned->setValue(Common::SettingsNames::smtpSslPemPubKey, chain.first().publicKey().toPem());
    if (accepted && profile && !chain.isEmpty())
        Common::TrustedCertificates::trust(*profile, host, chain.first());
    m_submission->setCertificateAccepted(accepted);
}

void ComposeWidget::askPassword(const QString &user, const QString &host)
{
    const bool jmap = m_accountSettings && JmapSyncer::sendsThroughJmap(*m_accountSettings);
    auto w = Gui::PasswordDialog::getPassword(this, tr("Authentication Required"),
                                              (jmap ? tr("<p>Please provide the JMAP password for user <b>%1</b> on <b>%2</b>:</p>")
                                                    : tr("<p>Please provide SMTP password for user <b>%1</b> on <b>%2</b>:</p>")).arg(
                                                  user.toHtmlEscaped(),
                                                  host.toHtmlEscaped()));
    connect(w, &Gui::PasswordDialog::gotPassword, m_submission, &Composer::Submission::setPassword);
    connect(w, &Gui::PasswordDialog::rejected, m_submission, &Composer::Submission::cancelPassword);
}

void ComposeWidget::changeEvent(QEvent *e)
{
    QWidget::changeEvent(e);
    switch (e->type()) {
    case QEvent::LanguageChange:
        ui->retranslateUi(this);
        break;
    default:
        break;
    }
}

/**
 * We capture the close event and check whether there's something to save
 * (not sent, not up-to-date or persistent autostore)
 * The offer the user to store or omit the message or not close at all
 */

void ComposeWidget::closeEvent(QCloseEvent *ce)
{
    const bool noSaveRequired = m_sentMail || !m_saveState->everEdited() ||
                                (m_explicitDraft && !m_saveState->updated())
                                || !interactiveComposer(); // autosave to permanent draft and no update

    if (!noSaveRequired) {  // save is required
        QMessageBox msgBox(this);
        msgBox.setWindowModality(Qt::WindowModal);
        msgBox.setWindowTitle(tr("Save Draft?"));
        QString message(tr("The mail has not been sent.<br>Do you want to save the draft?"));
        if (ui->attachmentsView->model()->rowCount() > 0)
            message += tr("<br><span style=\"color:red\">Warning: Attachments are <b>not</b> saved with the draft!</span>");
        msgBox.setText(message);
        msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Save);
        int ret = msgBox.exec();
        if (ret == QMessageBox::Save) {
            if (m_explicitDraft) { // editing a present draft - override it
                saveDraft(m_autoSavePath);
            } else {
                // Explicitly stored drafts should be saved in a location with proper i18n support, so let's make sure both main
                // window and this code uses the same tr() calls
                QString path(Common::writablePath(Common::LOCATION_DATA) + Gui::MainWindow::tr("Drafts"));
                QDir().mkpath(path);
                QString filename = ui->subject->text();
                if (filename.isEmpty()) {
                    filename = QDateTime::currentDateTime().toString(Qt::ISODate);
                }
                // Some characters are best avoided in file names. This is probably not a definitive list, but the hope is that
                // it's going to be more readable than an unformatted hash or similar stuff.  The list of characters was taken
                // from http://en.wikipedia.org/wiki/Filename#Reserved_characters_and_words .
                static const QRegularExpression re(QLatin1String("[/\\\\:\"|<>*?]"));
                filename.replace(re, QStringLiteral("_"));
                path = QFileDialog::getSaveFileName(this, tr("Save as"), path + QLatin1Char('/') + filename + QLatin1String(".draft"),
                                                    tr("Drafts") + QLatin1String(" (*.draft)"));
                if (path.isEmpty()) { // cancelled save
                    ret = QMessageBox::Cancel;
                } else {
                    m_explicitDraft = true;
                    saveDraft(path);
                    if (path != m_autoSavePath) // we can remove the temp save
                        QFile::remove(m_autoSavePath);
                }
            }
        }
        if (ret == QMessageBox::Cancel) {
            ce->ignore(); // don't close the window
            return;
        }
    }
    if (m_sentMail || !m_explicitDraft) { // is the mail has been sent or the user does not want to store it
        QFile::remove(m_autoSavePath); // get rid of draft
        // with the server's reason for refusing it, should the outbox have brought it back
        QFile::remove(m_autoSavePath + QLatin1String(Composer::Outbox::reasonSuffix));
    }
    ce->accept(); // ultimately close the window
}



bool ComposeWidget::buildMessageData()
{
    // Recipients are checked at all times, including when bouncing/redirecting
    QList<QPair<Composer::RecipientKind,Imap::Message::MailAddress> > recipients;
    QString errorMessage;
    if (!parseRecipients(recipients, errorMessage)) {
        gotError(tr("Cannot parse recipients:\n%1").arg(errorMessage));
        return false;
    }
    if (recipients.isEmpty()) {
        gotError(tr("You haven't entered any recipients"));
        return false;
    }
    m_composer->setRecipients(recipients);

    // The same applies to the sender which is needed by some MSAs for origin information
    Imap::Message::MailAddress fromAddress;
    if (!Imap::Message::MailAddress::fromPrettyString(fromAddress, ui->sender->currentText())) {
        gotError(tr("The From: address does not look like a valid one"));
        return false;
    }
    m_composer->setFrom(fromAddress);

    if (auto composer = interactiveComposer()) {
        if (ui->subject->text().isEmpty()) {
            gotError(tr("You haven't entered any subject. Cannot send such a mail, sorry."));
            ui->subject->setFocus();
            return false;
        }

        composer->setTimestamp(QDateTime::currentDateTime());
        composer->setSubject(ui->subject->text());

        QAbstractProxyModel *proxy = qobject_cast<QAbstractProxyModel*>(ui->sender->model());
        Q_ASSERT(proxy);

        if (ui->sender->findText(ui->sender->currentText()) != -1) {
            QModelIndex proxyIndex = ui->sender->model()->index(ui->sender->currentIndex(), 0, ui->sender->rootModelIndex());
            Q_ASSERT(proxyIndex.isValid());
            composer->setOrganization(
                        proxy->mapToSource(proxyIndex).sibling(proxyIndex.row(), Composer::SenderIdentitiesModel::COLUMN_ORGANIZATION)
                        .data().toString());
        }
        composer->setText(ui->mailText->toPlainText());

        if (m_actionInReplyTo->isChecked()) {
            composer->setInReplyTo(m_inReplyTo);
            composer->setReferences(m_references);
            composer->setReplyingToMessage(m_replyingToMessage);
        } else {
            composer->setInReplyTo(QList<QByteArray>());
            composer->setReferences(QList<QByteArray>());
            composer->setReplyingToMessage(QModelIndex());
        }
    }

    if (m_remoteFetcher && m_remoteFetcher->pendingCount() > 0) {
        gotError(tr("Some attached files are still being fetched from other computers. Send the message once they "
                    "are fetched, or cancel fetching them."));
        return false;
    }
    if (!m_nextcloudCopies.isEmpty()) {
        gotError(i18nc("@info", "Some attached files are still being downloaded from Nextcloud. Send the message once "
                                "they are, or remove them from the attachments."));
        return false;
    }

    if (!m_composer->isReadyForSerialization()) {
        gotError(tr("Cannot prepare this e-mail for sending: some parts are not available"));
        return false;
    }

    return true;
}

bool ComposeWidget::shareLinksConfirmed()
{
    if (!interactiveComposer())
        return true;
    const QList<QUrl> links = Nextcloud::findShareLinks(ui->mailText->toPlainText());
    if (links.isEmpty() || links == m_confirmedShareLinks)
        return true;
    if (m_checkingShareLinks)
        return false;
    m_checkingShareLinks = true;
    setUiWidgetsEnabled(false);
    const quint64 busy = m_fetchNotice->showBusy(i18ncp("@info", "Checking who can open the Nextcloud link…",
                                                        "Checking who can open the %1 Nextcloud links…",
                                                        int(links.size())));
    NextcloudHub *hub = m_mainWindow->nextcloud();
    auto ask = [this, links, busy, hub](const QList<NextcloudHub::LinkShare> &shares) {
        m_fetchNotice->dismissBusy(busy);
        m_checkingShareLinks = false;
        QStringList described;
        for (const NextcloudHub::LinkShare &share : shares) {
            QStringList lines{share.link.toDisplayString()};
            if (!share.accountId.isEmpty() && hub)
                lines << i18nc("@info %1 is a Nextcloud account", "Shared from %1.", hub->account(share.accountId).title());
            else if (share.knownServer)
                lines << i18nc("@info", "Not one of the shares of your connected Nextcloud accounts.");
            else
                lines << i18nc("@info", "No connected Nextcloud account is on its server, so it could not be checked.");
            lines << share.details;
            if (!share.problems.isEmpty())
                lines << i18nc("@info %1 is a list of error messages", "The shares could not be checked: %1",
                               share.problems.join(QLatin1Char(' ')));
            described << lines.join(QLatin1Char('\n'));
        }
        auto *box = new QMessageBox(QMessageBox::Warning, i18nc("@title:window", "Send Nextcloud Links?"),
                                    i18ncp("@info",
                                           "This message contains a Nextcloud share link. Everyone who gets the "
                                           "message can open it as described below.",
                                           "This message contains %1 Nextcloud share links. Everyone who gets the "
                                           "message can open them as described below.",
                                           int(shares.size())),
                                    QMessageBox::NoButton, this);
        box->setObjectName(QStringLiteral("nextcloudShareConfirm"));
        box->setAttribute(Qt::WA_DeleteOnClose);
        box->setTextFormat(Qt::PlainText);
        box->setInformativeText(described.join(QLatin1String("\n\n")));
        QPushButton *sendButton = box->addButton(i18nc("@action:button", "Send"), QMessageBox::AcceptRole);
        sendButton->setObjectName(QStringLiteral("nextcloudShareSend"));
        box->addButton(QMessageBox::Cancel);
        box->setDefaultButton(sendButton);
        connect(box, &QMessageBox::finished, this, [this, box, sendButton, links]() {
            if (box->clickedButton() == sendButton) {
                m_confirmedShareLinks = links;
                send();
                return;
            }
            setUiWidgetsEnabled(true);
        });
        box->open();
    };
    if (hub) {
        hub->lookUpShares(links, this, ask);
    } else {
        QList<NextcloudHub::LinkShare> shares;
        for (const QUrl &link : links)
            shares.append(NextcloudHub::LinkShare{link, {}, Nextcloud::describe(nullptr), {}, false});
        ask(shares);
    }
    return false;
}

void ComposeWidget::send()
{
    if (interactiveComposer()) {
        // Well, Trojita is of course rock solid and will never ever crash :), but experience has shown that every now and then,
        // there is a subtle issue $somewhere. This means that it's probably a good idea to save the draft explicitly -- better
        // than losing some work. It's cheap anyway.
        saveDraft(m_autoSavePath);
    }

    if (!m_accountSettings || !m_imapAccess) {
        gotError(removedAccountText());
        return;
    }
    if (!m_msaFactory) {
        gotError(noOutgoingServerText());
        return;
    }

    if (!buildMessageData()) {
        return;
    }
    if (!shareLinksConfirmed()) {
        return;
    }

    // Offline, the outbox keeps the message until the account can reach its server again
    const auto *model = qobject_cast<const Imap::Mailbox::Model *>(m_imapAccess->imapModel());
    if (model && !model->isNetworkAvailable() && m_mainWindow->sendsOverNetwork(m_accountId)
        && m_mainWindow->canQueueMessages(m_accountId)) {
        queueInOutbox(true);
        return;
    }

    // Send with the account this composer was opened from, even if another account is active now.
    QSettings &account = *m_accountSettings;
    const bool reuseImapCreds = account.value(Common::SettingsNames::smtpAuthReuseImapCredsKey, false).toBool();
    m_submission->setImapOptions(!sentCopyFolder().isEmpty(),
        account.value(Common::SettingsNames::composerImapSentKey, QStringLiteral("Sent")).toString(),
        account.value(Common::SettingsNames::imapHostKey).toString(),
        account.value(Common::SettingsNames::imapUserKey).toString(),
        account.value(Common::SettingsNames::msaMethodKey).toString() == Common::SettingsNames::methodImapSendmail);
    m_submission->setSmtpOptions(account.value(Common::SettingsNames::smtpUseBurlKey, false).toBool(),
                                 reuseImapCreds ?
                                     m_imapAccess->username() :
                                     account.value(Common::SettingsNames::smtpUserKey).toString());

    ProgressPopUp *progress = new ProgressPopUp();
    OverlayWidget *overlay = new OverlayWidget(progress, this);
    overlay->show();
    setUiWidgetsEnabled(false);

    connect(m_submission, &Composer::Submission::progressMin, progress, &ProgressPopUp::setMinimum);
    connect(m_submission, &Composer::Submission::progressMax, progress, &ProgressPopUp::setMaximum);
    connect(m_submission, &Composer::Submission::progress, progress, &ProgressPopUp::setValue);
    connect(m_submission, &Composer::Submission::updateStatusMessage, progress, &ProgressPopUp::setLabelText);
    connect(m_submission, &Composer::Submission::succeeded, overlay, &QObject::deleteLater);
    connect(m_submission, &Composer::Submission::failed, overlay, &QObject::deleteLater);

    m_submission->send();
}

void ComposeWidget::setUiWidgetsEnabled(const bool enabled)
{
    ui->verticalSplitter->setEnabled(enabled);
    ui->buttonBox->setEnabled(enabled);
}

/** @short Set private data members to get pre-filled by available parameters

The semantics of the @arg inReplyTo and @arg references are the same as described for the Composer::MessageComposer,
i.e. the data are not supposed to contain the angle bracket.  If the @arg replyingToMessage is present, it will be used
as an index to a message which will get marked as replied to.  This is needed because IMAP doesn't really support site-wide
search by a Message-Id (and it cannot possibly support it in general, either), and because Trojita's lazy loading and lack
of cross-session persistent indexes means that "mark as replied" and "extract message-id from" are effectively two separate
operations.
*/
void ComposeWidget::setResponseData(const QList<QPair<Composer::RecipientKind, QString> > &recipients,
                            const QString &subject, const QString &body, const QList<QByteArray> &inReplyTo,
                            const QList<QByteArray> &references, const QModelIndex &replyingToMessage)
{
    InhibitComposerDirtying inhibitor(this);
    for (int i = 0; i < recipients.size(); ++i) {
        addRecipient(i, recipients.at(i).first, recipients.at(i).second);
    }
    updateRecipientList();
    ui->envelopeLayout->itemAt(OFFSET_OF_FIRST_ADDRESSEE, QFormLayout::FieldRole)->widget()->setFocus();
    ui->subject->setText(subject);
    ui->mailText->setText(body);
    m_inReplyTo = inReplyTo;

    // Trim the References header as per RFC 5537
    QList<QByteArray> trimmedReferences = references;
    int referencesSize = QByteArray("References: ").size();
    const int lineOverhead = 3; // one for the " " prefix, two for the \r\n suffix
    Q_FOREACH(const QByteArray &item, references)
        referencesSize += item.size() + lineOverhead;
    // The magic numbers are from RFC 5537
    while (referencesSize >= 998 && trimmedReferences.size() > 3) {
        referencesSize -= trimmedReferences.takeAt(1).size() + lineOverhead;
    }
    m_references = trimmedReferences;
    m_replyingToMessage = replyingToMessage;
    if (m_replyingToMessage.isValid()) {
        m_markButton->show();
        m_replyModeButton->show();
        // Got to use trigger() so that the default action of the QToolButton is updated
        m_actionInReplyTo->setToolTip(tr("This mail will be marked as a response<hr/>%1").arg(
                                          m_replyingToMessage.data(Imap::Mailbox::RoleMessageSubject).toString().toHtmlEscaped()
                                          ));
        m_actionInReplyTo->trigger();

        // Enable only those Reply Modes that are applicable to the message to be replied
        Composer::RecipientList dummy;
        m_actionReplyModePrivate->setEnabled(Composer::Util::replyRecipientList(Composer::REPLY_PRIVATE,
                                                                                m_senderIdentities,
                                                                                m_replyingToMessage, dummy));
        m_actionReplyModeAllButMe->setEnabled(Composer::Util::replyRecipientList(Composer::REPLY_ALL_BUT_ME,
                                                                                 m_senderIdentities,
                                                                                 m_replyingToMessage, dummy,
                                                                                 ownLoginAddresses()));
        m_actionReplyModeAll->setEnabled(Composer::Util::replyRecipientList(Composer::REPLY_ALL,
                                                                            m_senderIdentities,
                                                                            m_replyingToMessage, dummy));
        m_actionReplyModeList->setEnabled(Composer::Util::replyRecipientList(Composer::REPLY_LIST,
                                                                             m_senderIdentities,
                                                                             m_replyingToMessage, dummy));
    } else {
        m_markButton->hide();
        m_replyModeButton->hide();
        m_actionInReplyTo->setToolTip(QString());
        m_actionStandalone->trigger();
    }

    int row = -1;
    bool ok = Composer::Util::chooseSenderIdentityForReply(m_senderIdentities, replyingToMessage, row);
    if (ok) {
        Q_ASSERT(row >= 0 && row < m_senderIdentities->rowCount());
        ui->sender->setCurrentIndex(row);
    }

    slotUpdateSignature();
}

/** @short Find out what type of recipient to use for the last row */
Composer::RecipientKind ComposeWidget::recipientKindForNextRow(const Composer::RecipientKind kind)
{
    using namespace Imap::Mailbox;
    switch (kind) {
    case Composer::ADDRESS_TO:
        // Heuristic: if the last one is "to", chances are that the next one shall not be "to" as well.
        // Cc is reasonable here.
        return Composer::ADDRESS_CC;
    case Composer::ADDRESS_RESENT_TO:
        return Composer::ADDRESS_RESENT_CC;
    case Composer::ADDRESS_CC:
    case Composer::ADDRESS_BCC:
    case Composer::ADDRESS_RESENT_CC:
    case Composer::ADDRESS_RESENT_BCC:
        // In any other case, it is probably better to just reuse the type of the last row
        return kind;
    case Composer::ADDRESS_FROM:
    case Composer::ADDRESS_SENDER:
    case Composer::ADDRESS_REPLY_TO:
    case Composer::ADDRESS_RESENT_FROM:
    case Composer::ADDRESS_RESENT_SENDER:
        // shall never be used here
        Q_ASSERT(false);
        return kind;
    }
    Q_ASSERT(false);
    return Composer::ADDRESS_TO;
}

//BEGIN QFormLayout workarounds

/** First issue: QFormLayout messes up rows by never removing them
 * ----------------------------------------------------------------
 * As a result insertRow(int pos, .) does not pick the expected row, but usually minor
 * (if you ever removed all items of a row in this layout)
 *
 * Solution: we count all rows non empty rows and when we have enough, return the row suitable for
 * QFormLayout (which is usually behind the requested one)
 */
static int actualRow(QFormLayout *form, int row)
{
    for (int i = 0, c = 0; i < form->rowCount(); ++i) {
        if (c == row) {
            return i;
        }
        if (form->itemAt(i, QFormLayout::LabelRole) || form->itemAt(i, QFormLayout::FieldRole) ||
            form->itemAt(i, QFormLayout::SpanningRole))
            ++c;
    }
    return form->rowCount(); // append
}

/** Second (related) issue: QFormLayout messes the tab order
 * ----------------------------------------------------------
 * "Inserted" rows just get appended to the present ones and by this to the tab focus order
 * It's therefore necessary to fix this forcing setTabOrder()
 *
 * Approach: traverse all rows until we have the widget that shall be inserted in tab order and
 * return it's predecessor
 */

static QWidget* formPredecessor(QFormLayout *form, QWidget *w)
{
    QWidget *pred = nullptr;
    QWidget *runner = nullptr;
    QLayoutItem *item = nullptr;
    for (int i = 0; i < form->rowCount(); ++i) {
        if ((item = form->itemAt(i, QFormLayout::LabelRole))) {
            runner = item->widget();
            if (runner == w)
                return pred;
            else if (runner)
                pred = runner;
        }
        if ((item = form->itemAt(i, QFormLayout::FieldRole))) {
            runner = item->widget();
            if (runner == w)
                return pred;
            else if (runner)
                pred = runner;
        }
        if ((item = form->itemAt(i, QFormLayout::SpanningRole))) {
            runner = item->widget();
            if (runner == w)
                return pred;
            else if (runner)
                pred = runner;
        }
    }
    return pred;
}

//END QFormLayout workarounds

void ComposeWidget::calculateMaxVisibleRecipients()
{
    const int oldMaxVisibleRecipients = m_maxVisibleRecipients;
    int spacing, bottom;
    ui->envelopeLayout->getContentsMargins(&spacing, &spacing, &spacing, &bottom);
    // we abuse the fact that there's always an addressee and that they all look the same
    QRect itemRects[2];
    for (int i = 0; i < 2; ++i) {
        if (QLayoutItem *li = ui->envelopeLayout->itemAt(OFFSET_OF_FIRST_ADDRESSEE - i, QFormLayout::LabelRole)) {
            itemRects[i] |= li->geometry();
        }
        if (QLayoutItem *li = ui->envelopeLayout->itemAt(OFFSET_OF_FIRST_ADDRESSEE - i, QFormLayout::FieldRole)) {
            itemRects[i] |= li->geometry();
        }
        if (QLayoutItem *li = ui->envelopeLayout->itemAt(OFFSET_OF_FIRST_ADDRESSEE - i, QFormLayout::SpanningRole)) {
            itemRects[i] |= li->geometry();
        }
    }
    int itemHeight = itemRects[0].height();
    spacing = qMax(0, itemRects[0].top() - itemRects[1].bottom() - 1); // QFormLayout::[vertical]spacing() is useless ...
    int firstTop = itemRects[0].top();
    const int subjectHeight = ui->subject->height();
    const int height = ui->verticalSplitter->sizes().at(0) - // entire splitter area
                       firstTop - // offset of first recipient
                       (subjectHeight + spacing) - // for the subject
                       bottom - // layout bottom padding
                       2; // extra pixels padding to detect that the user wants to shrink
    if (itemHeight + spacing == 0) {
        m_maxVisibleRecipients = MIN_MAX_VISIBLE_RECIPIENTS;
    } else {
        m_maxVisibleRecipients = height / (itemHeight + spacing);
    }
    if (m_maxVisibleRecipients < MIN_MAX_VISIBLE_RECIPIENTS)
        m_maxVisibleRecipients = MIN_MAX_VISIBLE_RECIPIENTS; // allow up to 4 recipients w/o need for a sliding
    if (oldMaxVisibleRecipients != m_maxVisibleRecipients) {
        const int max = qMax(0, m_recipients.count() - m_maxVisibleRecipients);
        int v = qRound(1.0f*(ui->recipientSlider->value()*m_maxVisibleRecipients)/oldMaxVisibleRecipients);
        ui->recipientSlider->setMaximum(max);
        ui->recipientSlider->setVisible(max > 0);
        scrollRecipients(qMin(qMax(0, v), max));
    }
}

void ComposeWidget::addRecipient(int position, Composer::RecipientKind kind, const QString &address)
{
    QComboBox *combo = new QComboBox(this);
    if (interactiveComposer()) {
        combo->addItem(tr("To"), Composer::ADDRESS_TO);
        combo->addItem(tr("Cc"), Composer::ADDRESS_CC);
        combo->addItem(tr("Bcc"), Composer::ADDRESS_BCC);
    } else {
        combo->addItem(tr("Resent-To"), Composer::ADDRESS_RESENT_TO);
        combo->addItem(tr("Resent-Cc"), Composer::ADDRESS_RESENT_CC);
        combo->addItem(tr("Resent-Bcc"), Composer::ADDRESS_RESENT_BCC);
    }
    combo->setCurrentIndex(combo->findData(kind));
    combo->setAccessibleName(i18nc("@label:listbox accessible name", "Recipient type"));
    LineEdit *edit = new LineEdit(address, this);
    const auto nameAddress = [combo, edit]() {
        edit->setAccessibleName(
            i18nc("@label:textbox accessible name, %1 is To, Cc or Bcc", "%1 address", combo->currentText()));
    };
    nameAddress();
    connect(combo, &QComboBox::currentIndexChanged, edit, nameAddress);
    m_headerGuard->watch(edit);
    slotCheckAddress(edit);
    connect(edit, &QLineEdit::textChanged, this, &ComposeWidget::slotCheckAddressOfSender);
    connect(edit, &QLineEdit::textChanged, this, &ComposeWidget::setMessageUpdated);
    connect(edit, &QLineEdit::textEdited, this, &ComposeWidget::completeRecipients);
    connect(edit, &QLineEdit::editingFinished, this, &ComposeWidget::collapseRecipients);
    connect(edit, &QLineEdit::textChanged, m_recipientListUpdateTimer, static_cast<void (QTimer::*)()>(&QTimer::start));
    connect(edit, &QLineEdit::textChanged, this, &ComposeWidget::markReplyModeHandpicked);
    connect(edit, &QLineEdit::returnPressed, this, [=, this]() { gotoNextInputLineFrom(edit); });
    m_recipients.insert(position, Recipient(combo, edit));
    ui->envelopeWidget->setUpdatesEnabled(false);
    ui->envelopeLayout->insertRow(actualRow(ui->envelopeLayout, position + OFFSET_OF_FIRST_ADDRESSEE), combo, edit);
    setTabOrder(formPredecessor(ui->envelopeLayout, combo), combo);
    setTabOrder(combo, edit);
    const int max = qMax(0, m_recipients.count() - m_maxVisibleRecipients);
    ui->recipientSlider->setMaximum(max);
    ui->recipientSlider->setVisible(max > 0);
    if (ui->recipientSlider->isVisible()) {
        const int v = ui->recipientSlider->value();
        int keepInSight = ++position;
        for (int i = 0; i < m_recipients.count(); ++i) {
            if (m_recipients.at(i).first->hasFocus() || m_recipients.at(i).second->hasFocus()) {
                keepInSight = i;
                break;
            }
        }
        if (qAbs(keepInSight - position) < m_maxVisibleRecipients)
            ui->recipientSlider->setValue(position*max/m_recipients.count());
        if (v == ui->recipientSlider->value()) // force scroll update
            scrollRecipients(v);
    }
    ui->envelopeWidget->setUpdatesEnabled(true);
}

void ComposeWidget::slotCheckAddressOfSender()
{
    QLineEdit *edit = qobject_cast<QLineEdit*>(sender());
    Q_ASSERT(edit);
    slotCheckAddress(edit);
}

void ComposeWidget::slotCheckAddress(QLineEdit *edit)
{
    Imap::Message::MailAddress addr;
    const bool valid = edit->text().isEmpty() || Imap::Message::MailAddress::fromPrettyString(addr, edit->text());
    StateColors::applyToField(edit, valid ? StateColors::State::Normal : StateColors::State::Negative);
    // The tint alone does not reach screen readers
    edit->setAccessibleDescription(valid ? QString() : i18nc("@info:accessibility", "Not a valid e-mail address"));
}

void ComposeWidget::removeRecipient(int pos)
{
    // removing the widgets from the layout is important
    // a) not doing so leaks (minor)
    // b) deleteLater() crosses the evenchain and so our actualRow function would be tricked
    QWidget *formerFocus = QApplication::focusWidget();
    if (!formerFocus)
        formerFocus = m_lastFocusedRecipient;

    if (pos + 1 < m_recipients.count()) {
        if (m_recipients.at(pos).first == formerFocus) {
            m_recipients.at(pos + 1).first->setFocus();
            formerFocus = m_recipients.at(pos + 1).first;
        } else if (m_recipients.at(pos).second == formerFocus) {
            m_recipients.at(pos + 1).second->setFocus();
            formerFocus = m_recipients.at(pos + 1).second;
        }
    } else if (m_recipients.at(pos).first == formerFocus || m_recipients.at(pos).second == formerFocus) {
            formerFocus = nullptr;
    }

    ui->envelopeLayout->removeWidget(m_recipients.at(pos).first);
    ui->envelopeLayout->removeWidget(m_recipients.at(pos).second);
    m_recipients.at(pos).first->deleteLater();
    m_recipients.at(pos).second->deleteLater();
    m_recipients.removeAt(pos);
    const int max = qMax(0, m_recipients.count() - m_maxVisibleRecipients);
    ui->recipientSlider->setMaximum(max);
    ui->recipientSlider->setVisible(max > 0);
    if (formerFocus) {
        // skip event loop, remove might be triggered by imminent focus loss
        CALL_LATER_NOARG(formerFocus, setFocus);
    }
}

static inline Composer::RecipientKind currentRecipient(const QComboBox *box)
{
    return Composer::RecipientKind(box->itemData(box->currentIndex()).toInt());
}

void ComposeWidget::updateRecipientList()
{
    // we ensure there's always one empty available
    bool haveEmpty = false;
    for (int i = 0; i < m_recipients.count(); ++i) {
        if (m_recipients.at(i).second->text().isEmpty()) {
            if (haveEmpty) {
                removeRecipient(i);
            }
            haveEmpty = true;
        }
    }
    if (!haveEmpty) {
        addRecipient(m_recipients.count(),
                     !interactiveComposer() ?
                         Composer::ADDRESS_RESENT_TO :
                         (
                             m_recipients.isEmpty() ?
                                 Composer::ADDRESS_TO :
                                 recipientKindForNextRow(currentRecipient(m_recipients.last().first))
                         ),
                     QString());
    }
}

void ComposeWidget::gotoNextInputLineFrom(QWidget *w)
{
    bool wFound = false;
    for(const auto &recipient : std::as_const(m_recipients)) {
        if (wFound) {
            recipient.second->setFocus();
            return;
        }
        if (recipient.second == w)
            wFound = true;
    }
    Q_ASSERT(wFound);
    ui->subject->setFocus();
}

void ComposeWidget::handleFocusChange()
{
    // got explicit focus on other widget - don't restore former focused recipient on scrolling
    m_lastFocusedRecipient = QApplication::focusWidget();

    if (m_lastFocusedRecipient)
        QTimer::singleShot(150, this, SLOT(scrollToFocus())); // give user chance to notice the focus change disposition
}

void ComposeWidget::scrollToFocus()
{
    if (!ui->recipientSlider->isVisible())
        return;

    QWidget *focus = QApplication::focusWidget();
    if (focus == ui->envelopeWidget)
        focus = m_lastFocusedRecipient;
    if (!focus)
        return;

    // if this is the first or last visible recipient, show one more (to hint there's more and allow tab progression)
    for (int i = 0, pos = 0; i < m_recipients.count(); ++i) {
        if (m_recipients.at(i).first->isVisible())
            ++pos;
        if (focus == m_recipients.at(i).first || focus == m_recipients.at(i).second) {
            if (pos > 1 && pos < m_maxVisibleRecipients) // prev & next are in sight
                break;
            if (pos == 1)
                ui->recipientSlider->setValue(i - 1); // scroll to prev
            else
                ui->recipientSlider->setValue(i + 2 - m_maxVisibleRecipients);  // scroll to next
            break;
        }
    }
    if (focus == m_lastFocusedRecipient)
        focus->setFocus(); // in case we scrolled to m_lastFocusedRecipient
}

void ComposeWidget::fadeIn(QWidget *w)
{
    QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(w);
    w->setGraphicsEffect(effect);
    QPropertyAnimation *animation = new QPropertyAnimation(effect, "opacity", w);
    connect(animation, &QAbstractAnimation::finished, this, &ComposeWidget::slotFadeFinished);
    animation->setObjectName(impresario_opacityAnimation);
    animation->setDuration(AppearanceManager::instance()->animationDuration(333));
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void ComposeWidget::slotFadeFinished()
{
    Q_ASSERT(sender());
    QWidget *animatedEffectWidget = qobject_cast<QWidget*>(sender()->parent());
    Q_ASSERT(animatedEffectWidget);
    animatedEffectWidget->setGraphicsEffect(nullptr); // deletes old one
}

void ComposeWidget::scrollRecipients(int value)
{
    // ignore focus changes caused by "scrolling"
    disconnect(qApp, &QApplication::focusChanged, this, &ComposeWidget::handleFocusChange);

    QList<QWidget*> visibleWidgets;
    for (int i = 0; i < m_recipients.count(); ++i) {
        // remove all widgets from the form because of vspacing - causes spurious padding

        QWidget *toCC = m_recipients.at(i).first;
        QWidget *lineEdit = m_recipients.at(i).second;
        if (!m_lastFocusedRecipient) { // apply only _once_
            if (toCC->hasFocus())
                m_lastFocusedRecipient = toCC;
            else if (lineEdit->hasFocus())
                m_lastFocusedRecipient = lineEdit;
        }
        if (toCC->isVisible())
            visibleWidgets << toCC;
        if (lineEdit->isVisible())
            visibleWidgets << lineEdit;
        ui->envelopeLayout->removeWidget(toCC);
        ui->envelopeLayout->removeWidget(lineEdit);
        toCC->hide();
        lineEdit->hide();
    }

    const int begin = qMin(m_recipients.count(), value);
    const int end   = qMin(m_recipients.count(), value + m_maxVisibleRecipients);
    for (int i = begin, j = 0; i < end; ++i, ++j) {
        const int pos = actualRow(ui->envelopeLayout, j + OFFSET_OF_FIRST_ADDRESSEE);
        QWidget *toCC = m_recipients.at(i).first;
        QWidget *lineEdit = m_recipients.at(i).second;
        ui->envelopeLayout->insertRow(pos, toCC, lineEdit);
        if (!visibleWidgets.contains(toCC))
            fadeIn(toCC);
        visibleWidgets.removeOne(toCC);
        if (!visibleWidgets.contains(lineEdit))
            fadeIn(lineEdit);
        visibleWidgets.removeOne(lineEdit);
        toCC->show();
        lineEdit->show();
        setTabOrder(formPredecessor(ui->envelopeLayout, toCC), toCC);
        setTabOrder(toCC, lineEdit);
        if (toCC == m_lastFocusedRecipient)
            toCC->setFocus();
        else if (lineEdit == m_lastFocusedRecipient)
            lineEdit->setFocus();
    }

    if (m_lastFocusedRecipient && !m_lastFocusedRecipient->hasFocus() && QApplication::focusWidget())
        ui->envelopeWidget->setFocus();

    Q_FOREACH (QWidget *w, visibleWidgets) {
        // was visible, is no longer -> stop animation so it won't conflict later ones
        w->setGraphicsEffect(nullptr); // deletes old one
        if (QPropertyAnimation *pa = w->findChild<QPropertyAnimation*>(impresario_opacityAnimation))
            pa->stop();
    }
    connect(qApp, &QApplication::focusChanged, this, &ComposeWidget::handleFocusChange);
}

void ComposeWidget::collapseRecipients()
{
    QLineEdit *edit = qobject_cast<QLineEdit*>(sender());
    Q_ASSERT(edit);
    if (edit->hasFocus() || !edit->text().isEmpty())
        return; // nothing to clean up

    // an empty recipient line just lost focus -> we "place it at the end", ie. simply remove it
    // and append a clone
    bool needEmpty = false;
    Composer::RecipientKind carriedKind = recipientKindForNextRow(interactiveComposer() ?
                                                                      Composer::RecipientKind::ADDRESS_TO :
                                                                      Composer::RecipientKind::ADDRESS_RESENT_TO);
    for (int i = 0; i < m_recipients.count() - 1; ++i) { // sic! on the -1, no action if it trails anyway
        if (m_recipients.at(i).second == edit) {
            carriedKind = currentRecipient(m_recipients.last().first);
            removeRecipient(i);
            needEmpty = true;
            break;
        }
    }
    if (needEmpty)
        addRecipient(m_recipients.count(), carriedKind, QString());
}

void ComposeWidget::gotError(const QString &error)
{
    QMessageBox::critical(this, tr("Failed to Send Mail"), error);
    setUiWidgetsEnabled(true);
}

void ComposeWidget::submissionFailed(const QString &error)
{
    // A refused message gets the same answer every time, and without a server of its own the outbox cannot send it
    if (m_submission->refused() || !m_mainWindow->outbox() || !m_mainWindow->canQueueMessages(m_accountId)) {
        gotError(error);
        return;
    }
    QMessageBox box(QMessageBox::Critical, tr("Failed to Send Mail"), error, QMessageBox::NoButton, this);
    box.setObjectName(QStringLiteral("sendFailedBox"));
    box.setInformativeText(
        i18nc("@info", "The outbox can keep the message and send it once the server answers again."));
    QPushButton *later = box.addButton(i18nc("@action:button", "Send Later"), QMessageBox::AcceptRole);
    later->setObjectName(QStringLiteral("sendLater"));
    box.addButton(QMessageBox::Close);
    box.setDefaultButton(later);
    box.exec();
    // The copy in Sent is not filed twice
    if (box.clickedButton() == later && queueInOutbox(!m_submission->sentCopyFiled()))
        return;
    setUiWidgetsEnabled(true);
}

QString ComposeWidget::sentCopyFolder() const
{
    if (!m_accountSettings)
        return QString();
    const QSettings &account = *m_accountSettings;
    const QString method = account.value(Common::SettingsNames::msaMethodKey).toString();
    // Gmail's SMTP server files every message it sends into Sent Mail; a second copy would show up twice
    const bool serverKeepsCopy
        = (method == Common::SettingsNames::methodSMTP || method == Common::SettingsNames::methodSSMTP)
        && UiUtils::ServerDiscovery::keepsSentCopies(account.value(Common::SettingsNames::smtpHostKey).toString());
    // A POP3 account has only its inbox, so there is no Sent folder to keep a copy in
    const bool hasSentFolder
        = Imap::AccountCapabilities::forAccount(account).supports(Imap::AccountOperation::ServerFolders);
    // A JMAP server files what it sends in Sent itself, and the next synchronization brings that copy here
    const bool jmapKeepsCopy = JmapSyncer::sendsThroughJmap(account);
    if (!account.value(Common::SettingsNames::composerSaveToImapKey, true).toBool() || serverKeepsCopy || !hasSentFolder
        || jmapKeepsCopy)
        return QString();
    return account.value(Common::SettingsNames::composerImapSentKey, QStringLiteral("Sent")).toString();
}

bool ComposeWidget::queueInOutbox(bool fileCopy)
{
    Composer::Outbox *outbox = m_mainWindow->outbox();
    if (!outbox)
        return false;
    if (!m_composer->isReadyForSerialization()) {
        gotError(i18nc("@info",
            "Some attachments are still on the server, so the message cannot wait in the outbox. "
            "Send it once the account is online."));
        return false;
    }
    Composer::Outbox::Message message;
    QString error;
    {
        QBuffer buffer(&message.data);
        buffer.open(QIODevice::WriteOnly);
        if (!m_composer->asRawMessage(&buffer, &error, Composer::BccMode::Omit)) {
            gotError(error);
            return false;
        }
    }
    message.sentFolder = fileCopy ? sentCopyFolder() : QString();
    if (!message.sentFolder.isEmpty()) {
        // The copy in Sent keeps the Bcc recipients, as one filed right away does
        QBuffer buffer(&message.sentCopy);
        buffer.open(QIODevice::WriteOnly);
        if (!m_composer->asRawMessage(&buffer, &error, Composer::BccMode::Keep)) {
            gotError(error);
            return false;
        }
        if (message.sentCopy == message.data)
            message.sentCopy.clear();
    }
    message.accountId = m_accountId;
    message.subject = ui->subject->text();
    message.from = m_composer->rawFromAddress();
    message.recipients = m_composer->rawRecipientAddresses();
    message.timestamp = m_composer->timestamp();

    const auto setFollowUpTarget = [this, &message](const QModelIndex &source, const QByteArray &flag) {
        if (!source.isValid() || flag.isEmpty())
            return;
        const QString mailbox = source.data(Imap::Mailbox::RoleMailboxName).toString();
        const uint uid = source.data(Imap::Mailbox::RoleMessageUid).toUInt();
        if (mailbox.isEmpty() || uid == 0)
            return;

        message.followUpMailbox = mailbox;
        message.followUpUidValidity = source.data(Imap::Mailbox::RoleMailboxUidValidity).toUInt();
        message.followUpUid = uid;
        message.followUpFlag = flag;

        QString sourceAccountId = source.data(Imap::Mailbox::RoleMessageAccountId).toString();
        if (sourceAccountId.isEmpty()) {
            auto *sourceModel = qobject_cast<const Imap::Mailbox::Model *>(source.model());
            if (!sourceModel && m_imapAccess)
                sourceModel = qobject_cast<const Imap::Mailbox::Model *>(m_imapAccess->imapModel());
            sourceAccountId = m_mainWindow->accountIdOfModel(sourceModel);
            if (sourceAccountId.isEmpty())
                sourceAccountId = m_accountId;
        }
        message.followUpAccountId = sourceAccountId;
    };

    if (const QModelIndex replyingTo = m_composer->replyingToMessage(); replyingTo.isValid()) {
        setFollowUpTarget(replyingTo, QByteArray("\\Answered"));
    } else if (const QModelIndex forwarding = m_composer->forwardingMessage(); forwarding.isValid()) {
        setFollowUpTarget(forwarding, QByteArray("$Forwarded"));
    }

    // Should the server refuse the message, the draft comes back to be edited; it stays until it is sent or removed
    if (interactiveComposer())
        message.draft = draftData(true);
    if (outbox->enqueue(message, &error).isEmpty()) {
        gotError(error);
        return false;
    }
    m_sentMail = true;
    QTimer::singleShot(0, this, &QWidget::close);
    return true;
}

void ComposeWidget::sent()
{
    // FIXME: move back to the currently selected mailbox

    m_sentMail = true;
    QTimer::singleShot(0, this, SLOT(close()));
}

bool ComposeWidget::parseRecipients(QList<QPair<Composer::RecipientKind, Imap::Message::MailAddress> > &results, QString &errorMessage)
{
    for (int i = 0; i < m_recipients.size(); ++i) {
        Composer::RecipientKind kind = currentRecipient(m_recipients.at(i).first);

        QString text = m_recipients.at(i).second->text();
        if (text.isEmpty())
            continue;
        Imap::Message::MailAddress addr;
        bool ok = Imap::Message::MailAddress::fromPrettyString(addr, text);
        if (ok) {
            // TODO: should we *really* learn every junk entered into a recipient field?
            // m_mainWindow->addressBook()->learn(addr);
            results << qMakePair(kind, addr);
        } else {
            errorMessage = tr("Can't parse \"%1\" as an e-mail address.").arg(text);
            return false;
        }
    }
    return true;
}

void ComposeWidget::completeRecipients(const QString &text)
{
    if (text.isEmpty()) {
        // if there's a popup close it and set back the receiver
        m_completionPopup->close();
        m_completionReceiver = nullptr;
        return; // we do not suggest "nothing"
    }
    Q_ASSERT(sender());
    QLineEdit *toEdit = qobject_cast<QLineEdit*>(sender());
    Q_ASSERT(toEdit);

    Plugins::AddressbookJob *firstJob = m_firstCompletionRequests.take(toEdit);
    Plugins::AddressbookJob *secondJob = m_secondCompletionRequests.take(toEdit);

    // if two jobs are running, first was started before second so first should finish earlier
    // stop second job
    if (firstJob && secondJob) {
        disconnect(secondJob, nullptr, this, nullptr);
        secondJob->stop();
        secondJob->deleteLater();
        secondJob = nullptr;
    }
    // now at most one job is running

    Plugins::AddressbookPlugin *addressbook = m_mainWindow->pluginManager()->addressbook();
    if (!addressbook || !(addressbook->features() & Plugins::AddressbookPlugin::FeatureCompletion))
        return;

    auto newJob = addressbook->requestCompletion(text, QStringList(), m_completionCount);

    if (!newJob)
        return;

    if (secondJob) {
        // if only second job is running move second to first and push new as second
        firstJob = secondJob;
        secondJob = newJob;
    } else if (firstJob) {
        // if only first job is running push new job as second
        secondJob = newJob;
    } else {
        // if no jobs is running push new job as first
        firstJob = newJob;
    }

    if (firstJob)
        m_firstCompletionRequests.insert(toEdit, firstJob);

    if (secondJob)
        m_secondCompletionRequests.insert(toEdit, secondJob);

    connect(newJob, &Plugins::AddressbookCompletionJob::completionAvailable, this, &ComposeWidget::onCompletionAvailable);
    connect(newJob, &Plugins::AddressbookCompletionJob::error, this, &ComposeWidget::onCompletionFailed);

    newJob->setAutoDelete(true);
    newJob->start();
}

void ComposeWidget::onCompletionFailed(Plugins::AddressbookJob::Error error)
{
    Q_UNUSED(error);
    onCompletionAvailable(Plugins::NameEmailList());
}

void ComposeWidget::onCompletionAvailable(const Plugins::NameEmailList &completion)
{
    Plugins::AddressbookJob *job = qobject_cast<Plugins::AddressbookJob *>(sender());
    Q_ASSERT(job);
    QLineEdit *toEdit = m_firstCompletionRequests.key(job);

    if (!toEdit)
        toEdit = m_secondCompletionRequests.key(job);

    if (!toEdit)
        return;

    // jobs are removed from QMap below
    Plugins::AddressbookJob *firstJob = m_firstCompletionRequests.value(toEdit);
    Plugins::AddressbookJob *secondJob = m_secondCompletionRequests.value(toEdit);

    if (job == secondJob) {
        // second job finished before first and first was started before second
        // so stop first because it has old data
        if (firstJob) {
            disconnect(firstJob, nullptr, this, nullptr);
            firstJob->stop();
            firstJob->deleteLater();
            firstJob = nullptr;
        }
        m_firstCompletionRequests.remove(toEdit);
        m_secondCompletionRequests.remove(toEdit);
    } else if (job == firstJob) {
        // first job finished, but if second is still running it will have new data, so do not stop it
        m_firstCompletionRequests.remove(toEdit);
    }

    QStringList contacts;

    for (int i = 0; i < completion.size(); ++i) {
        const Plugins::NameEmail &item = completion.at(i);
        contacts << Imap::Message::MailAddress::fromNameAndMail(item.name, item.email).asPrettyString();
    }

    if (contacts.isEmpty()) {
        m_completionReceiver = nullptr;
        m_completionPopup->close();
    } else {
        m_completionReceiver = toEdit;
        m_completionPopup->setUpdatesEnabled(false);
        QList<QAction *> acts = m_completionPopup->actions();
        Q_FOREACH(const QString &s, contacts)
            m_completionPopup->addAction(s)->setData(s);
        Q_FOREACH(QAction *act, acts) {
            m_completionPopup->removeAction(act);
            delete act;
        }
        if (m_completionPopup->isHidden())
            m_completionPopup->popup(toEdit->mapToGlobal(QPoint(0, toEdit->height())));
        m_completionPopup->setUpdatesEnabled(true);
    }
}

void ComposeWidget::completeRecipient(QAction *act)
{
    if (act->data().toString().isEmpty())
        return;
    m_completionReceiver->setText(act->data().toString());
    m_completionReceiver = nullptr;
    m_completionPopup->close();
}

bool ComposeWidget::eventFilter(QObject *o, QEvent *e)
{
    if (o == m_completionPopup) {
        if (!m_completionPopup->isVisible())
            return false;

        if (e->type() == QEvent::KeyPress || e->type() == QEvent::KeyRelease) {
            QKeyEvent *ke = static_cast<QKeyEvent*>(e);
            if (!(  ke->key() == Qt::Key_Up || ke->key() == Qt::Key_Down || // Navigation
                    ke->key() == Qt::Key_Escape || // "escape"
                    ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter)) { // selection
                Q_ASSERT(m_completionReceiver);
                QCoreApplication::sendEvent(m_completionReceiver, e);
                return true;
            }
        }
        return false;
    }

    if (o == ui->envelopeWidget)  {
        if (e->type() == QEvent::Wheel) {
            int v = ui->recipientSlider->value();
            if (static_cast<QWheelEvent*>(e)->angleDelta().y() > 0)
                --v;
            else
                ++v;
            // just QApplication::sendEvent(ui->recipientSlider, e) will cause a recursion if
            // ui->recipientSlider ignores the event (eg. because it would lead to an invalid value)
            // since ui->recipientSlider is child of ui->envelopeWidget
            // my guts tell me to not send events to children if it can be avoided, but its just a gut feeling
            ui->recipientSlider->setValue(v);
            e->accept();
            return true;
        }
        if (e->type() == QEvent::KeyPress && ui->envelopeWidget->hasFocus()) {
            scrollToFocus();
            QWidget *focus = QApplication::focusWidget();
            if (focus && focus != ui->envelopeWidget) {
                int key = static_cast<QKeyEvent*>(e)->key();
                if (!(key == Qt::Key_Tab || key == Qt::Key_Backtab)) // those alter the focus again
                    QApplication::sendEvent(focus, e);
            }
            return true;
        }
        if (e->type() == QEvent::Resize) {
            QResizeEvent *re = static_cast<QResizeEvent*>(e);
            if (re->size().height() != re->oldSize().height())
                calculateMaxVisibleRecipients();
            return false;
        }
        return false;
    }

    return false;
}


void ComposeWidget::slotAskForFileAttachment()
{
    static QUrl directory = QUrl::fromLocalFile(QDir::homePath());
    // KDE's file dialog also browses other computers through KIO; their files are fetched once chosen
    FileChooser::Request request;
    request.title = tr("Attach File...");
    request.mode = FileChooser::Mode::Files;
    request.folder = directory;
    request.fallbackOptions = QFileDialog::DontResolveSymlinks;
    const QList<QUrl> urls = FileChooser::choose(this, request);
    if (urls.isEmpty())
        return;
    directory = urls.constFirst().adjusted(QUrl::RemoveFilename);
    slotAttachFiles(urls);
}

void ComposeWidget::attachFromNextcloud()
{
    auto *browser = m_mainWindow->createNextcloudBrowser(int(NextcloudBrowserDialog::Mode::ChooseFiles), this);
    browser->setWindowTitle(i18nc("@title:window", "Attach from Nextcloud"));
    connect(browser, &NextcloudBrowserDialog::filesChosen, this, &ComposeWidget::attachNextcloudFiles);
    browser->addChooseButton(UiUtils::SymbolicIcon::fromTheme(QStringLiteral("insert-link")),
                             i18nc("@action:button", "Insert &Links"),
                             [this](const QString &accountId, const QList<Nextcloud::Entry> &files) {
                                 insertNextcloudLinks(accountId, files);
                             });
    browser->open();
}

void ComposeWidget::attachNextcloudFiles(const QString &accountId, const QList<Nextcloud::Entry> &files)
{
    auto composer = interactiveComposer();
    NextcloudTransfers *transfers = m_mainWindow->nextcloudTransfers();
    if (!composer || !transfers)
        return;
    const Nextcloud::Account account = m_mainWindow->nextcloud()->account(accountId);
    QStringList refused;
    for (const Nextcloud::Entry &file : files) {
        QString error;
        // The copy shows in the list as being fetched, and is not sent before it is complete
        const QString copy = composer->addRemoteFileAttachment(account.fileUrl(file.path), &error, false);
        if (copy.isEmpty()) {
            refused << i18nc("@info %1 is a file name, %2 the reason", "%1: %2", file.name, error);
            continue;
        }
        m_nextcloudCopies.insert(copy);
        const QString name = file.name;
        auto fail = [this, copy, name](const QString &message) {
            if (auto composer = interactiveComposer())
                composer->removeRemoteFileAttachment(copy);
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
                if (auto composer = interactiveComposer())
                    composer->setRemoteFileFetched(copy);
            },
            [this, copy, fail](const QString &message) {
                if (!m_nextcloudCopies.remove(copy))
                    return;
                fail(message);
            });
    }
    if (!refused.isEmpty())
        m_fetchNotice->showError(i18nc("@info %1 is a list of files with reasons", "Could not attach from Nextcloud: %1",
                                       refused.join(QLatin1String("; "))));
}

void ComposeWidget::insertNextcloudLinks(const QString &accountId, const QList<Nextcloud::Entry> &files)
{
    NextcloudTransfers *transfers = m_mainWindow->nextcloudTransfers();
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
        if (!urls.isEmpty()) {
            ui->mailText->insertPlainText(urls.join(QLatin1Char('\n')) + QLatin1Char('\n'));
            ui->mailText->setFocus();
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
        if (!problems.isEmpty())
            m_fetchNotice->showWarning(problems.join(QLatin1Char(' ')));
    });
}

void ComposeWidget::slotAttachFiles(QList<QUrl> urls)
{
    using namespace Composer::AttachmentRequests;
    auto composer = interactiveComposer();
    if (!composer)
        return;
    QStringList refused;
    for (const QUrl &url : std::as_const(urls)) {
        // The user chose these, like files named on the command line
        const Request request = resolve(url.toString(QUrl::FullyEncoded), Source::CommandLine);
        QString problem = request.problem;
        if (request.accepted() && !request.remote.isEmpty()) {
            QString error;
            if (composer->addRemoteFileAttachment(request.remote, &error).isEmpty())
                problem = error;
        } else if (request.accepted() && !composer->addFileAttachment(request.path)) {
            problem = i18nc("@info", "It cannot be read.");
        }
        if (!problem.isEmpty())
            refused << i18nc("@item %1 is a file, %2 why it was not attached", "%1: %2", displayUrl(url), problem);
    }
    if (!refused.isEmpty())
        m_remoteFetcher->reportRefused(refused);
}

void ComposeWidget::slotUpdateSignature()
{
    InhibitComposerDirtying inhibitor(this);
    QAbstractProxyModel *proxy = qobject_cast<QAbstractProxyModel*>(ui->sender->model());
    Q_ASSERT(proxy);
    QModelIndex proxyIndex = ui->sender->model()->index(ui->sender->currentIndex(), 0, ui->sender->rootModelIndex());

    if (!proxyIndex.isValid()) {
        // This happens when the settings dialog gets closed and the SenderIdentitiesModel reloads data from the on-disk cache
        return;
    }

    QString newSignature = proxy->mapToSource(proxyIndex).sibling(proxyIndex.row(),
                                                                  Composer::SenderIdentitiesModel::COLUMN_SIGNATURE)
            .data().toString();

    Composer::Util::replaceSignature(ui->mailText->document(), newSignature);
}

/** @short Massage the list of recipients so that they match the desired type of reply

In case of an error, the original list of recipients is left as is.
*/
/** @short The login address of the account this composer was opened for, which replies treat as the user's own */
QList<Imap::Message::MailAddress> ComposeWidget::ownLoginAddresses() const
{
    return m_accountSettings ? Composer::AccountIdentities::loginAddresses(*m_accountSettings)
                             : QList<Imap::Message::MailAddress>();
}

bool ComposeWidget::setReplyMode(const Composer::ReplyMode mode)
{
    if (!m_replyingToMessage.isValid())
        return false;

    // Determine the new list of recipients
    Composer::RecipientList list;
    if (!Composer::Util::replyRecipientList(mode, m_senderIdentities,
                                            m_replyingToMessage, list, ownLoginAddresses())) {
        return false;
    }

    while (!m_recipients.isEmpty())
        removeRecipient(0);

    Q_FOREACH(Composer::RecipientList::value_type recipient, list) {
        if (!recipient.second.hasUsefulDisplayName())
            recipient.second.name.clear();
        addRecipient(m_recipients.size(), recipient.first, recipient.second.asPrettyString());
    }

    updateRecipientList();

    switch (mode) {
    case Composer::REPLY_PRIVATE:
        m_actionReplyModePrivate->setChecked(true);
        break;
    case Composer::REPLY_ALL_BUT_ME:
        m_actionReplyModeAllButMe->setChecked(true);
        break;
    case Composer::REPLY_ALL:
        m_actionReplyModeAll->setChecked(true);
        break;
    case Composer::REPLY_LIST:
        m_actionReplyModeList->setChecked(true);
        break;
    }

    m_replyModeButton->setText(m_replyModeActions->checkedAction()->text());
    m_replyModeButton->setIcon(m_replyModeActions->checkedAction()->icon());

    ui->mailText->setFocus();

    return true;
}

/** local draft serializaton:
 * Version (int)
 * Whether this draft was stored explicitly (bool)
 * The sender (QString)
 * The ID of the account which sends the message (QString, since version 5)
 * Amount of recipients (int)
 * n * (RecipientKind ("int") + recipient (QString))
 * Subject (QString)
 * The message text (QString)
 */

void ComposeWidget::saveDraft(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return; // TODO: error message?
    file.write(draftData(m_explicitDraft));
    file.close();
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
}

QByteArray ComposeWidget::draftData(bool explicitDraft)
{
    constexpr int impresarioDraftVersion = 5;

    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_4_6);
    stream << impresarioDraftVersion << explicitDraft << ui->sender->currentText() << m_accountId;
    stream << (qint32)m_recipients.count();
    for (auto i = 0; i < m_recipients.count(); ++i) {
        stream << m_recipients.at(i).first->itemData(m_recipients.at(i).first->currentIndex()).toInt();
        stream << m_recipients.at(i).second->text();
    }
    stream << m_composer->timestamp() << m_inReplyTo << m_references;
    stream << m_actionInReplyTo->isChecked();
    stream << ui->subject->text();
    stream << ui->mailText->toPlainText();
    // we spare attachments
    // a) serializing isn't an option, they could be HUUUGE
    // b) storing urls only works for urls
    // c) the data behind the url or the url validity might have changed
    // d) nasty part is writing mails - DnD a file into it is not a problem
    return data;
}

/**
 * When loading a draft we omit the present autostorage (content is replaced anyway) and make
 * the loaded path the autosave path, so all further automatic storage goes into the present
 * draft file
 */

void ComposeWidget::loadDraft(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;

    if (m_autoSavePath != path) {
        QFile::remove(m_autoSavePath);
        m_autoSavePath = path;
    }

    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_4_6);
    QString string;
    int version;
    stream >> version;
    stream >> m_explicitDraft;
    stream >> string; // sender

    QString accountId;
    if (version >= 5)
        stream >> accountId;
    // The identities to pick the sender from are those of the draft's account
    if (!accountId.isEmpty() && !setAccount(accountId)) {
        m_accountProblem = i18nc("@info", "The account this draft was written from no longer exists, so it is sent from %1.",
                                 m_mainWindow->accountName(m_accountId));
    }

    int senderIndex = ui->sender->findText(string);
    if (senderIndex != -1) {
        ui->sender->setCurrentIndex(senderIndex);
    } else {
        ui->sender->setEditText(string);
    }
    m_draftSender = string;

    qint32 recipientCount;
    if (version >= 4) {
        stream >> recipientCount;
    } else {
        int r;
        stream >> r;
        recipientCount = r;
    }

    for (auto i = 0; i < recipientCount; ++i) {
        int kind;
        stream >> kind >> string;
        if (!string.isEmpty())
            addRecipient(i, static_cast<Composer::RecipientKind>(kind), string);
    }
    if (version >= 2) {
        QDateTime timestamp;
        stream >> timestamp >> m_inReplyTo >> m_references;
        interactiveComposer()->setTimestamp(timestamp);
        if (!m_inReplyTo.isEmpty()) {
            m_markButton->show();
            // FIXME: in-reply-to's validitiy isn't the best check for showing or not showing the reply mode.
            // For eg: consider cases of mailto, forward, where valid in-reply-to won't mean choice of reply modes.
            m_replyModeButton->show();

            m_actionReplyModeAll->setEnabled(false);
            m_actionReplyModeAllButMe->setEnabled(false);
            m_actionReplyModeList->setEnabled(false);
            m_actionReplyModePrivate->setEnabled(false);
            markReplyModeHandpicked();

            // We do not have the message index at this point, but we can at least show the Message-Id here
            QStringList inReplyTo;
            Q_FOREACH(auto item, m_inReplyTo) {
                // There's no HTML escaping to worry about
                inReplyTo << QLatin1Char('<') + QString::fromUtf8(item.constData()) + QLatin1Char('>');
            }
            m_actionInReplyTo->setToolTip(tr("This mail will be marked as a response<hr/>%1").arg(
                                              inReplyTo.join(tr("<br/>")).toHtmlEscaped()
                                              ));
            if (version == 2) {
                // it is always marked as a reply in v2
                m_actionInReplyTo->trigger();
            }
        }
    }
    if (version >= 3) {
        bool replyChecked;
        stream >> replyChecked;
        // Got to use trigger() so that the default action of the QToolButton is updated
        if (replyChecked) {
            m_actionInReplyTo->trigger();
        } else {
            m_actionStandalone->trigger();
        }
    }
    stream >> string;
    ui->subject->setText(string);
    stream >> string;
    ui->mailText->setPlainText(string);
    m_saveState->setMessageUpdated(false); // this is now the most up-to-date one
    file.close();
    // The outbox brought this message back because the server refused it
    QFile reason(path + QLatin1String(Composer::Outbox::reasonSuffix));
    m_refusalProblem = reason.open(QIODevice::ReadOnly)
        ? i18nc("@info server's reason", "The server refused this message: %1",
              QString::fromUtf8(reason.readAll()).trimmed())
        : QString();
    updateAccountWarning();
}

/** @short The account which the draft at @p path was written from, or an empty string for older drafts */
QString ComposeWidget::draftAccountId(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_4_6);
    int version = 0;
    bool explicitDraft = false;
    QString sender, accountId;
    stream >> version >> explicitDraft >> sender;
    if (version >= 5)
        stream >> accountId;
    return stream.status() == QDataStream::Ok ? accountId : QString();
}

void ComposeWidget::autoSaveDraft()
{
    if (m_saveState->updated()) {
        m_saveState->setMessageUpdated(false);
        saveDraft(m_autoSavePath);
    }
}

void ComposeWidget::saveDraftNow()
{
    if (!m_sentMail)
        autoSaveDraft();
}

void ComposeWidget::setMessageUpdated()
{
    m_saveState->setMessageUpdated(true);
    m_saveState->setMessageEverEdited(true);
}

void ComposeWidget::updateWindowTitle()
{
    if (ui->subject->text().isEmpty()) {
        setWindowTitle(tr("Compose Mail"));
    } else {
        setWindowTitle(tr("%1 - Compose Mail").arg(ui->subject->text()));
    }
}

void ComposeWidget::toggleReplyMarking()
{
    (m_actionInReplyTo->isChecked() ? m_actionStandalone : m_actionInReplyTo)->trigger();
}

void ComposeWidget::updateReplyMarkingAction()
{
    auto action = m_markAsReply->checkedAction();
    m_actionToggleMarking->setText(action->text());
    m_actionToggleMarking->setIcon(action->icon());
    m_actionToggleMarking->setToolTip(action->toolTip());
}
}
