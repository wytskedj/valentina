/************************************************************************
 **
 **  @file   vpiecelabelimage.h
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

#ifndef VPIECELABELIMAGE_H
#define VPIECELABELIMAGE_H

#include <QByteArray>
#include <QGraphicsItem>
#include <QImage>
#include <QSizeF>
#include <QString>
#include <QtGlobal>

#include "../vmisc/def.h"

class QPainter;
class QSvgRenderer;

/**
 * @brief The VPieceLabelImage class holds the image a piece label was given, kept as the bytes the file had, so a
 * pattern travels without the picture next to it. An SVG is rendered from those bytes, so it stays a vector drawing in
 * SVG and PDF output; anything else is decoded once into a QImage.
 */
class VPieceLabelImage
{
public:
    /** @brief labelLogoWidth the width a piece label logo is drawn at, in millimetres of pattern units. */
    static constexpr qreal labelLogoWidth = 18.;

    /** @brief labelLogoGap the distance between the logo and the first text line, in millimetres. */
    static constexpr qreal labelLogoGap = 2.;

    VPieceLabelImage() = default;
    VPieceLabelImage(const QByteArray &data, const QString &fileName);

    /** @brief IsSvg tells whether the bytes are an SVG document rather than a raster image. */
    static auto IsSvg(const QString &fileName, const QByteArray &data) -> bool;

    auto IsValid() const -> bool;
    auto IsSvg() const -> bool;

    /** @brief AspectRatio the height divided by the width of the picture, 0 when it is not a picture. */
    auto AspectRatio() const -> qreal;

    /** @brief HeightForWidth the height the picture takes when it is drawn labelLogoWidth wide. */
    auto HeightForWidth(qreal width) const -> qreal;

    /** @brief Paint draws the picture into @p rect, which already has the picture's aspect ratio. */
    void Paint(QPainter *painter, const QRectF &rect) const;

private:
    QByteArray m_data{};
    bool m_svg{false};
    QImage m_image{};
    QSizeF m_naturalSize{};
};

/**
 * @brief PieceLabelLogoRect the rectangle the logo takes when it hangs above the first line of @p labelRect, centred
 * on it and labelLogoWidth wide. It returns a null rectangle when the logo does not fit: a label box narrower than the
 * logo, no room above the box, or a picture that would leave @p pieceRect. The logo is never scaled down to fit and
 * nothing is drawn in its place.
 */
auto PieceLabelLogoRect(const VPieceLabelImage &image, const QRectF &labelRect, const QRectF &pieceRect) -> QRectF;

/**
 * @brief The VGraphicsLabelLogoItem class draws a piece label logo as a child item, so a layout and Puzzle carry it in
 * the same coordinates as the label lines next to it, and the SVG and PDF writers keep it a vector drawing.
 */
class VGraphicsLabelLogoItem : public QGraphicsItem
{
public:
    explicit VGraphicsLabelLogoItem(const VPieceLabelImage &image, const QRectF &rect, QGraphicsItem *parent = nullptr);

    auto boundingRect() const -> QRectF override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    Q_DISABLE_COPY_MOVE(VGraphicsLabelLogoItem) // NOLINT

    VPieceLabelImage m_image;
    QRectF m_rect{};
};

#endif // VPIECELABELIMAGE_H
