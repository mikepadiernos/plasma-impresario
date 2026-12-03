/* Copyright (C) 2006 - 2016 Jan Kundrát <jkt@kde.org>
   Copyright (C) 2014        Luke Dashjr <luke+trojita@dashjr.org>
   Copyright (C) 2012        Mohammed Nafees <nafees.technocool@gmail.com>
   Copyright (C) 2013        Pali Rohár <pali.rohar@gmail.com>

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
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDataWidgetMapper>
#include <QDialogButtonBox>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QInputDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QTabWidget>
#include <QToolTip>
#include <QVBoxLayout>
#include "SettingsDialog.h"
#include "ColoredItemDelegate.h"
#include "Common/InvokeMethod.h"
#include "Common/PortNumbers.h"
#include "Common/SettingsNames.h"
#include "Composer/AccountIdentities.h"
#include "Gui/HeaderInputGuard.h"
#include "Gui/InlineNotificationBar.h"
#include "Gui/StartAfterLogin.h"
#include "Gui/ThemeGroup.h"
#include "Gui/Util.h"
#include "Gui/Window.h"
#include "Imap/Model/AccountCapabilities.h"
#include "Imap/Model/ImapAccess.h"
#include "MSA/Account.h"
#include "Jmap/Settings.h"
#include "Pop3/FetchJob.h"
#include "OAuth/OAuth.h"
#include "Plugins/AddressbookPlugin.h"
#include "Plugins/PasswordPlugin.h"
#include "Plugins/PluginManager.h"
#include "UiUtils/BackgroundRunning.h"
#include "UiUtils/DesktopFeedback.h"
#include "UiUtils/MailSafetySettings.h"
#include "UiUtils/PlasmaSearch.h"
#include "UiUtils/IconLoader.h"
#include "SettingsOAuthControls.h"
#include "UiUtils/MailStatus.h"
#include "UiUtils/PasswordWatcher.h"
#include "UiUtils/ServerDiscovery.h"
#include "UiUtils/SettingsSchema.h"
#include "UiUtils/SettingsStore.h"
#include "SettingsFieldProblem.h"
#include "SettingsGroups.h"
#include "SettingsSearchField.h"
#include <KConfigGroup>
#include <KDirWatch>
#include <KLocalizedString>
#include <KPageWidget>
#include <QAbstractItemView>
#include <KSharedConfig>
#include "ShortcutHandler/ShortcutHandler.h"

namespace Gui
{

QString SettingsDialog::warningStyleSheet()
{
    return Util::cssWarningBorder() + QStringLiteral("font-weight: bold;");
}

/** @short Check a text field which the page needs for being non empty. If it is empty, mark the field and say so; a
 * field the page does not need is unmarked. Returns whether there is a problem. */
bool checkProblemWithEmptyTextField(QLineEdit *field, const QString &message, bool required = true)
{
    if (required && field->text().isEmpty()) {
        Gui::SettingsFieldProblem::show(field, message);
        return true;
    }
    Gui::SettingsFieldProblem::clear(field);
    return false;
}

SettingsDialog::SettingsDialog(MainWindow *parent, Scope scope, Composer::SenderIdentitiesModel *sharedIdentities,
        Composer::SenderIdentitiesModel *accountIdentities, Imap::Mailbox::FavoriteTagsModel *favoriteTagsModel,
        QSettings *settings):
    QDialog(parent), mainWindow(parent), m_scope(scope), m_accountSettings(parent->accountSettings()),
        m_senderIdentities(sharedIdentities), m_accountIdentities(accountIdentities),
        m_favoriteTags(favoriteTagsModel), m_settings(settings)
{
    setWindowTitle(scope == Scope::Account ? i18nc("@title:window", "Account Settings")
                                           : i18nc("@title:window", "Settings"));

    QVBoxLayout *layout = new QVBoxLayout(this);

    if (scope == Scope::Account) {
        m_accountHeader = new QLabel(this);
        m_accountHeader->setObjectName(QStringLiteral("accountSettingsScope"));
        m_accountHeader->setWordWrap(true);
        m_accountHeader->setTextFormat(Qt::PlainText);
        layout->addWidget(m_accountHeader);
        setAccountName(QString());
        stack = new QTabWidget(this);
        layout->addWidget(stack);
        stack->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::MinimumExpanding);
        addPage(new IdentitiesPage(this, *m_accountSettings, *m_settings, m_accountIdentities, m_senderIdentities),
                i18nc("@title:tab", "I&dentities"), m_accountSettings);
        const Imap::AccountProtocol protocol = Imap::AccountCapabilities::forAccount(*m_accountSettings).protocol();
        JmapPage *jmapPage = nullptr;
        if (protocol == Imap::AccountProtocol::Pop3) {
            // The mail is on this computer already, so there is no cache to configure
            addPage(new Pop3Page(this, *m_accountSettings), i18nc("@title:tab", "&POP3"), m_accountSettings);
        } else if (protocol == Imap::AccountProtocol::Jmap) {
            // The synchronized copy is the account's whole mail on this computer, so there is no cache either
            jmapPage = new JmapPage(this, *m_accountSettings);
            addPage(jmapPage, i18nc("@title:tab", "&JMAP"), m_accountSettings);
        } else {
            m_imapPage = new ImapPage(this, *m_accountSettings);
            addPage(m_imapPage, tr("I&MAP"), m_accountSettings);
            addPage(new CachePage(this, *m_accountSettings), tr("&Offline"), m_accountSettings);
        }
        auto *outgoing = new OutgoingPage(this, *m_accountSettings);
        addPage(outgoing, tr("&SMTP"), m_accountSettings);
        if (jmapPage) {
            outgoing->setJmapSending(jmapPage->sendsThroughJmap());
            connect(jmapPage, &JmapPage::sendingChanged, outgoing, &OutgoingPage::setJmapSending);
        }
    } else {
        m_pageWidget = new KPageWidget(this);
        m_pageWidget->setObjectName(QStringLiteral("settingsGroups"));
        m_pageWidget->setFaceType(KPageView::List);
        layout->addWidget(m_pageWidget);
        addApplicationGroups();
        // KPageView leaves its group list without a name for screen readers
        if (auto *groups = m_pageWidget->findChild<QAbstractItemView *>()) {
            groups->setObjectName(QStringLiteral("settingsGroupList"));
            groups->setAccessibleName(i18nc("@label accessible name", "Settings groups"));
        }
        // Finds a group by the text of its options too, rather than KPageView's own search
        auto *search = new SettingsSearchField(m_pageWidget, this);
        if (!search->isInPageView())
            layout->insertWidget(0, search);
    }

    m_saveNotice = new Gui::InlineNotificationBar(this);
    m_saveNotice->setObjectName(QStringLiteral("settingsSaveNotice"));
    layout->addWidget(m_saveNotice);
    if (scope == Scope::Application) {
        // Settings saved by this dialog are compared with the file, so that a change made outside shows up
        m_config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
        rebaseline();
        // KConfigWatcher only reports writes made with KConfigBase::Notify, and KConfig saves by replacing the file, so
        // the folder is watched; checkConfigChanged() compares the file itself
        m_fileWatcher = new KDirWatch(this);
        m_fileWatcher->addDir(
            QFileInfo(UiUtils::SettingsSaving::filePath(*m_config)).absolutePath(), KDirWatch::WatchFiles);
        connect(m_fileWatcher, &KDirWatch::dirty, this, &SettingsDialog::checkConfigChanged);
        m_changeNotice = new Gui::InlineNotificationBar(this);
        m_changeNotice->setObjectName(QStringLiteral("settingsChangeNotice"));
        layout->insertWidget(0, m_changeNotice);
    }

    QDialogButtonBox::StandardButtons standardButtons = QDialogButtonBox::Save | QDialogButtonBox::Cancel;
    // Saving account settings reconnects the account, whose connection the open tabs use, so only Save closes them
    if (scope == Scope::Application)
        standardButtons |= QDialogButtonBox::Apply;
    buttons = new QDialogButtonBox(standardButtons, Qt::Horizontal, this);
    if (scope == Scope::Account) {
        buttons->button(QDialogButtonBox::Save)
            ->setToolTip(i18nc("@info:tooltip", "Save the changes on every tab and close"));
        buttons->button(QDialogButtonBox::Cancel)
            ->setToolTip(i18nc("@info:tooltip", "Close without saving the changes on any tab"));
    } else {
        buttons->button(QDialogButtonBox::Save)
            ->setToolTip(i18nc("@info:tooltip", "Save the changes on every page and close"));
        buttons->button(QDialogButtonBox::Cancel)
            ->setToolTip(i18nc("@info:tooltip",
                "Close without saving the changes made since the last Save or Apply; changes marked as saved at "
                "once stay"));
        QPushButton *applyButton = buttons->button(QDialogButtonBox::Apply);
        applyButton->setToolTip(
            i18nc("@info:tooltip", "Save the changes on every page and keep the dialog open; Cancel then keeps them"));
        connect(applyButton, &QPushButton::clicked, this, &SettingsDialog::apply);
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
    layout->addWidget(buttons);

    EMIT_LATER_NOARG(this, reloadPasswordsRequested);
}

SettingsDialog::~SettingsDialog() = default;

void SettingsDialog::addApplicationGroups()
{
    using UiUtils::SettingsSchema::Group;
    m_context = std::make_unique<SettingsContext>(mainWindow->settingsContext());
    m_context->showGroup = [this](UiUtils::SettingsSchema::Group group) {
        if (KPageWidgetItem *item = m_groupItems.value(UiUtils::SettingsSchema::groupId(group)))
            m_pageWidget->setCurrentPage(item);
    };
    resize(900, 640);

    // The groups show the widgets of these pages, which still load and save them
    auto *general = new GeneralPage(this, *m_settings);
    general->hide();
    registerPage(general, m_settings);
    delete general->widget()->layout();
    if (auto *line = general->findChild<QWidget *>(QStringLiteral("line")))
        line->hide();
    auto *favoriteTags = new FavoriteTagsPage(this, *m_settings, m_favoriteTags);
    registerPage(favoriteTags, m_settings);

    const SettingsContext &context = *m_context;
    ThemeGroup *themes = nullptr;
    WorkspacesGroup *workspaces = nullptr;
    const QList<std::tuple<SettingsGroupPage *, QString, QString>> groups {
        {new GeneralGroup(general, context, this), i18nc("@title:group of settings", "General"),
            QStringLiteral("preferences-system")},
        {new AccountsGroup(context, this), i18nc("@title:group of settings", "Accounts"),
            QStringLiteral("system-users")},
        {new AppearanceGroup(favoriteTags, context, this), i18nc("@title:group of settings", "Appearance"),
            QStringLiteral("preferences-desktop-theme-global")},
        {themes = new ThemeGroup(context, this), i18nc("@title:group of settings", "Themes"),
            QStringLiteral("preferences-desktop-color")},
        {new ReadingGroup(general, context, this), i18nc("@title:group of settings", "Reading"),
            QStringLiteral("mail-read")},
        {new CompositionGroup(general, context, this), i18nc("@title:group of settings", "Composition"),
            QStringLiteral("mail-message-new")},
        {new PrivacyGroup(general, context, this), i18nc("@title:group of settings", "Privacy"),
            QStringLiteral("preferences-security")},
        {new NotificationsGroup(general, context, this), i18nc("@title:group of settings", "Notifications"),
            QStringLiteral("preferences-desktop-notification")},
        {new SearchGroup(context, this), i18nc("@title:group of settings", "Search"),
            QStringLiteral("edit-find")},
        {new IntegrationsGroup(context, this), i18nc("@title:group of settings", "Integrations"),
            QStringLiteral("applications-office")},
        {workspaces = new WorkspacesGroup(context, this), i18nc("@title:group of settings", "Workspaces"),
            QStringLiteral("activities")},
        {new KeyboardGroup(context, this), i18nc("@title:group of settings", "Keyboard"),
            QStringLiteral("preferences-desktop-keyboard")},
    };
    // A workspace's option reset on the Themes page is saved with the Workspaces group, which would write it back
    themes->setWorkspaces([workspaces]() { return workspaces->workspaces(); },
                          [workspaces](const UiUtils::Workspaces::Workspace &changed) {
                              workspaces->updateWorkspace(changed);
                          });

    const QString last = KSharedConfig::openStateConfig()->group(QStringLiteral("SettingsDialog"))
                             .readEntry("LastGroup", QString());
    KPageWidgetItem *current = nullptr;
    for (const auto &[page, title, icon] : groups) {
        registerPage(page, m_settings);
        auto *item = m_pageWidget->addPage(page, title);
        item->setIcon(UiUtils::loadIcon(icon));
        const QString id = UiUtils::SettingsSchema::groupId(page->group());
        item->setProperty("groupId", id);
        m_groupItems.insert(id, item);
        if (id == last)
            current = item;
    }
    if (current)
        m_pageWidget->setCurrentPage(current);
    connect(m_pageWidget, &KPageWidget::currentPageChanged, this, [](KPageWidgetItem *item) {
        if (!item)
            return;
        KConfigGroup state = KSharedConfig::openStateConfig()->group(QStringLiteral("SettingsDialog"));
        state.writeEntry("LastGroup", item->property("groupId").toString());
    });
}

SettingsDialog::Scope SettingsDialog::scope() const
{
    return m_scope;
}

void SettingsDialog::setAccountName(const QString &name)
{
    if (!m_accountHeader)
        return;
    setWindowTitle(name.isEmpty() ? i18nc("@title:window", "Account Settings")
                                  : i18nc("@title:window %1 is the account name", "Account Settings: %1", name));
    const QString text = name.isEmpty()
        ? i18nc("@info",
              "These settings apply only to this account. Settings for the whole application are in "
              "Application › Settings…, whose Accounts page also sets reading settings for this account "
              "and its folders.")
        : i18nc("@info %1 is the account name",
              "These settings apply only to the account %1. Settings for the whole application are in "
              "Application › Settings…, whose Accounts page also sets reading settings for this account "
              "and its folders.",
              name);
    m_accountHeader->setText(text);
    m_accountHeader->setAccessibleName(text);
}

void SettingsDialog::setOriginalPlugins(const QString &passwordPlugin, const QString &addressBookPlugin,
                                        const QString &spellcheckerPlugin)
{
    m_originalPasswordPlugin = passwordPlugin;
    m_originalAddressbookPlugin = addressBookPlugin;
    m_originalSpellcheckerPlugin = spellcheckerPlugin;
}

