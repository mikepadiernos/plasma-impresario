/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "AccountSidebar.h"

#include <QEvent>
#include <QFont>
#include <QIcon>
#include <QKeyEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QToolButton>
#include <QVBoxLayout>

#include <KLocalizedString>

#include "Common/AccountRegistry.h"
#include "Common/AccountStatus.h"
#include "UiUtils/IconLoader.h"

namespace {
const char accountIdProperty[] = "accountId";
const char attentionProperty[] = "accountNeedsAttention";
const char nameProperty[] = "accountName";
const char statusTipProperty[] = "accountStatusTip";

void configureHeaderButton(QToolButton *button) {
  button->setAutoRaise(true);
  button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  // Keep section-header parity with Plasma Opus: text starts at the left,
  // indicator icon sits at the far right.
  button->setLayoutDirection(Qt::RightToLeft);
  button->setStyleSheet(
      QStringLiteral("QToolButton { text-align: left; padding: 4px 8px; }"));
  button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  button->setFocusPolicy(Qt::StrongFocus);
}

QString headerAccount(const QToolButton *header) {
  return header->property(accountIdProperty).toString();
}
} // namespace

namespace Gui {

AccountSidebar::AccountSidebar(QWidget *folders, QWidget *parent)
    : QWidget(parent), m_unifiedInbox(new QToolButton(this)),
      m_unifiedSpam(new QToolButton(this)), m_folders(folders),
      m_layout(new QVBoxLayout(this)) {
  setObjectName(QStringLiteral("accountSidebar"));
  m_layout->setContentsMargins(0, 0, 0, 0);
  m_layout->setSpacing(0);

  m_unifiedInbox->setObjectName(QStringLiteral("unifiedInboxHeader"));
  configureHeaderButton(m_unifiedInbox);
  m_unifiedInbox->setCheckable(true);
  m_unifiedInbox->setIcon(
      UiUtils::SymbolicIcon::fromTheme(QStringLiteral("mail-folder-inbox")));
  m_unifiedInbox->setText(i18nc("@action:button", "Unified Inbox"));
  m_unifiedInbox->setAccessibleName(
      i18nc("@label:accessibility", "Unified Inbox"));
  m_unifiedInbox->setToolTip(
      i18nc("@info:tooltip", "Show the INBOX of all accounts in one list"));
  m_unifiedInbox->installEventFilter(this);
  connect(m_unifiedInbox, &QToolButton::clicked, this,
          &AccountSidebar::unifiedInboxActivated);

  m_unifiedSpam->setObjectName(QStringLiteral("unifiedSpamHeader"));
  configureHeaderButton(m_unifiedSpam);
  m_unifiedSpam->setCheckable(true);
  m_unifiedSpam->setIcon(
      UiUtils::SymbolicIcon::fromTheme(QStringLiteral("mail-folder-junk")));
  m_unifiedSpam->setText(i18nc("@action:button", "Unified Spam"));
  m_unifiedSpam->setAccessibleName(
      i18nc("@label:accessibility", "Unified Spam"));
  m_unifiedSpam->setToolTip(
      i18nc("@info:tooltip",
            "Show the Junk or Spam folder of all accounts in one list"));
  m_unifiedSpam->installEventFilter(this);
  connect(m_unifiedSpam, &QToolButton::clicked, this,
          &AccountSidebar::unifiedSpamActivated);

  setUnifiedInboxActive(false);
  setUnifiedSpamActive(false);

  m_layout->addWidget(m_folders, 1);
  // Focus entering the sidebar goes to the folders, as it did before the
  // sidebar wrapped them
  setFocusProxy(m_folders);
}

QList<QToolButton *> AccountSidebar::headers() const {
  QList<QToolButton *> shown;
  for (QToolButton *header : m_headers) {
    if (!header->isHidden())
      shown.append(header);
  }
  return shown;
}

bool AccountSidebar::unifiedInboxActive() const {
  return m_unifiedInbox->isChecked();
}

void AccountSidebar::setUnifiedInboxActive(bool active) {
  {
    const QSignalBlocker blocker(m_unifiedInbox);
    m_unifiedInbox->setChecked(active);
  }
  {
    const QSignalBlocker blocker(m_unifiedSpam);
    if (active)
      m_unifiedSpam->setChecked(false);
  }

  const bool inboxShown = m_unifiedInbox->isChecked();
  const bool spamShown = m_unifiedSpam->isChecked();

  QFont inboxFont = m_unifiedInbox->font();
  inboxFont.setBold(inboxShown);
  m_unifiedInbox->setFont(inboxFont);

  QFont spamFont = m_unifiedSpam->font();
  spamFont.setBold(spamShown);
  m_unifiedSpam->setFont(spamFont);

  m_unifiedInbox->setAccessibleDescription(
      inboxShown ? i18nc("@info:accessibility Unified Inbox state", "Shown")
                 : i18nc("@info:accessibility Unified Inbox state", "Hidden"));
  m_unifiedSpam->setAccessibleDescription(
      spamShown ? i18nc("@info:accessibility Unified Spam state", "Shown")
                : i18nc("@info:accessibility Unified Spam state", "Hidden"));
}

bool AccountSidebar::unifiedSpamActive() const {
  return m_unifiedSpam->isChecked();
}

void AccountSidebar::setUnifiedSpamActive(bool active) {
  {
    const QSignalBlocker blocker(m_unifiedSpam);
    m_unifiedSpam->setChecked(active);
  }
  {
    const QSignalBlocker blocker(m_unifiedInbox);
    if (active)
      m_unifiedInbox->setChecked(false);
  }

  const bool spamShown = m_unifiedSpam->isChecked();
  const bool inboxShown = m_unifiedInbox->isChecked();

  QFont spamFont = m_unifiedSpam->font();
  spamFont.setBold(spamShown);
  m_unifiedSpam->setFont(spamFont);

  QFont inboxFont = m_unifiedInbox->font();
  inboxFont.setBold(inboxShown);
  m_unifiedInbox->setFont(inboxFont);

  m_unifiedSpam->setAccessibleDescription(
      spamShown ? i18nc("@info:accessibility Unified Spam state", "Shown")
                : i18nc("@info:accessibility Unified Spam state", "Hidden"));
  m_unifiedInbox->setAccessibleDescription(
      inboxShown ? i18nc("@info:accessibility Unified Inbox state", "Shown")
                 : i18nc("@info:accessibility Unified Inbox state", "Hidden"));
}

void AccountSidebar::refresh(const Common::AccountRegistry &accounts,
                             const Common::AccountStatusTracker &status) {
  const QStringList ids = accounts.accountIds();
  const QString active = accounts.activeAccount();
  if (active != m_activeAccount)
    m_expanded = true;
  m_activeAccount = active;

  // Keep existing headers, so that a status change does not take focus away
  // from them
  QList<QToolButton *> headers;
  QList<QToolButton *> unused = m_headers;
  for (const QString &id : ids) {
    QToolButton *header = nullptr;
    for (QToolButton *candidate : std::as_const(unused)) {
      if (headerAccount(candidate) == id) {
        header = candidate;
        break;
      }
    }
    if (header) {
      unused.removeOne(header);
    } else {
      header = new QToolButton(this);
      header->setObjectName(QStringLiteral("accountHeader"));
      header->setProperty(accountIdProperty, id);
      configureHeaderButton(header);
      header->installEventFilter(this);
      header->setContextMenuPolicy(Qt::CustomContextMenu);
      connect(header, &QToolButton::clicked, this,
              [this, header]() { activateHeader(header); });
      connect(header, &QWidget::customContextMenuRequested, this,
              [this, header](const QPoint &pos) {
                emit accountMenuRequested(headerAccount(header),
                                          header->mapToGlobal(pos));
              });
    }
    const Common::AccountStatus accountStatus = status.status(id);
    const bool attention =
        Common::AccountStatusTracker::needsAttention(accountStatus.kind);
    const QString name = accounts.displayName(id);
    header->setProperty(nameProperty, name);
    header->setProperty(attentionProperty, attention);
    QString tip = name;
    if (attention) {
      tip = i18nc("@info:tooltip account name and its status", "%1: %2", name,
                  Common::AccountStatusTracker::label(accountStatus.kind));
      if (!accountStatus.detail.isEmpty())
        tip += QLatin1String(": ") + accountStatus.detail;
    }
    header->setProperty(statusTipProperty, tip);
    updateHeaderText(header);
    headers.append(header);
  }
  for (QToolButton *header : std::as_const(unused)) {
    m_unread.remove(headerAccount(header));
    header->deleteLater();
  }
  m_headers = headers;

  while (QLayoutItem *item = m_layout->takeAt(0))
    delete item;
  const bool grouped = m_headers.size() > 1;
  m_unifiedInbox->setVisible(grouped);
  m_unifiedSpam->setVisible(grouped);
  if (grouped) {
    m_layout->addWidget(m_unifiedInbox);
    m_layout->addWidget(m_unifiedSpam);
  }

  bool afterActive = false;
  for (QToolButton *header : std::as_const(m_headers)) {
    header->setVisible(grouped);
    if (!grouped)
      continue;
    m_layout->addWidget(header);
    if (headerAccount(header) == m_activeAccount) {
      m_layout->addWidget(m_folders, 1);
      afterActive = true;
    }
  }
  if (!afterActive)
    m_layout->addWidget(m_folders, 1);
  // Keeps the headers together at the top while the folders are collapsed
  m_layout->addStretch(0);
  m_stretchIndex = m_layout->count() - 1;
  if (m_footer)
    m_layout->addWidget(m_footer);
  setFoldersExpanded(grouped ? m_expanded : true);
}

void AccountSidebar::setFooter(QWidget *footer) {
  if (footer == m_footer)
    return;
  if (m_footer) {
    m_layout->removeWidget(m_footer);
    m_footer->deleteLater();
  }
  m_footer = footer;
  // The layout takes the footer over, keeping it hidden if it hid itself
  if (m_footer)
    m_layout->addWidget(m_footer);
}

void AccountSidebar::setUnreadCount(const QString &accountId, int count) {
  if (count < 0)
    m_unread.remove(accountId);
  else
    m_unread.insert(accountId, count);
  for (QToolButton *header : std::as_const(m_headers)) {
    if (headerAccount(header) == accountId)
      updateHeaderText(header);
  }
}

void AccountSidebar::updateHeaderText(QToolButton *header) {
  const QString name = header->property(nameProperty).toString();
  const int unread = m_unread.value(headerAccount(header), 0);
  QString tip = header->property(statusTipProperty).toString();
  QFont font = header->font();
  font.setBold(unread > 0);
  header->setFont(font);
  if (unread > 0) {
    header->setText(i18nc("@action:button account name and its unread count",
                          "%1 (%2)", name, unread));
    header->setAccessibleName(
        i18ncp("@info:accessibility account name and its unread count",
               "%2, %1 unread", "%2, %1 unread", unread, name));
    tip += QLatin1Char('\n') + i18ncp("@info:tooltip",
                                      "%1 unread message in Inbox",
                                      "%1 unread messages in Inbox", unread);
  } else {
    header->setText(name);
    header->setAccessibleName(name);
  }
  header->setToolTip(tip);
}

void AccountSidebar::activateHeader(QToolButton *header) {
  const QString id = headerAccount(header);
  if (id == m_activeAccount) {
    setFoldersExpanded(!m_expanded);
    return;
  }
  emit accountActivated(id);
}

void AccountSidebar::setFoldersExpanded(bool expanded) {
  m_expanded = expanded;
  m_folders->setVisible(expanded);
  if (m_stretchIndex >= 0)
    m_layout->setStretch(m_stretchIndex, expanded ? 0 : 1);
  updateHeaderStates();
}

void AccountSidebar::updateHeaderStates() {
  for (QToolButton *header : std::as_const(m_headers)) {
    const bool open = headerAccount(header) == m_activeAccount && m_expanded;
    const bool attention = header->property(attentionProperty).toBool();
    QIcon icon;
    if (attention)
      icon = UiUtils::SymbolicIcon::fromTheme(QStringLiteral("dialog-warning"));
    else if (open)
      icon = UiUtils::SymbolicIcon::fromTheme(QStringLiteral("go-down"));
    else
      icon = UiUtils::SymbolicIcon::fromTheme(QStringLiteral("go-next"));
    header->setIcon(icon);
    header->setAccessibleDescription(
        open ? i18nc("@info:accessibility account folders", "Folders shown")
             : i18nc("@info:accessibility account folders", "Folders hidden"));
  }
}

QList<QToolButton *> AccountSidebar::focusButtons() const {
  QList<QToolButton *> buttons;
  if (m_unifiedInbox->isVisible())
    buttons.append(m_unifiedInbox);
  if (m_unifiedSpam->isVisible())
    buttons.append(m_unifiedSpam);
  buttons.append(headers());
  return buttons;
}

bool AccountSidebar::eventFilter(QObject *watched, QEvent *event) {
  auto *header = qobject_cast<QToolButton *>(watched);
  const bool knownHeader =
      header && (m_headers.contains(header) || header == m_unifiedInbox ||
                 header == m_unifiedSpam);
  if (knownHeader && event->type() == QEvent::KeyPress) {
    const int key = static_cast<QKeyEvent *>(event)->key();
    if (key == Qt::Key_Return || key == Qt::Key_Enter) {
      if (header == m_unifiedInbox)
        m_unifiedInbox->click();
      else if (header == m_unifiedSpam)
        m_unifiedSpam->click();
      else
        activateHeader(header);
      return true;
    }
    if (key == Qt::Key_Up || key == Qt::Key_Down) {
      const QList<QToolButton *> shown = focusButtons();
      const int index = shown.indexOf(header) + (key == Qt::Key_Up ? -1 : 1);
      if (index >= 0 && index < shown.size())
        shown.at(index)->setFocus(Qt::OtherFocusReason);
      return true;
    }
  }
  return QWidget::eventFilter(watched, event);
}

} // namespace Gui
