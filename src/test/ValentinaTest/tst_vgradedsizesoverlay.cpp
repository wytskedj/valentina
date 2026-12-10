/************************************************************************
 **
 **  @file   tst_vgradedsizesoverlay.cpp
 **  @author Valentina project
 **  @date   3 12, 2025
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2025 Valentina project
 **  <https://gitlab.com/smart-pattern/valentina> All Rights Reserved.
 **
 **  Valentina is free software: you can redistribute it and/or modify
 **  it under the terms of the GNU General Public License as published by
 **  the Free Software Foundation, either version 3 of the License, or
 **  (at your option) any later version.
 **
 **  Valentina is distributed in the hope that it will be useful,
 **  but WITHOUT ANY WARRANTY; without even the implied warranty of
 **  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 **  GNU General Public License for more details.
 **
 **  You should have received a copy of the GNU General Public License
 **  along with Valentina.  If not, see <http://www.gnu.org/licenses/>.
 **
 *************************************************************************/

#include "tst_vgradedsizesoverlay.h"

#include "../../app/valentina/graded/vgradedsizesoverlay.h"

#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QImage>
#include <QLineF>
#include <QPainter>
#include <QPolygonF>
#include <QtTest>

namespace
{
const quint32 pieceId = 9;

//---------------------------------------------------------------------------------------------------------------------
auto Square(const QPointF &corner, qreal side) -> QPolygonF
{
    QPolygonF polygon;
    polygon << corner << QPointF(corner.x() + side, corner.y()) << QPointF(corner.x() + side, corner.y() + side)
            << QPointF(corner.x(), corner.y() + side) << corner;
    return polygon;
}

//---------------------------------------------------------------------------------------------------------------------
auto PieceAt(const QPointF &anchor) -> VGradedPieceGeometry
{
    VGradedPieceGeometry pieceGeometry;
    pieceGeometry.name = QStringLiteral("Detail");
    pieceGeometry.anchorId = 5;
    pieceGeometry.anchor = anchor;
    pieceGeometry.seam.append(Square(anchor, 10));
    return pieceGeometry;
}

//---------------------------------------------------------------------------------------------------------------------
auto Stack(const QPointF &anchor, const QString &size, bool withMarks) -> VGradedSizeGeometry
{
    VGradedPieceGeometry pieceGeometry = PieceAt(anchor);

    if (withMarks)
    {
        VGradedPassmarkGeometry passmark;
        passmark.type = QStringLiteral("one");
        passmark.angle = QStringLiteral("straightforward");
        passmark.node = 6;
        passmark.lines.append(QLineF(QPointF(500, 500), QPointF(520, 500)));
        pieceGeometry.passmarks.append(passmark);

        pieceGeometry.grainline.enabled = true;
        pieceGeometry.grainline.visible = true;
        pieceGeometry.grainline.mainLine = QLineF(QPointF(600, 600), QPointF(600, 640));

        pieceGeometry.foldline.type = QStringLiteral("2ArrowsTextAbove");
        pieceGeometry.foldline.visible = true;
        pieceGeometry.foldline.line = QLineF(QPointF(700, 700), QPointF(740, 700));
    }

    VGradedSizeGeometry sizeGeometry;
    sizeGeometry.size = size;
    sizeGeometry.pieces.insert(pieceId, pieceGeometry);
    return sizeGeometry;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
TST_VGradedSizesOverlay::TST_VGradedSizesOverlay(QObject *parent)
  : QObject(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
// A stack that accepted a button could be clicked and dragged on its own, which is exactly what the maintainer
// saw: the graded lines moved while the piece stayed put.
void TST_VGradedSizesOverlay::StackTakesNoEvents()
{
    VGradedSizesOverlay overlay;

    QCOMPARE(overlay.acceptedMouseButtons(), Qt::MouseButtons(Qt::NoButton));
    QVERIFY(not overlay.flags().testFlag(QGraphicsItem::ItemIsSelectable));
    QVERIFY(not overlay.flags().testFlag(QGraphicsItem::ItemIsMovable));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedSizesOverlay::StackFollowsThePiece()
{
    QGraphicsScene scene;
    auto *piece = new QGraphicsRectItem(QRectF(0, 0, 200, 200)); // NOLINT(cppcoreguidelines-owning-memory)
    scene.addItem(piece);

    auto *overlay = new VGradedSizesOverlay(piece); // NOLINT(cppcoreguidelines-owning-memory)
    QCOMPARE(overlay->parentItem(), static_cast<QGraphicsItem *>(piece));

    const QVector<VGradedSizeGeometry> geometry = {Stack(QPointF(0, 0), QStringLiteral("1"), false),
                                                   Stack(QPointF(20, 0), QStringLiteral("2"), false)};
    overlay->SetGeometry(geometry, QStringLiteral("1"), false);

    const QRectF before = overlay->sceneBoundingRect();

    // Moving the piece is the only way the stack moves: the overlay itself is not an item anyone can drag.
    piece->setPos(100, 50);
    QCOMPARE(overlay->pos(), QPointF(0, 0));
    QCOMPARE(overlay->sceneBoundingRect(), before.translated(100, 50));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedSizesOverlay::MarksArePartOfTheDrawing()
{
    VGradedSizesOverlay overlay;

    // Size 2 sits 20 to the right of the pattern's own anchor, so its anchor delta moves all of its lines 20 to
    // the left: the passmark at 500..520 arrives at 480..500, the grainline at 600 arrives at 580, the fold line at
    // 700..740 arrives at 680..720.
    const QVector<VGradedSizeGeometry> geometry = {Stack(QPointF(0, 0), QStringLiteral("1"), false),
                                                   Stack(QPointF(20, 0), QStringLiteral("2"), true)};
    overlay.SetGeometry(geometry, QStringLiteral("1"), false);

    const QRectF rect = overlay.boundingRect();

    // The seam lines alone cover x 0..10 and y 0..10. The marks reach 720 across and 620 down, and only the marks
    // can explain that.
    QVERIFY2(rect.right() >= 720, qUtf8Printable(QStringLiteral("right = %1").arg(rect.right())));
    QVERIFY2(rect.bottom() >= 620, qUtf8Printable(QStringLiteral("bottom = %1").arg(rect.bottom())));

    // A stack without marks stays inside the seam lines.
    VGradedSizesOverlay plain;
    const QVector<VGradedSizeGeometry> withoutMarks = {Stack(QPointF(0, 0), QStringLiteral("1"), false),
                                                       Stack(QPointF(20, 0), QStringLiteral("2"), false)};
    plain.SetGeometry(withoutMarks, QStringLiteral("1"), false);
    QVERIFY(plain.boundingRect().right() < 100);
}

namespace
{
//---------------------------------------------------------------------------------------------------------------------
// A legend of three sizes, the way the window fills it after grading a piece in three size chart columns.
auto ThreeSizeLegend(QGraphicsItem *parent) -> VGradedSizesLegend *
{
    auto *legend = new VGradedSizesLegend(parent); // NOLINT(cppcoreguidelines-owning-memory)
    legend->SetEntries({{Qt::SolidLine, QStringLiteral("32"), true},
                        {Qt::DashLine, QStringLiteral("34"), false},
                        {Qt::DotLine, QStringLiteral("36"), false}});
    return legend;
}

//---------------------------------------------------------------------------------------------------------------------
auto RectText(const QRectF &rect) -> QString
{
    return QStringLiteral("[%1, %2, %3 x %4]")
        .arg(rect.left(), 0, 'f', 1)
        .arg(rect.top(), 0, 'f', 1)
        .arg(rect.width(), 0, 'f', 1)
        .arg(rect.height(), 0, 'f', 1);
}

//---------------------------------------------------------------------------------------------------------------------
// How far the legend stands outside @p obstacle on the side it took, measured along the axis that side separates on.
auto Clearance(Qt::Edge side, const QRectF &legendRect, const QRectF &obstacle) -> qreal
{
    switch (side)
    {
        case Qt::RightEdge:
            return legendRect.left() - obstacle.right();
        case Qt::LeftEdge:
            return obstacle.left() - legendRect.right();
        case Qt::BottomEdge:
            return legendRect.top() - obstacle.bottom();
        default:
            return obstacle.top() - legendRect.bottom();
    }
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
// A legend drawn over the piece hides the outlines it explains, which is what the maintainer saw in the Details view:
// the rows sat at the top left corner of the stack, on the piece. It has to stand beside what it explains, and stay a
// child of the stack so it travels with the piece.
void TST_VGradedSizesOverlay::LegendSitsBesideThePiece()
{
    QGraphicsScene scene;
    scene.setSceneRect(-1000, -1000, 4000, 4000);

    // One piece-sized outline: the piece's own item, which the stack is a child of.
    auto *piece = new QGraphicsRectItem(QRectF(0, 0, 400, 300)); // NOLINT(cppcoreguidelines-owning-memory)
    scene.addItem(piece);

    auto *overlay = new VGradedSizesOverlay(piece); // NOLINT(cppcoreguidelines-owning-memory)
    const QVector<VGradedSizeGeometry> geometry = {Stack(QPointF(0, 0), QStringLiteral("32"), false),
                                                   Stack(QPointF(20, 0), QStringLiteral("34"), false),
                                                   Stack(QPointF(40, 0), QStringLiteral("36"), false)};
    overlay->SetGeometry(geometry, QStringLiteral("32"), false);

    auto *legend = ThreeSizeLegend(overlay);
    QCOMPARE(legend->parentItem(), static_cast<QGraphicsItem *>(overlay));

    // The window asks for the stack's lines and the piece's own outline together, in the stack's coordinates.
    const QRectF obstacleInStack = overlay->boundingRect().united(
        overlay->mapRectFromItem(piece, piece->boundingRect()));

    const Qt::Edge side = PlaceGradedLegendBeside(legend, overlay->boundingRect(),
                                                  overlay->mapRectFromItem(piece, piece->boundingRect()),
                                                  overlay->mapRectFromScene(scene.sceneRect()));

    const QRectF obstacle = obstacleInStack.translated(piece->pos());
    const QRectF legendRect = legend->sceneBoundingRect();

    qInfo("piece %s, legend %s, side %d", qUtf8Printable(RectText(obstacle)), qUtf8Printable(RectText(legendRect)),
          static_cast<int>(side));

    QVERIFY2(not legendRect.intersects(obstacle),
             qUtf8Printable(QStringLiteral("the legend covers the piece: %1").arg(RectText(legendRect))));
    QVERIFY2(Clearance(side, legendRect, obstacle) >= VGradedSizesLegend::legendClearance,
             qUtf8Printable(QStringLiteral("clearance %1").arg(Clearance(side, legendRect, obstacle))));

    // Moving the piece is the only way the stack moves, so the legend has to come along and keep its distance.
    piece->setPos(150, 90);

    const QRectF movedObstacle = obstacle.translated(150, 90);
    const QRectF movedLegend = legend->sceneBoundingRect();
    qInfo("moved piece %s, moved legend %s", qUtf8Printable(RectText(movedObstacle)),
          qUtf8Printable(RectText(movedLegend)));

    QCOMPARE(movedLegend, legendRect.translated(150, 90));
    QVERIFY2(not movedLegend.intersects(movedObstacle),
             qUtf8Printable(QStringLiteral("the legend covers the moved piece: %1").arg(RectText(movedLegend))));
    QCOMPARE(Clearance(side, movedLegend, movedObstacle), Clearance(side, legendRect, obstacle));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedSizesOverlay::LegendStaysOutOfASceneTooSmallForIt()
{
    QGraphicsScene scene;
    // The piece and fifteen units of air: not one of the four sides has room for a legend 220 wide and 78 high.
    scene.setSceneRect(-15, -15, 430, 330);

    auto *piece = new QGraphicsRectItem(QRectF(0, 0, 400, 300)); // NOLINT(cppcoreguidelines-owning-memory)
    scene.addItem(piece);

    auto *overlay = new VGradedSizesOverlay(piece); // NOLINT(cppcoreguidelines-owning-memory)
    const QVector<VGradedSizeGeometry> geometry = {Stack(QPointF(0, 0), QStringLiteral("32"), false),
                                                   Stack(QPointF(20, 0), QStringLiteral("34"), false),
                                                   Stack(QPointF(40, 0), QStringLiteral("36"), false)};
    overlay->SetGeometry(geometry, QStringLiteral("32"), false);

    auto *legend = ThreeSizeLegend(overlay);

    // The scene is the piece and nothing more, so no side of it has room for a legend of this size.
    const QRectF pieceRect = overlay->boundingRect().united(overlay->mapRectFromItem(piece, piece->boundingRect()));
    const Qt::Edge side = PlaceGradedLegendBeside(legend, overlay->boundingRect(),
                                                  overlay->mapRectFromItem(piece, piece->boundingRect()),
                                                  overlay->mapRectFromScene(scene.sceneRect()));

    const QRectF legendRect = legend->sceneBoundingRect();

    qInfo("small scene: piece %s, legend %s, side %d", qUtf8Printable(RectText(pieceRect)),
          qUtf8Printable(RectText(legendRect)), static_cast<int>(side));

    // It cannot clear the piece entirely, so it takes the side that ends up furthest out, and its centre sits on
    // that side of the piece's centre rather than on the middle of the piece.
    const QPointF offset = legendRect.center() - pieceRect.center();
    const bool towards = (side == Qt::RightEdge && offset.x() > 0) || (side == Qt::LeftEdge && offset.x() < 0)
                         || (side == Qt::BottomEdge && offset.y() > 0) || (side == Qt::TopEdge && offset.y() < 0);
    QVERIFY2(towards, qUtf8Printable(QStringLiteral("the legend sits in the middle of the piece: %1")
                                         .arg(RectText(legendRect))));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedSizesOverlay::CurrentSizeAloneDrawsNothing()
{
    VGradedSizesOverlay overlay;

    const QVector<VGradedSizeGeometry> onlyCurrent = {Stack(QPointF(0, 0), QStringLiteral("1"), true)};
    overlay.SetGeometry(onlyCurrent, QStringLiteral("1"), false);

    // The piece draws its own size in its own colours; a stack of that size alone has nothing of its own to add.
    QVERIFY(overlay.boundingRect().isNull());
}
//---------------------------------------------------------------------------------------------------------------------
// The legend lists every size the helper evaluated, the pattern's own among them, so a size's dash comes from that
// list and not from the order the stack happens to draw in. When the stack skipped the own size and counted its own
// loop, every size after the first got the previous size's dash and the drawing stopped matching its legend.
void TST_VGradedSizesOverlay::StylesFollowTheHelperOrder()
{
    VGradedSizesOverlay overlay;

    // Three sizes in the helper's order, the pattern's own size in the middle.
    const QVector<VGradedSizeGeometry> geometry = {Stack(QPointF(0, 0), QStringLiteral("1"), false),
                                                   Stack(QPointF(20, 0), QStringLiteral("2"), false),
                                                   Stack(QPointF(40, 0), QStringLiteral("3"), false)};
    overlay.SetGeometry(geometry, QStringLiteral("2"), false);

    // Index 0 of the legend's cycle is the solid line, so the first size drawn here is the solid one.
    QCOMPARE(overlay.PlacedPenStyle(QStringLiteral("1")), std::optional<Qt::PenStyle>(Qt::SolidLine));
    QCOMPARE(overlay.PlacedPenStyle(QStringLiteral("3")), std::optional<Qt::PenStyle>(Qt::DotLine));
    // The own size is not drawn here, so it has no stroke of its own to report.
    QCOMPARE(overlay.PlacedPenStyle(QStringLiteral("2")), std::optional<Qt::PenStyle>());

    // The styles are the legend's own function, so the two cannot name a size differently.
    QCOMPARE(overlay.PlacedPenStyle(QStringLiteral("1")), std::optional<Qt::PenStyle>(VGradedGeometry::VGradedSizePenStyle(0)));
    QCOMPARE(overlay.PlacedPenStyle(QStringLiteral("3")), std::optional<Qt::PenStyle>(VGradedGeometry::VGradedSizePenStyle(2)));
}

//---------------------------------------------------------------------------------------------------------------------
// The maintainer's own files: the chart was given A to G while the pattern still says its own size is 32, so the
// geometry the helper returned holds A to G and not one line for 32. Nothing can be laid against nothing, and the
// window must not answer that with a legend over an empty drawing.
void TST_VGradedSizesOverlay::NoLineForTheOwnSizeDrawsNoStack()
{
    VGradedSizesOverlay overlay;

    const QVector<VGradedSizeGeometry> geometry = {Stack(QPointF(0, 0), QStringLiteral("A"), false),
                                                   Stack(QPointF(20, 0), QStringLiteral("B"), false),
                                                   Stack(QPointF(40, 0), QStringLiteral("C"), false)};
    QVERIFY2(not overlay.SetGeometry(geometry, QStringLiteral("32"), false),
             "A stack without the pattern's own size has to refuse to draw.");

    // Nothing to draw means nothing to name: no box, no stroke, nothing for a legend to explain.
    QVERIFY(overlay.boundingRect().isNull());
    QVERIFY(not overlay.PlacedPenStyle(QStringLiteral("B")).has_value());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedSizesOverlay::AStackWithTheOwnSizeIsDrawn()
{
    VGradedSizesOverlay overlay;

    // Size 2 sits 20 to the right of the pattern's own anchor, so it is drawn 20 to the left of it.
    const QVector<VGradedSizeGeometry> geometry = {Stack(QPointF(0, 0), QStringLiteral("1"), false),
                                                   Stack(QPointF(20, 0), QStringLiteral("2"), false)};
    QVERIFY2(overlay.SetGeometry(geometry, QStringLiteral("1"), false),
             "A stack that carries the pattern's own size has to draw.");

    const QRectF box = overlay.boundingRect();
    QVERIFY2(not box.isEmpty(), "The drawn stack has a box of its own.");

    QImage paper(QSize(qRound(box.width()) + 4, qRound(box.height()) + 4), QImage::Format_ARGB32_Premultiplied);
    paper.fill(Qt::white);
    {
        QPainter painter(&paper);
        painter.translate(-box.topLeft() + QPointF(2, 2));
        overlay.paint(&painter, nullptr, nullptr);
    }

    qsizetype inked = 0;
    for (int y = 0; y < paper.height(); ++y)
    {
        for (int x = 0; x < paper.width(); ++x)
        {
            if (paper.pixelColor(x, y) != QColor(Qt::white))
            {
                ++inked;
            }
        }
    }

    qInfo("stack box %s, inked pixels %lld", qUtf8Printable(RectText(box)), static_cast<long long>(inked));
    QVERIFY2(inked > 0, "The stack answered that it drew, so its paint has to put ink on the page.");
}