void SettingsDialog::adjustSizeToScrollAreas()
{
    if (!stack)
        return;
    QScrollArea *area = qobject_cast<QScrollArea*>(sender());
    Q_ASSERT(area && area->widget());

    // task #A: figure the "minimum" size for the tabwidget

    // #A.1: search scrollareas and align their size to their content
    // update size of the widget in the tabbed scrollarea
    area->widget()->adjustSize();

    // figure the size demand of this scroll area (content + margins)
    const auto margins = area->contentsMargins();
    QSize minSize(area->widget()->size() + QSize(margins.left() + margins.right(), margins.top() + margins.bottom()));

    // TODO: clamp this to 640x480 or QDesktopWidget::availableGeometry() dependent?

    // do not shrink (prevent nasty size jumps for no reason)
    minSize.setWidth(qMax(area->width(), minSize.width()));
    minSize.setHeight(qMax(area->height(), minSize.height()));

    // task #B: find the QStackedWidget inside the QTabWidget to determine its margins
    const QObjectList children = stack->children();
    for (const QObject *o : children) {
        if (const QStackedWidget *actualStack = qobject_cast<const QStackedWidget*>(o)) {
            minSize.setWidth(minSize.width() + stack->width() - actualStack->width());
            minSize.setHeight(minSize.height() + stack->height() - actualStack->height());
            break;
        }
    }

    // task #C: convince the dialog to the new size
    // #C.1: arrest the tabwidget
    stack->setMinimumSize(minSize);
    // #C.2: force a relayout of the dialog (do NOT use "adjustSize", which may still shrink)
    layout()->activate();
    // #C.3: release the tabwidget minimum size
    stack->setMinimumSize(QSize(0, 0));
}

Plugins::PluginManager *SettingsDialog::pluginManager()
{
    return mainWindow->pluginManager();
}

Imap::ImapAccess *SettingsDialog::imapAccess()
{
    return mainWindow->imapAccess();
}

void SettingsDialog::accept()
{
    savePages(AfterSaving::Close);
}

void SettingsDialog::apply()
{
    savePages(AfterSaving::StayOpen);
}

void SettingsDialog::savePages(AfterSaving after)
{
    // Still waiting for a page, such as for a password being stored
    if (!m_savingPages.isEmpty())
        return;
    for (ConfigurationWidgetInterface *page : std::as_const(pages)) {
        if (!page->checkValidity()) {
            showProblemPage(page);
            return;
        }
    }
    m_afterSaving = after;

#ifndef Q_OS_WIN
    // Try to wour around QSettings' inability to set umask for its file access. We don't want to set umask globally.
    QFile settingsFile(m_settings->fileName());
    settingsFile.setPermissions(QFile::ReadUser | QFile::WriteUser);
    QFile accountFile(m_accountSettings->fileName());
    accountFile.setPermissions(QFile::ReadUser | QFile::WriteUser);
#endif

    m_focusBeforeSaving = focusWidget();
    buttons->setEnabled(false);
    for (ConfigurationWidgetInterface *page : std::as_const(pages)) {
        page->asWidget()->setEnabled(false);
        m_savingPages.insert(page->asWidget());
    }

    m_askingPages = true;
    for (ConfigurationWidgetInterface *page : std::as_const(pages)) {
        page->save(*m_pageSettings.value(page));
    }
    // Only now do the settings say whether the SMTP page uses a sign-in made on the IMAP page
    if (m_imapPage)
        m_imapPage->finish(*m_accountSettings);

    m_settings->sync();
    m_accountSettings->sync();
#ifndef Q_OS_WIN
    settingsFile.setPermissions(QFile::ReadUser | QFile::WriteUser);
    accountFile.setPermissions(QFile::ReadUser | QFile::WriteUser);
#endif
    m_saveFailures = saveFailures();
    m_askingPages = false;
    if (m_savingPages.isEmpty())
        finishSaving();
}

void SettingsDialog::pageSaved()
{
    // A page saying so outside of Save or Apply, or twice, is not waited for
    if (!m_savingPages.remove(sender()))
        return;
    if (m_savingPages.isEmpty() && !m_askingPages)
        finishSaving();
}

void SettingsDialog::finishSaving()
{
    QStringList passwordFailures;
    for (ConfigurationWidgetInterface *page : std::as_const(pages)) {
        QString message;
        if (page->passwordFailures(message)) {
            passwordFailures << message;
        }
    }
    if (!passwordFailures.isEmpty()) {
        Gui::Util::messageBoxWarning(this, tr("Saving passwords failed"),
                                     tr("<p>Couldn't save passwords. These were the error messages:</p>\n<p>%1</p>")
                                     .arg(passwordFailures.join(QStringLiteral("<br/>"))));
    }

    buttons->setEnabled(true);
    for (ConfigurationWidgetInterface *page : std::as_const(pages))
        page->asWidget()->setEnabled(true);
    if (!m_saveFailures.isEmpty()) {
        // Nothing is applied or closed, so the changes stay for another try
        m_saveNotice->showError(m_saveFailures.join(QLatin1Char(' ')));
        if (m_focusBeforeSaving)
            m_focusBeforeSaving->setFocus();
        return;
    }
    m_saveNotice->dismiss();
    if (m_config) {
        rebaseline();
        m_changeNotice->dismiss();
    }
    if (m_afterSaving == AfterSaving::Close) {
        QDialog::accept();
        return;
    }
    if (m_focusBeforeSaving)
        m_focusBeforeSaving->setFocus();
    // Cancel goes back to what is saved now, not to the plugins chosen when the dialog opened
    setOriginalPlugins(
        pluginManager()->passwordPlugin(), pluginManager()->addressbookPlugin(), pluginManager()->spellcheckerPlugin());
    emit applied();
}

void SettingsDialog::reject()
{
    // The changes were performed on the live data, so we have to make sure they are discarded when user cancels
#define HANDLE_PLUGIN(LOWERCASE, UPPERCASE) \
    if (!m_original##UPPERCASE##Plugin.isEmpty() && pluginManager()->LOWERCASE##Plugin() != m_original##UPPERCASE##Plugin) { \
        pluginManager()->set##UPPERCASE##Plugin(m_original##UPPERCASE##Plugin); \
    }
    HANDLE_PLUGIN(addressbook, Addressbook)
    HANDLE_PLUGIN(password, Password)
    HANDLE_PLUGIN(spellchecker, Spellchecker)
#undef HANDLE_PLUGIN
    // Such as a previewed appearance
    for (ConfigurationWidgetInterface *page : std::as_const(pages)) {
        if (auto *group = dynamic_cast<SettingsGroupPage *>(page))
            group->discardChanges();
    }
    m_senderIdentities->loadFromSettings(*m_settings);
    m_accountIdentities->loadFromSettings(*m_accountSettings);
    m_favoriteTags->loadFromSettings(*m_settings);
    if (m_imapPage)
        m_imapPage->finish(*m_accountSettings);
    discardUnsavedConfig();
    QDialog::reject();
}

bool SettingsDialog::reloadRequested() const
{
    return m_reloadRequested;
}

void SettingsDialog::showProblemPage(ConfigurationWidgetInterface *page)
{
    QWidget *widget = page->asWidget();
    QLineEdit *problem = Gui::SettingsFieldProblem::firstProblem(widget);
    if (stack) {
        stack->setCurrentWidget(widget);
    } else if (m_pageWidget && problem) {
        // Each group is a page of its own, so the group which holds the problem is shown
        KPageWidgetItem *group = nullptr;
        for (QWidget *parent = problem; parent && !group; parent = parent->parentWidget()) {
            for (KPageWidgetItem *item : std::as_const(m_groupItems)) {
                if (item->widget() == parent) {
                    group = item;
                    break;
                }
            }
        }
        if (group)
            m_pageWidget->setCurrentPage(group);
    }
    if (problem)
        problem->setFocus();
}

QStringList SettingsDialog::saveFailures()
{
    using UiUtils::SettingsSaving::Failure;
    QStringList failures;
    const auto check = [&failures](Failure failure, const QString &fileName) {
        if (failure != Failure::None)
            failures << UiUtils::SettingsSaving::message(failure, fileName);
    };
    check(UiUtils::SettingsSaving::failure(m_settings->status(), m_settings->fileName()), m_settings->fileName());
    if (m_scope == Scope::Account)
        check(UiUtils::SettingsSaving::failure(m_accountSettings->status(), m_accountSettings->fileName()),
            m_accountSettings->fileName());
    if (m_config) {
        const QString fileName = UiUtils::SettingsSaving::filePath(*m_config);
        const auto configFailure = UiUtils::SettingsSaving::failure(m_config->sync(), fileName);
        m_configPending = configFailure != Failure::None;
        check(configFailure, fileName);
    }
    return failures;
}

void SettingsDialog::rebaseline()
{
    if (auto now = UiUtils::SettingsSaving::snapshot(UiUtils::SettingsSaving::filePath(*m_config)))
        m_configSnapshot = std::move(*now);
}

void SettingsDialog::checkConfigChanged()
{
    const auto now = UiUtils::SettingsSaving::snapshot(UiUtils::SettingsSaving::filePath(*m_config));
    if (!now || !m_configSnapshot)
        return;
    // The values this dialog wrote are not reported, so the notice is only for a change from outside
    if (UiUtils::SettingsSaving::externalChanges(*m_configSnapshot, *now, *m_config).isEmpty())
        return;
    m_changeNotice->showWarning(
        i18nc("@info",
            "Settings were changed outside this dialog. Reload discards the unsaved changes made here and shows "
            "the saved values. Keep My Changes keeps them, and Save then replaces the values changed outside."),
        {{i18nc("@action:button", "Reload"), QStringLiteral("view-refresh"), QStringLiteral("settingsChangeReload"),
             [this]() { reloadConfig(); }},
            {i18nc("@action:button", "Keep My Changes"), QString(), QStringLiteral("settingsChangeKeep"),
                [this]() { keepMyChanges(); }}});
}

void SettingsDialog::keepMyChanges()
{
    rebaseline();
    m_changeNotice->dismiss();
}

void SettingsDialog::reloadConfig()
{
    m_reloadRequested = true;
    discardUnsavedConfig();
    reject();
}

void SettingsDialog::discardUnsavedConfig()
{
    if (!m_config)
        return;
    // reparseConfiguration() syncs pending values first, so a failed save's values are marked clean before the file is
    // read
    if (m_configPending) {
        m_config->markAsClean();
        m_configPending = false;
    }
    m_config->reparseConfiguration();
}

template <typename Page>
void SettingsDialog::addPage(Page *page, const QString &title, QSettings *pageSettings)
{
    stack->addTab(page->asWidget(), title);
    registerPage(page, pageSettings);
}

template <typename Page>
void SettingsDialog::registerPage(Page *page, QSettings *pageSettings)
{
    m_pageSettings.insert(page, pageSettings);
    connect(page, &Page::saved, this, &SettingsDialog::pageSaved);
    connect(page, &Page::widgetsUpdated, this, &SettingsDialog::adjustSizeToScrollAreas);
    QMetaObject::invokeMethod(page->asWidget(), "updateWidgets", Qt::QueuedConnection);
    pages << page;
}

FavoriteTagsPage::FavoriteTagsPage(SettingsDialog *parent, QSettings &s, Imap::Mailbox::FavoriteTagsModel *favoriteTagsModel):
    QScrollArea(parent), Ui_FavoriteTagsPage(), m_favoriteTagsModel(favoriteTagsModel), m_parent(parent)
{
    Ui_FavoriteTagsPage::setupUi(this);
    Q_ASSERT(m_favoriteTagsModel);
    moveUpButton->setIcon(UiUtils::loadIcon(QStringLiteral("go-up")));
    moveDownButton->setIcon(UiUtils::loadIcon(QStringLiteral("go-down")));
    tagTableView->setModel(m_favoriteTagsModel);
    tagTableView->setItemDelegate(new ColoredItemDelegate(this));
    tagTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tagTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tagTableView->setGridStyle(Qt::NoPen);
    tagTableView->resizeRowsToContents();
    tagTableView->horizontalHeader()->setStretchLastSection(true);
    // show tag name in color instead
    tagTableView->hideColumn(Imap::Mailbox::FavoriteTagsModel::COLUMN_COLOR);

    connect(tagTableView, &QAbstractItemView::clicked, this, &FavoriteTagsPage::updateWidgets);
    connect(tagTableView, &QAbstractItemView::doubleClicked, this, &FavoriteTagsPage::editButtonClicked);
    connect(m_favoriteTagsModel, &QAbstractItemModel::modelReset, this, &FavoriteTagsPage::updateWidgets);
    connect(m_favoriteTagsModel, &QAbstractItemModel::rowsInserted, this, &FavoriteTagsPage::updateWidgets);
    connect(m_favoriteTagsModel, &QAbstractItemModel::rowsRemoved, this, &FavoriteTagsPage::updateWidgets);
    connect(m_favoriteTagsModel, &QAbstractItemModel::dataChanged, this, &FavoriteTagsPage::updateWidgets);
    connect(moveUpButton, &QAbstractButton::clicked, this, [this](){ FavoriteTagsPage::moveTagBy(-1); });
    connect(moveDownButton, &QAbstractButton::clicked, this, [this](){ FavoriteTagsPage::moveTagBy(1); });
    connect(addButton, &QAbstractButton::clicked, this, &FavoriteTagsPage::addButtonClicked);
    connect(editButton, &QAbstractButton::clicked, this, &FavoriteTagsPage::editButtonClicked);
    connect(deleteButton, &QAbstractButton::clicked, this, &FavoriteTagsPage::deleteButtonClicked);

    updateWidgets();
}

void FavoriteTagsPage::updateWidgets()
{
    bool enabled = tagTableView->currentIndex().isValid();
    deleteButton->setEnabled(enabled);
    editButton->setEnabled(enabled);
    bool upEnabled = m_favoriteTagsModel->rowCount() > 0 && tagTableView->currentIndex().row() > 0;
    bool downEnabled = m_favoriteTagsModel->rowCount() > 0 && tagTableView->currentIndex().isValid() &&
            tagTableView->currentIndex().row() < m_favoriteTagsModel->rowCount() - 1;
    moveUpButton->setEnabled(upEnabled);
    moveDownButton->setEnabled(downEnabled);

    tagTableView->resizeColumnToContents(Imap::Mailbox::FavoriteTagsModel::COLUMN_INDEX);
    tagTableView->resizeColumnToContents(Imap::Mailbox::FavoriteTagsModel::COLUMN_NAME);

    emit widgetsUpdated();
}

void FavoriteTagsPage::moveTagBy(const int offset)
{
    int from = tagTableView->currentIndex().row();
    int to = tagTableView->currentIndex().row() + offset;

    m_favoriteTagsModel->moveTag(from, to);
    updateWidgets();
}

