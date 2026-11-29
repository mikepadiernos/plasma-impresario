/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <memory>

#include <QApplication>
#include <QLabel>
#include <QSet>
#include <QSettings>
#include <QSplitter>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QVBoxLayout>

#include "Gui/EmbeddedPanel.h"
#include "Gui/ShellLayoutCoordinator.h"

using Gui::ShellLayoutCoordinator;
using Region = Gui::ShellLayoutCoordinator::Region;

namespace {

class TestPanel : public Gui::EmbeddedPanel {
public:
  explicit TestPanel(const QString &id)
      : EmbeddedPanel(descriptorFor(id), QStringLiteral("testPanel") + id,
                      nullptr) {}
  bool hasContent() const override { return true; }
  QWidget *focusTarget() const override { return nullptr; }

private:
  static Descriptor descriptorFor(const QString &id) {
    Descriptor descriptor;
    descriptor.id = id;
    descriptor.configKey = id;
    descriptor.title = id;
    descriptor.defaultEnabled = true;
    return descriptor;
  }
};

/** @short The shell's splitters, as MainWindow::createShell() builds them */
struct Shell {
  QWidget window;
  QSplitter *body = new QSplitter(Qt::Vertical);
  QSplitter *row = new QSplitter(Qt::Horizontal);
  QWidget *mainArea = new QWidget;
  QSplitter *left = new QSplitter(Qt::Vertical);
  QSplitter *right = new QSplitter(Qt::Vertical);
  QSplitter *footer = new QSplitter(Qt::Horizontal);
  QSplitter *readerColumn = new QSplitter(Qt::Vertical);
  QLabel *reader = new QLabel(QStringLiteral("reader"));
  QSet<const QSplitter *> withContent;
  ShellLayoutCoordinator coordinator;

  Shell() {
    readerColumn->addWidget(reader);
    auto *mainLayout = new QVBoxLayout(mainArea);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(readerColumn);
    left->addWidget(new QLabel(QStringLiteral("folders")));
    row->addWidget(left);
    row->addWidget(mainArea);
    row->addWidget(right);
    row->setStretchFactor(1, 1);
    body->addWidget(row);
    body->addWidget(footer);
    body->setStretchFactor(0, 1);
    auto *layout = new QVBoxLayout(&window);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(body);
    window.resize(1000, 700);

    ShellLayoutCoordinator::Splitters splitters;
    splitters.body = body;
    splitters.row = row;
    splitters.mainArea = mainArea;
    splitters.left = left;
    splitters.right = right;
    splitters.footer = footer;
    splitters.readerColumn = readerColumn;
    coordinator.attach(splitters, [this](const QSplitter *region) {
      return withContent.contains(region);
    });
    for (QSplitter *region : {left, right, footer})
      region->hide();
  }
};

} // namespace

class ShellLayoutCoordinatorTest : public QObject {
  Q_OBJECT

private:
  QTemporaryDir m_dir;

  std::unique_ptr<QSettings> settings(const QString &name) {
    return std::make_unique<QSettings>(m_dir.filePath(name),
                                       QSettings::IniFormat);
  }

private slots:
  void savedSplitterSizes() {
    QSplitter splitter;
    splitter.addWidget(new QLabel(QStringLiteral("a")));
    splitter.addWidget(new QLabel(QStringLiteral("b")));
    splitter.resize(400, 100);
    splitter.setSizes({150, 250});
    const QList<int> sizes =
        ShellLayoutCoordinator::savedSplitterSizes(splitter.saveState());
    QCOMPARE(sizes.size(), 2);
    // The state keeps the requested sizes, before the handle takes its share
    QVERIFY(sizes.at(0) > 0);
    QVERIFY(sizes.at(1) > sizes.at(0));
    QVERIFY(ShellLayoutCoordinator::savedSplitterSizes(QByteArray("junk"))
                .isEmpty());
    QVERIFY(ShellLayoutCoordinator::savedSplitterSizes({}).isEmpty());
  }

  void regionsFollowContent() {
    Shell shell;
    QVERIFY(shell.coordinator.isAttached());
    QCOMPARE(shell.coordinator.region(Region::Left), shell.left);
    QCOMPARE(shell.coordinator.region(Region::Footer), shell.footer);
    shell.withContent.insert(shell.left);
    shell.coordinator.updateRegions();
    QVERIFY(shell.coordinator.isShown(Region::Left));
    QVERIFY(!shell.coordinator.isShown(Region::Right));
    QVERIFY(!shell.coordinator.isShown(Region::Footer));
    QVERIFY(!shell.right->isVisibleTo(&shell.window));
    QVERIFY(shell.left->isVisibleTo(&shell.window));
  }

