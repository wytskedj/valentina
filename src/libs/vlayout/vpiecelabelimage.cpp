/************************************************************************
 **
 **  @file   vpiecelabelimage.cpp
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   7 12, 2026
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2026 Valentina project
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

#include "vpiecelabelimage.h"

#include <QFileInfo>
#include <QImageReader>
#include <QPainter>
#include <QSvgRenderer>

#include "../vmisc/def.h"

//---------------------------------------------------------------------------------------------------------------------
VPieceLabelImage::VPieceLabelImage(const QByteArray &data, const QString &fileName)
  : m_data(data),
    m_svg(IsSvg(fileName, data))
{
    if (m_svg)
    {
        QSvgRenderer renderer(m_data);
        if (renderer.isValid())
        {
            m_naturalSize = renderer.defaultSize();
        }
        else
        {
            m_data.clear();
        }
    }
    else
    {
        m_image = QImage::fromData(m_data);
        if (m_image.isNull())
        {
            m_data.clear();
        }
        else
        {
            m_naturalSize = m_image.size();
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto VPieceLabelImage::IsSvg(const QString &fileName, const QByteArray &data) -> bool
{
    if (QFileInfo(fileName).suffix().compare(QStringLiteral("svg"), Qt::CaseInsensitive) == 0)
    {
        return true;
    }

    // A picture saved from a dialog may come without its name, and an SVG says so in its first bytes.
    return data.startsWith("<?xml") || data.startsWith("<svg");
}

//---------------------------------------------------------------------------------------------------------------------
auto VPieceLabelImage::IsValid() const -> bool
{
    if (m_svg)
    {
        return not m_data.isEmpty() && m_naturalSize.isValid() && m_naturalSize.width() > 0
               && m_naturalSize.height() > 0;
    }

    return not m_image.isNull();
}

//---------------------------------------------------------------------------------------------------------------------
auto VPieceLabelImage::IsSvg() const -> bool
{
    return m_svg;
}

//---------------------------------------------------------------------------------------------------------------------
auto VPieceLabelImage::AspectRatio() const -> qreal
{
    if (not IsValid() || m_naturalSize.width() <= 0)
    {
        return 0;
    }

    return m_naturalSize.height() / m_naturalSize.width();
}

//---------------------------------------------------------------------------------------------------------------------
auto VPieceLabelImage::HeightForWidth(qreal width) const -> qreal
{
    return width * AspectRatio();
}

//---------------------------------------------------------------------------------------------------------------------
void VPieceLabelImage::Paint(QPainter *painter, const QRectF &rect) const
{
    if (not IsValid() || painter == nullptr || rect.isEmpty())
    {
        return;
    }

    if (m_svg)
    {
        QSvgRenderer renderer(m_data);
        if (renderer.isValid())
        {
            renderer.render(painter, rect);
        }
        return;
    }

    painter->drawImage(rect, m_image);
}

//---------------------------------------------------------------------------------------------------------------------
auto PieceLabelLogoRect(const VPieceLabelImage &image, const QRectF &labelRect, const QRectF &pieceRect) -> QRectF
{
    if (not image.IsValid() || labelRect.isEmpty())
    {
        return {};
    }

    const qreal logoWidth = ToPixel(VPieceLabelImage::labelLogoWidth, Unit::Mm);
    if (labelRect.width() < logoWidth)
    {
        return {};
    }

    const qreal logoHeight = image.HeightForWidth(logoWidth);
    if (logoHeight <= 0)
    {
        return {};
    }

    const qreal gap = ToPixel(VPieceLabelImage::labelLogoGap, Unit::Mm);
    const QRectF logoRect(labelRect.center().x() - logoWidth / 2, labelRect.top() - gap - logoHeight, logoWidth,
                          logoHeight);

    // The label box may stand anywhere in the piece; the logo may not leave it.
    if (not pieceRect.isNull() && not pieceRect.contains(logoRect))
    {
        return {};
    }

    return logoRect;
}

//---------------------------------------------------------------------------------------------------------------------
VGraphicsLabelLogoItem::VGraphicsLabelLogoItem(const VPieceLabelImage &image, const QRectF &rect,
                                               QGraphicsItem *parent)
  : QGraphicsItem(parent),
    m_image(image),
    m_rect(rect)
{
}

//---------------------------------------------------------------------------------------------------------------------
auto VGraphicsLabelLogoItem::boundingRect() const -> QRectF
{
    return m_rect;
}

//---------------------------------------------------------------------------------------------------------------------
void VGraphicsLabelLogoItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (painter == nullptr)
    {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    m_image.Paint(painter, m_rect);
    painter->restore();
}
