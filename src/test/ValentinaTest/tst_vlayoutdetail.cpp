/************************************************************************
 **
 **  @file   tst_vlayoutdetail.cpp
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   17 5, 2015
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2015 Valentina project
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

#include "tst_vlayoutdetail.h"
#include "../vlayout/vlayoutgradedlegend.h"
#include "../vlayout/vlayoutpiece.h"

#include "../vlayout/vlayoutpaper.h"
#include "../vlayout/vrawlayout.h"

#include <QBuffer>
#include <QLineF>
#include <QDataStream>
#include <QGraphicsRectItem>
#include <QImage>
#include <QPainter>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include <QPen>
#include <QtDebug>

#include <limits>

//---------------------------------------------------------------------------------------------------------------------
TST_VLayoutDetail::TST_VLayoutDetail(QObject *parent)
  : AbstractTest(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VLayoutDetail::RemoveDublicates() const
{
    qDebug() << "Case 1.";
    Case1();

    qDebug() << "Case 2.";
    Case2();

    qDebug() << "Case 3.";
    Case3();
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VLayoutDetail::Case1() const
{
    // See issue #304. Layout appears different than my pattern.
    // https://bitbucket.org/dismine/valentina/issue/304/layout-appears-different-than-my-pattern

    VLayoutPiece det;
    QVector<VLayoutPoint> inputPoints;
    CastTo(InputPointsCase1(), inputPoints);
    det.SetContourPoints(inputPoints);

    // Begin comparison
    QVector<QPointF> contourPoints;
    CastTo(det.GetMappedContourPoints(), contourPoints);
    ComparePaths(contourPoints, OutputPointsCase1());
}

//---------------------------------------------------------------------------------------------------------------------
auto TST_VLayoutDetail::InputPointsCase1() const -> QVector<QPointF>
{
    QVector<QPointF> points;

    points += QPointF(557.0, -94.0);
    points += QPointF(760.0, -53.0);
    points += QPointF(661.0, 411.0);
    points += QPointF(708.0, 467.0);
    points += QPointF(366.0, 845.0);
    points += QPointF(750.0, 509.0);
    points += QPointF(957.0, 556.0);
    points += QPointF(933.0, 787.0);
    points += QPointF(366.0, 845.0);
    points += QPointF(921.0, 901.0);
    points += QPointF(883.0, 1158.0);
    points += QPointF(866.0, 1446.0);
    points += QPointF(396.0, 1446.0);
    points += QPointF(400.0, 1093.0);
    points += QPointF(366.0, 917.0);
    points += QPointF(366.0, 845.0);
    points += QPointF(466.0, 411.0);

    return points;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QPointF> TST_VLayoutDetail::OutputPointsCase1() const //-V524
{
    QVector<QPointF> points;

    points += QPointF(557.0, -94.0);
    points += QPointF(760.0, -53.0);
    points += QPointF(661.0, 411.0);
    points += QPointF(708.0, 467.0);
    points += QPointF(366.0, 845.0);
    points += QPointF(750.0, 509.0);
    points += QPointF(957.0, 556.0);
    points += QPointF(933.0, 787.0);
    points += QPointF(366.0, 845.0);
    points += QPointF(921.0, 901.0);
    points += QPointF(883.0, 1158.0);
    points += QPointF(866.0, 1446.0);
    points += QPointF(396.0, 1446.0);
    points += QPointF(400.0, 1093.0);
    points += QPointF(366.0, 917.0);
    points += QPointF(366.0, 845.0);
    points += QPointF(466.0, 411.0);

    return points;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VLayoutDetail::Case2() const
{
    VLayoutPiece det;
    QVector<VLayoutPoint> inputPoints;
    CastTo(InputPointsCase2(), inputPoints);
    det.SetContourPoints(inputPoints);

    // Begin comparison
    QVector<QPointF> contourPoints;
    CastTo(det.GetMappedContourPoints(), contourPoints);
    ComparePaths(contourPoints, OutputPointsCase2());
}

//---------------------------------------------------------------------------------------------------------------------
auto TST_VLayoutDetail::InputPointsCase2() const -> QVector<QPointF>
{
    QVector<QPointF> points;

    points += QPointF(557.0, -94.0);
    points += QPointF(760.0, -53.0);
    points += QPointF(760.0, -53.0); // Need delete this part
    points += QPointF(760.0, -53.0); // Need delete this part
    points += QPointF(760.0, -53.0); // Need delete this part
    points += QPointF(661.0, 411.0);
    points += QPointF(708.0, 467.0);
    points += QPointF(366.0, 845.0);

    return points;
}

//---------------------------------------------------------------------------------------------------------------------
auto TST_VLayoutDetail::OutputPointsCase2() const -> QVector<QPointF>
{
    QVector<QPointF> points;

    points += QPointF(557.0, -94.0);
    points += QPointF(760.0, -53.0);
    points += QPointF(661.0, 411.0);
    points += QPointF(708.0, 467.0);
    points += QPointF(366.0, 845.0);

    return points;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VLayoutDetail::Case3() const
{
    VLayoutPiece det;
    QVector<VLayoutPoint> inputPoints;
    CastTo(InputPointsCase3(), inputPoints);
    det.SetContourPoints(inputPoints);

    // Begin comparison
    QVector<QPointF> contourPoints;
    CastTo(det.GetMappedContourPoints(), contourPoints);
    ComparePathsDistance(contourPoints, OutputPointsCase3());
}

//---------------------------------------------------------------------------------------------------------------------
auto TST_VLayoutDetail::InputPointsCase3() const -> QVector<QPointF>
{
    QVector<QPointF> points;

    points += QPointF(557.0, -94.0); // Only one point

    return points;
}

//---------------------------------------------------------------------------------------------------------------------
QVector<QPointF> TST_VLayoutDetail::OutputPointsCase3() const //-V524
{
    QVector<QPointF> points;

    points += QPointF(557.0, -94.0); // Only one point

    return points;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VLayoutDetail::CreateFromParts() const
{
    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail 2");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("2");
    parts.saWidth = 10;
    parts.quantity = 2;
    parts.contour = {VLayoutPoint(0, 0), VLayoutPoint(100, 0), VLayoutPoint(100, 200), VLayoutPoint(0, 200)};
    parts.allowance = {VLayoutPoint(-10, -10), VLayoutPoint(110, -10), VLayoutPoint(110, 210),
                       VLayoutPoint(-10, 210)};
    parts.foldLineType = FoldLineType::TwoArrows;

    VLayoutPassmark passmark;
    passmark.lines = {QLineF(0, 0, 0, -20), QLineF(-5, 0, 5, 0)};
    passmark.type = PassmarkLineType::TwoLines;
    passmark.baseLine = passmark.lines.constFirst();
    parts.passmarks = {passmark};

    VPieceGrainline grainline(QLineF(50, 10, 50, 190), GrainlineArrowDirection::oneWayUp);
    grainline.SetEnabled(true);
    parts.grainline = grainline;

    const VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);

    QCOMPARE(piece.GetName(), QStringLiteral("Detail 2"));
    QCOMPARE(piece.GetId(), static_cast<vidtype>(9));
    QCOMPARE(piece.GetUniqueID(), parts.uuid.toString() + QStringLiteral("_2"));
    QCOMPARE(piece.GetSAWidth(), 10.0);
    QCOMPARE(piece.GetQuantity(), static_cast<quint16>(2));
    QCOMPARE(piece.GetContourPoints().size(), 4);
    QCOMPARE(piece.GetSeamAllowancePoints().size(), 4);
    QCOMPARE(piece.GetPassmarks().size(), 1);
    QCOMPARE(piece.GetPassmarks().constFirst().lines.size(), 2);
    QCOMPARE(piece.GetPassmarks().constFirst().type, PassmarkLineType::TwoLines);
    QVERIFY(piece.IsGrainlineEnabled());
    QCOMPARE(piece.GetGrainlineMainLine(), QLineF(50, 10, 50, 190));
    QCOMPARE(piece.GetFoldLineType(), FoldLineType::TwoArrows);
}

//---------------------------------------------------------------------------------------------------------------------
// A graded size arrives as a contour plus the marks the helper wrote for it. The layout has to draw those marks with
// the contour, not drop them: the piece path carries the sew line, the allowance and the mark's own line as subpaths,
// so whoever renders that path renders the notch with it.
void TST_VLayoutDetail::PassmarksReachTheLayoutContour() const
{
    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail 2");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("2");
    parts.seamAllowance = true;
    parts.contour = {VLayoutPoint(0, 0), VLayoutPoint(100, 0), VLayoutPoint(100, 200), VLayoutPoint(0, 200)};
    parts.allowance = {VLayoutPoint(-10, -10), VLayoutPoint(110, -10), VLayoutPoint(110, 210), VLayoutPoint(-10, 210)};

    VLayoutPassmark passmark;
    passmark.lines = {QLineF(0, 100, 20, 100)};
    passmark.type = PassmarkLineType::OneLine;
    passmark.baseLine = passmark.lines.constFirst();
    parts.passmarks = {passmark};

    const VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);

    QCOMPARE(piece.GetMappedPassmarks().size(), 1);
    QCOMPARE(piece.GetMappedPassmarks().constFirst().lines.size(), 1);

    // The sew line, the seam allowance and the mark's own line: the mark is a subpath of the piece, so a drawing that
    // renders this path renders the notch with it.
    const QVector<QPolygonF> subpaths = piece.MappedContourPath(false, false).toSubpathPolygons();
    QCOMPARE(subpaths.size(), 3);

    // A piece without seam allowance loses its marks in the layout: VLayoutPiece::SetPassmarks keeps them only when
    // IsSeamAllowance() is true. That is how the layout treats every piece, the pattern's own size included.
    VLayoutPieceParts bare = parts;
    bare.seamAllowance = false;
    QCOMPARE(VLayoutPiece::CreateFromParts(bare).GetPassmarks().size(), 0);
}

//---------------------------------------------------------------------------------------------------------------------
// A pattern piece carrying several sizes stays one detail on the sheet: its own size is the contour, and every other
// size is an extra contour of that same detail with its own stroke. One detail per size would print four pieces where
// the pattern has two, which is what the maintainer saw in the layout.
void TST_VLayoutDetail::OneDetailCarriesEverySize() const
{
    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("2");
    parts.seamAllowance = true;
    parts.contour = {VLayoutPoint(0, 0), VLayoutPoint(100, 0), VLayoutPoint(100, 200), VLayoutPoint(0, 200)};
    parts.allowance = {VLayoutPoint(-10, -10), VLayoutPoint(110, -10), VLayoutPoint(110, 210), VLayoutPoint(-10, 210)};
    parts.ownSize = QStringLiteral("2");

    VLayoutGradedContour neighbor;
    neighbor.size = QStringLiteral("1");
    neighbor.penStyle = Qt::DashLine;
    neighbor.contour = {VLayoutPoint(0, 0), VLayoutPoint(90, 0), VLayoutPoint(90, 190), VLayoutPoint(0, 190)};
    neighbor.grainline = QLineF(45, 10, 45, 180);

    VLayoutGradedContour bigger;
    bigger.size = QStringLiteral("3");
    bigger.penStyle = Qt::DotLine;
    bigger.contour = {VLayoutPoint(-20, -20), VLayoutPoint(300, -20), VLayoutPoint(300, 400), VLayoutPoint(-20, 400)};

    parts.gradedContours = {neighbor, bigger};

    const VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);

    // One piece, not three, and it says which size its own contour is.
    QCOMPARE(piece.GetId(), static_cast<vidtype>(9));
    QCOMPARE(piece.GetGradedContours().size(), 2);
    QCOMPARE(piece.GetGradedOwnSize(), QStringLiteral("2"));
    QCOMPARE(piece.GetGradedContours().constFirst().size, QStringLiteral("1"));
    QCOMPARE(piece.GetGradedContours().constLast().penStyle, Qt::DotLine);

    // The biggest size is part of the room the detail asks for: nesting may not pack a neighbour on top of it.
    QVERIFY2(piece.MappedDetailBoundingRect().right() >= 300,
             qUtf8Printable(QStringLiteral("right = %1").arg(piece.MappedDetailBoundingRect().right())));

    // The scene every writer renders gets one path item per size, each with its own pen, plus the legend: a stroke
    // per size is possible because the sizes are items, where one painter path would force one pen on all of them.
    QGraphicsItem *item = piece.GetItem(/*textAsPaths=*/false, /*togetherWithNotches=*/false,
                                        /*showLayoutAllowance=*/false);

    QVector<QGraphicsPathItem *> paths;
    int legends = 0;
    for (QGraphicsItem *child : item->childItems())
    {
        if (auto *path = qgraphicsitem_cast<QGraphicsPathItem *>(child); path != nullptr)
        {
            paths.append(path);
        }
        else if (dynamic_cast<VLayoutGradedLegend *>(child) != nullptr)
        {
            ++legends;
        }
    }

    QCOMPARE(paths.size(), 2);
    QCOMPARE(paths.constFirst()->pen().style(), Qt::DashLine);
    QCOMPARE(paths.constLast()->pen().style(), Qt::DotLine);
    QCOMPARE(legends, 1);

    delete item; // NOLINT(cppcoreguidelines-owning-memory)
}

