/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Gui/AppearanceManager.h"
#include "Gui/AppearanceStyle.h"
#include "Gui/MailTabBar.h"
#include "UiUtils/Color.h"
#include "UiUtils/SettingsStore.h"
#include "UiUtils/Theme.h"

#include <KConfig>
#include <KLocalizedString>
#include <QApplication>
#include <QLabel>
#include <QMenu>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

using Gui::AppearanceManager;
using Gui::AppearanceStyle;
namespace Theme = UiUtils::Theme;

namespace {
// Pixels inside @arg area that differ clearly from the flat @arg fill
QList<QColor> markerPixels(const QImage &image, const QRect &area, const QColor &fill)
{
    QList<QColor> found;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            const QColor color = image.pixelColor(x, y);
            if (UiUtils::contrastRatio(color, fill) > 1.5)
                found.append(color);
        }
    }
    return found;
}

// The strongest contrast any marker pixel reaches against @arg fill
qreal strongestContrast(const QList<QColor> &pixels, const QColor &fill)
{
    qreal strongest = 0;
    for (const QColor &color : pixels)
        strongest = qMax(strongest, UiUtils::contrastRatio(color, fill));
    return strongest;
}
}

class AppearanceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();
    void defaultsLeavePlasmasLook();
    void accentColoursSelectionAndGoesBack();
    void fontsReachTheirWidgets();
    void menuMarkerReplacesTheArrow();
    void menuMarkerOpensMenuFromKeyboard();
    void menuMarkerCornerFollowsLayoutDirection();
    void menuMarkerKeepsContrastWithItsFill();
    void selectionStyles();
    void spacingScalesTheStyle();
    void animationsCanBeTurnedOff();
    void loadReadsTheConfigAndWorkspacesCanBeIgnored();
    void tabsShowTheirColourShapeAndIndicator();
    void statusBarStyles();

private:
    static Theme::Values with(std::initializer_list<std::pair<const char *, QVariant>> changes)
    {
        Theme::Values values = Theme::defaults();
        for (const auto &change : changes)
            values.insert(QLatin1String(change.first), change.second);
        return values;
    }
    static void apply(const Theme::Values &values)
    {
        AppearanceManager::instance()->apply(values, UiUtils::FolderColors::Colors());
    }
    QTemporaryDir m_home;
};

void AppearanceTest::initTestCase()
{
    KLocalizedString::setApplicationDomain("plasma-impresario");
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_home.isValid());
    AppearanceStyle::ensureInstalled();
    QVERIFY(qobject_cast<AppearanceStyle *>(QApplication::style()));
}

void AppearanceTest::cleanup()
{
    apply(Theme::defaults());
}

void AppearanceTest::defaultsLeavePlasmasLook()
{
    const QPalette before = QApplication::palette();
    apply(Theme::defaults());
    QCOMPARE(QApplication::palette(), before);
    QVERIFY(qApp->styleSheet().isEmpty());
    QVERIFY(!AppearanceManager::instance()->effectsSuspended());
    QCOMPARE(AppearanceManager::instance()->cornerRadius(), -1);
}

void AppearanceTest::accentColoursSelectionAndGoesBack()
{
    const QColor plasmaHighlight = QApplication::palette().color(QPalette::Highlight);
    apply(with({{"AccentColor", QStringLiteral("#c0392b")}}));
    QCOMPARE(QApplication::palette().color(QPalette::Active, QPalette::Highlight), QColor(0xc0, 0x39, 0x2b));
    QCOMPARE(AppearanceManager::instance()->accent(), QColor(0xc0, 0x39, 0x2b));
    apply(Theme::defaults());
    QCOMPARE(QApplication::palette().color(QPalette::Highlight), plasmaHighlight);
}