void FavoriteTagsPage::addButtonClicked()
{
    m_favoriteTagsModel->appendTag(Imap::Mailbox::ItemFavoriteTagItem());
    tagTableView->setCurrentIndex(m_favoriteTagsModel->index(m_favoriteTagsModel->rowCount() - 1, 0));
    EditFavoriteTag *dialog = new EditFavoriteTag(this, m_favoriteTagsModel, tagTableView->currentIndex());
    dialog->setDeleteOnReject();
    dialog->setWindowTitle(tr("Add New Tag"));
    dialog->show();
    updateWidgets();
}

void FavoriteTagsPage::editButtonClicked()
{
    EditFavoriteTag *dialog = new EditFavoriteTag(this, m_favoriteTagsModel, tagTableView->currentIndex());
    dialog->setWindowTitle(tr("Edit Tag"));
    dialog->show();
}

void FavoriteTagsPage::deleteButtonClicked()
{
    Q_ASSERT(tagTableView->currentIndex().isValid());
    m_favoriteTagsModel->removeTagAt(tagTableView->currentIndex().row());
    updateWidgets();
}

void FavoriteTagsPage::save(QSettings &s)
{
    m_favoriteTagsModel->saveToSettings(s);

    emit saved();
}

QWidget *FavoriteTagsPage::asWidget()
{
    return this;
}

bool FavoriteTagsPage::checkValidity() const
{
    return true;
}

bool FavoriteTagsPage::passwordFailures(QString &message) const
{
    Q_UNUSED(message);
    return false;
}

namespace {

/** The application value of the schema setting @arg key, or its default from the schema when it is not set */
QVariant schemaValue(const char *key)
{
    return UiUtils::SettingsStore::appValue(QLatin1String(key));
}

void setSchemaValue(const char *key, const QVariant &value)
{
    UiUtils::SettingsStore::setAppValue(QLatin1String(key), value);
}

}