//---------------------------------------------------------------------------------------------------------------------
// The sheet is drawn from the scene items of each detail, so the extra sizes have to be there as items of their
// own: children of the main item (a child is in the scene the moment its parent is), visible, and with the pen
// the legend names. The paper copies pieces, so they also have to survive the stream the layout cache uses.
void TST_VLayoutDetail::GradedContoursReachTheScene() const
{
    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("1");
    parts.seamAllowance = true;
    parts.contour = {VLayoutPoint(0, 0), VLayoutPoint(100, 0), VLayoutPoint(100, 200), VLayoutPoint(0, 200)};
    parts.allowance = {VLayoutPoint(-10, -10), VLayoutPoint(110, -10), VLayoutPoint(110, 210), VLayoutPoint(-10, 210)};
    parts.ownSize = QStringLiteral("1");

    VLayoutGradedContour dashed;
    dashed.size = QStringLiteral("2");
    dashed.penStyle = Qt::DashLine;
    dashed.contour = {VLayoutPoint(0, 0), VLayoutPoint(104, 0), VLayoutPoint(104, 204), VLayoutPoint(0, 204)};

    VLayoutGradedContour dotted;
    dotted.size = QStringLiteral("3");
    dotted.penStyle = Qt::DotLine;
    dotted.contour = {VLayoutPoint(0, 0), VLayoutPoint(108, 0), VLayoutPoint(108, 208), VLayoutPoint(0, 208)};

    parts.gradedContours = {dashed, dotted};

    VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);

    // A paper holds copies of the pieces, so the stream has to carry the extra sizes.
    QByteArray buffer;
    {
        QDataStream out(&buffer, QIODevice::WriteOnly);
        out << piece;
    }
    {
        VLayoutPiece restored;
        QDataStream in(&buffer, QIODevice::ReadOnly);
        in >> restored;
        QCOMPARE(restored.GetGradedContours().size(), 2);
        QCOMPARE(restored.GetGradedOwnSize(), QStringLiteral("1"));
        QCOMPARE(restored.GetGradedContours().constLast().penStyle, Qt::DotLine);
        piece = restored;
    }

    QGraphicsItem *item =
        piece.GetItem(/*textAsPaths=*/false, /*togetherWithNotches=*/false, /*showLayoutAllowance=*/false);
    QGraphicsScene scene;
    scene.addItem(item);

    QVector<QGraphicsPathItem *> paths;
    int legends = 0;
    for (QGraphicsItem *child : item->childItems())
    {
        if (auto *path = qgraphicsitem_cast<QGraphicsPathItem *>(child); path != nullptr)
        {
            paths.append(path);

            // The report of "only one size on the sheet" is what an invisible or detached item looks like.
            QVERIFY(path->isVisible());
            QVERIFY(path->parentItem() == item);
            QCOMPARE(path->zValue(), item->zValue());
            QVERIFY(not path->path().isEmpty());
            QVERIFY(path->pen().style() == Qt::DashLine || path->pen().style() == Qt::DotLine);
        }
        else if (auto *legend = dynamic_cast<VLayoutGradedLegend *>(child); legend != nullptr)
        {
            ++legends;
            QVERIFY(legend->isVisible());
        }
    }

    QCOMPARE(paths.size(), 2);
    QCOMPARE(legends, 1);

    // One scene lookup, the way every writer sees the sheet: the piece plus its two sizes and its legend.
    QCOMPARE(scene.items().size(), 4);

    // A bigger size may not be cut off by the area the paper crops to.
    QVERIFY(piece.MappedDetailBoundingRect().right() >= 108);

    delete item; // NOLINT(cppcoreguidelines-owning-memory)
}

