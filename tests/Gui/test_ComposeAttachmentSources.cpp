/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <memory>

#include <QApplication>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTextEdit>

#include <KLocalizedString>

#include "Common/MetaTypes.h"
#include "Composer/MessageComposer.h"
#include "Gui/ComposeAttachmentSources.h"
#include "Gui/InlineNotificationBar.h"

using Gui::ComposeAttachmentSources;
using Gui::InlineNotificationBar;

class ComposeAttachmentSourcesTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void cleanup();
    void requestedFileIsAttachedOnceFromBothSources();
    void refusedRequestsAreListedWithTheAttachedOnes();
    void allRequestsRefusedShowsOnlyTheRefusals();
    void unreadableChosenFileIsReported();
    void linkRequestIsRefused();
    void nothingIsUnfinishedInitially();
    void withoutComposerNothingIsAttached();

private:
    QString writeFile(const QString &name);
    void createSources(std::shared_ptr<Composer::MessageComposer> composer);

    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<QWidget> m_window;
    std::shared_ptr<Composer::MessageComposer> m_composer;
    InlineNotificationBar *m_handoffNotice = nullptr;
    InlineNotificationBar *m_fetchNotice = nullptr;
    QTextEdit *m_text = nullptr;
    ComposeAttachmentSources *m_sources = nullptr;
};

void ComposeAttachmentSourcesTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    KLocalizedString::setApplicationDomain("plasma-impresario");
    Common::registerMetaTypes();
}

void ComposeAttachmentSourcesTest::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    m_window = std::make_unique<QWidget>();
    m_handoffNotice = new InlineNotificationBar(m_window.get());
    m_fetchNotice = new InlineNotificationBar(m_window.get());
    m_text = new QTextEdit(m_window.get());
    m_composer = std::make_shared<Composer::MessageComposer>(nullptr);
    createSources(m_composer);
}

void ComposeAttachmentSourcesTest::cleanup()
{
    m_window.reset();
    m_sources = nullptr;
    m_handoffNotice = nullptr;
    m_fetchNotice = nullptr;
    m_text = nullptr;
    m_composer.reset();
    m_dir.reset();
}

QString ComposeAttachmentSourcesTest::writeFile(const QString &name)
{
    const QString path = m_dir->filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write("attached\n") < 0)
        return QString();
    return path;
}

void ComposeAttachmentSourcesTest::createSources(std::shared_ptr<Composer::MessageComposer> composer)
{
    delete m_sources;
    m_sources = new ComposeAttachmentSources(m_window.get(), nullptr, std::move(composer), m_handoffNotice,
                                             m_fetchNotice, m_text);
}

void ComposeAttachmentSourcesTest::requestedFileIsAttachedOnceFromBothSources()
{
    const QString path = writeFile(QStringLiteral("report.txt"));
    QVERIFY(!path.isEmpty());

    // The mailto: URL and the command line are resolved separately, and may name the same file
    m_sources->attachRequestedFiles({path}, {path});

    QCOMPARE(m_composer->rowCount(), 1);
    QCOMPARE(m_handoffNotice->kind(), InlineNotificationBar::Kind::Info);
    QVERIFY2(m_handoffNotice->text().contains(QLatin1String("report.txt")), qPrintable(m_handoffNotice->text()));
    QVERIFY(m_handoffNotice->text().contains(QLatin1String("another application")));
}

void ComposeAttachmentSourcesTest::refusedRequestsAreListedWithTheAttachedOnes()
{
    const QString path = writeFile(QStringLiteral("report.txt"));
    const QString hidden = writeFile(QStringLiteral(".secret"));
    QVERIFY(!path.isEmpty());
    QVERIFY(!hidden.isEmpty());
    const QString missing = m_dir->filePath(QStringLiteral("missing.txt"));

    // A mailto: URL may not attach hidden files; the command line may
    m_sources->attachRequestedFiles({hidden}, {path, missing});

    QCOMPARE(m_composer->rowCount(), 1);
    QCOMPARE(m_handoffNotice->kind(), InlineNotificationBar::Kind::Error);
    const QString text = m_handoffNotice->text();
    QVERIFY2(text.startsWith(QLatin1String("2 requested files could not be attached:")), qPrintable(text));
    QVERIFY(text.contains(QLatin1String("missing.txt")));
    QVERIFY(text.contains(QLatin1String(".secret")));
    QVERIFY(text.contains(QLatin1String("hidden")));
    // What was attached is still named, to be checked before sending
    QVERIFY(text.contains(QLatin1String("report.txt")));
}

