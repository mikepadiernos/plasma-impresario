/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Cryptography/MessageModel.h"
#include "Gui/ContactPanel.h"
#include "Gui/EmbeddedPanelsMenu.h"
#include "Gui/MessageDetailsPanel.h"
#include "Gui/MsgListView.h"
#include "Gui/PartWidget.h"
#include "Gui/RelatedMessagesPanel.h"
#include "Gui/SearchResultsPanel.h"
#include "Imap/Model/FavoriteTagsModel.h"
#include "Imap/Model/ItemRoles.h"
#include "Imap/Model/MsgListModel.h"
#include "Imap/Model/UnifiedMsgListModel.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QAction>
#include <QApplication>
#include <QDateTime>
#include <QLabel>
#include <QListWidget>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QTest>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <memory>

namespace {

QVariantList addresses(const QStringList &mailboxes)
{
    QVariantList out;
    for (const auto &mailbox : mailboxes) {
        const auto parts = mailbox.split(QLatin1Char('@'));
        out << QStringList{parts.at(0).toUpper(), QString(), parts.at(0), parts.value(1)};
    }
    return out;
}

/** A fetched message as Imap::Mailbox::Model reports it */
QStandardItem *messageItem(const QString &subject, const QString &from, bool fetched = true)
{
    auto *item = new QStandardItem(subject);
    item->setData(fetched, Imap::Mailbox::RoleIsFetched);
    item->setData(subject, Imap::Mailbox::RoleMessageSubject);
    item->setData(addresses({from}), Imap::Mailbox::RoleMessageFrom);
    return item;
}

/** Hosts panels in a shown window, like the reader column does */
struct Host {
    QWidget window;
    QVBoxLayout *layout;
    Host()
        : layout(new QVBoxLayout(&window))
    {
        layout->addWidget(new QWidget(&window), 1);
        window.resize(500, 600);
        window.show();
    }
    template<typename T>
    T *add(T *panel)
    {
        layout->addWidget(panel);
        return panel;
    }
};

template<typename T>
T *child(QWidget *panel, const QString &name)
{
    return panel->findChild<T *>(name);
}

/** A folder of found messages as FolderSearch lists them, with the same data in every column */
std::unique_ptr<QStandardItemModel> foundMessages(const QList<std::pair<QString, int>> &subjectsAndHours)
{
    using namespace Imap::Mailbox;
    auto model = std::make_unique<QStandardItemModel>(0, MsgListModel::COLUMN_COUNT);
    uint uid = 0;
    for (const auto &[subject, hour] : subjectsAndHours) {
        const QDateTime date(QDate(2026, 11, 25), QTime(hour, 0), QTimeZone::UTC);
        QList<QStandardItem *> items;
        ++uid;
        for (int column = 0; column < MsgListModel::COLUMN_COUNT; ++column) {
            auto *item = new QStandardItem(subject);
            item->setData(true, RoleIsFetched);
            item->setData(uid, RoleMessageUid);
            item->setData(subject, RoleMessageSubject);
            item->setData(date, RoleMessageDate);
            item->setData(date, RoleMessageInternalDate);
            item->setData(true, RoleMessageIsMarkedRead);
            item->setData(QStringLiteral("Archive"), RoleMailboxName);
            items << item;
        }
        model->appendRow(items);
    }
    return model;
}

QStringList shownSubjects(const QAbstractItemModel *model)
{
    QStringList subjects;
    for (int row = 0; row < model->rowCount(); ++row)
        subjects << model->index(row, 0).data(Imap::Mailbox::RoleMessageSubject).toString();
    return subjects;
}

QString placeholder(QWidget *panel)
{
    return child<QLabel>(panel, panel->objectName() + QLatin1String("Placeholder"))->text();
}

}

class EmbeddedPanelsTest : public QObject
{
    Q_OBJECT
private slots:
    void descriptorsAndDefaults()
    {
        const auto details = Gui::MessageDetailsPanel::panelDescriptor();
        const auto contacts = Gui::ContactPanel::panelDescriptor();
        const auto related = Gui::RelatedMessagesPanel::panelDescriptor();
        QCOMPARE(details.configKey, QStringLiteral("MessageDetailsPanel"));
        QCOMPARE(contacts.configKey, QStringLiteral("ContactPanel"));
        QCOMPARE(related.configKey, QStringLiteral("RelatedMessagesPanel"));
        // Off by default so that the shell keeps the classic look
        QVERIFY(!details.defaultEnabled);
        QVERIFY(!contacts.defaultEnabled);
        QVERIFY(!related.defaultEnabled);
        QCOMPARE(details.defaultPlacement, Gui::EmbeddedPanel::Placement::RightColumn);

        Gui::MessageDetailsPanel panel;
        QCOMPARE(panel.objectName(), QStringLiteral("messageDetailsPanel"));
        QVERIFY(!panel.isPanelEnabled());
        QVERIFY(!panel.shouldBeShown());
        QCOMPARE(placeholder(&panel), i18nc("@info", "No message selected"));

        for (const auto placement : Gui::EmbeddedPanel::placements()) {
            const QString id = Gui::EmbeddedPanel::placementId(placement);
            QCOMPARE(Gui::EmbeddedPanel::placementFromId(id, Gui::EmbeddedPanel::Placement::Footer), placement);
            QVERIFY(!Gui::EmbeddedPanel::placementTitle(placement).isEmpty());
        }
        QCOMPARE(Gui::EmbeddedPanel::placementFromId(QStringLiteral("nowhere"), Gui::EmbeddedPanel::Placement::Footer),
                 Gui::EmbeddedPanel::Placement::Footer);

        QSignalSpy placementSpy(&panel, &Gui::EmbeddedPanel::placementChanged);
        panel.setPlacement(Gui::EmbeddedPanel::Placement::LeftColumn);
        panel.setPlacement(Gui::EmbeddedPanel::Placement::LeftColumn);
        QCOMPARE(placementSpy.count(), 1);
        QCOMPARE(panel.placement(), Gui::EmbeddedPanel::Placement::LeftColumn);
    }