//---------------------------------------------------------------------------------------------------------------------
// A sheet is pixels. Two sizes on one detail are only real when a raster of the paper, drawn the way the exporters
// draw it, carries a stroke from each: the pattern's own size solid, the extra size dashed. Counting items proves
// nothing, because an item can be present and still paint nothing.
void TST_VLayoutDetail::TwoSizesArePainted() const
{
    auto square = [](qreal left, qreal top, qreal right, qreal bottom) -> QVector<VLayoutPoint>
    {
        return {VLayoutPoint(left, top), VLayoutPoint(right, top), VLayoutPoint(right, bottom),
                VLayoutPoint(left, bottom), VLayoutPoint(left, top)};
    };

    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("1");
    parts.seamAllowance = false;
    parts.contour = square(0, 0, 100, 100);
    parts.ownSize = QStringLiteral("1");

    VLayoutGradedContour bigger;
    bigger.size = QStringLiteral("2");
    bigger.penStyle = Qt::DashLine;
    bigger.contour = square(30, 30, 170, 170);
    parts.gradedContours = {bigger};

    VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);

    // The scene the preview builds: a paper sheet, then the details on top.
    VLayoutPaper paper;
    paper.SetDetails(QVector<VLayoutPiece>{piece});

    auto *scene = new QGraphicsScene(); // NOLINT(cppcoreguidelines-owning-memory)
    scene->setBackgroundBrush(QBrush(QColor(Qt::gray)));
    auto *sheet = new QGraphicsRectItem(QRectF(0, 0, 220, 220)); // NOLINT
    sheet->setBrush(Qt::white);
    sheet->setPen(Qt::NoPen);
    scene->addItem(sheet);
    const QList<QGraphicsItem *> details = paper.GetItemDetails(false, false, false);
    for (QGraphicsItem *detail : details)
    {
        scene->addItem(detail);
    }

    // 1:1 in millimetres: one millimetre of paper is ToPixel(1, Mm) pixels of the layout.
    const qreal pxPerMm = ToPixel(1, Unit::Mm);
    const qreal mmPerPx = 1.0 / pxPerMm;
    const QSizeF mm(220 * mmPerPx, 220 * mmPerPx);
    QImage image(QSize(qCeil(mm.width() * pxPerMm), qCeil(mm.height() * pxPerMm)), QImage::Format_ARGB32);
    image.fill(Qt::white);
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        scene->render(&painter, QRectF(QPointF(0, 0), QSizeF(image.size())), QRectF(0, 0, 220, 220),
                      Qt::IgnoreAspectRatio);
    }

    auto dark = [&image](int x, int y) -> bool
    {
        if (x < 0 || y < 0 || x >= image.width() || y >= image.height())
        {
            return false;
        }
        return image.pixelColor(x, y).lightness() < 245;
    };

    auto columnRuns = [&](qreal x, qreal from, qreal to) -> int
    {
        const int cx = qRound(x);
        int runs = 0;
        bool inside = false;
        for (int y = qRound(from); y <= qRound(to); ++y)
        {
            const bool hit = dark(cx - 1, y) || dark(cx, y) || dark(cx + 1, y);
            if (hit && not inside)
            {
                ++runs;
            }
            inside = hit;
        }
        return runs;
    };

    auto rowRuns = [&](qreal y, qreal from, qreal to) -> int
    {
        const int cy = qRound(y);
        int runs = 0;
        bool inside = false;
        for (int x = qRound(from); x <= qRound(to); ++x)
        {
            const bool hit = dark(x, cy - 1) || dark(x, cy) || dark(x, cy + 1);
            if (hit && not inside)
            {
                ++runs;
            }
            inside = hit;
        }
        return runs;
    };

    // The own size's right edge at x = 100: solid, so one run over its whole length.
    const int ownRuns = columnRuns(100, 2, 98);
    // The extra size's right edge at x = 170: dashed, so many runs.
    const int gradedRuns = columnRuns(170, 32, 168);
    // The extra size's top edge at y = 30: the same story, counted along the stroke.
    const int gradedTopRuns = rowRuns(30, 32, 168);

    qDebug().noquote() << "own column runs" << ownRuns << "| graded column runs" << gradedRuns << "| graded row runs"
                       << gradedTopRuns;

    // A scanline through both squares: the own size ends at x = 100, the extra one starts at 30 and ends at 170.
    const int cy = 120;
    QVector<int> crossings;
    for (int x = 0; x < image.width(); ++x)
    {
        if ((dark(x, cy) || dark(x, cy - 1) || dark(x, cy + 1)) && not (x > 0 && (dark(x - 1, cy) || dark(x - 1, cy - 1) || dark(x - 1, cy + 1)))) { crossings.append(qRound(x * mmPerPx)); }
    }
    qDebug().noquote() << "crossings at y=120 (layout units)" << crossings;

    // Ink outside the own size's outline can only come from the extra size: nothing else is on the sheet.
    int inkOutsideOwn = 0;
    const int ownRight = 105;
    const int ownBottom = 105;
    for (int y = ownBottom; y < image.height(); ++y)
    {
        for (int x = ownRight; x < image.width(); ++x)
        {
            if (dark(x, y))
            {
                ++inkOutsideOwn;
            }
        }
    }
    qDebug().noquote() << "dark pixels outside the own size" << inkOutsideOwn;

    // The window shows the sheet fitted, not at 1:1: an A0 page in a 1200 px wide view is about four times smaller
    // than the paper. A stroke that only lives at 1:1 is a stroke nobody sees, so the same paper is measured again
    // at 4x, the way a fitted preview draws it.
    const int zoom = 4;
    QImage fitted(QSize(image.width() * zoom, image.height() * zoom), QImage::Format_ARGB32);
    fitted.fill(Qt::white);
    {
        QPainter painter(&fitted);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.scale(zoom, zoom);
        scene->render(&painter, QRectF(QPointF(0, 0), QSizeF(image.size())), QRectF(0, 0, 220, 220),
                      Qt::IgnoreAspectRatio);
    }
    auto fittedDark = [&fitted](int x, int y) -> bool
    {
        if (x < 0 || y < 0 || x >= fitted.width() || y >= fitted.height())
        {
            return false;
        }
        return fitted.pixelColor(x, y).lightness() < 245;
    };
    auto fittedBandInk = [&](qreal x, qreal from, qreal to) -> int
    {
        const int cx = static_cast<int>(x * zoom);
        int inked = 0;
        for (int y = static_cast<int>(from * zoom); y <= static_cast<int>(to * zoom); ++y)
        {
            for (int dx = -6; dx <= 6; ++dx)
            {
                if (fittedDark(cx + dx, y))
                {
                    ++inked;
                }
            }
        }
        return inked;
    };
    const int fittedGradedInk = fittedBandInk(170, 32, 168);

    int fittedGradedRuns = 0;
    {
        const int cx = 170 * zoom;
        bool inside = false;
        for (int y = 32 * zoom; y <= 168 * zoom; ++y)
        {
            const bool hit = fittedDark(cx - 2, y) || fittedDark(cx - 1, y) || fittedDark(cx, y) || fittedDark(cx + 1, y)
                             || fittedDark(cx + 2, y);
            if (hit && not inside)
            {
                ++fittedGradedRuns;
            }
            inside = hit;
        }
    }
    qDebug().noquote() << "fitted 4x: graded stroke inked" << fittedGradedInk << "| graded runs" << fittedGradedRuns;

    QVERIFY2(fittedGradedInk > 0, qPrintable(QStringLiteral("fitted graded ink: %1").arg(fittedGradedInk)));
    QVERIFY2(fittedGradedRuns >= 5, qPrintable(QStringLiteral("fitted graded runs: %1").arg(fittedGradedRuns)));

    QCOMPARE(ownRuns, 1);
    QVERIFY2(gradedRuns >= 5, qPrintable(QStringLiteral("graded column runs: %1").arg(gradedRuns)));
    QVERIFY2(gradedTopRuns >= 5, qPrintable(QStringLiteral("graded row runs: %1").arg(gradedTopRuns)));
    QVERIFY2(inkOutsideOwn > 100, qPrintable(QStringLiteral("ink outside the own size: %1").arg(inkOutsideOwn)));

    delete scene; // NOLINT(cppcoreguidelines-owning-memory)
}