GeneralPage::GeneralPage(SettingsDialog *parent, QSettings &):
    QScrollArea(parent), Ui_GeneralPage(), m_parent(parent)
{
    Ui_GeneralPage::setupUi(this);

    Plugins::PluginManager *pluginManager = parent->pluginManager();
    QMap<QString, QString>::const_iterator it;
    int i = 0;

#define HANDLE_PLUGIN(LOWERCASE, UPPERCASE, DISABLE, NOTFOUND) \
    const QMap<QString, QString> &LOWERCASE##Plugins = pluginManager->available##UPPERCASE##Plugins(); \
    const QString &LOWERCASE##Plugin = pluginManager->LOWERCASE##Plugin(); \
    int LOWERCASE##Index = -1; \
    \
    for (it = LOWERCASE##Plugins.constBegin(), i = 0; it != LOWERCASE##Plugins.constEnd(); ++it, ++i) { \
        LOWERCASE##Box->addItem(it.value(), it.key()); \
        if (LOWERCASE##Index < 0 && LOWERCASE##Plugin == it.key()) \
            LOWERCASE##Index = i; \
    } \
    \
    LOWERCASE##Box->addItem(DISABLE); \
    \
    if (LOWERCASE##Plugin == QLatin1String("none")) \
        LOWERCASE##Index = LOWERCASE##Box->count()-1; \
    \
    if (LOWERCASE##Index == -1) { \
        if (!LOWERCASE##Plugin.isEmpty()) \
            LOWERCASE##Box->addItem(NOTFOUND.arg(LOWERCASE##Plugin), LOWERCASE##Plugin); \
        LOWERCASE##Index = LOWERCASE##Box->count()-1; \
    } \
    \
    LOWERCASE##Box->setCurrentIndex(LOWERCASE##Index);

    QString pluginNotFound = tr("Plugin not found (%1)");
    HANDLE_PLUGIN(addressbook, Addressbook, tr("Disable address book"), pluginNotFound)
    HANDLE_PLUGIN(password, Password, tr("Disable passwords"), pluginNotFound)
    HANDLE_PLUGIN(spellchecker, Spellchecker, tr("Disable spell checking"), pluginNotFound)
#undef HANDLE_PLUGIN

    m_parent->setOriginalPlugins(passwordPlugin, addressbookPlugin, spellcheckerPlugin);


    markReadCheckbox->setChecked(schemaValue("Reading/AutoMarkRead").toBool());
    markReadSeconds->setValue(schemaValue("Reading/MarkReadDelay").toInt());
    connect(markReadCheckbox, &QAbstractButton::toggled, markReadSeconds, &QWidget::setEnabled);

    auto mboxDropAction = schemaValue("Reading/FolderDropAction").toString();

    connect(mboxDropActionCheckbox, &QAbstractButton::toggled, mboxDropActionBox, &QWidget::setEnabled);
    if (mboxDropAction != QStringLiteral("ask"))
        mboxDropActionCheckbox->setChecked(true);

    mboxDropActionBox->addItem(tr("Move"), QStringLiteral("move"));
    if (mboxDropAction == QStringLiteral("move"))
        mboxDropActionBox->setCurrentIndex(mboxDropActionBox->count() - 1);
    mboxDropActionBox->addItem(tr("Copy"), QStringLiteral("copy"));
    if (mboxDropAction == QStringLiteral("copy"))
        mboxDropActionBox->setCurrentIndex(mboxDropActionBox->count() - 1);

    guiSystrayCheckbox->setChecked(schemaValue("General/ShowTrayIcon").toBool());
    guiStartMinimizedCheckbox->setChecked(schemaValue("General/StartMinimized").toBool());
    {
        const auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
        guiRunInBackgroundCheckbox->setChecked(UiUtils::BackgroundRunning::runsInBackground(*config));
        // Starting after login starts in the background, so it needs running in the background
        guiStartAfterLoginCheckbox->setChecked(guiRunInBackgroundCheckbox->isChecked()
                                               && UiUtils::BackgroundRunning::startsAfterLogin(*config));
        guiStartAfterLoginCheckbox->setEnabled(guiRunInBackgroundCheckbox->isChecked());
        connect(guiRunInBackgroundCheckbox, &QAbstractButton::toggled, this, [this](bool checked) {
            guiStartAfterLoginCheckbox->setEnabled(checked);
            if (!checked)
                guiStartAfterLoginCheckbox->setChecked(false);
        });
        guiPlasmaSearchCheckbox->setChecked(UiUtils::PlasmaSearch::isEnabled(*config));
        guiUnreadCountCheckbox->setChecked(UiUtils::DesktopFeedback::showsUnreadCount(*config));
        {
            using UiUtils::MailStatus::Sharing;
            guiPlasmaWidgetsBox->addItem(i18nc("@item:inlistbox what Plasma widgets may show", "Nothing"),
                                         QVariant::fromValue(int(Sharing::Nothing)));
            guiPlasmaWidgetsBox->addItem(i18nc("@item:inlistbox what Plasma widgets may show", "Unread counts and account status"),
                                         QVariant::fromValue(int(Sharing::Counts)));
            guiPlasmaWidgetsBox->addItem(i18nc("@item:inlistbox what Plasma widgets may show", "Also the senders of unread mail"),
                                         QVariant::fromValue(int(Sharing::Senders)));
            guiPlasmaWidgetsBox->addItem(i18nc("@item:inlistbox what Plasma widgets may show", "Also the senders and subjects of unread mail"),
                                         QVariant::fromValue(int(Sharing::Subjects)));
            guiPlasmaWidgetsBox->setCurrentIndex(guiPlasmaWidgetsBox->findData(int(UiUtils::MailStatus::sharing(*config))));
        }
        guiScanAttachmentsCheckbox->setChecked(UiUtils::MailSafetySettings::scansAttachments(*config));
        guiMoveJunkCheckbox->setChecked(UiUtils::MailSafetySettings::movesJunk(*config));
    }

    // Read through the schema, so that a missing value shows the default which the reader uses
    preferPlaintextCheckbox->setChecked(schemaValue("Reading/PreferPlainText").toBool());
    revealImpresarioVersions->setChecked(schemaValue("Privacy/RevealVersions").toBool());

    connect(passwordBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &GeneralPage::passwordPluginChanged);

    connect(this, &GeneralPage::reloadPasswords, m_parent, &SettingsDialog::reloadPasswordsRequested);

    updateWidgets();
}

void GeneralPage::passwordPluginChanged()
{
    const QString &passwordPlugin = m_parent->pluginManager()->passwordPlugin();
    const QString &selectedPasswordPlugin = passwordBox->itemData(passwordBox->currentIndex()).toString();

    if (selectedPasswordPlugin != passwordPlugin) {
        m_parent->pluginManager()->setPasswordPlugin(selectedPasswordPlugin);
        emit reloadPasswords();
    }
}

void GeneralPage::updateWidgets()
{
    emit widgetsUpdated();
}

IdentitiesPage::IdentitiesPage(SettingsDialog *parent, QSettings &account, QSettings &shared,
                               Composer::SenderIdentitiesModel *accountIdentities,
                               Composer::SenderIdentitiesModel *sharedIdentities):
    QScrollArea(parent), Ui_IdentitiesPage(), m_accountIdentities(accountIdentities),
    m_sharedIdentities(sharedIdentities), m_identitiesModel(nullptr), m_shared(shared)
{
    Ui_IdentitiesPage::setupUi(this);
    Q_ASSERT(m_accountIdentities);
    Q_ASSERT(m_sharedIdentities);
    identitySourceLabel->setText(i18nc("@label:listbox", "Send from:"));
    identitySourceCombo->addItem(i18nc("@item:inlistbox identity source", "This account's own identities"),
                                 static_cast<int>(Composer::AccountIdentities::Source::Own));
    identitySourceCombo->addItem(i18nc("@item:inlistbox identity source", "Identities shared by all accounts"),
                                 static_cast<int>(Composer::AccountIdentities::Source::Shared));
    identitySourceCombo->addItem(i18nc("@item:inlistbox identity source", "No identity"),
                                 static_cast<int>(Composer::AccountIdentities::Source::None));
    addButton->setText(i18nc("@action:button", "Add"));
    editButton->setText(i18nc("@action:button", "Edit"));
    deleteButton->setText(i18nc("@action:button", "Delete"));
    moveUpButton->setIcon(UiUtils::loadIcon(QStringLiteral("go-up")));
    moveDownButton->setIcon(UiUtils::loadIcon(QStringLiteral("go-down")));
    moveUpButton->setToolTip(i18nc("@info:tooltip", "Move identity up"));
    moveDownButton->setToolTip(i18nc("@info:tooltip", "Move identity down"));
    // Icon-only buttons; screen readers announce the tooltip text as their name
    moveUpButton->setAccessibleName(moveUpButton->toolTip());
    moveDownButton->setAccessibleName(moveDownButton->toolTip());
    identityTabelView->setAccessibleName(i18nc("@label accessible name", "Identities"));
    identityTabelView->setSelectionBehavior(QAbstractItemView::SelectRows);
    identityTabelView->setSelectionMode(QAbstractItemView::SingleSelection);
    identityTabelView->setGridStyle(Qt::NoPen);
    identityTabelView->horizontalHeader()->setStretchLastSection(true);

    identitySourceCombo->setCurrentIndex(identitySourceCombo->findData(
            static_cast<int>(Composer::AccountIdentities::source(account))));

    for (auto *model : {m_accountIdentities, m_sharedIdentities}) {
        connect(model, &QAbstractItemModel::modelReset, this, &IdentitiesPage::updateWidgets);
        connect(model, &QAbstractItemModel::layoutChanged, this, &IdentitiesPage::updateWidgets);
        connect(model, &QAbstractItemModel::rowsInserted, this, &IdentitiesPage::updateWidgets);
        connect(model, &QAbstractItemModel::rowsRemoved, this, &IdentitiesPage::updateWidgets);
        connect(model, &QAbstractItemModel::dataChanged, this, &IdentitiesPage::updateWidgets);
    }
    connect(identitySourceCombo, &QComboBox::currentIndexChanged, this, &IdentitiesPage::showIdentitiesInUse);
    connect(identityTabelView, &QAbstractItemView::clicked, this, &IdentitiesPage::updateWidgets);
    connect(identityTabelView, &QAbstractItemView::doubleClicked, this, &IdentitiesPage::editButtonClicked);
    connect(moveUpButton, &QAbstractButton::clicked, this, &IdentitiesPage::moveIdentityUp);
    connect(moveDownButton, &QAbstractButton::clicked, this, &IdentitiesPage::moveIdentityDown);
    connect(addButton, &QAbstractButton::clicked, this, &IdentitiesPage::addButtonClicked);
    connect(editButton, &QAbstractButton::clicked, this, &IdentitiesPage::editButtonClicked);
    connect(deleteButton, &QAbstractButton::clicked, this, &IdentitiesPage::deleteButtonClicked);

    showIdentitiesInUse();
}

Composer::AccountIdentities::Source IdentitiesPage::selectedSource() const
{
    return static_cast<Composer::AccountIdentities::Source>(identitySourceCombo->currentData().toInt());
}

void IdentitiesPage::showIdentitiesInUse()
{
    using Composer::AccountIdentities::Source;
    const Source source = selectedSource();
    // With no identity, the account's own list stays visible but read-only, so it can be reviewed before switching back.
    m_identitiesModel = source == Source::Shared ? m_sharedIdentities : m_accountIdentities;
    identityTabelView->setModel(m_identitiesModel);
    identityTabelView->hideColumn(Composer::SenderIdentitiesModel::COLUMN_ORGANIZATION);
    identityTabelView->hideColumn(Composer::SenderIdentitiesModel::COLUMN_SIGNATURE);
    identityTabelView->resizeRowsToContents();
    identityTabelView->setEnabled(source != Source::None);
    addButton->setEnabled(source != Source::None);
    switch (source) {
    case Source::Shared:
        scopeLabel->setText(i18nc("@info", "This account sends from the shared identities. "
                                           "Changes here apply to every account that uses them."));
        break;
    case Source::None:
        scopeLabel->setText(i18nc("@info", "This account does not use an identity. New messages start with an empty "
                                           "From address and no signature. This account's own identities are kept "
                                           "for when you switch back."));
        break;
    case Source::Own:
        scopeLabel->setText(
                i18nc("@info", "This account sends from its own identities. Other accounts are not affected."));
        break;
    }
    updateWidgets();
}

void IdentitiesPage::updateWidgets()
{
    bool enabled = identityTabelView->isEnabled() && identityTabelView->currentIndex().isValid();
    deleteButton->setEnabled(enabled);
    editButton->setEnabled(enabled);
    bool upEnabled = enabled && m_identitiesModel->rowCount() > 0 && identityTabelView->currentIndex().row() > 0;
    bool downEnabled = enabled && m_identitiesModel->rowCount() > 0 &&
            identityTabelView->currentIndex().row() < m_identitiesModel->rowCount() - 1;
    moveUpButton->setEnabled(upEnabled);
    moveDownButton->setEnabled(downEnabled);

    identityTabelView->resizeColumnToContents(Composer::SenderIdentitiesModel::COLUMN_NAME);

    emit widgetsUpdated();
}

void IdentitiesPage::moveIdentityUp()
{
    int from = identityTabelView->currentIndex().row();
    int to = identityTabelView->currentIndex().row() - 1;

    m_identitiesModel->moveIdentity(from, to);
    updateWidgets();
}

void IdentitiesPage::moveIdentityDown()
{
    int from = identityTabelView->currentIndex().row();
    int to = identityTabelView->currentIndex().row() + 1;

    m_identitiesModel->moveIdentity(from, to);
    updateWidgets();
}

void IdentitiesPage::addButtonClicked()
{
    m_identitiesModel->appendIdentity(Composer::ItemSenderIdentity());
    identityTabelView->setCurrentIndex(m_identitiesModel->index(m_identitiesModel->rowCount() - 1, 0));
    EditIdentity *dialog = new EditIdentity(this, m_identitiesModel, identityTabelView->currentIndex());
    dialog->setDeleteOnReject();
    dialog->setWindowTitle(tr("Add New Identity"));
    dialog->show();
    updateWidgets();
}

void IdentitiesPage::editButtonClicked()
{
    EditIdentity *dialog = new EditIdentity(this,  m_identitiesModel, identityTabelView->currentIndex());
    dialog->setWindowTitle(tr("Edit Identity"));
    dialog->show();
}

void IdentitiesPage::deleteButtonClicked()
{
    Q_ASSERT(identityTabelView->currentIndex().isValid());
    QMessageBox::StandardButton answer =
            QMessageBox::question(this, tr("Delete Identity?"),
                                  tr("Are you sure you want to delete identity %1 <%2>?").arg(
                                      m_identitiesModel->index(identityTabelView->currentIndex().row(),
                                                               Composer::SenderIdentitiesModel::COLUMN_NAME).data().toString(),
                                      m_identitiesModel->index(identityTabelView->currentIndex().row(),
                                                               Composer::SenderIdentitiesModel::COLUMN_EMAIL).data().toString()),
                                  QMessageBox::Yes | QMessageBox::No);
    if (answer == QMessageBox::Yes) {
        m_identitiesModel->removeIdentityAt(identityTabelView->currentIndex().row());
        updateWidgets();
    }
}

void IdentitiesPage::save(QSettings &s)
{
    // Both lists are saved: an account that switches away from its own identities keeps them for later.
    Composer::AccountIdentities::setSource(s, selectedSource());
    m_accountIdentities->saveToSettings(s);
    m_sharedIdentities->saveToSettings(m_shared);
    emit saved();
}

QWidget *IdentitiesPage::asWidget()
{
    return this;
}

bool IdentitiesPage::checkValidity() const
{
    // A new account starts without identities; the composer then accepts a typed From address.
    return true;
}

bool IdentitiesPage::passwordFailures(QString &message) const
{
    Q_UNUSED(message);
    return false;
}

void GeneralPage::save(QSettings &)
{
    setSchemaValue("Reading/AutoMarkRead", markReadCheckbox->isChecked());
    setSchemaValue("Reading/MarkReadDelay", markReadSeconds->value());
    setSchemaValue("Reading/FolderDropAction",
            mboxDropActionCheckbox->isChecked() ? mboxDropActionBox->currentData() : QStringLiteral("ask"));
    setSchemaValue("Reading/PreferPlainText", preferPlaintextCheckbox->isChecked());
    setSchemaValue("General/ShowTrayIcon", guiSystrayCheckbox->isChecked());
    setSchemaValue("General/StartMinimized", guiStartMinimizedCheckbox->isChecked());
    setSchemaValue("Privacy/RevealVersions", revealImpresarioVersions->isChecked());
    {
        namespace Background = UiUtils::BackgroundRunning;
        const auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
        Background::setRunsInBackground(*config, guiRunInBackgroundCheckbox->isChecked());
        const bool startAfterLogin = guiRunInBackgroundCheckbox->isChecked() && guiStartAfterLoginCheckbox->isChecked();
        if (startAfterLogin != Background::startsAfterLogin(*config)) {
            // Turning it off removes the autostart entry; a failure keeps the earlier choice so that it can be retried
            if (StartAfterLogin::apply(startAfterLogin, this))
                Background::setStartsAfterLogin(*config, startAfterLogin);
        }
        UiUtils::PlasmaSearch::setEnabled(*config, guiPlasmaSearchCheckbox->isChecked());
        UiUtils::DesktopFeedback::setShowsUnreadCount(*config, guiUnreadCountCheckbox->isChecked());
        UiUtils::MailStatus::setSharing(*config, UiUtils::MailStatus::Sharing(guiPlasmaWidgetsBox->currentData().toInt()));
        UiUtils::MailSafetySettings::setScansAttachments(*config, guiScanAttachmentsCheckbox->isChecked());
        UiUtils::MailSafetySettings::setMovesJunk(*config, guiMoveJunkCheckbox->isChecked());
    }

#define HANDLE_PLUGIN(LOWERCASE, UPPERCASE) \
    const QString &LOWERCASE##Plugin = m_parent->pluginManager()->LOWERCASE##Plugin(); \
    const QString &selected##UPPERCASE##Plugin = LOWERCASE##Box->itemData(LOWERCASE##Box->currentIndex()).toString(); \
    if (selected##UPPERCASE##Plugin != LOWERCASE##Plugin) { \
        m_parent->pluginManager()->set##UPPERCASE##Plugin(selected##UPPERCASE##Plugin); \
    }

    HANDLE_PLUGIN(addressbook, Addressbook);
    HANDLE_PLUGIN(password, Password);
    HANDLE_PLUGIN(spellchecker, Spellchecker);
#undef HANDLE_PLUGIN

    emit saved();
}

QWidget *GeneralPage::asWidget()
{
    return this;
}

bool GeneralPage::checkValidity() const
{
    return true;
}

bool GeneralPage::passwordFailures(QString &message) const
{
    Q_UNUSED(message);
    return false;
}

EditIdentity::EditIdentity(QWidget *parent, Composer::SenderIdentitiesModel *identitiesModel, const QModelIndex &currentIndex):
    QDialog(parent), Ui_EditIdentity(), m_identitiesModel(identitiesModel), m_deleteOnReject(false)
{
    Ui_EditIdentity::setupUi(this);
    m_mapper = new QDataWidgetMapper(this);
    m_mapper->setModel(m_identitiesModel);
    m_mapper->addMapping(realNameLineEdit, Composer::SenderIdentitiesModel::COLUMN_NAME);
    m_mapper->addMapping(emailLineEdit, Composer::SenderIdentitiesModel::COLUMN_EMAIL);
    m_mapper->addMapping(organisationLineEdit, Composer::SenderIdentitiesModel::COLUMN_ORGANIZATION);
    m_mapper->addMapping(signaturePlainTextEdit, Composer::SenderIdentitiesModel::COLUMN_SIGNATURE);
    m_mapper->setSubmitPolicy(QDataWidgetMapper::ManualSubmit);
    m_mapper->setCurrentIndex(currentIndex.row());
    buttonBox->button(QDialogButtonBox::Ok)->setEnabled(false);
    connect(realNameLineEdit, &QLineEdit::textChanged, this, &EditIdentity::enableButton);
    connect(emailLineEdit, &QLineEdit::textChanged, this, &EditIdentity::enableButton);
    connect(organisationLineEdit, &QLineEdit::textChanged, this, &EditIdentity::enableButton);
    connect(signaturePlainTextEdit, &QPlainTextEdit::textChanged, this, &EditIdentity::enableButton);
    connect(buttonBox->button(QDialogButtonBox::Ok), &QAbstractButton::clicked, this, &QDialog::accept);
    connect(buttonBox->button(QDialogButtonBox::Cancel), &QAbstractButton::clicked, this, &QDialog::reject);
    connect(this, &QDialog::accepted, m_mapper, &QDataWidgetMapper::submit);
    connect(this, &QDialog::rejected, this, &EditIdentity::onReject);
    setModal(true);
    signaturePlainTextEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    m_cleanedNote = new QLabel(this);
    m_cleanedNote->setObjectName(QStringLiteral("identityCleanedNote"));
    m_cleanedNote->setWordWrap(true);
    m_cleanedNote->setTextFormat(Qt::PlainText);
    m_cleanedNote->hide();
    int buttonRow = -1;
    QFormLayout::ItemRole buttonRole{};
    formLayout->getWidgetPosition(buttonBox, &buttonRow, &buttonRole);
    formLayout->insertRow(buttonRow, m_cleanedNote);
    auto *guard = new HeaderInputGuard(this);
    guard->watch(realNameLineEdit, i18nc("@label the field name in a notice", "Name"));
    guard->watch(emailLineEdit, i18nc("@label the field name in a notice", "Email"));
    guard->watch(organisationLineEdit, i18nc("@label the field name in a notice", "Organization"));
    connect(guard, &HeaderInputGuard::cleaned, m_cleanedNote, [this](QLineEdit *, const QString &notice) {
        m_cleanedNote->setText(notice);
        m_cleanedNote->show();
    });
}

void EditIdentity::enableButton()
{
    buttonBox->button(QDialogButtonBox::Ok)->setEnabled(
        !realNameLineEdit->text().isEmpty() && !emailLineEdit->text().isEmpty());
}

/** @short If enabled, make sure that the current row gets deleted when the dialog is rejected */
void EditIdentity::setDeleteOnReject(const bool reject)
{
    m_deleteOnReject = reject;
}

void EditIdentity::onReject()
{
    if (m_deleteOnReject)
        m_identitiesModel->removeIdentityAt(m_mapper->currentIndex());
}

EditFavoriteTag::EditFavoriteTag(QWidget *parent, Imap::Mailbox::FavoriteTagsModel *favoriteTagsModel, const QModelIndex &currentIndex):
    QDialog(parent), Ui_EditFavoriteTag(), m_favoriteTagsModel(favoriteTagsModel), currentIndex(currentIndex), m_deleteOnReject(false)
{
    Ui_EditFavoriteTag::setupUi(this);

    nameLineEdit->setText(name());
    setColorButtonColor(color());
    buttonBox->button(QDialogButtonBox::Ok)->setEnabled(false);

    connect(colorButton, &QAbstractButton::clicked, this, &EditFavoriteTag::colorButtonClick);
    connect(nameLineEdit, &QLineEdit::textChanged, this, &EditFavoriteTag::tryEnableButton);

    connect(buttonBox->button(QDialogButtonBox::Ok), &QAbstractButton::clicked, this, &QDialog::accept);
    connect(buttonBox->button(QDialogButtonBox::Cancel), &QAbstractButton::clicked, this, &QDialog::reject);
    connect(this, &QDialog::accepted, this, &EditFavoriteTag::onAccept);
    connect(this, &QDialog::rejected, this, &EditFavoriteTag::onReject);
    setModal(true);
}

QString EditFavoriteTag::name()
{
    return m_favoriteTagsModel->data(m_favoriteTagsModel->index(currentIndex.row(), Imap::Mailbox::FavoriteTagsModel::COLUMN_NAME)).toString();
}

QString EditFavoriteTag::color()
{
    return m_favoriteTagsModel->data(m_favoriteTagsModel->index(currentIndex.row(), Imap::Mailbox::FavoriteTagsModel::COLUMN_COLOR)).toString();
}

void EditFavoriteTag::setColorButtonColor(const QString color)
{
    colorButton->setProperty("colorName", color);
    QPalette pal = colorButton->palette();
    pal.setColor(QPalette::Button, QColor(color));
    colorButton->setAutoFillBackground(true);
    colorButton->setPalette(pal);
    colorButton->setFlat(true);
    colorButton->update();
}

void EditFavoriteTag::colorButtonClick()
{
    const QColor color = QColorDialog::getColor(QColor(colorButton->property("colorName").toString()), this, tr("Select tag color"));
    if (color.isValid()) {
        setColorButtonColor(color.name());
        tryEnableButton();
    }
}

void EditFavoriteTag::tryEnableButton()
{
    buttonBox->button(QDialogButtonBox::Ok)->setEnabled(
        !nameLineEdit->text().isEmpty() && QColor(colorButton->property("colorName").toString()).isValid()
    );
}

/** @short If enabled, make sure that the current row gets deleted when the dialog is rejected */
void EditFavoriteTag::setDeleteOnReject(const bool reject)
{
    m_deleteOnReject = reject;
}

void EditFavoriteTag::onAccept()
{
    m_favoriteTagsModel->setData(m_favoriteTagsModel->index(currentIndex.row(), Imap::Mailbox::FavoriteTagsModel::COLUMN_NAME),
            nameLineEdit->text());
    m_favoriteTagsModel->setData(m_favoriteTagsModel->index(currentIndex.row(), Imap::Mailbox::FavoriteTagsModel::COLUMN_COLOR),
            colorButton->property("colorName"));
}

void EditFavoriteTag::onReject()
{
    if (m_deleteOnReject)
        m_favoriteTagsModel->removeTagAt(currentIndex.row());
}

ImapPage::ImapPage(SettingsDialog *parent, QSettings &s): QScrollArea(parent), Ui_ImapPage(), m_parent(parent)
{
    Ui_ImapPage::setupUi(this);
    method->insertItem(NETWORK, tr("Network Connection"));
    method->insertItem(PROCESS, tr("Local Process"));

    encryption->insertItem(NONE, tr("No encryption"));
    encryption->insertItem(STARTTLS, tr("Use encryption (STARTTLS)"));
    encryption->insertItem(SSL, tr("Force encryption (TLS)"));
    using Common::SettingsNames;
    int defaultImapPort = Common::PORT_IMAPS;

    if (s.value(SettingsNames::imapMethodKey).toString() == SettingsNames::methodTCP) {
        method->setCurrentIndex(NETWORK);

        if (s.value(SettingsNames::imapStartTlsKey,true).toBool())
            encryption->setCurrentIndex(STARTTLS);
        else
            encryption->setCurrentIndex(NONE);

        defaultImapPort = Common::PORT_IMAP;
    } else if (s.value(SettingsNames::imapMethodKey).toString() == SettingsNames::methodSSL) {
        method->setCurrentIndex(NETWORK);
        encryption->setCurrentIndex(SSL);
    } else if (s.value(SettingsNames::imapMethodKey).toString() == SettingsNames::methodProcess) {
        method->setCurrentIndex(PROCESS);
    } else {
        // Default settings -- let's assume SSL and hope that users who just press Cancel will configure when they see
        // the network error...
        method->setCurrentIndex(NETWORK);
        encryption->setCurrentIndex(SSL);
    }

    imapHost->setText(s.value(SettingsNames::imapHostKey).toString());
    imapPort->setText(s.value(SettingsNames::imapPortKey, QString::number(defaultImapPort)).toString());
    imapPort->setValidator(new QIntValidator(1, 65535, this));
    connect(imapPort, &QLineEdit::textChanged, this, &ImapPage::maybeShowPortWarning);
    connect(encryption, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &ImapPage::maybeShowPortWarning);
    connect(method, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &ImapPage::maybeShowPortWarning);
    connect(encryption, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &ImapPage::changePort);
    portWarning->setStyleSheet(SettingsDialog::warningStyleSheet());
    connect(imapPass, &QLineEdit::textChanged, this, &ImapPage::updateWidgets);
    imapUser->setText(s.value(SettingsNames::imapUserKey).toString());
    processPath->setText(s.value(SettingsNames::imapProcessKey).toString());

    imapCapabilitiesBlacklist->setText(s.value(SettingsNames::imapBlacklistedCapabilities).toStringList().join(QStringLiteral(" ")));
    imapUseSystemProxy->setChecked(s.value(SettingsNames::imapUseSystemProxy, true).toBool());
    imapNeedsNetwork->setChecked(s.value(SettingsNames::imapNeedsNetwork, true).toBool());
    imapIdleRenewal->setValue(s.value(SettingsNames::imapIdleRenewal, QVariant(29)).toInt());
    imapNumberRefreshInterval->setValue(m_parent->imapAccess()->numberRefreshInterval());
    accountIcon->setText(s.value(SettingsNames::imapAccountIcon).toString());
    archiveFolderName->setText(s.value(SettingsNames::imapArchiveFolderName).toString());
    archiveFolderName->setPlaceholderText(i18nc("@info:placeholder archive folder chosen from the server", "Automatic"));
    archiveFolderName->setToolTip(i18nc("@info:tooltip", "Leave empty to use the server's archive folder, a folder called Archive, or All Mail on Gmail"));

    m_imapPort = s.value(SettingsNames::imapPortKey, QString::number(defaultImapPort)).value<quint16>();

    connect(method, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &ImapPage::updateWidgets);

    // FIXME: use another account-id
    m_pwWatcher = m_parent->imapAccess()->passwordWatcher();
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::stateChanged, this, &ImapPage::updateWidgets);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingFailed, this, &ImapPage::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingDone, this, &ImapPage::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::readingDone, this, &ImapPage::slotSetPassword);
    connect(m_parent, &SettingsDialog::reloadPasswordsRequested, imapPass, &QLineEdit::clear);
    connect(m_parent, &SettingsDialog::reloadPasswordsRequested, m_pwWatcher, &UiUtils::PasswordWatcher::reloadPassword);

    imapAuthMethod = new QComboBox(this);
    imapAuthMethod->setObjectName(QStringLiteral("imapAuthMethod"));
    imapAuthMethod->addItem(tr("Password"), SettingsNames::authMethodPassword);
    imapAuthMethod->addItem(tr("OAuth 2.0 sign-in with the provider"), SettingsNames::authMethodOAuth);
    imapAuthMethod->setCurrentIndex(OAuth::isEnabled(s, OAuth::Service::Imap) ? 1 : 0);
    int authRow = 0;
    QFormLayout::ItemRole role{};
    formLayout->getWidgetPosition(imapPass, &authRow, &role);
    formLayout->insertRow(authRow, tr("Authentication:"), imapAuthMethod);
    int oauthRow = 0;
    formLayout->getWidgetPosition(passwordPluginStatus, &oauthRow, &role);
    QPointer<Plugins::PluginManager> pluginManager = m_parent->pluginManager();
    m_oauth = new SettingsOAuthControls(formLayout, oauthRow + 1, s, m_parent->imapAccess()->credentialAccountId(),
                                        [pluginManager]() -> Plugins::PasswordPlugin * {
                                            return pluginManager ? pluginManager->password() : nullptr;
                                        }, this);
    m_oauth->setLoginHint(imapUser->text());
    connect(imapUser, &QLineEdit::textChanged, m_oauth, &SettingsOAuthControls::setLoginHint);
    connect(imapAuthMethod, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &ImapPage::updateWidgets);

    updateWidgets();
    maybeShowPortWarning();
}

bool ImapPage::usesOAuth() const
{
    return imapAuthMethod && imapAuthMethod->currentData().toString() == Common::SettingsNames::authMethodOAuth;
}

void ImapPage::slotSetPassword()
{
    imapPass->setText(m_pwWatcher->password());
}

void ImapPage::changePort()
{
    imapPort->setText(QString::number(encryption->currentIndex() == SSL ? Common::PORT_IMAPS : Common::PORT_IMAP));
}

void ImapPage::updateWidgets()
{
    QFormLayout *lay = formLayout;
    Q_ASSERT(lay);

    switch (method->currentIndex()) {
    case NETWORK:
        imapHost->setVisible(true);
        imapPort->setVisible(true);
        encryption->setVisible(true);
        lay->labelForField(imapHost)->setVisible(true);
        lay->labelForField(imapPort)->setVisible(true);
        lay->labelForField(encryption)->setVisible(true);
        processPath->setVisible(false);
        lay->labelForField(processPath)->setVisible(false);
        imapUseSystemProxy->setVisible(true);
        lay->labelForField(imapUseSystemProxy)->setVisible(true);
        // the "needs network" can very well apply to accounts using "local process" via SSH, so it is not disabled here
        break;
    default:
        imapHost->setVisible(false);
        imapPort->setVisible(false);
        encryption->setVisible(false);
        lay->labelForField(imapHost)->setVisible(false);
        lay->labelForField(imapPort)->setVisible(false);
        lay->labelForField(encryption)->setVisible(false);
        processPath->setVisible(true);
        lay->labelForField(processPath)->setVisible(true);
        imapUseSystemProxy->setVisible(false);
        lay->labelForField(imapUseSystemProxy)->setVisible(false);
    }

    switch (encryption->currentIndex()) {
    case NONE:
    case STARTTLS:
        if (imapPort->text().isEmpty() || imapPort->text() == QString::number(Common::PORT_IMAPS))
            imapPort->setText(QString::number(Common::PORT_IMAP));
        break;
    default:
        if (imapPort->text().isEmpty() || imapPort->text() == QString::number(Common::PORT_IMAP))
            imapPort->setText(QString::number(Common::PORT_IMAPS));
    }

    if (!m_pwWatcher->isPluginAvailable())
        imapPass->setText(QString());

    passwordWarning->setVisible(!imapPass->text().isEmpty());
    if (m_pwWatcher->isStorageEncrypted()) {
        passwordWarning->setStyleSheet(QString());
        passwordWarning->setText(tr("This password will be saved in encrypted storage. "
            "If you do not enter password here, Plasma Impresario will prompt for one when needed."));
    } else {
        passwordWarning->setStyleSheet(SettingsDialog::warningStyleSheet());
        passwordWarning->setText(tr("This password will be saved in clear text. "
            "If you do not enter password here, Plasma Impresario will prompt for one when needed."));
    }

    passwordPluginStatus->setVisible(!m_pwWatcher->isPluginAvailable() || m_pwWatcher->isWaitingForPlugin() || !m_pwWatcher->didReadOk() || !m_pwWatcher->didWriteOk());
    passwordPluginStatus->setText(m_pwWatcher->progressMessage());

    imapPass->setEnabled(m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin());
    imapPassLabel->setEnabled(m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin());

    if (m_oauth) {
        // With OAuth, the stored sign-in replaces the password
        const bool oauth = usesOAuth();
        lay->setRowVisible(imapPass, !oauth);
        if (oauth) {
            passwordWarning->setVisible(false);
            passwordPluginStatus->setVisible(false);
        }
        m_oauth->setActive(oauth);
    }

    emit widgetsUpdated();
}

void ImapPage::save(QSettings &s)
{
    using Common::SettingsNames;
    if (s.value(SettingsNames::imapHostKey) != imapHost->text()) {
        s.remove(Common::SettingsNames::imapSslPemPubKey);
    }
    switch (method->currentIndex()) {
    case NETWORK:
        if (imapHost->text().isEmpty()) {
            s.remove(SettingsNames::imapMethodKey);
        } else if (encryption->currentIndex() == NONE){
            s.setValue(SettingsNames::imapMethodKey, SettingsNames::methodTCP);
            s.setValue(SettingsNames::imapStartTlsKey, false);
        } else if (encryption->currentIndex() == STARTTLS){
            s.setValue(SettingsNames::imapMethodKey, SettingsNames::methodTCP);
            s.setValue(SettingsNames::imapStartTlsKey, true);
        } else {
            s.setValue(SettingsNames::imapMethodKey, SettingsNames::methodSSL);
            s.setValue(SettingsNames::imapStartTlsKey, true);
        }
        s.setValue(SettingsNames::imapHostKey, imapHost->text());
        s.setValue(SettingsNames::imapPortKey, imapPort->text());
        s.setValue(SettingsNames::imapUseSystemProxy, imapUseSystemProxy->isChecked());
        break;
    default:
        if (processPath->text().isEmpty()) {
            s.remove(SettingsNames::imapMethodKey);
        } else {
            s.setValue(SettingsNames::imapMethodKey, SettingsNames::methodProcess);
        }
        s.setValue(SettingsNames::imapProcessKey, processPath->text());
    }
    s.setValue(SettingsNames::imapUserKey, imapUser->text());
    s.setValue(SettingsNames::imapBlacklistedCapabilities, imapCapabilitiesBlacklist->text().split(QStringLiteral(" ")));
    s.setValue(SettingsNames::imapNeedsNetwork, imapNeedsNetwork->isChecked());
    s.setValue(SettingsNames::imapIdleRenewal, imapIdleRenewal->value());
    m_parent->imapAccess()->setNumberRefreshInterval(imapNumberRefreshInterval->value());

    s.setValue(SettingsNames::imapAccountIcon, accountIcon->text().isEmpty() ? QVariant() : QVariant(accountIcon->text()));
    s.setValue(SettingsNames::imapArchiveFolderName, archiveFolderName->text().trimmed());

    if (usesOAuth())
        s.setValue(SettingsNames::imapAuthMethodKey, SettingsNames::authMethodOAuth);
    else
        s.remove(SettingsNames::imapAuthMethodKey);
    m_oauth->save(s);

    if (usesOAuth()) {
        emit saved();
    } else if (m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin()) {
        m_pwWatcher->setPassword(imapPass->text());
    } else {
        emit saved();
    }
}

QWidget *ImapPage::asWidget()
{
    return this;
}

void ImapPage::finish(const QSettings &s)
{
    if (m_oauth)
        m_oauth->finish(s);
}

bool ImapPage::checkValidity() const
{
    switch (method->currentIndex()) {
    case NETWORK:
        // We don't require the username, and that's on purpose. Some servers *could* possibly support PREAUTH :)
        if (checkProblemWithEmptyTextField(imapHost, tr("The IMAP server hostname is missing here")))
            return false;
        if (checkProblemWithEmptyTextField(m_oauth->clientId, tr("The OAuth client ID is missing here"),
                usesOAuth() && m_oauth->accountConfig().clientId.isEmpty()))
            return false;
        if (m_oauth->hasUnsavedClientSecret()) {
            Gui::SettingsFieldProblem::show(
                m_oauth->clientSecret, tr("Sign in to store this client secret, or clear it"));
            return false;
        }
        Gui::SettingsFieldProblem::clear(m_oauth->clientSecret);
        break;
    default:
        // PREAUTH must definitely be supported here -- think imap-over-ssh-with-ssh-keys etc.
        if (checkProblemWithEmptyTextField(processPath,
                               tr("The command line to the IMAP server is missing here. Perhaps you need to use SSL or TCP?"))) {
            return false;
        }
        break;
    }
    return true;
}

void ImapPage::maybeShowPortWarning()
{
    if (method->currentIndex() == PROCESS) {
        portWarning->setVisible(false);
        return;
    }

    if (encryption->currentIndex() == SSL) {
        portWarning->setVisible(imapPort->text() != QString::number(Common::PORT_IMAPS));
        portWarning->setText(tr("This port is nonstandard. The default port for IMAP secured over SSL/TLS is %1.").arg(Common::PORT_IMAPS));
    } else {
        portWarning->setVisible(imapPort->text() != QString::number(Common::PORT_IMAP));
        if (encryption->currentIndex() == STARTTLS) {
            portWarning->setText(tr("This port is nonstandard. The default port for IMAP secured via STARTTLS is %1.").arg(Common::PORT_IMAP));
        } else {
            portWarning->setText(tr("This port is nonstandard. The default port for IMAP over cleartext is %1.").arg(Common::PORT_IMAP));
        }
    }
}

bool ImapPage::passwordFailures(QString &message) const
{
    if (usesOAuth() || !m_pwWatcher->isPluginAvailable() || m_pwWatcher->isWaitingForPlugin() || m_pwWatcher->didWriteOk()) {
        return false;
    } else {
        message = m_pwWatcher->progressMessage();
        return true;
    }
}


CachePage::CachePage(QWidget *parent, QSettings &s): QScrollArea(parent), Ui_CachePage()
{
    Ui_CachePage::setupUi(this);

    using Common::SettingsNames;

    QString val = s.value(SettingsNames::cacheOfflineKey).toString();
    if (val == SettingsNames::cacheOfflineAll) {
        offlineEverything->setChecked(true);
    } else if (val == SettingsNames::cacheOfflineNone) {
        offlineNope->setChecked(true);
    } else {
        offlineXDays->setChecked(true);
    }

    offlineNumberOfDays->setValue(s.value(SettingsNames::cacheOfflineNumberDaysKey, QVariant(30)).toInt());

    searchIndex = new QCheckBox(i18nc("@option:check", "&Index downloaded mail for searching offline"), offlineModeGroup);
    searchIndex->setObjectName(QStringLiteral("searchIndex"));
    searchIndex->setChecked(s.value(SettingsNames::searchIndexKey, false).toBool());
    searchIndex->setToolTip(i18nc("@info:tooltip",
                                  "Keeps an index of the headers and the downloaded text of the cached messages on "
                                  "this computer, so that searches work without a connection. Nothing is downloaded "
                                  "for the index. Turning it off deletes the index."));
    searchIndexDecrypted = new QCheckBox(i18nc("@option:check", "Also index the &decrypted text of encrypted messages I open"),
                                         offlineModeGroup);
    searchIndexDecrypted->setObjectName(QStringLiteral("searchIndexDecrypted"));
    searchIndexDecrypted->setChecked(s.value(SettingsNames::searchIndexDecryptedKey, false).toBool());
    searchIndexDecrypted->setToolTip(i18nc("@info:tooltip",
                                           "Adds the text of an encrypted message to the index once you open and decrypt "
                                           "it, so that offline searches find it. The index itself is not encrypted, so "
                                           "anyone who can read your files can read that text. Turning this off removes "
                                           "the decrypted text from the index."));
    auto *attachmentRow = new QWidget(offlineModeGroup);
    auto *attachmentLayout = new QHBoxLayout(attachmentRow);
    attachmentLayout->setContentsMargins(0, 0, 0, 0);
    searchIndexAttachments = new QCheckBox(i18nc("@option:check followed by a size limit",
                                                 "Also index the text of downloaded &attachments up to"),
                                           attachmentRow);
    searchIndexAttachments->setObjectName(QStringLiteral("searchIndexAttachments"));
    searchIndexAttachments->setChecked(s.value(SettingsNames::searchIndexAttachmentsKey, false).toBool());
    searchIndexAttachments->setToolTip(i18nc("@info:tooltip",
                                             "Reads the text of attached files once you download them, such as by "
                                             "opening or saving them, using the text extractors of Plasma's file "
                                             "search. Nothing is downloaded for this, and larger files are skipped. "
                                             "Offline Search Index lists the formats which no installed extractor "
                                             "can read."));
    searchIndexAttachmentLimit = new QSpinBox(attachmentRow);
    searchIndexAttachmentLimit->setObjectName(QStringLiteral("searchIndexAttachmentLimit"));
    searchIndexAttachmentLimit->setRange(1, 1024);
    searchIndexAttachmentLimit->setSuffix(i18nc("@item:valuesuffix size in megabytes", " MB"));
    searchIndexAttachmentLimit->setValue(s.value(SettingsNames::searchIndexAttachmentLimitKey, 10).toInt());
    searchIndexAttachmentLimit->setToolTip(i18nc("@info:tooltip", "Largest attached file to read, per file"));
    searchIndexAttachmentLimit->setAccessibleName(i18nc("@label accessible name", "Largest attachment to index"));
    attachmentLayout->addWidget(searchIndexAttachments);
    attachmentLayout->addWidget(searchIndexAttachmentLimit);
    attachmentLayout->addStretch();
    searchIndexNote = new QLabel(offlineModeGroup);
    searchIndexNote->setObjectName(QStringLiteral("searchIndexNote"));
    searchIndexNote->setWordWrap(true);
    searchIndexNote->setEnabled(false);
    formLayout->addRow(searchIndex);
    formLayout->addRow(searchIndexDecrypted);
    formLayout->addRow(attachmentRow);
    formLayout->addRow(searchIndexNote);

    val = s.value(SettingsNames::watchedFoldersKey).toString();
    if (val == Common::SettingsNames::watchAll) {
        watchAll->setChecked(true);
    } else if (val == Common::SettingsNames::watchSubscribed) {
        watchSubscribed->setChecked(true);
    } else {
        watchInbox->setChecked(true);
    }

    updateWidgets();

    connect(offlineNope, &QAbstractButton::clicked, this, &CachePage::updateWidgets);
    connect(offlineXDays, &QAbstractButton::clicked, this, &CachePage::updateWidgets);
    connect(offlineEverything, &QAbstractButton::clicked, this, &CachePage::updateWidgets);
    connect(searchIndex, &QAbstractButton::toggled, this, &CachePage::updateWidgets);
    connect(searchIndexAttachments, &QAbstractButton::toggled, this, &CachePage::updateWidgets);
}

void CachePage::updateWidgets()
{
    offlineNumberOfDays->setEnabled(offlineXDays->isChecked());
    // The index lives in the offline cache, so there is nothing to index without one
    searchIndex->setEnabled(!offlineNope->isChecked());
    searchIndexDecrypted->setEnabled(!offlineNope->isChecked() && searchIndex->isChecked());
    searchIndexAttachments->setEnabled(!offlineNope->isChecked() && searchIndex->isChecked());
    searchIndexAttachmentLimit->setEnabled(searchIndexAttachments->isEnabled() && searchIndexAttachments->isChecked());
    searchIndexNote->setText(offlineNope->isChecked()
                                 ? i18nc("@info", "Without mail kept offline there is nothing to index; an existing "
                                                  "index is deleted.")
                                 : i18nc("@info", "Only mail kept offline is indexed; nothing extra is downloaded."));
    emit widgetsUpdated();
}

void CachePage::save(QSettings &s)
{
    using Common::SettingsNames;

    if (offlineEverything->isChecked())
        s.setValue(SettingsNames::cacheOfflineKey, SettingsNames::cacheOfflineAll);
    else if (offlineXDays->isChecked())
        s.setValue(SettingsNames::cacheOfflineKey, SettingsNames::cacheOfflineXDays);
    else
        s.setValue(SettingsNames::cacheOfflineKey, SettingsNames::cacheOfflineNone);

    s.setValue(SettingsNames::cacheOfflineNumberDaysKey, offlineNumberOfDays->value());
    s.setValue(SettingsNames::searchIndexKey, searchIndex->isChecked());
    s.setValue(SettingsNames::searchIndexDecryptedKey, searchIndexDecrypted->isChecked());
    s.setValue(SettingsNames::searchIndexAttachmentsKey, searchIndexAttachments->isChecked());
    s.setValue(SettingsNames::searchIndexAttachmentLimitKey, searchIndexAttachmentLimit->value());

    if (watchAll->isChecked()) {
        s.setValue(SettingsNames::watchedFoldersKey, SettingsNames::watchAll);
    } else if (watchSubscribed->isChecked()) {
        s.setValue(SettingsNames::watchedFoldersKey, SettingsNames::watchSubscribed);
    } else {
        s.setValue(SettingsNames::watchedFoldersKey, SettingsNames::watchOnlyInbox);
    }

    emit saved();
}

QWidget *CachePage::asWidget()
{
    return this;
}

bool CachePage::checkValidity() const
{
    // Nothing really special for this class
    return true;
}

bool CachePage::passwordFailures(QString &message) const
{
    Q_UNUSED(message);
    return false;
}

Pop3Page::Pop3Page(SettingsDialog *parent, QSettings &s)
    : QScrollArea(parent)
    , m_host(new QLineEdit)
    , m_port(new QSpinBox)
    , m_security(new QComboBox)
    , m_securityWarning(new QLabel)
    , m_user(new QLineEdit)
    , m_password(new QLineEdit)
    , m_passwordStatus(new QLabel)
    , m_retention(new QComboBox)
    , m_retentionDays(new QSpinBox)
    , m_interval(new QSpinBox)
    , m_pwWatcher(new UiUtils::PasswordWatcher(this, parent->pluginManager(), parent->imapAccess()->credentialAccountId(),
                                               QStringLiteral("pop3")))
{
    using Pop3::Retention;
    using Pop3::Security;
    const Pop3::Settings settings = Pop3::Settings::fromSettings(s);

    auto *contents = new QWidget;
    auto *layout = new QVBoxLayout(contents);
    auto *serverGroup = new QGroupBox(i18nc("@title:group", "Incoming Mail Server"), contents);
    auto *serverForm = new QFormLayout(serverGroup);
    auto *downloadGroup = new QGroupBox(i18nc("@title:group", "Downloading"), contents);
    auto *downloadForm = new QFormLayout(downloadGroup);

    m_host->setObjectName(QStringLiteral("pop3Host"));
    m_port->setObjectName(QStringLiteral("pop3Port"));
    m_security->setObjectName(QStringLiteral("pop3Security"));
    m_securityWarning->setObjectName(QStringLiteral("pop3SecurityWarning"));
    m_user->setObjectName(QStringLiteral("pop3User"));
    m_password->setObjectName(QStringLiteral("pop3Password"));
    m_passwordStatus->setObjectName(QStringLiteral("pop3PasswordStatus"));
    m_retention->setObjectName(QStringLiteral("pop3Retention"));
    m_retentionDays->setObjectName(QStringLiteral("pop3RetentionDays"));
    m_interval->setObjectName(QStringLiteral("pop3Interval"));

    m_host->setText(settings.host);
    m_host->setPlaceholderText(i18nc("@info:placeholder", "pop.example.com"));
    m_security->addItem(i18nc("@item:inlistbox connection security", "SSL/TLS"), static_cast<int>(Security::Tls));
    m_security->addItem(i18nc("@item:inlistbox connection security", "STARTTLS"), static_cast<int>(Security::StartTls));
    m_security->addItem(i18nc("@item:inlistbox connection security", "None"), static_cast<int>(Security::None));
    m_security->setCurrentIndex(m_security->findData(static_cast<int>(settings.security)));
    m_port->setRange(0, 65535);
    m_port->setValue(settings.port);
    m_securityWarning->setWordWrap(true);
    m_securityWarning->setStyleSheet(SettingsDialog::warningStyleSheet());
    m_securityWarning->setText(i18nc("@info", "Your password and your mail cross the network unencrypted, where others "
                                              "can read them."));
    m_user->setText(settings.user);
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText(i18nc("@info:placeholder", "Asked for when needed"));
    m_passwordStatus->setWordWrap(true);

    m_retention->addItem(i18nc("@item:inlistbox", "Keep messages on the server"), static_cast<int>(Retention::Keep));
    m_retention->addItem(i18nc("@item:inlistbox", "Remove messages from the server once downloaded"),
                         static_cast<int>(Retention::AfterDownload));
    m_retention->addItem(i18nc("@item:inlistbox", "Remove messages from the server after some days"),
                         static_cast<int>(Retention::AfterDays));
    m_retention->setCurrentIndex(m_retention->findData(static_cast<int>(settings.retention)));
    m_retentionDays->setRange(1, 3650);
    m_retentionDays->setValue(settings.retentionDays);
    m_retentionDays->setSuffix(i18nc("@item:valuesuffix", " days"));
    m_interval->setRange(0, 1440);
    m_interval->setValue(settings.interval);
    m_interval->setSuffix(i18nc("@item:valuesuffix", " minutes"));
    m_interval->setSpecialValueText(i18nc("@item:valuetext", "Only when asked"));
    m_interval->setToolTip(i18nc("@info:tooltip", "Reloading the folders also checks the server"));

    serverForm->addRow(i18nc("@label:textbox", "Server:"), m_host);
    serverForm->addRow(i18nc("@label:listbox", "Encryption:"), m_security);
    serverForm->addRow(i18nc("@label:spinbox", "Port:"), m_port);
    serverForm->addRow(m_securityWarning);
    serverForm->addRow(i18nc("@label:textbox", "Username:"), m_user);
    serverForm->addRow(i18nc("@label:textbox", "Password:"), m_password);
    serverForm->addRow(m_passwordStatus);
    downloadForm->addRow(i18nc("@label:listbox", "After downloading:"), m_retention);
    downloadForm->addRow(i18nc("@label:spinbox", "Remove after:"), m_retentionDays);
    downloadForm->addRow(i18nc("@label:spinbox", "Check for new mail every:"), m_interval);

    QStringList limits;
    const Imap::AccountCapabilities capabilities(Imap::AccountProtocol::Pop3);
    for (const auto operation : {Imap::AccountOperation::ServerFolders, Imap::AccountOperation::ServerSideFlags,
                                 Imap::AccountOperation::ServerSideSearch, Imap::AccountOperation::SaveDraftsOnServer}) {
        limits << capabilities.limitation(operation).toHtmlEscaped();
    }
    auto *note = new QLabel(contents);
    note->setObjectName(QStringLiteral("pop3Limitations"));
    note->setWordWrap(true);
    note->setTextFormat(Qt::RichText);
    note->setText(i18nc("@info %1 is a list of limitations", "<p>Mail is downloaded to this computer and read there. "
                                                             "Removing the account deletes it.</p><ul>%1</ul>",
                        QStringLiteral("<li>") + limits.join(QStringLiteral("</li><li>")) + QStringLiteral("</li>")));

    layout->addWidget(serverGroup);
    layout->addWidget(downloadGroup);
    layout->addWidget(note);
    layout->addStretch();
    setWidget(contents);
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);

    connect(m_security, &QComboBox::currentIndexChanged, this, &Pop3Page::updateWidgets);
    connect(m_retention, &QComboBox::currentIndexChanged, this, &Pop3Page::updateWidgets);
    connect(m_password, &QLineEdit::textChanged, this, &Pop3Page::updateWidgets);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::stateChanged, this, &Pop3Page::updateWidgets);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingFailed, this, &Pop3Page::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingDone, this, &Pop3Page::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::readingDone, this, [this]() { m_password->setText(m_pwWatcher->password()); });
    connect(parent, &SettingsDialog::reloadPasswordsRequested, m_password, &QLineEdit::clear);
    connect(parent, &SettingsDialog::reloadPasswordsRequested, m_pwWatcher, &UiUtils::PasswordWatcher::reloadPassword);

    updateWidgets();
}

