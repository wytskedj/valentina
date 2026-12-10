/************************************************************************
 **
 **  @file   vgradedsizesoverlay.h
 **  @author Valentina project
 **  @date   3 12, 2025
 **
 **  @brief  Items that draw the same pattern pieces at several size chart columns, lined up on one
 **          anchor point, over the detail view's own pieces, with a legend naming every stroke style.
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

#ifndef VGRADEDSIZESOVERLAY_H
#define VGRADEDSIZESOVERLAY_H

#include <QGraphicsObject>
#include <QVector>
#include <optional>

#include "vgradedgeometry.h"

/**
 * @brief The VGradedSizesOverlay class draws the other sizes of a piece as extra lines of that piece, in the
 * pattern's own coordinate space, each size moved so its anchor point lands on the anchor of the pattern's own
 * size. Every such size cycles through the dashed styles; the pattern's own size is not drawn here at all,
 * because the piece itself already draws it in its own colours.
 *
 * It is a child of the piece's item and takes no mouse events: a click selects the piece and a drag moves the
 * piece with every graded line, as one drawing. Nothing can drag the stack on its own, because the stack is not
 * an object of its own. A QGraphicsObject, not a bare QGraphicsItem, so the window can hold it through a
 * QPointer that goes null when the piece is rebuilt.
 */
class VGradedSizesOverlay final : public QGraphicsObject
{
    Q_OBJECT // NOLINT

public:
    explicit VGradedSizesOverlay(QGraphicsItem *parent = nullptr);
    ~VGradedSizesOverlay() override = default;

    /**
     * @brief SetGeometry lays every other size of @p geometry against the pattern's own size @p currentSize.
     *
     * Returns false when @p geometry carries no @p currentSize for any piece, so there is nothing to line the other
     * sizes up on and nothing can be drawn: the caller must not build a legend over an empty stack. The pattern's
     * own size alone is not a failure - the piece draws it - and answers true with nothing extra to draw.
     */
    auto SetGeometry(const QVector<VGradedSizeGeometry> &geometry, const QString &currentSize, bool showAllowance)
        -> bool;
    void Clear();

    /**
     * @brief PlacedPenStyle the pen style this size is drawn with, or nothing when the size is not part of the
     * stack. The style belongs to the size as the helper returned it, not to the order of what is drawn, so a
     * legend and the drawing can never show different strokes for the same size.
     */
    auto PlacedPenStyle(const QString &size) const -> std::optional<Qt::PenStyle>;

    auto boundingRect() const -> QRectF override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    /** @brief ZValue the stacking sits above the pieces the detail view drew. */
    static constexpr int overlayZValue = 100;

private:
    Q_DISABLE_COPY_MOVE(VGradedSizesOverlay) // NOLINT

    struct PlacedPiece
    {
        QVector<QPolygonF> seam{};
        QVector<QPolygonF> allowance{};
        // What makes a piece complete on the drawing, exactly as the helper computed it for this size.
        QVector<QLineF> passmarkLines{};
        QLineF grainline{};
        bool hasGrainline{false};
        QVector<QPolygonF> grainlineArrows{};
        QLineF foldline{};
        bool hasFoldline{false};
    };

    struct PlacedSize
    {
        QString size{};
        qsizetype styleIndex{0};
        QVector<PlacedPiece> pieces{};
    };

    QVector<PlacedSize> m_sizes{};
    QRectF m_boundingRect{};
    bool m_showAllowance{false};

    auto GradedPen(qsizetype index) const -> QPen;
};

/**
 * @brief The VGradedSizesLegend class paints one row per size over the view, at a fixed size whatever
 * the zoom is, so the styles stay readable while the pattern is fitted to the window.
 */
class VGradedSizesLegend final : public QGraphicsObject
{
    Q_OBJECT // NOLINT

public:
    struct Entry
    {
        Qt::PenStyle style{Qt::SolidLine};
        QString label{};
        bool current{false};
    };

    explicit VGradedSizesLegend(QGraphicsItem *parent = nullptr);
    ~VGradedSizesLegend() override = default;

    void SetEntries(const QVector<Entry> &entries);

    /**
     * @brief PlaceBeside moves the legend out of @p obstacle, at least legendClearance away from it, and keeps it
     * inside @p limits when that leaves a side free. Right, left, below and above are tried in that order and the
     * side taken is returned. A scene where no side is free gets the side that ends up furthest from the obstacle,
     * so the legend is not dropped on the middle of the piece it explains.
     * @p obstacle and @p limits are in the coordinates of the legend's parent, which is also the space its position
     * lives in.
     */
    auto PlaceBeside(const QRectF &obstacle, const QRectF &limits) -> Qt::Edge;

    /** @brief legendClearance the least distance, in layout units, a placed legend keeps from what it explains. */
    static constexpr qreal legendClearance = 12;

    auto boundingRect() const -> QRectF override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    Q_DISABLE_COPY_MOVE(VGradedSizesLegend) // NOLINT

    QVector<Entry> m_entries{};
};

/**
 * @brief PlaceGradedLegendBeside stands @p legend outside the piece it explains: the first free side of the union of
 * @p overlayRect and @p pieceRect, at least VGradedSizesLegend::legendClearance clear of it. The legend is a child of
 * the stack, so a position in the stack's own coordinates is where it has to be put, and it then travels with the
 * piece. All three rectangles are in that same space.
 */
auto PlaceGradedLegendBeside(VGradedSizesLegend *legend, const QRectF &overlayRect, const QRectF &pieceRect,
                             const QRectF &limits) -> Qt::Edge;

#endif // VGRADEDSIZESOVERLAY_H