//---------------------------------------------------------------------------------------------------------------------
// A manual layout reaches Puzzle as a file: the pieces are written by Valentina and read back by Puzzle. The extra
// sizes travel that way only if the stream carries them, so the stream is where the manual layout starts.
void TST_VLayoutDetail::GradedContoursSurviveTheRawLayout() const
{
    auto square = [](qreal left, qreal top, qreal right, qreal bottom) -> QVector<VLayoutPoint>
    {
        return {VLayoutPoint(left, top), VLayoutPoint(right, top), VLayoutPoint(right, bottom),
                VLayoutPoint(left, bottom), VLayoutPoint(left, top)};
    };

    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("1");
    parts.seamAllowance = true;
    parts.contour = square(0, 0, 100, 100);
    parts.allowance = square(-5, -5, 105, 105);
    parts.ownSize = QStringLiteral("1");

    VLayoutGradedContour bigger;
    bigger.size = QStringLiteral("2");
    bigger.penStyle = Qt::DashLine;
    bigger.contour = square(30, 30, 170, 170);
    bigger.allowance = square(25, 25, 175, 175);
    bigger.ownAnchor = QPointF(10, 10);
    bigger.sizeAnchor = QPointF(-20, -15);

    VLayoutGradedContour largest;
    largest.size = QStringLiteral("3");
    largest.penStyle = Qt::DotLine;
    largest.contour = square(40, 40, 180, 180);

    parts.gradedContours = {bigger, largest};

    VRawLayoutData written;
    written.pieces = QVector<VLayoutPiece>{VLayoutPiece::CreateFromParts(parts)};

    QBuffer buffer;
    QVERIFY(buffer.open(QIODevice::ReadWrite));

    VRawLayout writer;
    QVERIFY2(writer.WriteFile(&buffer, written), qPrintable(writer.ErrorString()));

    QVERIFY(buffer.seek(0));

    VRawLayoutData read;
    VRawLayout reader;
    QVERIFY2(reader.ReadFile(&buffer, read), qPrintable(reader.ErrorString()));

    QCOMPARE(read.pieces.size(), 1);
    const VLayoutPiece &piece = read.pieces.constFirst();

    QCOMPARE(piece.GetGradedOwnSize(), QStringLiteral("1"));

    const QVector<VLayoutGradedContour> contours = piece.GetGradedContours();
    QCOMPARE(contours.size(), 2);

    QCOMPARE(contours.at(0).size, QStringLiteral("2"));
    QCOMPARE(contours.at(0).penStyle, Qt::DashLine);
    QCOMPARE(contours.at(0).contour.size(), 5);
    QCOMPARE(contours.at(0).allowance.size(), 5);
    QCOMPARE(contours.at(0).ownAnchor, QPointF(10, 10));
    QCOMPARE(contours.at(0).sizeAnchor, QPointF(-20, -15));
    QCOMPARE(contours.at(0).AnchorShift(), QPointF(30, 25));

    QCOMPARE(contours.at(1).size, QStringLiteral("3"));
    QCOMPARE(contours.at(1).penStyle, Qt::DotLine);
    QCOMPARE(contours.at(1).contour.size(), 5);
    QVERIFY(contours.at(1).allowance.isEmpty());

    // Two sizes are two subpaths of one path, plus the allowance of the first size.
    QCOMPARE(piece.GradedContoursPath(true).elementCount(), piece.GradedContoursPath(false).elementCount());
    QVERIFY(piece.GradedContoursPath(true).boundingRect().right() >= 180);
}

