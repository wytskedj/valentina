/************************************************************************
 **
 **  @file   vgradedgeometry.h
 **  @author Valentina project
 **  @date   15 6, 2025
 **
 **  @brief  Plain geometry of one graded size, as it travels between the process that evaluates a
 **          pattern and the window that stacks the sizes on screen.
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

#ifndef VGRADEDGEOMETRY_H
#define VGRADEDGEOMETRY_H

#include <QHash>
#include <QJsonObject>
#include <QLineF>
#include <QPointF>
#include <QPolygonF>
#include <QString>
#include <QVector>
#include <QtCore/qnamespace.h>
#include <QtGlobal>

#include "../vpatterndb/floatItemData/floatitemdef.h"

class QJsonValue;
class QPainterPath;

/**
 * @brief The VGradedPassmarkGeometry struct holds one passmark as the detail view draws it: the lines of
 * the mark, its type and the angle it leaves the piece at.
 */
struct VGradedPassmarkGeometry
{
    QString type{};
    QString angle{};
    quint32 node{0};
    QVector<QLineF> lines{};
};

/**
 * @brief The VGradedGrainlineGeometry struct holds the grainline of a piece: the main line, the arrow
 * style and the arrow ends as polygons.
 */
struct VGradedGrainlineGeometry
{
    bool enabled{false};
    bool visible{false};
    QString arrowType{};
    QLineF mainLine{};
    QVector<QPolygonF> arrows{};
};

/**
 * @brief The VGradedFoldLineGeometry struct holds the fold line of a piece: the line the piece is folded
 * on, the mark's style and whether the detail view shows it.
 */
struct VGradedFoldLineGeometry
{
    QString type{};
    bool visible{false};
    QLineF line{};
};

/**
 * @brief The VGradedPieceGeometry struct holds one piece at one size: the seam line and the seam
 * allowance, both flattened to polylines so they survive a process boundary, and the marks the detail
 * view draws on top of them.
 */
struct VGradedPieceGeometry
{
    QString name{};
    quint32 anchorId{0};
    QPointF anchor{};
    QVector<QPolygonF> seam{};
    QVector<QPolygonF> allowance{};
    QVector<VGradedPassmarkGeometry> passmarks{};
    VGradedGrainlineGeometry grainline{};
    VGradedFoldLineGeometry foldline{};
};

/** @brief gradedGeometryVersion the version of the JSON the helper writes and the window reads. */
constexpr int gradedGeometryVersion = 3;

/**
 * @brief The VGradedSizeGeometry struct holds every graded piece of the pattern evaluated for one size.
 *
 * Each piece carries the position of its own anchor point at this size, because every piece is lined up
 * on a point of its own.
 */
struct VGradedSizeGeometry
{
    QString size{};
    QHash<quint32, VGradedPieceGeometry> pieces{};
};

namespace VGradedGeometry
{
/**
 * @brief VGradedSizePenStyle names the stroke style one size cycles through. The detail view and the sheet both
get their style from here, so the drawing, its legend and the printed sheet cannot drift apart.
 */
auto VGradedSizePenStyle(qsizetype index) -> Qt::PenStyle;


auto PathPolygons(const QPainterPath &path) -> QVector<QPolygonF>;

/** @brief GrainlineArrowName names a grainline arrow style the way the JSON spells it. */
auto GrainlineArrowName(GrainlineArrowDirection arrow) -> QString;

/** @brief GrainlineArrowFromName reads the arrow style back out of the name the JSON carries. */
auto GrainlineArrowFromName(const QString &name) -> GrainlineArrowDirection;

auto ToJson(const VGradedSizeGeometry &geometry) -> QJsonObject;
auto FromJson(const QJsonObject &json, VGradedSizeGeometry *geometry) -> bool;
auto ErrorFromJson(const QJsonObject &json) -> QString;
} // namespace VGradedGeometry

#endif // VGRADEDGEOMETRY_H