void AppearanceTest::fontsReachTheirWidgets()
{
    QWidget list;
    QWidget tree;
    AppearanceManager::instance()->registerFont(&list, AppearanceManager::FontTarget::MessageList);
    AppearanceManager::instance()->registerFont(&tree, AppearanceManager::FontTarget::FolderTree);
    QFont chosen(QStringLiteral("Serif"));
    chosen.setPointSize(17);
    apply(with({{"MessageListFont", chosen.toString()}}));
    QCOMPARE(list.font().pointSize(), 17);
    QVERIFY(tree.font().pointSize() != 17 || QApplication::font().pointSize() == 17);
    // Back to the default, the list follows its parent and Plasma again
    apply(Theme::defaults());
    QCOMPARE(list.font().resolveMask(), QFont().resolveMask());
}

void AppearanceTest::menuMarkerReplacesTheArrow()
{
    QMenu menu;
    menu.addAction(QStringLiteral("Other"));
    QAction main(QStringLiteral("Reply"));
    QToolButton arrow;
    QToolButton marked;
    for (QToolButton *button : {&arrow, &marked}) {
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setPopupMode(QToolButton::MenuButtonPopup);
        button->setMenu(&menu);
        button->setDefaultAction(&main);
    }
    AppearanceStyle::addMenuMarker(&marked);
    QCOMPARE(marked.popupMode(), QToolButton::DelayedPopup);
    QCOMPARE(marked.menu(), &menu);
    // Screen readers must hear that the button has a menu
    QVERIFY(marked.accessibleDescription().contains(QStringLiteral("menu"), Qt::CaseInsensitive));
    // No room is kept for an arrow beside the button
    QVERIFY(marked.sizeHint().width() < arrow.sizeHint().width());
    // A button which only opens its menu keeps opening it at once
    QToolButton instant;
    instant.setPopupMode(QToolButton::InstantPopup);
    AppearanceStyle::addMenuMarker(&instant);
    QCOMPARE(instant.popupMode(), QToolButton::InstantPopup);
}