    void detailsFollowTheMessage()
    {
        QStandardItemModel model;
        auto *item = messageItem(QStringLiteral("Quarterly report"), QStringLiteral("ann@example.org"), false);
        item->setData(addresses({QStringLiteral("bob@example.org"), QStringLiteral("carol@example.org")}), Imap::Mailbox::RoleMessageTo);
        item->setData(QStringLiteral("INBOX"), Imap::Mailbox::RoleMailboxName);
        item->setData(true, Imap::Mailbox::RoleMessageIsMarkedFlagged);
        item->setData(quint64(4096), Imap::Mailbox::RoleMessageSize);
        auto *root = new QStandardItem(QStringLiteral("root"));
        root->setData(QStringLiteral("multipart/signed"), Imap::Mailbox::RolePartMimeType);
        item->appendRow(root);
        model.appendRow(item);

        Host host;
        auto *panel = host.add(new Gui::MessageDetailsPanel);
        QSignalSpy relevance(panel, &Gui::EmbeddedPanel::relevanceChanged);
        panel->setPanelEnabled(true);
        panel->setAutoHide(true);
        QVERIFY(panel->isHidden());

        panel->setMessage(item->index());
        QVERIFY(!panel->hasContent());
        QVERIFY(panel->isHidden());
        QCOMPARE(placeholder(panel), i18nc("@info", "Loading message…"));

        // The envelope arrives later and is announced through dataChanged
        item->setData(true, Imap::Mailbox::RoleIsFetched);
        QTRY_VERIFY(panel->hasContent());
        QVERIFY(panel->isVisible());
        QCOMPARE(relevance.last().constFirst().toBool(), true);
        QCOMPARE(panel->fieldText(QStringLiteral("Subject")), QStringLiteral("Quarterly report"));
        QVERIFY(panel->fieldText(QStringLiteral("From")).contains(QStringLiteral("ANN")));
        QVERIFY(panel->fieldText(QStringLiteral("To")).contains(QStringLiteral("CAROL")));
        QVERIFY(panel->fieldText(QStringLiteral("Cc")).isEmpty());
        QCOMPARE(panel->fieldText(QStringLiteral("Folder")), QStringLiteral("INBOX"));
        // Only a window with several accounts names the message's account
        QVERIFY(panel->fieldText(QStringLiteral("Account")).isEmpty());
        panel->setAccountResolver([](const QModelIndex &message) {
            return message.isValid() ? QStringLiteral("Home") : QString();
        });
        QTRY_COMPARE(panel->fieldText(QStringLiteral("Account")), QStringLiteral("Home"));
        panel->setAccountResolver([](const QModelIndex &) { return QString(); });
        QTRY_VERIFY(panel->fieldText(QStringLiteral("Account")).isEmpty());
        QVERIFY(!panel->fieldText(QStringLiteral("Size")).isEmpty());
        QCOMPARE(panel->fieldText(QStringLiteral("Status")),
                 i18nc("@info message status", "Unread") + i18nc("@info separator of message status", ", ")
                     + i18nc("@info message status", "Flagged"));
        // Without the reader's results, MIME-level signing is never presented as verified
        QCOMPARE(panel->fieldText(QStringLiteral("Security")), i18nc("@info message security", "Signed, not verified"));

        item->setData(true, Imap::Mailbox::RoleMessageIsMarkedRead);
        QTRY_VERIFY(panel->fieldText(QStringLiteral("Status")).startsWith(i18nc("@info message status", "Read")));

        panel->setMessage(QModelIndex());
        QVERIFY(panel->isHidden());
        QCOMPARE(placeholder(panel), i18nc("@info", "No message selected"));

        // Without auto-hide, the panel stays and explains why it is empty
        panel->setAutoHide(false);
        QVERIFY(panel->isVisible());
        panel->setPanelEnabled(false);
        QVERIFY(panel->isHidden());
    }

