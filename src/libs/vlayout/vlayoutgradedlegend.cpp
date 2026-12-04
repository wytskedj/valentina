/************************************************************************
 **
 **  @file   vlayoutgradedlegend.cpp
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

#include "vlayoutgradedlegend.h"

#include "../vmisc/def.h"
#include "../vmisc/vabstractapplication.h"
#include "../vmisc/vabstractvalapplication.h"
#include "../vmisc/vcommonsettings.h"

#include <QFont>
#include <QPainter>

namespace
{
// Sizes in millimetres, converted to the paper's pixels: a legend is read on paper, so it is sized in paper units and
// not in the unit of whatever the pattern happens to be drawn at.
constexpr qreal rowHeightMm = 7;
constexpr qreal sampleLengthMm = 26;
constexpr qreal gapMm = 2;
constexpr qreal fontSizeMm = 4;
constexpr qreal marginMm = 4;
} // namespace

//---------------------------------------------------------------------------------------------------------------------
VLayoutGradedLegend::VLayoutGradedLegend(QVector<Row> rows, QGraphicsItem *parent)
  : QGraphicsItem(parent),
    m_rows(std::move(rows))
{
    Build();
}

//---------------------------------------------------------------------------------------------------------------------
auto VLayoutGradedLegend::boundingRect() const -> QRectF
{
    return m_boundingRect;
}

//---------------------------------------------------------------------------------------------------------------------
void VLayoutGradedLegend::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);

    const qreal width = qMax(0.5, VAbstractValApplication::VApp()->Settings()->WidthHairLine());
    const qreal sample = ToPixel(sampleLengthMm, Unit::Mm);
    const qreal rowHeight = ToPixel(rowHeightMm, Unit::Mm);
    const qreal margin = ToPixel(marginMm, Unit::Mm);

    for (qsizetype i = 0; i < m_rows.size(); ++i)
    {
        const Row &row = m_rows.at(i);
        const qreal y = margin + rowHeight * static_cast<qreal>(i) + rowHeight / 2.;

        // Not cosmetic: the sample row is measured in layout units like the strokes it explains, so it thickens
        // with the sheet instead of staying a third of a device pixel.
        QPen pen(Qt::black);
        pen.setStyle(row.style);
        pen.setWidthF(width);
        painter->setPen(pen);
        painter->drawLine(QLineF(margin, y, margin + sample, y));

        QFont font = painter->font();
        font.setPixelSize(qMax(1, qRound(ToPixel(fontSizeMm, Unit::Mm))));
        painter->setFont(font);
        painter->setPen(QPen(Qt::black));
        painter->drawText(QPointF(margin + sample + ToPixel(gapMm, Unit::Mm), y + ToPixel(fontSizeMm, Unit::Mm) / 2.),
                          row.label);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VLayoutGradedLegend::Build()
{
    const qreal sample = ToPixel(sampleLengthMm, Unit::Mm);
    const qreal rowHeight = ToPixel(rowHeightMm, Unit::Mm);
    const qreal margin = ToPixel(marginMm, Unit::Mm);
    const qreal gap = ToPixel(gapMm, Unit::Mm);

    QFont font;
    font.setPixelSize(qMax(1, qRound(ToPixel(fontSizeMm, Unit::Mm))));
    const QFontMetricsF metrics(font);

    qreal width = sample + gap;
    for (const Row &row : std::as_const(m_rows))
    {
        width = qMax(width, sample + gap + metrics.horizontalAdvance(row.label));
    }

    m_boundingRect = QRectF(0, 0, width + 2 * margin, rowHeight * static_cast<qreal>(m_rows.size()) + 2 * margin);
}