//---------------------------------------------------------------------------------------------------------------------
// Puzzle does not use the sheet's QGraphicsItems: it paints the piece itself. This is that painter, on a raster, at
// one layout unit to one pixel: the piece's own edge stays untouched, the extra size is a dashed line outside it.
void TST_VLayoutDetail::GradedContoursArePaintedByThePiece() const
{
    auto square = [](qreal left, qreal top, qreal right, qreal bottom) -> QVector<VLayoutPoint>
    {
        return {VLayoutPoint(left, top), VLayoutPoint(right, top), VLayoutPoint(right, bottom),
                VLayoutPoint(left, bottom), VLayoutPoint(left, top)};
    };

    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("1");
    parts.seamAllowance = false;
    parts.contour = square(0, 0, 100, 100);
    parts.ownSize = QStringLiteral("1");

    VLayoutGradedContour bigger;
    bigger.size = QStringLiteral("2");
    bigger.penStyle = Qt::DashLine;
    bigger.contour = square(130, 130, 190, 190); // clear of the own edge's column
    parts.gradedContours = {bigger};

    auto render = [](const VLayoutPiece &piece) -> QImage
    {
        QImage image(QSize(200, 200), QImage::Format_ARGB32);
        image.fill(Qt::white);

        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(Qt::black, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        piece.PaintGradedContours(&painter, 1.5, Qt::black);
        painter.end();

        return image;
    };

    auto dark = [](const QImage &image, int x, int y) -> bool
    {
        if (x < 0 || y < 0 || x >= image.width() || y >= image.height())
        {
            return false;
        }
        return image.pixelColor(x, y).lightness() < 245;
    };

    auto columnRuns = [&dark](const QImage &image, int cx, int from, int to) -> int
    {
        int runs = 0;
        bool inside = false;
        for (int y = from; y <= to; ++y)
        {
            const bool hit = dark(image, cx - 1, y) || dark(image, cx, y) || dark(image, cx + 1, y);
            if (hit && not inside)
            {
                ++runs;
            }
            inside = hit;
        }
        return runs;
    };

    const QImage painted = render(VLayoutPiece::CreateFromParts(parts));

    int ink = 0;
    for (int x = 105; x < 195; ++x)
    {
        for (int y = 105; y < 195; ++y)
        {
            if (dark(painted, x, y))
            {
                ++ink;
            }
        }
    }

    const int ownEdgeRuns = columnRuns(painted, 100, 2, 98);
    const int gradedEdgeRuns = columnRuns(painted, 190, 132, 188);

    qDebug().noquote() << "piece paint: own edge runs" << ownEdgeRuns << "| graded edge runs" << gradedEdgeRuns
                       << "| ink outside the own size" << ink;

    QVERIFY2(ink > 100, qPrintable(QStringLiteral("ink outside the own size: %1").arg(ink)));
    QVERIFY2(gradedEdgeRuns >= 5, qPrintable(QStringLiteral("graded edge runs: %1").arg(gradedEdgeRuns)));
    QCOMPARE(ownEdgeRuns, 0); // Only the other sizes are painted here; the own one is the piece's cutting line.

    // A piece that carries no other size paints nothing at all: the inks above are the extra sizes, not the piece.
    parts.gradedContours.clear();
    const QImage empty = render(VLayoutPiece::CreateFromParts(parts));
    int emptyInk = 0;
    for (int x = 0; x < empty.width(); ++x)
    {
        for (int y = 0; y < empty.height(); ++y)
        {
            if (dark(empty, x, y))
            {
                ++emptyInk;
            }
        }
    }
    QCOMPARE(emptyInk, 0);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VLayoutDetail::EveryPartOfAGradedSizeMovesWithItsAnchor() const
{
    auto square = [](qreal left, qreal top, qreal right, qreal bottom) -> QVector<VLayoutPoint>
    {
        return {VLayoutPoint(left, top), VLayoutPoint(right, top), VLayoutPoint(right, bottom),
                VLayoutPoint(left, bottom), VLayoutPoint(left, top)};
    };

    auto segmentDistance = [](const QPointF &point, const QPointF &a, const QPointF &b) -> qreal
    {
        const QPointF ab = b - a;
        const qreal length2 = QPointF::dotProduct(ab, ab);
        qreal t = 0;
        if (length2 > 0)
        {
            t = qBound(0.0, QPointF::dotProduct(point - a, ab) / length2, 1.0);
        }
        return QLineF(point, a + t * ab).length();
    };

    // Farthest a point of one polygon is from the other: 0 when the two are the same line, whatever the order.
    auto polygonDistance = [&segmentDistance](const QPolygonF &from, const QPolygonF &to) -> qreal
    {
        qreal worst = 0;
        for (const QPointF &point : from)
        {
            qreal nearest = std::numeric_limits<qreal>::max();
            for (int i = 0; i < to.size(); ++i)
            {
                nearest = qMin(nearest, segmentDistance(point, to.at(i), to.at((i + 1) % to.size())));
            }
            worst = qMax(worst, nearest);
        }
        return worst;
    };

    const QPointF ownAnchor(20, 20);
    const QPointF sizeAnchor(-20, -10);
    const QPointF shift = ownAnchor - sizeAnchor;

    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("1");
    parts.seamAllowance = false;
    parts.contour = square(20, 20, 120, 120);
    parts.ownSize = QStringLiteral("1");

    VLayoutGradedContour other;
    other.size = QStringLiteral("2");
    other.penStyle = Qt::DashLine;
    other.ownAnchor = ownAnchor;
    other.sizeAnchor = sizeAnchor;
    other.contour = square(-20, -10, 130, 150);
    other.allowance = square(-25, -15, 135, 155);
    other.passmarks = {VLayoutPassmark{QVector<QLineF>{QLineF(-20, -10, -20, 40)}, PassmarkLineType::OneLine,
                                       QLineF(-20, -10, -20, 40)}};
    other.grainline = QLineF(-20, 70, 130, 70);
    other.foldline = QLineF(-15, -10, -15, 150);

    QCOMPARE(other.AnchorShift(), shift);
    QVERIFY2(not shift.isNull(), "this size scores on the test only when the anchors disagree");

    parts.gradedContours = {other};
    VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);

    const QList<QPolygonF> subpaths = piece.GradedContourPath(other, false).toSubpathPolygons();
    QCOMPARE(subpaths.size(), qsizetype(5)); // seam, allowance, one passmark, grainline, fold line

    auto movedLine = [&shift](const QLineF &line) -> QPolygonF
    { return QPolygonF({line.p1() + shift, line.p2() + shift}); };

    auto movedContour = [&shift](const QVector<VLayoutPoint> &points) -> QPolygonF
    {
        QPolygonF polygon;
        for (const VLayoutPoint &point : points)
        {
            polygon.append(QPointF(point.x(), point.y()) + shift);
        }
        return polygon;
    };

    // Every part this size carries, in the order the layout draws them, each moved by the one shift.
    QVector<QPair<QString, QPolygonF>> expected;
    expected.append(qMakePair(QStringLiteral("seam"), movedContour(square(-20, -10, 130, 150))));
    expected.append(qMakePair(QStringLiteral("allowance"), movedContour(square(-25, -15, 135, 155))));
    expected.append(qMakePair(QStringLiteral("passmark"), movedLine(QLineF(-20, -10, -20, 40))));
    expected.append(qMakePair(QStringLiteral("grainline"), movedLine(QLineF(-20, 70, 130, 70))));
    expected.append(qMakePair(QStringLiteral("fold line"), movedLine(QLineF(-15, -10, -15, 150))));

    const qreal tolerance = ToPixel(0.01, Unit::Mm);

    // The parts of one size are drawn in the order the layout stores them, so each subpath is checked against the
    // line that size carries in its own frame, moved by the one shift the layout applies.
    for (qsizetype i = 0; i < expected.size() && i < subpaths.size(); ++i)
    {
        const qreal distance = qMax(polygonDistance(expected.at(i).second, subpaths.at(i)),
                                    polygonDistance(subpaths.at(i), expected.at(i).second));
        qDebug().noquote() << "graded part" << expected.at(i).first
                           << "off by" << distance / ToPixel(1, Unit::Mm) << "mm";
        QVERIFY2(distance <= tolerance,
                 qPrintable(QStringLiteral("the graded %1 is %2 mm off where the size puts it")
                                .arg(expected.at(i).first)
                                .arg(distance / ToPixel(1, Unit::Mm))));
    }
}

//---------------------------------------------------------------------------------------------------------------------
// A piece on a sheet is not the piece the helper wrote: Puzzle moves the piece's own lines to the piece's corner and
// places it with the piece matrix, which is not a move the sizes stored with the piece can see. They have to be
// carried along, anchors included, or a placed piece draws its extra sizes where the piece used to be - detached
// from it, however well the size's own frame lines up.
void TST_VLayoutDetail::GradedSizesRideWithAPlacedPiece() const
{
    auto square = [](qreal left, qreal top, qreal right, qreal bottom) -> QVector<VLayoutPoint>
    {
        return {VLayoutPoint(left, top), VLayoutPoint(right, top), VLayoutPoint(right, bottom),
                VLayoutPoint(left, bottom), VLayoutPoint(left, top)};
    };

    auto distanceToPath = [](const QPointF &point, const QPainterPath &path) -> qreal
    {
        qreal best = std::numeric_limits<qreal>::max();
        for (const QPolygonF &polygon : path.toSubpathPolygons())
        {
            for (int i = 0; i < polygon.size(); ++i)
            {
                const QPointF a = polygon.at(i);
                const QPointF b = polygon.at((i + 1) % polygon.size());
                const QPointF ab = b - a;
                const qreal length2 = QPointF::dotProduct(ab, ab);
                qreal t = 0;
                if (length2 > 0)
                {
                    t = qBound(0.0, QPointF::dotProduct(point - a, ab) / length2, 1.0);
                }
                best = qMin(best, QLineF(point, a + t * ab).length());
            }
        }
        return best;
    };

    // The piece as the helper writes it: its own lines in pattern coordinates, far from the origin, the way a
    // pattern that grew upwards leaves them.
    const QRectF pieceBounds(30, -728, 2272, 768); // x, y, width, height: a piece 600 by 200 mm
    const QPointF ownAnchor(30, 40);               // its bottom-left corner, and the point it is graded on

    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("1");
    parts.seamAllowance = false;
    parts.contour = square(pieceBounds.left(), pieceBounds.top(), pieceBounds.right(), pieceBounds.bottom());
    parts.ownSize = QStringLiteral("1");

    VLayoutGradedContour other;
    other.size = QStringLiteral("2");
    other.penStyle = Qt::DashLine;
    other.ownAnchor = ownAnchor;
    other.sizeAnchor = ownAnchor; // this pattern's anchor is a fixed point, so the size only grows
    other.contour = square(pieceBounds.left(), pieceBounds.top(), pieceBounds.right() + 26, pieceBounds.bottom());
    other.grainline = QLineF(pieceBounds.left(), 0, pieceBounds.right(), 0);
    parts.gradedContours = {other};

    // What Puzzle does to a piece it has just loaded: every line of the piece moves to the piece's own corner, and
    // the piece is then dropped on the sheet with its matrix alone.
    QTransform toCorner;
    toCorner.translate(-pieceBounds.left(), -pieceBounds.top());

    QTransform toSheet;
    toSheet.translate(900, 700);

    auto placed = [&](bool carryTheSizes) -> VLayoutPiece
    {
        VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);

        QVector<VLayoutPoint> contour = piece.GetContourPoints();
        for (VLayoutPoint &point : contour)
        {
            point = VLayoutPoint(toCorner.map(QPointF(point.x(), point.y())));
        }
        piece.SetContourPoints(contour, piece.IsHideMainPath());

        if (carryTheSizes)
        {
            piece.TranslateGradedContours(toCorner);
        }

        piece.SetMatrix(toSheet);
        return piece;
    };

    const QPointF anchorOnTheSheet = toSheet.map(toCorner.map(ownAnchor));
    const qreal tolerance = ToPixel(0.01, Unit::Mm);

    const VLayoutPiece carried = placed(true);
    const QPainterPath graded = carried.GradedContoursPath(true);
    const QPainterPath own = carried.MappedContourPath(false, false);

    const qreal gradedOff = distanceToPath(anchorOnTheSheet, graded);
    const qreal ownOff = distanceToPath(anchorOnTheSheet, own);
    qDebug().noquote() << "placed piece: graded size off the anchor by" << gradedOff / ToPixel(1, Unit::Mm) << "mm, own"
                       << "contour off by" << ownOff / ToPixel(1, Unit::Mm) << "mm";

    QVERIFY2(ownOff <= tolerance, "the anchor of the test has to sit on the piece's own contour");
    QVERIFY2(gradedOff <= tolerance,
             qPrintable(QStringLiteral("the graded size is %1 mm off the anchor of the piece it is placed with")
                            .arg(gradedOff / ToPixel(1, Unit::Mm))));

    // Both sizes cover the same area of the sheet, not one area twice.
    const QRectF ownRect = own.boundingRect();
    const QRectF gradedRect = graded.boundingRect();
    const QRectF shared = ownRect.intersected(gradedRect);
    const qreal ownArea = ownRect.width() * ownRect.height();
    qDebug().noquote() << "placed piece: own rect" << ownRect << "graded rect" << gradedRect << "shared"
                       << shared.width() * shared.height() / ownArea << "of the piece";
    QVERIFY2(shared.width() * shared.height() >= 0.9 * ownArea, "the sizes have to cover the piece, not sit beside it");

    // And the guard: the same piece, placed the same way, without the move, is off by the corner the piece moved
    // from - which is what a placed piece drew before this was fixed.
    const VLayoutPiece leftBehind = placed(false);
    const qreal staleOff = distanceToPath(anchorOnTheSheet, leftBehind.GradedContoursPath(true));
    qDebug().noquote() << "placed piece: without the move the size is" << staleOff / ToPixel(1, Unit::Mm) << "mm off";
    QVERIFY2(staleOff > ToPixel(100, Unit::Mm),
             "the test only proves anything when leaving the move out is visible at sheet scale");
}