  void pendingSizesWaitForLayout() {
    Shell shell;
    shell.withContent.insert(shell.left);
    auto saved = settings(QStringLiteral("pending.ini"));
    saved->setValue(QStringLiteral("shellLeftColumnWidth"), 200);
    shell.coordinator.restoreExtents(*saved, {}, false);
    // Before the shell is shown, its size says nothing; the sizes wait
    shell.coordinator.updateRegions(false, true);
    shell.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&shell.window));
    QTRY_COMPARE(shell.row->sizes().at(0), 200);
    QVERIFY(shell.row->sizes().at(1) > 600);
  }

  void regionTakesAtMostTwoFifths() {
    Shell shell;
    shell.withContent.insert(shell.left);
    auto saved = settings(QStringLiteral("clamp.ini"));
    saved->setValue(QStringLiteral("shellLeftColumnWidth"), 900);
    shell.coordinator.restoreExtents(*saved, {}, false);
    shell.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&shell.window));
    shell.coordinator.updateRegions(false, true);
    QTRY_COMPARE(shell.row->sizes().at(0), shell.row->width() * 2 / 5);
  }

  void sidesSwapTheirExtents() {
    Shell shell;
    auto saved = settings(QStringLiteral("swap.ini"));
    saved->setValue(QStringLiteral("shellLeftColumnWidth"), 150);
    saved->setValue(QStringLiteral("shellRightColumnWidth"), 250);
    saved->setValue(QStringLiteral("shellFooterHeight"), 90);
    shell.coordinator.restoreExtents(*saved, {}, true);
    QCOMPARE(shell.coordinator.extent(Region::Left), 250);
    QCOMPARE(shell.coordinator.extent(Region::Right), 150);
    QCOMPARE(shell.coordinator.extent(Region::Footer), 90);
    // Hidden regions keep their extents when the sides trade places
    shell.coordinator.swapSideExtents();
    QCOMPARE(shell.coordinator.extent(Region::Left), 150);
    QCOMPARE(shell.coordinator.extent(Region::Right), 250);
  }

  void panelsFillRegionWithoutAnchor() {
    Shell shell;
    auto *panel = new TestPanel(QStringLiteral("A"));
    shell.right->addWidget(panel);
    shell.withContent.insert(shell.right);
    shell.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&shell.window));
    shell.coordinator.updateRegions(false, true);
    QTRY_VERIFY(shell.right->height() > 0);
    shell.coordinator.fitPanelRegion(shell.right);
    QCOMPARE(shell.right->sizes().at(0), shell.right->height());
  }

  void readerKeepsAThird() {
    Shell shell;
    auto *panel = new TestPanel(QStringLiteral("Below"));
    shell.readerColumn->addWidget(panel);
    // The panel asks for more than the column has
    panel->setMinimumHeight(0);
    shell.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&shell.window));
    auto saved = settings(QStringLiteral("below.ini"));
    saved->setValue(QStringLiteral("embeddedPanelBelowExtent"), 5000);
    shell.coordinator.restoreExtents(*saved, {panel}, false);
    QCOMPARE(shell.coordinator.panelExtent(panel), 5000);
    QTRY_VERIFY(shell.readerColumn->height() > 0);
    shell.coordinator.fitPanelRegion(shell.readerColumn);
    const QList<int> sizes = shell.readerColumn->sizes();
    const int space =
        shell.readerColumn->height() - shell.readerColumn->handleWidth();
    QVERIFY2(sizes.at(0) >= space / 3 - 1,
             qPrintable(QStringLiteral("reader %1 of %2")
                            .arg(sizes.at(0))
                            .arg(space)));
  }

  void panelExtentsRoundTrip() {
    Shell shell;
    auto *panel = new TestPanel(QStringLiteral("A"));
    auto *other = new TestPanel(QStringLiteral("B"));
    shell.right->addWidget(panel);
    shell.right->addWidget(other);
    shell.withContent.insert(shell.right);
    shell.window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&shell.window));
    shell.coordinator.updateRegions(false, true);
    QTRY_VERIFY(shell.right->sizes().at(0) > 0);
    // Moving the divider records the sizes of the shown panels
    shell.coordinator.rememberPanelExtents(shell.right);
    const int extent = shell.coordinator.panelExtent(panel);
    QVERIFY(extent > 0);
    shell.coordinator.forgetPanelExtent(other);
    QCOMPARE(shell.coordinator.panelExtent(other), 0);

    auto saved = settings(QStringLiteral("roundtrip.ini"));
    saved->setValue(QStringLiteral("embeddedPanelBExtent"), 77);
    shell.coordinator.saveExtents(*saved, {panel, other});
    QCOMPARE(saved->value(QStringLiteral("embeddedPanelAExtent")).toInt(),
             extent);
    // A panel without a picked size follows its size hint, so nothing is kept
    QVERIFY(!saved->contains(QStringLiteral("embeddedPanelBExtent")));
    QVERIFY(saved->contains(QStringLiteral("shellRightColumnWidth")));

    ShellLayoutCoordinator restored;
    restored.restoreExtents(*saved, {panel, other}, false);
    QCOMPARE(restored.panelExtent(panel), extent);
    QCOMPARE(restored.panelExtent(other), 0);
    QCOMPARE(restored.extent(Region::Right),
             saved->value(QStringLiteral("shellRightColumnWidth")).toInt());
  }

  void unattachedIsInert() {
    ShellLayoutCoordinator coordinator;
    QVERIFY(!coordinator.isAttached());
    coordinator.updateRegions();
    coordinator.applyPendingSizes();
    coordinator.fitPanelRegions();
    coordinator.rememberShellExtents();
    QCOMPARE(coordinator.region(Region::Left), nullptr);
    QCOMPARE(coordinator.extent(Region::Footer), -1);
  }
};

int main(int argc, char **argv) {
  QTemporaryDir home;
  if (!home.isValid())
    return 1;
  qputenv("HOME", home.path().toUtf8());
  qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
  qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
  qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toUtf8());
  QStandardPaths::setTestModeEnabled(true);
  QApplication app(argc, argv);
  ShellLayoutCoordinatorTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_ShellLayoutCoordinator.moc"
