/************************************************************************
 **
 **  @file   vgradedgeometry.cpp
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

#include "vgradedgeometry.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QPainterPath>
#include <QProcessEnvironment>
#include <QPolygonF>
#include <QStringList>

namespace
{
auto PolygonToJson(const QPolygonF &polygon) -> QJsonArray
{
    QJsonArray points;
    for (const QPointF &point : polygon)
    {
        QJsonArray pair;
        pair.append(point.x());
        pair.append(point.y());
        points.append(pair);
    }
    return points;
}

auto PolygonsToJson(const QVector<QPolygonF> &polygons) -> QJsonArray
{
    QJsonArray subpaths;
    for (const QPolygonF &polygon : polygons)
    {
        subpaths.append(PolygonToJson(polygon));
    }
    return subpaths;
}

auto PolygonFromJson(const QJsonValue &value) -> QPolygonF
{
    QPolygonF polygon;
    const QJsonArray points = value.toArray();
    polygon.reserve(points.size());
    for (const QJsonValue &point : points)
    {
        const QJsonArray pair = point.toArray();
        if (pair.size() != 2)
        {
            continue;
        }
        polygon.append(QPointF(pair.at(0).toDouble(), pair.at(1).toDouble()));
    }
    return polygon;
}

auto PolygonsFromJson(const QJsonValue &value) -> QVector<QPolygonF>
{
    QVector<QPolygonF> polygons;
    const QJsonArray subpaths = value.toArray();
    polygons.reserve(subpaths.size());
    for (const QJsonValue &subpath : subpaths)
    {
        polygons.append(PolygonFromJson(subpath));
    }
    return polygons;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::EnvOutput() -> QString
{
    return QStringLiteral("VALENTINA_GRADED_OUT");
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::EnvSize() -> QString
{
    return QStringLiteral("VALENTINA_GRADED_SIZE");
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::EnvAnchor() -> QString
{
    return QStringLiteral("VALENTINA_GRADED_ANCHOR");
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::EnvValue(const QString &name) -> QString
{
    return QProcessEnvironment::systemEnvironment().value(name);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::PathPolygons(const QPainterPath &path) -> QVector<QPolygonF>
{
    const QList<QPolygonF> subpaths = path.toSubpathPolygons();
    QVector<QPolygonF> polygons;
    polygons.reserve(subpaths.size());
    for (const QPolygonF &polygon : subpaths)
    {
        if (polygon.size() < 2)
        {
            continue;
        }

        QPolygonF closed = polygon;
        if (closed.constFirst() != closed.constLast())
        {
            closed.append(closed.constFirst());
        }
        polygons.append(closed);
    }
    return polygons;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::ToJson(const VGradedSizeGeometry &geometry) -> QJsonObject
{
    QJsonObject root;
    root.insert(QStringLiteral("size"), geometry.size);

    QJsonArray anchor;
    anchor.append(geometry.anchor.x());
    anchor.append(geometry.anchor.y());
    root.insert(QStringLiteral("anchor"), anchor);

    QJsonArray pieces;
    for (auto it = geometry.pieces.constBegin(); it != geometry.pieces.constEnd(); ++it)
    {
        QJsonObject piece;
        piece.insert(QStringLiteral("id"), static_cast<qint64>(it.key()));
        piece.insert(QStringLiteral("seam"), PolygonsToJson(it.value().seam));
        piece.insert(QStringLiteral("allowance"), PolygonsToJson(it.value().allowance));
        pieces.append(piece);
    }
    root.insert(QStringLiteral("pieces"), pieces);

    return root;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::FromJson(const QJsonObject &json, VGradedSizeGeometry *geometry) -> bool
{
    if (geometry == nullptr)
    {
        return false;
    }

    geometry->size = json.value(QStringLiteral("size")).toString();

    const QJsonArray anchor = json.value(QStringLiteral("anchor")).toArray();
    if (anchor.size() != 2)
    {
        return false;
    }
    geometry->anchor = QPointF(anchor.at(0).toDouble(), anchor.at(1).toDouble());

    geometry->pieces.clear();
    const QJsonArray pieces = json.value(QStringLiteral("pieces")).toArray();
    for (const QJsonValue &value : pieces)
    {
        const QJsonObject piece = value.toObject();
        const quint32 id = static_cast<quint32>(piece.value(QStringLiteral("id")).toDouble());

        VGradedPieceGeometry pieceGeometry;
        pieceGeometry.seam = PolygonsFromJson(piece.value(QStringLiteral("seam")));
        pieceGeometry.allowance = PolygonsFromJson(piece.value(QStringLiteral("allowance")));
        geometry->pieces.insert(id, pieceGeometry);
    }

    return not geometry->pieces.isEmpty();
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::ErrorFromJson(const QJsonObject &json) -> QString
{
    return json.value(QStringLiteral("error")).toString();
}