void Pop3Page::updateWidgets()
{
    Pop3::Settings settings;
    settings.security = static_cast<Pop3::Security>(m_security->currentData().toInt());
    m_port->setSpecialValueText(i18nc("@item:valuetext %1 is a port number", "Default (%1)",
                                      QString::number(settings.effectivePort())));
    m_securityWarning->setVisible(settings.security == Pop3::Security::None);
    m_retentionDays->setEnabled(static_cast<Pop3::Retention>(m_retention->currentData().toInt())
                                == Pop3::Retention::AfterDays);

    const bool usable = m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin();
    m_password->setEnabled(usable);
    QString status = m_pwWatcher->progressMessage();
    if (status.isEmpty() && usable && !m_password->text().isEmpty() && !m_pwWatcher->isStorageEncrypted())
        status = i18nc("@info", "This password will be saved in clear text.");
    m_passwordStatus->setText(status);
    m_passwordStatus->setVisible(!status.isEmpty());
    emit widgetsUpdated();
}

void Pop3Page::save(QSettings &s)
{
    Pop3::Settings settings;
    settings.host = m_host->text().trimmed();
    settings.port = static_cast<quint16>(m_port->value());
    settings.security = static_cast<Pop3::Security>(m_security->currentData().toInt());
    settings.user = m_user->text();
    settings.retention = static_cast<Pop3::Retention>(m_retention->currentData().toInt());
    settings.retentionDays = m_retentionDays->value();
    settings.interval = m_interval->value();
    settings.save(s);

    if (m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin())
        m_pwWatcher->setPassword(m_password->text());
    else
        emit saved();
}

