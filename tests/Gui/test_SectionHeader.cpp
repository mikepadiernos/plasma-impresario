/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Gui/SectionHeader.h"

#include <QApplication>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QTest>

namespace {

QIcon squareIcon()
{
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::red);
    return QIcon(pixmap);
}

/** Whether any pixel in @p area differs from the background */
bool painted(const QImage &image, const QRect &area, QRgb background)
{
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            if (image.pixel(x, y) != background)
                return true;
        }
    }
    return false;
}

}

class SectionHeaderTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void caretAtTheTrailingEdgeIconBeforeTheTitle()
    {
        Gui::SectionHeader header;
        header.setText(QStringLiteral("Saved Searches"));
        header.resize(240, header.sizeHint().height());
        // Without an icon or a caret the title has the whole row
        QVERIFY(header.iconRect().isNull());
        QVERIFY(header.caretRect().isNull());
        QCOMPARE(header.titleRect().left(), 8);
        QCOMPARE(header.titleRect().right(), header.width() - 9);

        header.setExpandable(true);
        QVERIFY(!header.caretRect().isNull());
        QCOMPARE(header.caretRect().right(), header.width() - 9);
        QVERIFY(header.titleRect().right() < header.caretRect().left());
        QCOMPARE(header.titleRect().left(), 8);

        header.setIcon(squareIcon());
        QCOMPARE(header.iconRect().left(), 8);
        QVERIFY(header.iconRect().right() < header.titleRect().left());
        QVERIFY(header.titleRect().right() < header.caretRect().left());
        // The icon and the caret are centered on the row
        QCOMPARE(header.iconRect().center().y(), header.caretRect().center().y());

        // The size hint leaves room for the title, the icon and the caret
        const int width = header.sizeHint().width();
        QVERIFY(width >= header.fontMetrics().horizontalAdvance(header.text()) + 2 * header.iconRect().width() + 16);
        QVERIFY(header.minimumSizeHint().width() < width);
    }

    void mirroredInRightToLeft()
    {
        Gui::SectionHeader header;
        header.setLayoutDirection(Qt::RightToLeft);
        header.setText(QStringLiteral("Folders"));
        header.setIcon(squareIcon());
        header.setExpandable(true);
        header.resize(240, header.sizeHint().height());
        QCOMPARE(header.iconRect().right(), header.width() - 9);
        QCOMPARE(header.caretRect().left(), 8);
        QVERIFY(header.titleRect().right() < header.iconRect().left());
        QVERIFY(header.titleRect().left() > header.caretRect().right());
    }

    void expandedStateIsSeparateFromChecked()
    {
        Gui::SectionHeader header;
        header.setCheckable(true);
        header.setExpandable(true);
        QVERIFY(!header.isExpanded());
        header.setExpanded(true);
        QVERIFY(header.isExpanded());
        QVERIFY(!header.isChecked());
        header.setExpanded(false);
        QVERIFY(!header.isExpanded());
    }

    void drawsIconTitleAndCaret()
    {
        QWidget window;
        auto *header = new Gui::SectionHeader(&window);
        header->setText(QStringLiteral("&Places"));
        header->setIcon(squareIcon());
        header->setExpandable(true);
        header->setExpanded(true);
        header->resize(240, header->sizeHint().height());
        window.resize(header->size());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        const QImage image = header->grab().toImage().convertToFormat(QImage::Format_RGB32);
        const QRgb background = image.pixel(image.width() / 2, 0);
        const qreal ratio = image.devicePixelRatio();
        const auto scaled
            = [ratio](const QRect &rect) { return QRect((rect.topLeft() * ratio), (rect.size() * ratio)); };
        QVERIFY(painted(image, scaled(header->iconRect()), background));
        QVERIFY(painted(image, scaled(header->caretRect()), background));
        QVERIFY(painted(image, scaled(header->titleRect()), background));
        // The mnemonic marker is not drawn, and the title stays the accessible text
        QCOMPARE(header->text(), QStringLiteral("&Places"));
    }

    void titleStartsAtTheLeadingEdgeNotCentered()
    {
        QWidget window;
        auto *header = new Gui::SectionHeader(&window);
        header->setExpandable(true);
        header->resize(240, header->sizeHint().height());
        window.resize(header->size());
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // Compare the title against the same header without one, so the frame and the caret cancel out
        const QImage empty = header->grab().toImage().convertToFormat(QImage::Format_RGB32);
        header->setText(QStringLiteral("Folders"));
        const QImage image = header->grab().toImage().convertToFormat(QImage::Format_RGB32);
        QCOMPARE(image.size(), empty.size());
        const qreal ratio = image.devicePixelRatio();
        const int caretStart = qRound(header->caretRect().left() * ratio);
        int firstX = -1;
        int lastX = -1;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < caretStart; ++x) {
                if (image.pixel(x, y) == empty.pixel(x, y))
                    continue;
                if (firstX < 0 || x < firstX)
                    firstX = x;
                lastX = qMax(lastX, x);
            }
        }
        QVERIFY(firstX >= 0);
        // The title starts at the margin, and a centered title would end past the middle of the row
        QVERIFY(firstX <= qRound(header->titleRect().left() * ratio) + 2);
        QVERIFY(lastX < image.width() / 2);
    }
};

QTEST_MAIN(SectionHeaderTest)
#include "test_SectionHeader.moc"