    void securityFollowsTheReader()
    {
        using Security = UiUtils::MessageSecurity;
        QStandardItemModel model;
        auto *item = messageItem(QStringLiteral("Release"), QStringLiteral("ann@example.org"));
        auto *body = new QStandardItem(QStringLiteral("body"));
        body->setData(QByteArrayLiteral("multipart/signed"), Imap::Mailbox::RolePartMimeType);
        auto *signedText = new QStandardItem(QStringLiteral("text"));
        signedText->setData(QByteArrayLiteral("text/plain"), Imap::Mailbox::RolePartMimeType);
        body->appendRow(signedText);
        item->appendRow(body);
        model.appendRow(item);

        Host host;
        auto *panel = host.add(new Gui::MessageDetailsPanel);
        panel->setPanelEnabled(true);
        panel->setMessage(item->index());
        const auto *row = child<QWidget>(panel, QStringLiteral("messageDetailsPanelSecurityRow"));
        const auto *icon = child<QLabel>(panel, QStringLiteral("messageDetailsPanelSecurityIcon"));
        QVERIFY(row && icon);
        QCOMPARE(panel->security().signature, Security::Signature::NotVerified);
        QCOMPARE(panel->fieldText(QStringLiteral("Security")), i18nc("@info message security", "Signed, not verified"));
        QVERIFY(!icon->isHidden());
        QCOMPARE(icon->accessibleName(), panel->fieldText(QStringLiteral("Security")));
        QVERIFY(row->accessibleName().contains(panel->fieldText(QStringLiteral("Security"))));

        // The reader's part model forwards results of the cryptography layer, which arrive asynchronously.
        Cryptography::MessageModel reader(nullptr, item->index());
        panel->setMessageModel(&reader);
        QTRY_COMPARE(panel->security().signature, Security::Signature::NotVerified);
        body->setData(true, Imap::Mailbox::RolePartSignatureVerifySupported);
        body->setData(false, Imap::Mailbox::RolePartDecryptionSupported);
        body->setData(true, Imap::Mailbox::RolePartCryptoNotFinishedYet);
        QTRY_COMPARE(panel->security().signature, Security::Signature::Pending);
        QCOMPARE(panel->fieldText(QStringLiteral("Security")), i18nc("@info message security", "Signed, verifying the signature…"));

        body->setData(QStringLiteral("Ann <ann@example.org>"), Imap::Mailbox::RolePartSignatureSignerName);
        body->setData(QStringLiteral("Verified signature"), Imap::Mailbox::RolePartCryptoTLDR);
        body->setData(true, Imap::Mailbox::RolePartSignatureValidDisregardingTrust);
        body->setData(true, Imap::Mailbox::RolePartSignatureValidTrusted);
        body->setData(false, Imap::Mailbox::RolePartCryptoNotFinishedYet);
        QTRY_COMPARE(panel->security().signature, Security::Signature::Trusted);
        QCOMPARE(panel->fieldText(QStringLiteral("Security")),
                 i18nc("@info message security", "Valid signature from %1", QStringLiteral("Ann <ann@example.org>")));
        QVERIFY(row->toolTip().contains(QLatin1String("Verified signature")));
        QCOMPARE(icon->accessibleName(), panel->fieldText(QStringLiteral("Security")));

        body->setData(false, Imap::Mailbox::RolePartSignatureValidTrusted);
        body->setData(false, Imap::Mailbox::RolePartSignatureValidDisregardingTrust);
        body->setData(true, Imap::Mailbox::RolePartSignatureKeyMissing);
        QTRY_COMPARE(panel->security().signature, Security::Signature::UnknownKey);
        QCOMPARE(panel->fieldText(QStringLiteral("Security")), i18nc("@info message security", "Signed with an unknown key, not verified"));

        // A part model of another message is ignored, and so is a destroyed one.
        auto *other = messageItem(QStringLiteral("Other"), QStringLiteral("bob@example.org"));
        model.appendRow(other);
        {
            Cryptography::MessageModel otherReader(nullptr, other->index());
            panel->setMessageModel(&otherReader);
            QTRY_COMPARE(panel->security().signature, Security::Signature::UnknownKey);
        }
        QTRY_COMPARE(panel->security().signature, Security::Signature::UnknownKey);
        panel->setMessageModel(nullptr);
        QTRY_COMPARE(panel->security().signature, Security::Signature::UnknownKey);

        // Unprotected mail hides the row and the icon.
        panel->setMessage(other->index());
        QVERIFY(panel->security().isEmpty());
        QVERIFY(panel->fieldText(QStringLiteral("Security")).isEmpty());
    }