QWidget *Pop3Page::asWidget()
{
    return this;
}

bool Pop3Page::checkValidity() const
{
    return !checkProblemWithEmptyTextField(m_host, i18nc("@info:tooltip", "The POP3 server is missing here"));
}

bool Pop3Page::passwordFailures(QString &message) const
{
    if (!m_pwWatcher->isPluginAvailable() || m_pwWatcher->isWaitingForPlugin() || m_pwWatcher->didWriteOk())
        return false;
    message = m_pwWatcher->progressMessage();
    return true;
}

JmapPage::JmapPage(SettingsDialog *parent, QSettings &s)
    : QScrollArea(parent)
    , m_url(new QLineEdit)
    , m_urlStatus(new QLabel)
    , m_user(new QLineEdit)
    , m_authentication(new QComboBox)
    , m_password(new QLineEdit)
    , m_passwordStatus(new QLabel)
    , m_interval(new QSpinBox)
    , m_sending(new QComboBox)
    , m_sendingWarning(new QLabel)
    , m_canSubmit(true)
    , m_pwWatcher(new UiUtils::PasswordWatcher(this, parent->pluginManager(), parent->imapAccess()->credentialAccountId(),
                                               QStringLiteral("jmap")))
{
    const Jmap::Settings settings = Jmap::Settings::fromSettings(s);
    m_canSubmit = settings.canSubmit;

    auto *contents = new QWidget;
    auto *layout = new QVBoxLayout(contents);
    auto *serverGroup = new QGroupBox(i18nc("@title:group", "JMAP Server"), contents);
    auto *serverForm = new QFormLayout(serverGroup);
    auto *syncGroup = new QGroupBox(i18nc("@title:group", "Synchronizing and Sending"), contents);
    auto *syncForm = new QFormLayout(syncGroup);

    m_url->setObjectName(QStringLiteral("jmapUrl"));
    m_urlStatus->setObjectName(QStringLiteral("jmapUrlStatus"));
    m_user->setObjectName(QStringLiteral("jmapUser"));
    m_authentication->setObjectName(QStringLiteral("jmapAuthentication"));
    m_password->setObjectName(QStringLiteral("jmapPassword"));
    m_passwordStatus->setObjectName(QStringLiteral("jmapPasswordStatus"));
    m_interval->setObjectName(QStringLiteral("jmapInterval"));
    m_sending->setObjectName(QStringLiteral("jmapSending"));
    m_sendingWarning->setObjectName(QStringLiteral("jmapSendingWarning"));

    m_url->setText(settings.url);
    m_url->setPlaceholderText(i18nc("@info:placeholder", "jmap.example.com"));
    m_url->setToolTip(i18nc("@info:tooltip", "The server's host name, whose /.well-known/jmap address is asked, or the "
                                             "full address of its JMAP session"));
    m_urlStatus->setWordWrap(true);
    m_urlStatus->setTextFormat(Qt::PlainText);
    m_user->setText(settings.user);
    m_authentication->addItem(i18nc("@item:inlistbox sign-in", "Password"),
                              static_cast<int>(Jmap::Authentication::Basic));
    m_authentication->addItem(i18nc("@item:inlistbox sign-in", "Access token"),
                              static_cast<int>(Jmap::Authentication::Bearer));
    m_authentication->setItemData(1, i18nc("@info:tooltip", "A token made in the provider's settings, such as an app "
                                                            "token; the username is then only shown"),
                                  Qt::ToolTipRole);
    m_authentication->setCurrentIndex(m_authentication->findData(static_cast<int>(settings.authentication)));
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText(i18nc("@info:placeholder", "Asked for when needed"));
    m_passwordStatus->setWordWrap(true);

    m_interval->setRange(0, 1440);
    m_interval->setValue(settings.interval);
    m_interval->setSuffix(i18nc("@item:valuesuffix", " minutes"));
    m_interval->setSpecialValueText(i18nc("@item:valuetext", "Only when asked"));
    m_interval->setToolTip(i18nc("@info:tooltip", "Changes made here are sent soon after they are made; reloading the "
                                                  "folders also synchronizes"));
    m_sending->addItem(i18nc("@item:inlistbox", "Through the JMAP server"), static_cast<int>(Jmap::Sending::Jmap));
    m_sending->addItem(i18nc("@item:inlistbox", "Through the SMTP server on the SMTP page"),
                       static_cast<int>(Jmap::Sending::Smtp));
    m_sending->setCurrentIndex(m_sending->findData(static_cast<int>(settings.sending)));
    m_sendingWarning->setWordWrap(true);
    m_sendingWarning->setStyleSheet(SettingsDialog::warningStyleSheet());
    m_sendingWarning->setText(i18nc("@info", "When last asked, this server did not offer sending for the account. "
                                             "Choose the SMTP server if sending fails."));

    serverForm->addRow(i18nc("@label:textbox", "Server:"), m_url);
    serverForm->addRow(m_urlStatus);
    serverForm->addRow(i18nc("@label:textbox", "Username:"), m_user);
    serverForm->addRow(i18nc("@label:listbox", "Sign in with:"), m_authentication);
    serverForm->addRow(i18nc("@label:textbox", "Password:"), m_password);
    serverForm->addRow(m_passwordStatus);
    syncForm->addRow(i18nc("@label:spinbox", "Check for new mail every:"), m_interval);
    syncForm->addRow(i18nc("@label:listbox", "Send messages:"), m_sending);
    syncForm->addRow(m_sendingWarning);

    auto *note = new QLabel(contents);
    note->setObjectName(QStringLiteral("jmapLimitations"));
    note->setWordWrap(true);
    note->setTextFormat(Qt::RichText);
    note->setText(i18nc("@info", "<p>The mail is kept on the server, with a copy on this computer that the mail "
                                 "views read. Removing the account deletes the copy.</p><ul>"
                                 "<li>New mail is found at the interval above; the server's push notifications are "
                                 "not used yet.</li>"
                                 "<li>Folders that the server did not have when the account was first synchronized "
                                 "stay on this computer only.</li></ul>"));

    layout->addWidget(serverGroup);
    layout->addWidget(syncGroup);
    layout->addWidget(note);
    layout->addStretch();
    setWidget(contents);
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);

    connect(m_url, &QLineEdit::textChanged, this, &JmapPage::updateWidgets);
    connect(m_authentication, &QComboBox::currentIndexChanged, this, &JmapPage::updateWidgets);
    connect(m_sending, &QComboBox::currentIndexChanged, this, &JmapPage::updateWidgets);
    connect(m_sending, &QComboBox::currentIndexChanged, this, [this]() { emit sendingChanged(sendsThroughJmap()); });
    connect(m_password, &QLineEdit::textChanged, this, &JmapPage::updateWidgets);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::stateChanged, this, &JmapPage::updateWidgets);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingFailed, this, &JmapPage::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingDone, this, &JmapPage::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::readingDone, this, [this]() { m_password->setText(m_pwWatcher->password()); });
    connect(parent, &SettingsDialog::reloadPasswordsRequested, m_password, &QLineEdit::clear);
    connect(parent, &SettingsDialog::reloadPasswordsRequested, m_pwWatcher, &UiUtils::PasswordWatcher::reloadPassword);

    updateWidgets();
}

