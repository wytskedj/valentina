/************************************************************************
 **
 **  @file   vlayoutgradedlegend.h
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   4 12, 2025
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

#ifndef VLAYOUTGRADEDLEGEND_H
#define VLAYOUTGRADEDLEGEND_H

#include <QGraphicsItem>
#include <QRectF>
#include <QString>
#include <QVector>

/**
 * @brief The VLayoutGradedLegend class draws what the strokes of one detail mean: one row per size, a sample line in
 * that size's own style and the size's name. It is a child of the detail's main item, so it travels with the piece
 * through nesting and reaches every writer that renders the sheet scene, and it is placed by the piece itself just
 * below its outline, so a row is never printed away from the lines it explains.
 */
class VLayoutGradedLegend final : public QGraphicsItem
{
public:
    struct Row
    {
        QString label{};
        Qt::PenStyle style{Qt::SolidLine};
    };

    explicit VLayoutGradedLegend(QVector<Row> rows, QGraphicsItem *parent = nullptr);
    ~VLayoutGradedLegend() override = default;

    auto boundingRect() const -> QRectF override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    Q_DISABLE_COPY_MOVE(VLayoutGradedLegend) // NOLINT

private:
    void Build();

    QVector<Row> m_rows{};
    QRectF m_boundingRect{};
};

#endif // VLAYOUTGRADEDLEGEND_H