void AppearanceTest::menuMarkerOpensMenuFromKeyboard()
{
    QMenu menu;
    menu.addAction(QStringLiteral("Other"));
    // Showing the menu runs a nested loop, so close it again once it has opened
    int opened = 0;
    connect(&menu, &QMenu::aboutToShow, &menu, [&menu, &opened] {
        ++opened;
        QMetaObject::invokeMethod(&menu, &QMenu::hide, Qt::QueuedConnection);
    });
    QAction main(QStringLiteral("Reply"));
    QToolButton button;
    button.setToolButtonStyle(Qt::ToolButtonTextOnly);
    button.setPopupMode(QToolButton::MenuButtonPopup);
    button.setMenu(&menu);
    button.setDefaultAction(&main);
    AppearanceStyle::addMenuMarker(&button);
    button.show();
    QVERIFY(QTest::qWaitForWindowExposed(&button));

    // Alt+Down opens the menu without a mouse
    QTest::keyClick(&button, Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(opened, 1);

    // So does the context-menu key
    QContextMenuEvent contextEvent(QContextMenuEvent::Keyboard, QPoint(1, 1));
    QApplication::sendEvent(&button, &contextEvent);
    QCOMPARE(opened, 2);
}

void AppearanceTest::menuMarkerCornerFollowsLayoutDirection()
{
    QMenu menu;
    menu.addAction(QStringLiteral("Other"));
    QToolButton button;
    // A flat fill from the palette makes the marker the only thing that differs
    button.setAutoRaise(true);
    button.setAutoFillBackground(true);
    button.setToolButtonStyle(Qt::ToolButtonIconOnly);
    button.setPopupMode(QToolButton::MenuButtonPopup);
    button.setMenu(&menu);
    button.resize(120, 48);
    AppearanceStyle::addMenuMarker(&button);
    const QColor fill = button.palette().color(QPalette::Window);
    const QRect rightHalf(60, 24, 56, 20);
    const QRect leftHalf(4, 24, 56, 20);

    // Left to right the marker sits in the bottom-right corner
    const QImage ltr = button.grab().toImage();
    QVERIFY(markerPixels(ltr, rightHalf, fill).size() > 5);
    QVERIFY(markerPixels(ltr, leftHalf, fill).isEmpty());

    // Right to left it moves to the bottom-left corner
    button.setLayoutDirection(Qt::RightToLeft);
    const QImage rtl = button.grab().toImage();
    QVERIFY(markerPixels(rtl, leftHalf, fill).size() > 5);
    QVERIFY(markerPixels(rtl, rightHalf, fill).isEmpty());
}

void AppearanceTest::menuMarkerKeepsContrastWithItsFill()
{
    QMenu menu;
    menu.addAction(QStringLiteral("Other"));
    QToolButton button;
    button.setAutoRaise(true);
    button.setAutoFillBackground(true);
    button.setToolButtonStyle(Qt::ToolButtonIconOnly);
    button.setPopupMode(QToolButton::MenuButtonPopup);
    button.setMenu(&menu);
    button.resize(120, 48);
    const QRect corner(60, 24, 56, 20);

    // The default accent is readable on the default fill
    AppearanceStyle::addMenuMarker(&button);
    QColor fill = button.palette().color(QPalette::Window);
    QVERIFY(strongestContrast(markerPixels(button.grab().toImage(), corner, fill), fill) >= 3.0);

    // An accent that matches the button fill would vanish, so it is moved away from the fill
    apply(with({{"AccentColor", QStringLiteral("#1d4ed8")}}));
    const QColor accent = AppearanceManager::instance()->accent();
    QPalette palette = button.palette();
    palette.setColor(QPalette::Window, accent);
    palette.setColor(QPalette::Button, accent);
    button.setPalette(palette);
    fill = accent;
    const QList<QColor> marker = markerPixels(button.grab().toImage(), corner, fill);
    QVERIFY(!marker.isEmpty());
    QVERIFY(strongestContrast(marker, fill) >= 3.0);
}

void AppearanceTest::selectionStyles()
{
    QVERIFY(AppearanceStyle::selectionIsFilled());
    apply(with({{"SelectionStyle", QStringLiteral("Outlined")}}));
    QVERIFY(!AppearanceStyle::selectionIsFilled());
    apply(with({{"SelectionStyle", QStringLiteral("AccentBar")}}));
    QVERIFY(!AppearanceStyle::selectionIsFilled());
    apply(with({{"SelectionStyle", QStringLiteral("Rounded")}}));
    QVERIFY(AppearanceStyle::selectionIsFilled());
}

void AppearanceTest::spacingScalesTheStyle()
{
    QStyle *style = QApplication::style();
    const int normal = style->pixelMetric(QStyle::PM_LayoutLeftMargin);
    QVERIFY(normal > 0);
    apply(with({{"SpacingScale", 150}}));
    QCOMPARE(style->pixelMetric(QStyle::PM_LayoutLeftMargin), Theme::scaled(normal, 150));
    apply(Theme::defaults());
    QCOMPARE(style->pixelMetric(QStyle::PM_LayoutLeftMargin), normal);
}

void AppearanceTest::animationsCanBeTurnedOff()
{
    QVERIFY(AppearanceManager::instance()->animationDuration(250) > 0);
    apply(with({{"Animations", QStringLiteral("Off")}}));
    QCOMPARE(AppearanceManager::instance()->animationDuration(250), 0);
}

void AppearanceTest::loadReadsTheConfigAndWorkspacesCanBeIgnored()
{
    KConfig config(m_home.filePath(QStringLiteral("plasma-impresariorc")), KConfig::SimpleConfig);
    UiUtils::SettingsStore::setTheme(config, with({{"StripeFolderTree", true}}));
    AppearanceManager::instance()->load(config);
    QVERIFY(AppearanceManager::instance()->value(QStringLiteral("StripeFolderTree")).toBool());
    QVERIFY(AppearanceManager::instance()->problems().isEmpty());
    AppearanceManager::instance()->setWorkspaceAppearanceDisabled(true);
    QVERIFY(AppearanceManager::instance()->workspaceAppearanceDisabled());
    AppearanceManager::instance()->load(config);
    QVERIFY(AppearanceManager::instance()->value(QStringLiteral("StripeFolderTree")).toBool());
    AppearanceManager::instance()->setWorkspaceAppearanceDisabled(false);
}

void AppearanceTest::tabsShowTheirColourShapeAndIndicator()
{
    Gui::MailTabBar bar;
    const QColor folder(0xf6, 0x74, 0x00);
    bar.setEntries({{QStringLiteral("Inbox"), QString(), folder}, {QStringLiteral("Archive"), QString(), QColor()}}, 0);
    bar.resize(320, bar.sizeHint().height());
    bar.show();
    QVERIFY(QTest::qWaitForWindowExposed(&bar));
    QCOMPARE(bar.tabColor(0), folder);
    QVERIFY(!bar.tabColor(1).isValid());
    QVERIFY(!bar.tabColor(5).isValid());

    // Coloured text by default, readable on the window, and the palette's text without a colour
    const QColor window = bar.palette().color(QPalette::Window);
    QVERIFY(bar.tabTextColor(0).isValid());
    QVERIFY(UiUtils::contrastRatio(bar.tabTextColor(0), window) >= 4.4);
    QVERIFY(!bar.tabTextColor(1).isValid());
    const QImage plain = bar.grab().toImage();

    apply(with({{"TabColorStrength", QStringLiteral("Tint")}}));
    QVERIFY(!bar.tabTextColor(0).isValid());
    const QImage tinted = bar.grab().toImage();
    QVERIFY(tinted != plain);

    apply(with({{"TabColorStrength", QStringLiteral("Strong")}}));
    QCOMPARE(bar.tabTextColor(0), UiUtils::readableTextColor(folder));
    QVERIFY(bar.grab().toImage() != tinted);

    // A shape of the app's own, with each indicator
    QImage previous = plain;
    for (const char *shape : {"Rounded", "Square", "Flat"}) {
        apply(with({{"TabShape", QString::fromLatin1(shape)}}));
        const QImage line = bar.grab().toImage();
        QVERIFY2(line != previous, shape);
        apply(with({{"TabShape", QString::fromLatin1(shape)}, {"TabIndicator", QStringLiteral("ThickLine")}}));
        const QImage thick = bar.grab().toImage();
        QVERIFY2(thick != line, shape);
        apply(with({{"TabShape", QString::fromLatin1(shape)}, {"TabIndicator", QStringLiteral("None")}}));
        QVERIFY2(bar.grab().toImage() != line, shape);
        previous = line;
    }

    // Back to the defaults, the style draws the tabs as before
    apply(Theme::defaults());
    QCOMPARE(bar.grab().toImage(), plain);
}

void AppearanceTest::statusBarStyles()
{
    QStatusBar status;
    status.addWidget(new QLabel(QStringLiteral("Online")));
    status.addPermanentWidget(new QLabel(QStringLiteral("3 unread")));
    status.addPermanentWidget(new QLabel(QStringLiteral("Synced")));
    status.resize(360, status.sizeHint().height() + 6);
    status.show();
    QVERIFY(QTest::qWaitForWindowExposed(&status));
    const QImage style = status.grab().toImage();
    apply(with({{"StatusBarStyle", QStringLiteral("Separated")}}));
    const QImage separated = status.grab().toImage();
    QVERIFY(separated != style);
    apply(with({{"StatusBarStyle", QStringLiteral("Shaded")}}));
    const QImage shaded = status.grab().toImage();
    QVERIFY(shaded != style);
    QVERIFY(shaded != separated);
    apply(Theme::defaults());
    QCOMPARE(status.grab().toImage(), style);
}

QTEST_MAIN(AppearanceTest)
#include "test_Appearance.moc"