bool JmapPage::sendsThroughJmap() const
{
    return static_cast<Jmap::Sending>(m_sending->currentData().toInt()) == Jmap::Sending::Jmap;
}

void JmapPage::updateWidgets()
{
    const QString entered = m_url->text().trimmed();
    const QUrl session = Jmap::Settings::sessionUrlFor(entered);
    QString urlStatus;
    bool urlProblem = false;
    if (!entered.isEmpty() && !session.isValid()) {
        urlStatus = i18nc("@info", "This is not a server address.");
        urlProblem = true;
    } else if (session.isValid() && !Jmap::Settings::isAcceptable(session)) {
        urlStatus = i18nc("@info", "Only https addresses can be used, so that the sign-in and the mail are encrypted; "
                                   "plain http is allowed only to this computer.");
        urlProblem = true;
    } else if (session.isValid()) {
        urlStatus = i18nc("@info %1 is an address", "Asks %1", session.toDisplayString());
    }
    m_urlStatus->setText(urlStatus);
    m_urlStatus->setStyleSheet(urlProblem ? SettingsDialog::warningStyleSheet() : QString());
    m_urlStatus->setVisible(!urlStatus.isEmpty());

    const bool token = static_cast<Jmap::Authentication>(m_authentication->currentData().toInt())
        == Jmap::Authentication::Bearer;
    if (auto *form = qobject_cast<QFormLayout *>(m_password->parentWidget()->layout())) {
        if (auto *label = qobject_cast<QLabel *>(form->labelForField(m_password)))
            label->setText(token ? i18nc("@label:textbox", "Token:") : i18nc("@label:textbox", "Password:"));
    }
    m_sendingWarning->setVisible(sendsThroughJmap() && !m_canSubmit);

    const bool usable = m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin();
    m_password->setEnabled(usable);
    QString status = m_pwWatcher->progressMessage();
    if (status.isEmpty() && usable && !m_password->text().isEmpty() && !m_pwWatcher->isStorageEncrypted())
        status = token ? i18nc("@info", "This token will be saved in clear text.")
                       : i18nc("@info", "This password will be saved in clear text.");
    m_passwordStatus->setText(status);
    m_passwordStatus->setVisible(!status.isEmpty());
    emit widgetsUpdated();
}

void JmapPage::save(QSettings &s)
{
    Jmap::Settings settings = Jmap::Settings::fromSettings(s);
    settings.url = m_url->text().trimmed();
    settings.user = m_user->text().trimmed();
    settings.authentication = static_cast<Jmap::Authentication>(m_authentication->currentData().toInt());
    settings.interval = m_interval->value();
    settings.sending = static_cast<Jmap::Sending>(m_sending->currentData().toInt());
    settings.save(s);

    if (m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin())
        m_pwWatcher->setPassword(m_password->text());
    else
        emit saved();
}

QWidget *JmapPage::asWidget()
{
    return this;
}

bool JmapPage::checkValidity() const
{
    if (checkProblemWithEmptyTextField(m_url, i18nc("@info:tooltip", "The JMAP server is missing here")))
        return false;
    const QUrl session = Jmap::Settings::sessionUrlFor(m_url->text());
    if (!session.isValid() || !Jmap::Settings::isAcceptable(session)) {
        Gui::SettingsFieldProblem::show(m_url, i18nc("@info:tooltip", "Enter an https address or a host name here"));
        return false;
    }
    Gui::SettingsFieldProblem::clear(m_url);
    return true;
}

bool JmapPage::passwordFailures(QString &message) const
{
    if (!m_pwWatcher->isPluginAvailable() || m_pwWatcher->isWaitingForPlugin() || m_pwWatcher->didWriteOk())
        return false;
    message = m_pwWatcher->progressMessage();
    return true;
}

OutgoingPage::OutgoingPage(SettingsDialog *parent, QSettings &s): QScrollArea(parent), Ui_OutgoingPage(), m_parent(parent)
{
    using Common::SettingsNames;
    Ui_OutgoingPage::setupUi(this);
    m_smtpAccountSettings = new MSA::Account(this, &s, m_parent->imapAccess()->accountName());
    const Imap::AccountProtocol protocol = Imap::AccountCapabilities::forAccount(s).protocol();
    m_pop3 = protocol == Imap::AccountProtocol::Pop3;
    m_noImapSignIn = protocol != Imap::AccountProtocol::Imap;

    portWarningLabel->setStyleSheet(SettingsDialog::warningStyleSheet());

    method->insertItem(NETWORK, tr("Network"));
    method->insertItem(SENDMAIL, tr("Local sendmail-compatible"));
    method->insertItem(IMAP_SENDMAIL, tr("IMAP SENDMAIL Extension"));;
    if (m_noImapSignIn) {
        if (auto *items = qobject_cast<QStandardItemModel *>(method->model()))
            items->item(IMAP_SENDMAIL)->setEnabled(false);
    }

    encryption->insertItem(SMTP, tr("No encryption"));
    encryption->insertItem(SMTP_STARTTLS, tr("Use encryption (STARTTLS)"));
    encryption->insertItem(SSMTP, tr("Force encryption (TLS)"));
    encryption->setCurrentIndex(SSMTP);

    connect(method, static_cast<void (QComboBox::*)(const int)>(&QComboBox::currentIndexChanged), this, &OutgoingPage::slotSetSubmissionMethod);
    connect(encryption, static_cast<void (QComboBox::*)(const int)>(&QComboBox::currentIndexChanged), this, &OutgoingPage::slotSetSubmissionMethod);

    connect(m_smtpAccountSettings, &MSA::Account::submissionMethodChanged, this, &OutgoingPage::updateWidgets);
    connect(m_smtpAccountSettings, &MSA::Account::saveToImapChanged, this, &OutgoingPage::updateWidgets);
    connect(m_smtpAccountSettings, &MSA::Account::serverChanged, this, &OutgoingPage::updateWidgets);
    connect(m_smtpAccountSettings, &MSA::Account::authenticateEnabledChanged, this, &OutgoingPage::updateWidgets);
    connect(m_smtpAccountSettings, &MSA::Account::reuseImapAuthenticationChanged, this, &OutgoingPage::updateWidgets);
    connect(smtpPass, &QLineEdit::textChanged, this, &OutgoingPage::updateWidgets);
    connect(smtpHost, &LineEdit::textEditingFinished, m_smtpAccountSettings, &MSA::Account::setServer);
    connect(smtpUser, &LineEdit::textEditingFinished, m_smtpAccountSettings, &MSA::Account::setUsername);
    connect(smtpPort, &LineEdit::textEditingFinished, this, &OutgoingPage::setPortByText);
    connect(m_smtpAccountSettings, &MSA::Account::showPortWarning, this, &OutgoingPage::showPortWarning);
    connect(smtpAuth, &QAbstractButton::toggled, m_smtpAccountSettings, &MSA::Account::setAuthenticateEnabled);
    connect(smtpAuthReuseImapCreds, &QAbstractButton::toggled, m_smtpAccountSettings, &MSA::Account::setReuseImapAuthentication);
    connect(saveToImap, &QAbstractButton::toggled, m_smtpAccountSettings, &MSA::Account::setSaveToImap);
    connect(saveFolderName, &LineEdit::textEditingFinished, m_smtpAccountSettings, &MSA::Account::setSentMailboxName);
    connect(smtpBurl, &QAbstractButton::toggled, m_smtpAccountSettings, &MSA::Account::setUseBurl);
    connect(sendmail, &LineEdit::textEditingFinished, m_smtpAccountSettings, &MSA::Account::setPathToSendmail);

    m_pwWatcher = new UiUtils::PasswordWatcher(this, m_parent->pluginManager(),
                                               m_parent->imapAccess()->credentialAccountId(),
                                               QStringLiteral("smtp"));
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::stateChanged, this, &OutgoingPage::updateWidgets);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingFailed, this, &OutgoingPage::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::savingDone, this, &OutgoingPage::saved);
    connect(m_pwWatcher, &UiUtils::PasswordWatcher::readingDone, this, &OutgoingPage::slotSetPassword);
    connect(m_parent, &SettingsDialog::reloadPasswordsRequested, smtpPass, &QLineEdit::clear);
    connect(m_parent, &SettingsDialog::reloadPasswordsRequested, m_pwWatcher, &UiUtils::PasswordWatcher::reloadPassword);

    smtpAuthMethod = new QComboBox(this);
    smtpAuthMethod->setObjectName(QStringLiteral("smtpAuthMethod"));
    smtpAuthMethod->addItem(tr("Password"), SettingsNames::authMethodPassword);
    smtpAuthMethod->addItem(tr("OAuth 2.0 sign-in with the provider"), SettingsNames::authMethodOAuth);
    smtpAuthMethod->setCurrentIndex(OAuth::isEnabled(s, OAuth::Service::Smtp) ? 1 : 0);
    smtpOAuthNote = new QLabel(tr("Sending uses the OAuth provider, client and sign-in configured on the IMAP page."),
                               this);
    smtpOAuthNote->setObjectName(QStringLiteral("smtpOAuthNote"));
    smtpOAuthNote->setWordWrap(true);
    int authRow = 0;
    QFormLayout::ItemRole role{};
    formLayout->getWidgetPosition(smtpAuthReuseImapCreds, &authRow, &role);
    formLayout->insertRow(authRow + 1, tr("Authentication method:"), smtpAuthMethod);
    formLayout->insertRow(authRow + 2, smtpOAuthNote);
    connect(smtpAuthMethod, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &OutgoingPage::updateWidgets);
    if (protocol == Imap::AccountProtocol::Jmap) {
        m_jmapNote = new QLabel(i18nc("@info", "Messages are sent through the JMAP server. These settings are used "
                                               "only when the JMAP page sends through an SMTP server instead."),
                                this);
        m_jmapNote->setObjectName(QStringLiteral("smtpJmapNote"));
        m_jmapNote->setWordWrap(true);
        m_jmapNote->setVisible(false);
        formLayout->insertRow(0, m_jmapNote);
    }
    if (m_noImapSignIn) {
        // Sending signs in with its own password: there is no IMAP sign-in or OAuth set up to borrow
        smtpAuthMethod->setCurrentIndex(0);
        if (m_smtpAccountSettings->reuseImapAuthentication())
            m_smtpAccountSettings->setReuseImapAuthentication(false);
    }

    updateWidgets();
}

