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

#include <QFont>
#include <QGraphicsScene>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPolygonF>
#include <QStyleOptionGraphicsItem>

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
} // namespace

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizePenStyle(qsizetype index) -> Qt::PenStyle
{
    switch (index % 5)
    {
        case 1:
            return Qt::DashLine;
        case 2:
            return Qt::DotLine;
        case 3:
            return Qt::DashDotLine;
        case 4:
            return Qt::DashDotDotLine;
        case 0:
        default:
            return Qt::SolidLine;
    }
}

//---------------------------------------------------------------------------------------------------------------------
VGradedSizesOverlay::VGradedSizesOverlay(QGraphicsItem *parent)
  : QGraphicsObject(parent)
{
    setZValue(overlayZValue);
    // One item: a click anywhere on a line selects the whole stack, and a drag carries every size along.
    setAcceptedMouseButtons(Qt::LeftButton);
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemIsMovable, true);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesOverlay::GradedPen(qsizetype index, bool current) const -> QPen
{
    QPen pen;
    pen.setStyle(current ? Qt::SolidLine : VGradedSizePenStyle(index));
    pen.setWidth(current ? currentSizePenWidth : otherSizePenWidth);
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
void VGradedSizesOverlay::SetGeometry(const QVector<VGradedSizeGeometry> &geometry, const QString &currentSize,
                                      bool showAllowance)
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
        return;
    }

    m_sizes.reserve(geometry.size());
    for (const VGradedSizeGeometry &size : geometry)
    {
        PlacedSize placed;
        placed.size = size.size;
        placed.current = size.size == currentSize;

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
        }
    }

    update();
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
        const QPen pen = GradedPen(styleIndex, size.current);
        QPen allowancePen = pen;
        allowancePen.setWidth(allowancePenWidth);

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
                painter->setPen(allowancePen);
                painter->drawPath(path);
            }
        }
    };

    // Every size but the pattern's own first, so the pattern's own size sits on top of the stack.
    for (qsizetype i = 0; i < m_sizes.size(); ++i)
    {
        if (not m_sizes.at(i).current)
        {
            DrawSize(m_sizes.at(i), i);
        }
    }
    for (qsizetype i = 0; i < m_sizes.size(); ++i)
    {
        if (m_sizes.at(i).current)
        {
            DrawSize(m_sizes.at(i), i);
        }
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