    void securityTexts()
    {
        using Security = UiUtils::MessageSecurity;
        Security security;
        QVERIFY(Gui::MessageDetailsPanel::securityText(security).isEmpty());
        QVERIFY(Gui::MessageDetailsPanel::securityIconName(security).isEmpty());
        const QList<Security::Signature> signatures{Security::Signature::Pending, Security::Signature::NotVerified,
                                                    Security::Signature::Trusted, Security::Signature::Untrusted,
                                                    Security::Signature::Bad, Security::Signature::UnknownKey,
                                                    Security::Signature::Unverifiable};
        QSet<QString> texts;
        for (const auto signature : signatures) {
            security.signature = signature;
            texts.insert(Gui::MessageDetailsPanel::securityText(security));
            QVERIFY(!Gui::MessageDetailsPanel::securityIconName(security).isEmpty());
        }
        // Every state has its own text, so that none depends on the icon alone
        QCOMPARE(texts.size(), signatures.size());

        security = {};
        const QList<Security::Encryption> encryptions{Security::Encryption::Pending, Security::Encryption::NotDecrypted,
                                                      Security::Encryption::Decrypted, Security::Encryption::Failed};
        texts.clear();
        for (const auto encryption : encryptions) {
            security.encryption = encryption;
            texts.insert(Gui::MessageDetailsPanel::securityText(security));
            QVERIFY(!Gui::MessageDetailsPanel::securityIconName(security).isEmpty());
        }
        QCOMPARE(texts.size(), encryptions.size());

        security.encryption = Security::Encryption::NotDecrypted;
        security.inlinePgp = true;
        QCOMPARE(Gui::MessageDetailsPanel::securityText(security),
                 i18nc("@info message security", "Encrypted with inline PGP, not decrypted"));
        security.encryption = Security::Encryption::Decrypted;
        security.inlinePgp = false;
        security.signature = Security::Signature::Bad;
        QCOMPARE(Gui::MessageDetailsPanel::securityText(security).split(QLatin1Char('\n')).size(), 2);
        QCOMPARE(Gui::MessageDetailsPanel::securityIconName(security), QStringLiteral("security-low"));
    }

    void sizeHintIgnoresContent()
    {
        // Splitters size a panel when it is placed, usually before it shows a message
        QStandardItemModel model;
        auto *item = messageItem(QStringLiteral("Plans"), QStringLiteral("ann@example.org"));
        item->setData(addresses({QStringLiteral("bob@example.org"), QStringLiteral("carol@example.org"),
                                 QStringLiteral("dave@example.org"), QStringLiteral("erin@example.org")}),
                      Imap::Mailbox::RoleMessageTo);
        model.appendRow(item);

        Host host;
        auto *details = host.add(new Gui::MessageDetailsPanel);
        auto *contacts = host.add(new Gui::ContactPanel);
        for (Gui::MessageContextPanel *panel : std::initializer_list<Gui::MessageContextPanel *>{details, contacts}) {
            panel->setPanelEnabled(true);
            const QSize empty = panel->sizeHint();
            QVERIFY(empty.height() > 0);
            panel->setMessage(item->index());
            QVERIFY(panel->hasContent());
            QCOMPARE(panel->sizeHint(), empty);
            panel->setMessage(QModelIndex());
            QCOMPARE(panel->sizeHint(), empty);
        }
        // Details ask for more rows than contacts
        QVERIFY(details->sizeHint().height() > contacts->sizeHint().height());
    }

    void detailsForgetDestroyedModel()
    {
        auto *model = new QStandardItemModel;
        auto *item = messageItem(QStringLiteral("Gone soon"), QStringLiteral("ann@example.org"));
        model->appendRow(item);
        Gui::MessageDetailsPanel panel;
        panel.setPanelEnabled(true);
        panel.setMessage(item->index());
        QVERIFY(panel.hasContent());
        delete model;
        QTRY_VERIFY(!panel.hasContent());
        QVERIFY(!panel.message().isValid());
    }

    void distinctReplyToIsListed()
    {
        QStandardItemModel model;
        auto *item = messageItem(QStringLiteral("Plans"), QStringLiteral("ann@example.org"));
        item->setData(addresses({QStringLiteral("ann@example.org"), QStringLiteral("team@example.org")}),
                      Imap::Mailbox::RoleMessageReplyTo);
        model.appendRow(item);

        Host host;
        auto *panel = host.add(new Gui::ContactPanel);
        panel->setPanelEnabled(true);
        panel->setMessage(item->index());
        QCOMPARE(panel->contactCount(), 2);
        auto *list = child<QListWidget>(panel, QStringLiteral("contactPanelList"));
        QVERIFY(list);
        QVERIFY(list->item(0)->text().contains(i18nc("@info contact role", "Reply-To")));
        QVERIFY(panel->contactText(1).contains(QStringLiteral("team@example.org")));
        QVERIFY(list->item(1)->text().contains(i18nc("@info contact role", "Reply-To")));
    }

