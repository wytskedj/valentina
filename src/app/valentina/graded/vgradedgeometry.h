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
#include <QPointF>
#include <QPolygonF>
#include <QString>
#include <QVector>
#include <QtGlobal>

class QJsonValue;
class QPainterPath;

/**
 * @brief The VGradedPieceGeometry struct holds one piece at one size: the seam line and the seam
 * allowance, both flattened to polylines so they survive a process boundary.
 */
struct VGradedPieceGeometry
{
    QVector<QPolygonF> seam{};
    QVector<QPolygonF> allowance{};
};

/**
 * @brief The VGradedSizeGeometry struct holds every piece of the pattern evaluated for one size,
 * plus the position of the anchor point at that size.
 */
struct VGradedSizeGeometry
{
    QString size{};
    QPointF anchor{};
    QHash<quint32, VGradedPieceGeometry> pieces{};
};

namespace VGradedGeometry
{
/** @brief EnvOutput the file the helper process writes its JSON to. Its presence starts helper mode. */
auto EnvOutput() -> QString;
/** @brief EnvSize the size chart column the helper process evaluates. */
auto EnvSize() -> QString;
/** @brief EnvAnchor the record id of the point the graded sizes are lined up on. */
auto EnvAnchor() -> QString;
/** @brief EnvValue reads one of the helper variables, or an empty string when it is unset. */
auto EnvValue(const QString &name) -> QString;

auto PathPolygons(const QPainterPath &path) -> QVector<QPolygonF>;

auto ToJson(const VGradedSizeGeometry &geometry) -> QJsonObject;
auto FromJson(const QJsonObject &json, VGradedSizeGeometry *geometry) -> bool;
auto ErrorFromJson(const QJsonObject &json) -> QString;
} // namespace VGradedGeometry

#endif // VGRADEDGEOMETRY_H