//---------------------------------------------------------------------------------------------------------------------
// Every size of a piece is lined up on the anchor point the person picked for that piece: the outline of a size
// may only be bigger, never moved off the piece it belongs to. The size is stored in its own frame, so the whole
// claim is that the size's anchor ends up on the piece's own anchor - within 0.01 mm, on the sheet's path and on
// the painter Puzzle uses, with the piece's own matrix applied.
void TST_VLayoutDetail::GradedSizesArePinnedToTheAnchor() const
{
    auto square = [](qreal left, qreal top, qreal right, qreal bottom) -> QVector<VLayoutPoint>
    {
        return {VLayoutPoint(left, top), VLayoutPoint(right, top), VLayoutPoint(right, bottom),
                VLayoutPoint(left, bottom), VLayoutPoint(left, top)};
    };

    auto distanceToPath = [](const QPointF &point, const QPainterPath &path) -> qreal
    {
        qreal best = std::numeric_limits<qreal>::max();
        for (const QPolygonF &polygon : path.toSubpathPolygons())
        {
            for (int i = 0; i < polygon.size(); ++i)
            {
                const QPointF a = polygon.at(i);
                const QPointF b = polygon.at((i + 1) % polygon.size());
                const QPointF ab = b - a;
                const qreal length2 = QPointF::dotProduct(ab, ab);
                qreal t = 0;
                if (length2 > 0)
                {
                    t = qBound(0.0, QPointF::dotProduct(point - a, ab) / length2, 1.0);
                }
                best = qMin(best, QLineF(point, a + t * ab).length());
            }
        }
        return best;
    };

    const QPointF ownAnchor(20, 20); // the piece's own top-left corner, and the point the person graded on

    VLayoutPieceParts parts;
    parts.name = QStringLiteral("Detail");
    parts.uuid = QUuid::createUuid();
    parts.id = 9;
    parts.gradationId = QStringLiteral("1");
    parts.seamAllowance = false;
    parts.contour = square(20, 20, 120, 120);
    parts.ownSize = QStringLiteral("1");

    // The same corner of the other size sits 40 to the left and 30 up in that size's own frame: the size grew away
    // from the anchor, so its lines are nowhere near the piece until the anchors line them up.
    VLayoutGradedContour bigger;
    bigger.size = QStringLiteral("2");
    bigger.penStyle = Qt::DashLine;
    bigger.ownAnchor = ownAnchor;
    bigger.sizeAnchor = QPointF(-20, -10);
    bigger.contour = square(-20, -10, 130, 150);
    bigger.allowance = square(-25, -15, 135, 155);
    bigger.grainline = QLineF(-20, 70, 130, 70);

    VLayoutGradedContour marks;
    marks.size = QStringLiteral("2");
    marks.penStyle = Qt::DotLine;
    marks.ownAnchor = QPointF(5, 7);
    marks.sizeAnchor = QPointF(0, 0);
    marks.grainline = QLineF(0, 0, 10, 0);

    parts.gradedContours = {bigger, marks};

    VLayoutPiece piece = VLayoutPiece::CreateFromParts(parts);
    piece.Scale(2, 2); // the piece is placed on the sheet by its own matrix; the sizes have to follow it

    const QPointF mappedAnchor = static_cast<QPointF>(piece.GetMappedContourPoints().constFirst());
    QCOMPARE(mappedAnchor, QPointF(40, 40));

    const qreal tolerance = ToPixel(0.01, Unit::Mm);

    const qreal sheetDistance = distanceToPath(mappedAnchor, piece.GradedContourPath(bigger, true));
    QVERIFY2(sheetDistance <= tolerance,
             qPrintable(QStringLiteral("the size is %1 mm off the anchor on the sheet")
                            .arg(sheetDistance / ToPixel(1, Unit::Mm))));

    // The marks travel with the size: the grainline is stored 20 units left of the anchor and must arrive there.
    const qreal markDistance = distanceToPath(QPointF(10, 14), piece.GradedContourPath(marks, true));
    QVERIFY2(markDistance <= tolerance,
             qPrintable(QStringLiteral("the grainline is %1 mm off the size's anchor")
                            .arg(markDistance / ToPixel(1, Unit::Mm))));

    // The painter Puzzle uses draws the same path: the anchor is a corner of the size, so its ink reaches it.
    QImage image(QSize(400, 400), QImage::Format_ARGB32);
    image.fill(Qt::white);
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        piece.PaintGradedContours(&painter, 1.5, Qt::black);
    }

    int inkAtAnchor = 0;
    for (int x = 30; x < 50; ++x)
    {
        for (int y = 30; y < 50; ++y)
        {
            if (image.pixelColor(x, y).lightness() < 245)
            {
                ++inkAtAnchor;
            }
        }
    }

    qDebug().noquote() << "pinned to the anchor: sheet" << sheetDistance << "| grainline" << markDistance
                       << "| ink at the anchor" << inkAtAnchor;

    QVERIFY2(inkAtAnchor > 0, "the painted size does not reach the anchor point");
}
