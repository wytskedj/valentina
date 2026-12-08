/************************************************************************
 **
 **  @file   vgradedsizesoverlay.cpp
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

#include "vgradedsizesoverlay.h"

#include "../vmisc/def.h"

#include <QFont>
#include <QGraphicsScene>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPolygonF>
#include <QStyleOptionGraphicsItem>

#include <limits>
#include <utility>

namespace
{
const int currentSizePenWidth = 3;
const int otherSizePenWidth = 2;
const int allowancePenWidth = 1;

const int legendRowHeight = 22;
const int legendMargin = 6;
const int legendSwatchLeft = 4;
const int legendSwatchWidth = 44;
const int legendTextGap = 8;
const int legendWidth = 220;

//---------------------------------------------------------------------------------------------------------------------
auto LineRect(const QLineF &line) -> QRectF
{
    return QRectF(line.p1(), line.p2()).normalized();
}
} // namespace

VGradedSizesOverlay::VGradedSizesOverlay(QGraphicsItem *parent)
  : QGraphicsObject(parent)
{
    setZValue(overlayZValue);
    // Extra lines of the piece, not a layer of their own: no event reaches this item, so a click selects the
    // piece behind it and a drag moves the piece and every graded line together. Nothing drags the stack alone.
    setAcceptedMouseButtons(Qt::NoButton);
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemIsMovable, false);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesOverlay::PlacedPenStyle(const QString &size) const -> std::optional<Qt::PenStyle>
{
    for (const PlacedSize &placed : m_sizes)
    {
        if (placed.size == size)
        {
            return VGradedGeometry::VGradedSizePenStyle(placed.styleIndex);
        }
    }

    return std::nullopt;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesOverlay::GradedPen(qsizetype index) const -> QPen
{
    QPen pen;
    pen.setStyle(VGradedGeometry::VGradedSizePenStyle(index));
    pen.setWidth(otherSizePenWidth);
    pen.setCosmetic(true);
    return pen;
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesOverlay::Clear()
{
    prepareGeometryChange();
    m_sizes.clear();
    m_boundingRect = QRectF();
    update();
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesOverlay::SetGeometry(const QVector<VGradedSizeGeometry> &geometry, const QString &currentSize,
                                      bool showAllowance) -> bool
{
    prepareGeometryChange();

    m_sizes.clear();
    m_boundingRect = QRectF();
    m_showAllowance = showAllowance;

    // Each piece is lined up on a point of its own, so the shift is taken per piece from the pattern's own size.
    QHash<quint32, QPointF> currentAnchors;
    for (const VGradedSizeGeometry &size : geometry)
    {
        if (size.size != currentSize)
        {
            continue;
        }

        for (auto it = size.pieces.constBegin(); it != size.pieces.constEnd(); ++it)
        {
            currentAnchors.insert(it.key(), it.value().anchor);
        }
        break;
    }

    if (currentAnchors.isEmpty())
    { // Without the pattern's own size there is nothing to line the other sizes up on.
        update();
        return false;
    }

    m_sizes.reserve(geometry.size());
    for (qsizetype i = 0; i < geometry.size(); ++i)
    {
        const VGradedSizeGeometry &size = geometry.at(i);
        if (size.size == currentSize)
        { // The piece draws its own size in its own colours; the stack only adds the other sizes.
            continue;
        }

        PlacedSize placed;
        placed.size = size.size;
        // The legend numbers its rows over the whole helper output, own size included, so the drawing takes its
        // style from there as well. Numbering over what is drawn would give every size after the own one the
        // previous size's stroke, which is what the maintainer saw.
        placed.styleIndex = i;

        placed.pieces.reserve(size.pieces.size());
        for (auto it = size.pieces.constBegin(); it != size.pieces.constEnd(); ++it)
        {
            const VGradedPieceGeometry &pieceGeometry = it.value();
            const auto currentAnchor = currentAnchors.constFind(it.key());

            if (currentAnchor == currentAnchors.constEnd())
            { // This piece is not part of the pattern's own size, so it has nothing to sit on.
                continue;
            }

            const QPointF shift = currentAnchor.value() - pieceGeometry.anchor;

            PlacedPiece placedPiece;
            for (const QPolygonF &polygon : pieceGeometry.seam)
            {
                placedPiece.seam.append(polygon.translated(shift));
            }
            if (m_showAllowance)
            { // A stack is a seam line unless the grading dialog asked for the allowance as well.
                for (const QPolygonF &polygon : pieceGeometry.allowance)
                {
                    placedPiece.allowance.append(polygon.translated(shift));
                }
            }

            // The marks travel with the lines they belong to, one set per size, exactly as the helper wrote them.
            for (const VGradedPassmarkGeometry &passmark : pieceGeometry.passmarks)
            {
                for (const QLineF &line : passmark.lines)
                {
                    placedPiece.passmarkLines.append(line.translated(shift));
                }
            }

            if (pieceGeometry.grainline.enabled && not pieceGeometry.grainline.mainLine.isNull())
            {
                placedPiece.hasGrainline = true;
                placedPiece.grainline = pieceGeometry.grainline.mainLine.translated(shift);
                for (const QPolygonF &arrow : pieceGeometry.grainline.arrows)
                {
                    placedPiece.grainlineArrows.append(arrow.translated(shift));
                }
            }

            if (not pieceGeometry.foldline.line.isNull())
            {
                placedPiece.hasFoldline = true;
                placedPiece.foldline = pieceGeometry.foldline.line.translated(shift);
            }

            placed.pieces.append(placedPiece);
        }

        m_sizes.append(placed);
    }

    for (const PlacedSize &size : std::as_const(m_sizes))
    {
        for (const PlacedPiece &piece : size.pieces)
        {
            for (const QPolygonF &polygon : piece.seam)
            {
                m_boundingRect = m_boundingRect.united(polygon.boundingRect());
            }
            for (const QPolygonF &polygon : piece.allowance)
            {
                m_boundingRect = m_boundingRect.united(polygon.boundingRect());
            }
            for (const QLineF &line : piece.passmarkLines)
            {
                m_boundingRect = m_boundingRect.united(LineRect(line));
            }
            if (piece.hasGrainline)
            {
                m_boundingRect = m_boundingRect.united(LineRect(piece.grainline));
                for (const QPolygonF &arrow : piece.grainlineArrows)
                {
                    m_boundingRect = m_boundingRect.united(arrow.boundingRect());
                }
            }
            if (piece.hasFoldline)
            {
                m_boundingRect = m_boundingRect.united(LineRect(piece.foldline));
            }
        }
    }

    update();
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesOverlay::boundingRect() const -> QRectF
{
    return m_boundingRect;
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesOverlay::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (m_sizes.isEmpty())
    {
        return;
    }

    painter->setRenderHint(QPainter::Antialiasing, true);

    auto DrawSize = [this, painter](const PlacedSize &size, qsizetype styleIndex)
    {
        const QPen pen = GradedPen(styleIndex);
        QPen thinPen = pen;
        thinPen.setWidth(allowancePenWidth);

        for (const PlacedPiece &piece : size.pieces)
        {
            for (const QPolygonF &polygon : piece.seam)
            {
                QPainterPath path;
                path.addPolygon(polygon);
                painter->setPen(pen);
                painter->drawPath(path);
            }

            for (const QPolygonF &polygon : piece.allowance)
            {
                QPainterPath path;
                path.addPolygon(polygon);
                painter->setPen(thinPen);
                painter->drawPath(path);
            }

            // The marks a size carries, in that size's own dash style: never recomputed here, never borrowed
            // from the pattern's own size.
            painter->setPen(thinPen);
            for (const QLineF &line : piece.passmarkLines)
            {
                painter->drawLine(line);
            }

            if (piece.hasGrainline)
            {
                painter->drawLine(piece.grainline);
                for (const QPolygonF &arrow : piece.grainlineArrows)
                {
                    painter->drawPolygon(arrow);
                }
            }

            if (piece.hasFoldline)
            {
                painter->setPen(thinPen);
                painter->drawLine(piece.foldline);
            }
        }
    };

    // Only the sizes that are not the pattern's own: the piece draws its own outlines, marks and colours, and a
    // solid line over them would hide exactly what the person is checking the stack against. Their index stays the
    // one the legend uses, so a size keeps its stroke style in both places.
    for (const PlacedSize &size : std::as_const(m_sizes))
    {
        DrawSize(size, size.styleIndex);
    }
}

//---------------------------------------------------------------------------------------------------------------------
VGradedSizesLegend::VGradedSizesLegend(QGraphicsItem *parent)
  : QGraphicsObject(parent)
{
    setZValue(VGradedSizesOverlay::overlayZValue + 1);
    setAcceptedMouseButtons(Qt::NoButton);
    setFlag(QGraphicsItem::ItemIgnoresTransformations, true);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesLegend::PlaceBeside(const QRectF &obstacle, const QRectF &limits) -> Qt::Edge
{
    struct SidePlacement
    {
        Qt::Edge side{Qt::RightEdge};
        QRectF rect{};
    };

    const QSizeF size = boundingRect().size();
    const qreal halfWidth = size.width() / 2.;
    // A side is free when the legend fits there whole and touches nothing: right, left, below and above, in that
    // order, so a legend keeps to the right of the piece whenever the scene has room for it.
    QVector<SidePlacement> const sides = {
        {Qt::RightEdge,
         QRectF(QPointF(obstacle.right() + legendClearance, obstacle.top()), size)},
        {Qt::LeftEdge,
         QRectF(QPointF(obstacle.left() - legendClearance - size.width(), obstacle.top()), size)},
        {Qt::BottomEdge,
         QRectF(QPointF(obstacle.center().x() - halfWidth, obstacle.bottom() + legendClearance), size)},
        {Qt::TopEdge,
         QRectF(QPointF(obstacle.center().x() - halfWidth, obstacle.top() - legendClearance - size.height()), size)}};

    const bool bounded = limits.isValid() && not limits.isEmpty();
    for (const SidePlacement &candidate : sides)
    {
        const bool fits = not bounded || limits.contains(candidate.rect);
        if (fits && not candidate.rect.intersects(obstacle))
        {
            setPos(candidate.rect.topLeft());
            return candidate.side;
        }
    }

    // No side is free: the scene is smaller than the legend. Stay as far out as the scene allows, which still keeps
    // the piece readable, instead of landing on the middle of it.
    qreal bestDistance = std::numeric_limits<qreal>::lowest();
    SidePlacement best = sides.constFirst();
    for (const SidePlacement &candidate : sides)
    {
        QRectF placed = candidate.rect;
        if (bounded)
        {
            placed.moveLeft(qBound(limits.left(), placed.left(), qMax(limits.left(), limits.right() - size.width())));
            placed.moveTop(qBound(limits.top(), placed.top(), qMax(limits.top(), limits.bottom() - size.height())));
        }

        // Only the axis of the side counts: a clamped legend may reach past the obstacle on the other axis while
        // still lying on top of it.
        qreal distance = 0;
        switch (candidate.side)
        {
            case Qt::RightEdge:
                distance = placed.left() - obstacle.right();
                break;
            case Qt::LeftEdge:
                distance = obstacle.left() - placed.right();
                break;
            case Qt::BottomEdge:
                distance = placed.top() - obstacle.bottom();
                break;
            default:
                distance = obstacle.top() - placed.bottom();
                break;
        }

        if (distance > bestDistance)
        {
            bestDistance = distance;
            best = {candidate.side, placed};
        }
    }

    setPos(best.rect.topLeft());
    return best.side;
}

//---------------------------------------------------------------------------------------------------------------------
auto PlaceGradedLegendBeside(VGradedSizesLegend *legend, const QRectF &overlayRect, const QRectF &pieceRect,
                             const QRectF &limits) -> Qt::Edge
{

    // The stack alone is only the graded lines; the piece draws most of what the person sees, so the legend has to
    // clear both or it covers one of them.
    const QRectF obstacle = overlayRect.united(pieceRect);
    return legend->PlaceBeside(obstacle, limits);
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesLegend::SetEntries(const QVector<Entry> &entries)
{
    prepareGeometryChange();
    m_entries = entries;
    update();
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesLegend::boundingRect() const -> QRectF
{
    return QRectF(0, 0, legendWidth, static_cast<qreal>(m_entries.size() * legendRowHeight + 2 * legendMargin));
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesLegend::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)

    painter->setRenderHint(QPainter::Antialiasing, true);

    QPalette palette;
    if (widget != nullptr)
    {
        palette = widget->palette();
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(palette.color(QPalette::Base));
    painter->drawRect(boundingRect());

    int y = legendMargin;
    for (const Entry &entry : std::as_const(m_entries))
    {
        QPen pen;
        pen.setStyle(entry.style);
        pen.setWidth(entry.current ? currentSizePenWidth : otherSizePenWidth);
        painter->setPen(pen);
        painter->drawLine(legendSwatchLeft, y + legendRowHeight / 2, legendSwatchLeft + legendSwatchWidth,
                          y + legendRowHeight / 2);

        QFont font = painter->font();
        font.setBold(entry.current);
        painter->setFont(font);
        painter->setPen(palette.color(QPalette::WindowText));
        painter->drawText(legendSwatchLeft + legendSwatchWidth + legendTextGap, y,
                          legendWidth - legendSwatchLeft - legendSwatchWidth - legendTextGap, legendRowHeight,
                          Qt::AlignVCenter | Qt::AlignLeft, entry.label);
        y += legendRowHeight;
    }
}