bool OutgoingPage::usesOAuth() const
{
    return smtpAuthMethod && smtpAuthMethod->currentData().toString() == Common::SettingsNames::authMethodOAuth;
}

void OutgoingPage::slotSetPassword()
{
    smtpPass->setText(m_pwWatcher->password());
}

void OutgoingPage::slotSetSubmissionMethod()
{
    switch (method->currentIndex()) {
    case SENDMAIL:
        m_smtpAccountSettings->setSubmissionMethod(MSA::Account::Method::SENDMAIL);
        break;
    case IMAP_SENDMAIL:
        m_smtpAccountSettings->setSubmissionMethod(MSA::Account::Method::IMAP_SENDMAIL);
        break;
    case NETWORK:
        switch (encryption->currentIndex()) {
        case SMTP:
            m_smtpAccountSettings->setSubmissionMethod(MSA::Account::Method::SMTP);
            break;
        case SMTP_STARTTLS:
            m_smtpAccountSettings->setSubmissionMethod(MSA::Account::Method::SMTP_STARTTLS);
            break;
        case SSMTP:
            m_smtpAccountSettings->setSubmissionMethod(MSA::Account::Method::SSMTP);
            break;
        }
        break;
    default:
        Q_ASSERT(false);
    }
    // Toggle the default ports upon changing the delivery method
    smtpPort->setText(QString::number(m_smtpAccountSettings->port()));
}

void OutgoingPage::setPortByText(const QString &text)
{
    m_smtpAccountSettings->setPort(text.toUShort());
}

void OutgoingPage::updateWidgets()
{
    QFormLayout *lay = formLayout;
    Q_ASSERT(lay);

    switch (m_smtpAccountSettings->submissionMethod()) {
    case MSA::Account::Method::SMTP:
        method->setCurrentIndex(NETWORK);
        encryption->setCurrentIndex(SMTP);
        break;
    case MSA::Account::Method::SMTP_STARTTLS:
        method->setCurrentIndex(NETWORK);
        encryption->setCurrentIndex(SMTP_STARTTLS);
        break;
    case MSA::Account::Method::SSMTP:
        method->setCurrentIndex(NETWORK);
        encryption->setCurrentIndex(SSMTP);
        break;
    case MSA::Account::Method::SENDMAIL:
        method->setCurrentIndex(SENDMAIL);
        encryption->setVisible(false);
        encryptionLabel->setVisible(false);
        break;
    case MSA::Account::Method::IMAP_SENDMAIL:
        method->setCurrentIndex(IMAP_SENDMAIL);
        encryption->setVisible(false);
        encryptionLabel->setVisible(false);
        break;
    }

    switch (m_smtpAccountSettings->submissionMethod()) {
    case MSA::Account::Method::SMTP:
    case MSA::Account::Method::SMTP_STARTTLS:
    case MSA::Account::Method::SSMTP:
    {
        encryption->setVisible(true);
        encryptionLabel->setVisible(true);
        smtpHost->setVisible(true);
        lay->labelForField(smtpHost)->setVisible(true);
        smtpHost->setText(m_smtpAccountSettings->server());
        smtpPort->setVisible(true);
        lay->labelForField(smtpPort)->setVisible(true);
        smtpPort->setText(QString::number(m_smtpAccountSettings->port()));
        smtpPort->setValidator(new QIntValidator(1, 65535, this));
        smtpAuth->setVisible(true);
        lay->labelForField(smtpAuth)->setVisible(true);
        bool authEnabled = m_smtpAccountSettings->authenticateEnabled();
        smtpAuth->setChecked(authEnabled);
        smtpAuthReuseImapCreds->setVisible(authEnabled && !m_noImapSignIn);
        lay->labelForField(smtpAuthReuseImapCreds)->setVisible(authEnabled && !m_noImapSignIn);
        bool reuseImapCreds = m_smtpAccountSettings->reuseImapAuthentication() && !m_noImapSignIn;
        smtpAuthReuseImapCreds->setChecked(reuseImapCreds);
        smtpUser->setVisible(authEnabled && !reuseImapCreds);
        lay->labelForField(smtpUser)->setVisible(authEnabled && !reuseImapCreds);
        smtpUser->setText(m_smtpAccountSettings->username());
        sendmail->setVisible(false);
        lay->labelForField(sendmail)->setVisible(false);
        saveToImap->setVisible(!m_pop3);
        lay->labelForField(saveToImap)->setVisible(!m_pop3);
        {
            // Shown off without changing the stored choice, which applies again on another server
            const bool serverKeepsCopy = UiUtils::ServerDiscovery::keepsSentCopies(m_smtpAccountSettings->server());
            const QSignalBlocker blocker(saveToImap);
            saveToImap->setChecked(m_smtpAccountSettings->saveToImap() && !serverKeepsCopy);
            saveToImap->setEnabled(!serverKeepsCopy);
            saveToImap->setToolTip(serverKeepsCopy ?
                i18nc("@info:tooltip", "This server already keeps a copy of each message it sends in the Sent folder") : QString());
        }
        smtpBurl->setVisible(saveToImap->isChecked() && !m_noImapSignIn);
        lay->labelForField(smtpBurl)->setVisible(saveToImap->isChecked() && !m_noImapSignIn);
        smtpBurl->setChecked(m_smtpAccountSettings->useBurl());

        if (!m_pwWatcher->isPluginAvailable())
            smtpPass->setText(QString());

        passwordWarning->setVisible(authEnabled && !reuseImapCreds && !smtpPass->text().isEmpty());
        if (m_pwWatcher->isStorageEncrypted()) {
            passwordWarning->setStyleSheet(QString());
            passwordWarning->setText(tr("This password will be saved in encrypted storage. "
                "If you do not enter password here, Plasma Impresario will prompt for one when needed."));
        } else {
            passwordWarning->setStyleSheet(SettingsDialog::warningStyleSheet());
            passwordWarning->setText(tr("This password will be saved in clear text. "
                "If you do not enter password here, Plasma Impresario will prompt for one when needed."));
        }

        passwordPluginStatus->setVisible(authEnabled && !reuseImapCreds &&
                                         (!m_pwWatcher->isPluginAvailable() || m_pwWatcher->isWaitingForPlugin() || !m_pwWatcher->didReadOk() || !m_pwWatcher->didWriteOk()));
        passwordPluginStatus->setText(m_pwWatcher->progressMessage());

        smtpPass->setVisible(authEnabled && !reuseImapCreds);
        smtpPass->setEnabled(m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin());
        lay->labelForField(smtpPass)->setVisible(authEnabled && !reuseImapCreds);
        lay->labelForField(smtpPass)->setEnabled(m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin());

        if (smtpAuthMethod) {
            lay->setRowVisible(smtpAuthMethod, authEnabled && !m_noImapSignIn);
            smtpOAuthNote->setVisible(authEnabled && usesOAuth());
            if (authEnabled && usesOAuth()) {
                // The account's OAuth sign-in replaces the SMTP password
                smtpPass->setVisible(false);
                lay->labelForField(smtpPass)->setVisible(false);
                passwordWarning->setVisible(false);
                passwordPluginStatus->setVisible(false);
            }
        }

        break;
    }
    case MSA::Account::Method::SENDMAIL:
    case MSA::Account::Method::IMAP_SENDMAIL:
        encryption->setVisible(false);
        encryptionLabel->setVisible(false);
        smtpHost->setVisible(false);
        lay->labelForField(smtpHost)->setVisible(false);
        smtpPort->setVisible(false);
        lay->labelForField(smtpPort)->setVisible(false);
        showPortWarning(QString());
        smtpAuth->setVisible(false);
        lay->labelForField(smtpAuth)->setVisible(false);
        smtpUser->setVisible(false);
        lay->labelForField(smtpUser)->setVisible(false);
        smtpPass->setVisible(false);
        lay->labelForField(smtpPass)->setVisible(false);
        passwordWarning->setVisible(false);
        passwordPluginStatus->setVisible(false);
        if (smtpAuthMethod) {
            lay->setRowVisible(smtpAuthMethod, false);
            smtpOAuthNote->setVisible(false);
        }
        if (m_smtpAccountSettings->submissionMethod() == MSA::Account::Method::SENDMAIL) {
            sendmail->setVisible(true);
            lay->labelForField(sendmail)->setVisible(true);
            sendmail->setText(m_smtpAccountSettings->pathToSendmail());
            if (sendmail->text().isEmpty())
                sendmail->setText(Common::SettingsNames::sendmailDefaultCmd);
            saveToImap->setVisible(!m_pop3);
            saveToImap->setEnabled(true);
            saveToImap->setToolTip(QString());
            saveToImap->setChecked(m_smtpAccountSettings->saveToImap());
            lay->labelForField(saveToImap)->setVisible(!m_pop3);
        } else {
            sendmail->setVisible(false);
            lay->labelForField(sendmail)->setVisible(false);
            saveToImap->setChecked(true);
            saveToImap->setVisible(false);
            lay->labelForField(saveToImap)->setVisible(false);
        }
        smtpBurl->setVisible(false);
        lay->labelForField(smtpBurl)->setVisible(false);
        smtpBurl->setChecked(m_smtpAccountSettings->useBurl());
        passwordPluginStatus->setVisible(false);
    }
    saveFolderName->setVisible(saveToImap->isChecked());
    lay->labelForField(saveFolderName)->setVisible(saveToImap->isChecked());
    saveFolderName->setText(m_smtpAccountSettings->sentMailboxName());

    emit widgetsUpdated();

}

void OutgoingPage::save(QSettings &s)
{
    m_smtpAccountSettings->saveSettings();

    const bool oauth = method->currentIndex() == NETWORK && smtpAuth->isChecked() && usesOAuth();
    if (oauth)
        s.setValue(Common::SettingsNames::smtpAuthMethodKey, Common::SettingsNames::authMethodOAuth);
    else
        s.remove(Common::SettingsNames::smtpAuthMethodKey);

    if (oauth) {
        emit saved();
    } else if (smtpAuth->isVisibleTo(this) && smtpAuth->isChecked() && m_pwWatcher->isPluginAvailable() && !m_pwWatcher->isWaitingForPlugin()) {
        m_pwWatcher->setPassword(smtpPass->text());
    } else {
        emit saved();
    }
}

void OutgoingPage::showPortWarning(const QString &warning)
{
    if (!warning.isEmpty()) {
        portWarningLabel->setVisible(true);
        portWarningLabel->setText(warning);
    } else {
        portWarningLabel->setVisible(false);
    }

}

void OutgoingPage::setJmapSending(bool jmap)
{
    m_jmapSending = jmap;
    if (m_jmapNote)
        m_jmapNote->setVisible(jmap);
}

QWidget *OutgoingPage::asWidget()
{
    return this;
}

bool OutgoingPage::checkValidity() const
{
    if (m_jmapSending)
        return true;
    switch (m_smtpAccountSettings->submissionMethod()) {
    case MSA::Account::Method::SMTP:
    case MSA::Account::Method::SMTP_STARTTLS:
    case MSA::Account::Method::SSMTP:
        if (checkProblemWithEmptyTextField(smtpHost, tr("The SMTP server hostname is missing here")))
            return false;
        if (checkProblemWithEmptyTextField(smtpUser, tr("The SMTP username is missing here"),
                smtpAuth->isChecked() && !smtpAuthReuseImapCreds->isChecked()))
            return false;
        Gui::SettingsFieldProblem::clear(sendmail);
        break;
    case MSA::Account::Method::SENDMAIL:
        if (checkProblemWithEmptyTextField(sendmail, tr("The sendmail command is missing here")))
            return false;
        Gui::SettingsFieldProblem::clear(smtpHost);
        Gui::SettingsFieldProblem::clear(smtpUser);
        break;
    case MSA::Account::Method::IMAP_SENDMAIL:
        Gui::SettingsFieldProblem::clear(smtpHost);
        Gui::SettingsFieldProblem::clear(smtpUser);
        Gui::SettingsFieldProblem::clear(sendmail);
        break;
    }

    if (checkProblemWithEmptyTextField(
            saveFolderName, tr("Please specify the folder name here"), !m_pop3 && saveToImap->isChecked()))
        return false;

    return true;
}

bool OutgoingPage::passwordFailures(QString &message) const
{
    // The const_cast is needed as Qt4 does not define the arguement of isVisibleTo as const
    if (usesOAuth() || !smtpAuth->isVisibleTo(const_cast<Gui::OutgoingPage*>(this)) || !smtpAuth->isChecked() || !m_pwWatcher->isPluginAvailable() || m_pwWatcher->isWaitingForPlugin() || m_pwWatcher->didWriteOk()) {
        return false;
    } else {
        message = m_pwWatcher->progressMessage();
        return true;
    }
}

}
