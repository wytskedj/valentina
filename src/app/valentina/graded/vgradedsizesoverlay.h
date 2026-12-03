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

#include "vgradedgeometry.h"

/**
 * @brief VGradedSizePenStyle names the stroke style one stacked size cycles through, so the drawing and its
 * legend cannot drift apart.
 */
auto VGradedSizePenStyle(qsizetype index) -> Qt::PenStyle;

/**
 * @brief The VGradedSizesOverlay class draws every selected size of a piece in the pattern's own coordinate
 * space, each size moved so its anchor point lands on the anchor of the pattern's own size. The pattern's own
 * size is solid and thicker, the other sizes cycle through the dashed styles.
 *
 * It is one item on purpose: hit-testing it selects the whole stack, and dragging it moves every line of every
 * size at once. It lives as a child of the piece it was made for, so it follows the piece instead of sitting
 * loose in the scene. A QGraphicsObject, not a bare QGraphicsItem, so the window can hold it through a
 * QPointer that goes null when the piece is rebuilt.
 */
class VGradedSizesOverlay final : public QGraphicsObject
{
    Q_OBJECT // NOLINT

public:
    explicit VGradedSizesOverlay(QGraphicsItem *parent = nullptr);
    ~VGradedSizesOverlay() override = default;

    void SetGeometry(const QVector<VGradedSizeGeometry> &geometry, const QString &currentSize, bool showAllowance);
    void Clear();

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
    };

    struct PlacedSize
    {
        QString size{};
        bool current{false};
        QVector<PlacedPiece> pieces{};
    };

    QVector<PlacedSize> m_sizes{};
    QRectF m_boundingRect{};
    bool m_showAllowance{false};

    auto GradedPen(qsizetype index, bool current) const -> QPen;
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

    auto boundingRect() const -> QRectF override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    Q_DISABLE_COPY_MOVE(VGradedSizesLegend) // NOLINT

    QVector<Entry> m_entries{};
};

#endif // VGRADEDSIZESOVERLAY_H