    void contactsAreListedOnce()
    {
        QStandardItemModel model;
        auto *item = messageItem(QStringLiteral("Plans"), QStringLiteral("ann@example.org"));
        item->setData(addresses({QStringLiteral("ANN@example.org")}), Imap::Mailbox::RoleMessageReplyTo);
        item->setData(addresses({QStringLiteral("bob@example.org")}), Imap::Mailbox::RoleMessageTo);
        QVariantList cc = addresses({QStringLiteral("ann@example.org")});
        cc << QStringList{QString(), QString(), QStringLiteral("undisclosed-recipients"), QString()};
        item->setData(cc, Imap::Mailbox::RoleMessageCc);
        model.appendRow(item);

        Host host;
        auto *panel = host.add(new Gui::ContactPanel);
        panel->setPanelEnabled(true);
        auto *write = child<QToolButton>(panel, QStringLiteral("contactPanelWrite"));
        auto *copy = child<QToolButton>(panel, QStringLiteral("contactPanelCopy"));
        auto *addressBook = child<QToolButton>(panel, QStringLiteral("contactPanelAddressBook"));
        QVERIFY(write && copy && addressBook);
        QVERIFY(!write->isEnabled());

        panel->setMessage(item->index());
        QCOMPARE(panel->contactCount(), 2);
        QVERIFY(panel->contactText(0).contains(QStringLiteral("ann@example.org")));
        QVERIFY(panel->contactText(1).contains(QStringLiteral("bob@example.org")));
        auto *list = child<QListWidget>(panel, QStringLiteral("contactPanelList"));
        QVERIFY(list);
        // A Reply-To that repeats the sender is what servers report when the header is missing.
        QVERIFY(!list->item(0)->text().contains(i18nc("@info contact role", "Reply-To")));
        QVERIFY(list->item(0)->text().contains(i18nc("@info contact role", "Cc")));
        QCOMPARE(list->currentRow(), 0);
        QVERIFY(write->isEnabled());
        QVERIFY(copy->isEnabled());
        QVERIFY(!addressBook->isEnabled());

        QSignalSpy compose(panel, &Gui::ContactPanel::composeRequested);
        QSignalSpy manage(panel, &Gui::ContactPanel::manageContactRequested);
        list->setCurrentRow(1);
        write->click();
        QCOMPARE(compose.count(), 1);
        const QUrl mailto = compose.constFirst().constFirst().toUrl();
        QCOMPARE(mailto.scheme(), QStringLiteral("mailto"));
        QVERIFY(mailto.toString().contains(QStringLiteral("bob@example.org")));

        panel->openCurrentInAddressBook();
        QCOMPARE(manage.count(), 0);
        panel->setAddressBookAvailable(true);
        QVERIFY(addressBook->isEnabled());
        addressBook->click();
        QCOMPARE(manage.count(), 1);
        QCOMPARE(manage.constFirst().constFirst().toUrl().scheme(), QStringLiteral("x-trojita-manage-contact"));

        // The selection survives a refresh
        item->setData(true, Imap::Mailbox::RoleMessageIsMarkedRead);
        QTest::qWait(10);
        QCOMPARE(list->currentRow(), 1);

        auto *empty = messageItem(QStringLiteral("Nobody"), QString());
        empty->setData(QVariant(), Imap::Mailbox::RoleMessageFrom);
        model.appendRow(empty);
        panel->setAutoHide(true);
        panel->setMessage(empty->index());
        QCOMPARE(panel->contactCount(), 0);
        QVERIFY(!panel->hasContent());
        QVERIFY(panel->isHidden());
    }

    void relatedMessagesAreGrouped()
    {
        QStandardItemModel list;
        list.appendRow(messageItem(QStringLiteral("Plans"), QStringLiteral("bob@example.org")));
        list.appendRow(messageItem(QStringLiteral("Invoice"), QStringLiteral("ann@example.org")));
        list.appendRow(messageItem(QStringLiteral("Other"), QStringLiteral("carol@example.org")));
        auto *current = messageItem(QStringLiteral("Re: Plans"), QStringLiteral("ann@example.org"));
        list.appendRow(current);

        Host host;
        auto *panel = host.add(new Gui::RelatedMessagesPanel);
        panel->setMessageList(&list);
        panel->setMessage(current->index());
        // A turned-off panel does not scan the list
        QVERIFY(panel->conversation().isEmpty());

        panel->setPanelEnabled(true);
        QCOMPARE(panel->conversation().size(), 1);
        QCOMPARE(panel->sameSender().size(), 1);
        QCOMPARE(panel->conversation().constFirst().row(), 0);
        QCOMPARE(panel->sameSender().constFirst().row(), 1);
        auto *tree = child<QTreeWidget>(panel, QStringLiteral("relatedMessagesPanelList"));
        QVERIFY(tree);
        QCOMPARE(tree->topLevelItemCount(), 2);
        QCOMPARE(tree->topLevelItem(0)->childCount(), 1);
        QVERIFY(tree->topLevelItem(0)->child(0)->text(0).startsWith(QStringLiteral("Plans")));

        QSignalSpy activated(panel, &Gui::RelatedMessagesPanel::messageActivated);
        tree->setCurrentItem(tree->topLevelItem(1)->child(0));
        panel->activateCurrent();
        QCOMPARE(activated.count(), 1);
        QCOMPARE(activated.constFirst().constFirst().value<QModelIndex>().row(), 1);
        // Group headers are not messages
        tree->setCurrentItem(tree->topLevelItem(0));
        panel->activateCurrent();
        QCOMPARE(activated.count(), 1);

        // New arrivals are picked up after a short delay
        list.appendRow(messageItem(QStringLiteral("Fwd: plans"), QStringLiteral("dave@example.org")));
        QTRY_COMPARE(panel->conversation().size(), 2);

        panel->setAutoHide(true);
        QVERIFY(panel->isVisible());
        panel->setMessage(list.index(2, 0));
        QVERIFY(!panel->hasContent());
        QVERIFY(panel->isHidden());
        QCOMPARE(placeholder(panel), i18nc("@info", "No related messages in this folder"));
    }