void ComposeAttachmentSourcesTest::allRequestsRefusedShowsOnlyTheRefusals()
{
    const QString missing = m_dir->filePath(QStringLiteral("missing.txt"));

    m_sources->attachRequestedFiles({}, {missing});

    QCOMPARE(m_composer->rowCount(), 0);
    QCOMPARE(m_handoffNotice->kind(), InlineNotificationBar::Kind::Error);
    QVERIFY2(m_handoffNotice->text().startsWith(QLatin1String("A requested file could not be attached:")),
             qPrintable(m_handoffNotice->text()));
    QVERIFY(!m_handoffNotice->text().contains(QLatin1String("another application")));
}

void ComposeAttachmentSourcesTest::unreadableChosenFileIsReported()
{
    const QString path = writeFile(QStringLiteral("chosen.txt"));
    QVERIFY(!path.isEmpty());
    const QUrl missing = QUrl::fromLocalFile(m_dir->filePath(QStringLiteral("gone.txt")));

    m_sources->attachFiles({QUrl::fromLocalFile(path), missing});

    QCOMPARE(m_composer->rowCount(), 1);
    // Chosen files are reported with those being fetched, not as another application's request
    QVERIFY(m_handoffNotice->text().isEmpty());
    QCOMPARE(m_fetchNotice->kind(), InlineNotificationBar::Kind::Error);
    QVERIFY2(m_fetchNotice->text().contains(QLatin1String("gone.txt")), qPrintable(m_fetchNotice->text()));
}

void ComposeAttachmentSourcesTest::linkRequestIsRefused()
{
    m_sources->refuseLinkRequest(2);

    QCOMPARE(m_handoffNotice->kind(), InlineNotificationBar::Kind::Error);
    QVERIFY2(m_handoffNotice->text().contains(QLatin1String("asked to attach 2 files")),
             qPrintable(m_handoffNotice->text()));
    QCOMPARE(m_composer->rowCount(), 0);
}

void ComposeAttachmentSourcesTest::nothingIsUnfinishedInitially()
{
    QVERIFY(m_sources->unfinishedTransfers().isEmpty());
    const QString path = writeFile(QStringLiteral("local.txt"));
    m_sources->attachFiles({QUrl::fromLocalFile(path)});
    // Local files are attached at once, with nothing left to fetch
    QCOMPARE(m_composer->rowCount(), 1);
    QVERIFY(m_sources->unfinishedTransfers().isEmpty());
}

void ComposeAttachmentSourcesTest::withoutComposerNothingIsAttached()
{
    createSources(nullptr);
    const QString path = writeFile(QStringLiteral("report.txt"));

    m_sources->attachRequestedFiles({}, {path});
    m_sources->attachFiles({QUrl::fromLocalFile(m_dir->filePath(QStringLiteral("gone.txt")))});

    QCOMPARE(m_composer->rowCount(), 0);
    QVERIFY(m_handoffNotice->text().isEmpty());
    QVERIFY(m_fetchNotice->text().isEmpty());
    QVERIFY(m_sources->unfinishedTransfers().isEmpty());
    // Without the main window, Nextcloud is not offered
    m_sources->chooseFromNextcloud();
}

int main(int argc, char **argv)
{
    QTemporaryDir home;
    if (!home.isValid())
        return 1;
    qputenv("HOME", home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
    qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
    qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toUtf8());
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    ComposeAttachmentSourcesTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_ComposeAttachmentSources.moc"