    void toolTipsNeverRenderMessageMarkup()
    {
        // Tooltips detect rich text on their own; text taken from a message must stay literal.
        const auto literal = [](const QString &toolTip, const QString &markup) {
            return toolTip.contains(markup.toHtmlEscaped()) && !toolTip.contains(markup);
        };
        const QString name = QStringLiteral("<b>Mallory</b>");
        const QString subject = QStringLiteral("<img src=x>Invoice");
        const QString signer = QStringLiteral("<font color=green>Valid</font>");

        QStandardItemModel model;
        auto *item = messageItem(QStringLiteral("Re: Invoice"), QStringLiteral("mallory@example.org"));
        item->setData(
            QVariantList{QStringList{name, QString(), QStringLiteral("mallory"), QStringLiteral("example.org")}},
            Imap::Mailbox::RoleMessageFrom);
        auto *body = new QStandardItem(QStringLiteral("body"));
        body->setData(QByteArrayLiteral("multipart/signed"), Imap::Mailbox::RolePartMimeType);
        item->appendRow(body);
        model.appendRow(messageItem(subject, QStringLiteral("mallory@example.org")));
        model.appendRow(item);

        Host host;
        auto *contacts = host.add(new Gui::ContactPanel);
        contacts->setPanelEnabled(true);
        contacts->setMessage(item->index());
        auto *list = child<QListWidget>(contacts, QStringLiteral("contactPanelList"));
        QVERIFY(list && list->count() > 0);
        QVERIFY2(literal(list->item(0)->toolTip(), name), qPrintable(list->item(0)->toolTip()));

        auto *related = host.add(new Gui::RelatedMessagesPanel);
        related->setMessageList(&model);
        related->setMessage(item->index());
        related->setPanelEnabled(true);
        auto *tree = child<QTreeWidget>(related, QStringLiteral("relatedMessagesPanelList"));
        QVERIFY(tree && tree->topLevelItemCount() > 0 && tree->topLevelItem(0)->childCount() > 0);
        const QString relatedTip = tree->topLevelItem(0)->child(0)->toolTip(0);
        QVERIFY2(literal(relatedTip, subject), qPrintable(relatedTip));

        auto *details = host.add(new Gui::MessageDetailsPanel);
        details->setPanelEnabled(true);
        details->setMessage(item->index());
        Cryptography::MessageModel reader(nullptr, item->index());
        details->setMessageModel(&reader);
        body->setData(true, Imap::Mailbox::RolePartSignatureVerifySupported);
        body->setData(false, Imap::Mailbox::RolePartDecryptionSupported);
        body->setData(signer, Imap::Mailbox::RolePartSignatureSignerName);
        body->setData(signer, Imap::Mailbox::RolePartCryptoTLDR);
        body->setData(QStringLiteral("<a href=\"https://example.org\">details</a>"),
            Imap::Mailbox::RolePartCryptoDetailedMessage);
        body->setData(true, Imap::Mailbox::RolePartSignatureValidDisregardingTrust);
        body->setData(true, Imap::Mailbox::RolePartSignatureValidTrusted);
        body->setData(false, Imap::Mailbox::RolePartCryptoNotFinishedYet);
        QTRY_COMPARE(details->security().signature, UiUtils::MessageSecurity::Signature::Trusted);
        const auto *row = child<QWidget>(details, QStringLiteral("messageDetailsPanelSecurityRow"));
        QVERIFY(row);
        QVERIFY2(literal(row->toolTip(), signer), qPrintable(row->toolTip()));
        QVERIFY(!row->toolTip().contains(QLatin1String("<a href")));

        // The reader's own status banner shows the same strings
        Gui::PartStatusWidget banner(nullptr);
        banner.showStatus(QString(), signer, signer);
        const auto labels = banner.findChildren<QLabel *>();
        for (const auto *label : labels) {
            if (label->text() == signer)
                QCOMPARE(label->textFormat(), Qt::PlainText);
        }

        Imap::Mailbox::FavoriteTagsModel tags;
        auto *search = host.add(new Gui::SearchResultsPanel(&tags));
        search->setStatus(QStringLiteral("1 message found"), name);
        auto *status = child<QLabel>(search, QStringLiteral("searchResultsPanelStatus"));
        QVERIFY(status);
        QVERIFY(literal(status->toolTip(), name));
    }

    void menuControlsEveryPanel()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("plasma-impresariorc"));
        auto config = KSharedConfig::openConfig(path, KConfig::SimpleConfig);

        Host host;
        auto *details = host.add(new Gui::MessageDetailsPanel);
        auto *contacts = host.add(new Gui::ContactPanel);
        Gui::EmbeddedPanelsMenu menu(config);
        menu.addPanel(details);
        menu.addPanel(contacts);
        QCOMPARE(menu.objectName(), QStringLiteral("embeddedPanelsMenu"));
        QCOMPARE(menu.actions().size(), 2);
        QVERIFY(menu.findChild<QMenu *>(QStringLiteral("embeddedPanelMessageDetailsMenu")));
        QVERIFY(menu.findChild<QMenu *>(QStringLiteral("embeddedPanelContactMenu")));
        QCOMPARE(menu.visibleAction(details)->objectName(), QStringLiteral("embeddedPanelMessageDetails"));
        QCOMPARE(menu.placementAction(contacts, Gui::EmbeddedPanel::Placement::Footer)->objectName(),
                 QStringLiteral("embeddedPanelContactPlacementFooter"));
        QVERIFY(!menu.visibleAction(details)->isChecked());
        QVERIFY(!menu.autoHideAction(details)->isEnabled());
        QVERIFY(menu.placementAction(details, Gui::EmbeddedPanel::Placement::RightColumn)->isChecked());
        QVERIFY(details->isHidden());

        menu.visibleAction(details)->trigger();
        QVERIFY(details->isPanelEnabled());
        QVERIFY(details->isVisible());
        QVERIFY(menu.autoHideAction(details)->isEnabled());
        menu.autoHideAction(details)->trigger();
        QVERIFY(details->isHidden());
        menu.placementAction(details, Gui::EmbeddedPanel::Placement::LeftColumn)->trigger();
        QCOMPARE(details->placement(), Gui::EmbeddedPanel::Placement::LeftColumn);
        QVERIFY(!menu.placementAction(details, Gui::EmbeddedPanel::Placement::RightColumn)->isChecked());
        QCOMPARE(contacts->placement(), Gui::EmbeddedPanel::Placement::RightColumn);

        auto reread = KSharedConfig::openConfig(path, KConfig::SimpleConfig);
        reread->reparseConfiguration();
        const KConfigGroup appearance(reread, QStringLiteral("Appearance"));
        QCOMPARE(appearance.readEntry("MessageDetailsPanelVisible", false), true);
        QCOMPARE(appearance.readEntry("MessageDetailsPanelAutoHide", false), true);
        QCOMPARE(appearance.readEntry("MessageDetailsPanelPlacement", QString()), QStringLiteral("left"));
        QVERIFY(!appearance.hasKey("ContactPanelVisible"));

        Gui::MessageDetailsPanel restored;
        Gui::EmbeddedPanelsMenu restoredMenu(reread);
        restoredMenu.addPanel(&restored);
        QVERIFY(restored.isPanelEnabled());
        QVERIFY(restored.autoHide());
        QCOMPARE(restored.placement(), Gui::EmbeddedPanel::Placement::LeftColumn);
        QVERIFY(restoredMenu.placementAction(&restored, Gui::EmbeddedPanel::Placement::LeftColumn)->isChecked());
    }

    void searchResultsAreListedAndSorted()
    {
        const auto descriptor = Gui::SearchResultsPanel::panelDescriptor();
        QCOMPARE(descriptor.id, QStringLiteral("SearchResults"));
        QCOMPARE(descriptor.configKey, QStringLiteral("SearchResultsPanel"));
        // Off by default, so that searches list their results in the message list as before
        QVERIFY(!descriptor.defaultEnabled);
        QCOMPARE(descriptor.defaultPlacement, Gui::EmbeddedPanel::Placement::RightColumn);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto state = KSharedConfig::openConfig(dir.filePath(QStringLiteral("state")), KConfig::SimpleConfig);
        Imap::Mailbox::FavoriteTagsModel tags;
        Host host;
        auto *panel = host.add(new Gui::SearchResultsPanel(&tags));
        panel->setStateConfig(state);
        QCOMPARE(panel->objectName(), QStringLiteral("searchResultsPanel"));
        QVERIFY(!panel->hasContent());
        QVERIFY(!panel->isSearchShown());
        QVERIFY(panel->sortsByRelevance());
        QVERIFY(!placeholder(panel).isEmpty());
        auto *reveal = child<QToolButton>(panel, QStringLiteral("searchResultsPanelReveal"));
        auto *stop = child<QToolButton>(panel, QStringLiteral("searchResultsPanelStop"));
        auto *retry = child<QToolButton>(panel, QStringLiteral("searchResultsPanelRetry"));
        auto *server = child<QToolButton>(panel, QStringLiteral("searchResultsPanelSearchServer"));
        QVERIFY(reveal && stop && retry && server);
        QVERIFY(stop->isHidden() && retry->isHidden() && server->isHidden());

        auto work = foundMessages({{QStringLiteral("lunch"), 4}, {QStringLiteral("budget"), 1}});
        auto home = foundMessages({{QStringLiteral("budget review"), 3}, {QStringLiteral("news"), 2}});
        panel->results()->setAccountSource(QStringLiteral("work"), QStringLiteral("Work"), work.get());
        panel->results()->setAccountSource(QStringLiteral("home"), QStringLiteral("Home"), home.get());
        panel->setPanelEnabled(true);
        panel->setSearchShown(true, {QStringLiteral("budget")});
        QVERIFY(panel->hasContent());
        QVERIFY(panel->isVisible());
        Gui::MsgListView *view = panel->view();
        QCOMPARE(view->model(), panel->prettyResults());
        // The best matches first, and equal ones newest first
        QCOMPARE(shownSubjects(view->model()), (QStringList{QStringLiteral("budget review"), QStringLiteral("budget"),
                                                            QStringLiteral("lunch"), QStringLiteral("news")}));

        auto *byDate = panel->findChild<QAction *>(QStringLiteral("searchResultsPanelSortDate"));
        QVERIFY(byDate);
        byDate->trigger();
        QVERIFY(!panel->sortsByRelevance());
        QCOMPARE(shownSubjects(view->model()), (QStringList{QStringLiteral("lunch"), QStringLiteral("budget review"),
                                                            QStringLiteral("news"), QStringLiteral("budget")}));
        state->reparseConfiguration();
        QCOMPARE(KConfigGroup(state, QStringLiteral("SearchResultsPanel")).readEntry("SortByRelevance", true), false);
        {
            // The sorting is kept for the next session
            Gui::SearchResultsPanel restored(&tags);
            restored.setStateConfig(state);
            QVERIFY(!restored.sortsByRelevance());
        }
        panel->findChild<QAction *>(QStringLiteral("searchResultsPanelSortRelevance"))->trigger();
        QVERIFY(panel->sortsByRelevance());
        QCOMPARE(shownSubjects(view->model()).constFirst(), QStringLiteral("budget review"));
        // A search without text lists the newest first
        panel->setSearchShown(true, QStringList());
        QCOMPARE(shownSubjects(view->model()).constFirst(), QStringLiteral("lunch"));

        panel->setStatus(QStringLiteral("4 messages found"), QStringLiteral("Work: 2 found"));
        QCOMPARE(panel->statusText(), QStringLiteral("4 messages found"));
        auto *status = child<QLabel>(panel, QStringLiteral("searchResultsPanelStatus"));
        QVERIFY(status->isVisible());
        QVERIFY(status->toolTip().contains(QStringLiteral("Work: 2 found")));
        panel->setSearchActions(true, false, true);
        QVERIFY(!stop->isHidden() && retry->isHidden() && !server->isHidden());
        QSignalSpy stopped(panel, &Gui::SearchResultsPanel::stopRequested);
        QSignalSpy server_(panel, &Gui::SearchResultsPanel::searchServerRequested);
        stop->click();
        server->click();
        QCOMPARE(stopped.count(), 1);
        QCOMPARE(server_.count(), 1);

        // Opening a result hands over the message of the account's model
        QVERIFY(!reveal->isEnabled());
        QSignalSpy activated(panel, &Gui::SearchResultsPanel::messageActivated);
        QSignalSpy revealed(panel, &Gui::SearchResultsPanel::revealRequested);
        const QModelIndex first = view->model()->index(0, 0);
        view->setCurrentIndex(first);
        emit view->activated(first);
        QCOMPARE(activated.count(), 1);
        const QModelIndex message = activated.constFirst().constFirst().value<QModelIndex>();
        QCOMPARE(message.model(), static_cast<const QAbstractItemModel *>(work.get()));
        QCOMPARE(message.data(Imap::Mailbox::RoleMessageSubject).toString(), QStringLiteral("lunch"));
        QCOMPARE(panel->currentMessage(), message);
        QVERIFY(reveal->isEnabled());
        reveal->click();
        QCOMPARE(revealed.count(), 1);
        QCOMPARE(revealed.constFirst().constFirst().value<QModelIndex>(), message);

        // Without a search, the panel waits for one and can hide itself
        panel->setSearchShown(false);
        QVERIFY(!panel->hasContent());
        QVERIFY(panel->statusText().isEmpty());
        QVERIFY(stop->isHidden() && server->isHidden());
        QVERIFY(!reveal->isEnabled());
        panel->setAutoHide(true);
        QVERIFY(panel->isHidden());
        panel->setSearchShown(true, {QStringLiteral("budget")});
        QVERIFY(panel->isVisible());

        QSignalSpy enabled(panel, &Gui::SearchResultsPanel::enabledChanged);
        panel->setPanelEnabled(false);
        QCOMPARE(enabled.count(), 1);
        QCOMPARE(enabled.constFirst().constFirst().toBool(), false);
    }
};

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    EmbeddedPanelsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_EmbeddedPanels.moc"
