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
#include <QPolygonF>
#include <QStringList>

#include "../vpatterndb/floatItemData/floatitemdef.h"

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

auto LineToJson(const QLineF &line) -> QJsonArray
{
    QJsonArray pair;
    pair.append(line.x1());
    pair.append(line.y1());
    pair.append(line.x2());
    pair.append(line.y2());
    return pair;
}

auto LineFromJson(const QJsonValue &value) -> QLineF
{
    const QJsonArray line = value.toArray();
    if (line.size() != 4)
    {
        return {};
    }

    return {line.at(0).toDouble(), line.at(1).toDouble(), line.at(2).toDouble(), line.at(3).toDouble()};
}

auto LinesToJson(const QVector<QLineF> &lines) -> QJsonArray
{
    QJsonArray array;
    for (const QLineF &line : lines)
    {
        array.append(LineToJson(line));
    }
    return array;
}

auto LinesFromJson(const QJsonValue &value) -> QVector<QLineF>
{
    QVector<QLineF> lines;
    const QJsonArray array = value.toArray();
    lines.reserve(array.size());
    for (const QJsonValue &line : array)
    {
        lines.append(LineFromJson(line));
    }
    return lines;
}

auto PassmarkToJson(const VGradedPassmarkGeometry &passmark) -> QJsonObject
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), passmark.type);
    object.insert(QStringLiteral("angle"), passmark.angle);
    object.insert(QStringLiteral("node"), static_cast<qint64>(passmark.node));
    object.insert(QStringLiteral("lines"), LinesToJson(passmark.lines));
    return object;
}

auto PassmarkFromJson(const QJsonObject &object) -> VGradedPassmarkGeometry
{
    VGradedPassmarkGeometry passmark;
    passmark.type = object.value(QStringLiteral("type")).toString();
    passmark.angle = object.value(QStringLiteral("angle")).toString();
    passmark.node = static_cast<quint32>(object.value(QStringLiteral("node")).toDouble());
    passmark.lines = LinesFromJson(object.value(QStringLiteral("lines")));
    return passmark;
}

} // namespace

auto VGradedGeometry::VGradedSizePenStyle(qsizetype index) -> Qt::PenStyle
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
/** @brief GrainlineArrowName names a grainline arrow style so the JSON stays readable without the enum. */
auto VGradedGeometry::GrainlineArrowName(GrainlineArrowDirection arrow) -> QString
{
    switch (arrow)
    {
        case GrainlineArrowDirection::twoWaysUpDown:
            return QStringLiteral("twoWaysUpDown");
        case GrainlineArrowDirection::oneWayUp:
            return QStringLiteral("oneWayUp");
        case GrainlineArrowDirection::oneWayDown:
            return QStringLiteral("oneWayDown");
        case GrainlineArrowDirection::fourWays:
            return QStringLiteral("fourWays");
        case GrainlineArrowDirection::twoWaysUpLeft:
            return QStringLiteral("twoWaysUpLeft");
        case GrainlineArrowDirection::twoWaysUpRight:
            return QStringLiteral("twoWaysUpRight");
        case GrainlineArrowDirection::twoWaysDownLeft:
            return QStringLiteral("twoWaysDownLeft");
        case GrainlineArrowDirection::twoWaysDownRight:
            return QStringLiteral("twoWaysDownRight");
        case GrainlineArrowDirection::threeWaysUpDownLeft:
            return QStringLiteral("threeWaysUpDownLeft");
        case GrainlineArrowDirection::threeWaysUpDownRight:
            return QStringLiteral("threeWaysUpDownRight");
        case GrainlineArrowDirection::threeWaysUpLeftRight:
            return QStringLiteral("threeWaysUpLeftRight");
        case GrainlineArrowDirection::threeWaysDownLeftRight:
            return QStringLiteral("threeWaysDownLeftRight");
        default:
            break;
    }

    return QStringLiteral("unknown");
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::GrainlineArrowFromName(const QString &name) -> GrainlineArrowDirection
{
    static const QHash<QString, GrainlineArrowDirection> arrows{
        {QStringLiteral("twoWaysUpDown"), GrainlineArrowDirection::twoWaysUpDown},
        {QStringLiteral("oneWayUp"), GrainlineArrowDirection::oneWayUp},
        {QStringLiteral("oneWayDown"), GrainlineArrowDirection::oneWayDown},
        {QStringLiteral("fourWays"), GrainlineArrowDirection::fourWays},
        {QStringLiteral("twoWaysUpLeft"), GrainlineArrowDirection::twoWaysUpLeft},
        {QStringLiteral("twoWaysUpRight"), GrainlineArrowDirection::twoWaysUpRight},
        {QStringLiteral("twoWaysDownLeft"), GrainlineArrowDirection::twoWaysDownLeft},
        {QStringLiteral("twoWaysDownRight"), GrainlineArrowDirection::twoWaysDownRight},
        {QStringLiteral("threeWaysUpDownLeft"), GrainlineArrowDirection::threeWaysUpDownLeft},
        {QStringLiteral("threeWaysUpDownRight"), GrainlineArrowDirection::threeWaysUpDownRight},
        {QStringLiteral("threeWaysUpLeftRight"), GrainlineArrowDirection::threeWaysUpLeftRight},
        {QStringLiteral("threeWaysDownLeftRight"), GrainlineArrowDirection::threeWaysDownLeftRight}};

    return arrows.value(name, GrainlineArrowDirection::twoWaysUpDown);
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
    root.insert(QStringLiteral("version"), gradedGeometryVersion);
    root.insert(QStringLiteral("size"), geometry.size);

    QJsonArray pieces;
    for (auto it = geometry.pieces.constBegin(); it != geometry.pieces.constEnd(); ++it)
    {
        const VGradedPieceGeometry &pieceGeometry = it.value();

        QJsonObject piece;
        piece.insert(QStringLiteral("id"), static_cast<qint64>(it.key()));
        piece.insert(QStringLiteral("name"), pieceGeometry.name);
        piece.insert(QStringLiteral("anchorId"), static_cast<qint64>(pieceGeometry.anchorId));
        QJsonArray anchor;
        anchor.append(pieceGeometry.anchor.x());
        anchor.append(pieceGeometry.anchor.y());
        piece.insert(QStringLiteral("anchor"), anchor);
        piece.insert(QStringLiteral("seam"), PolygonsToJson(pieceGeometry.seam));
        piece.insert(QStringLiteral("allowance"), PolygonsToJson(pieceGeometry.allowance));

        QJsonArray passmarks;
        for (const VGradedPassmarkGeometry &passmark : pieceGeometry.passmarks)
        {
            passmarks.append(PassmarkToJson(passmark));
        }
        piece.insert(QStringLiteral("passmarks"), passmarks);

        QJsonObject grainline;
        grainline.insert(QStringLiteral("enabled"), pieceGeometry.grainline.enabled);
        grainline.insert(QStringLiteral("visible"), pieceGeometry.grainline.visible);
        grainline.insert(QStringLiteral("arrowType"), pieceGeometry.grainline.arrowType);
        grainline.insert(QStringLiteral("mainLine"), LineToJson(pieceGeometry.grainline.mainLine));
        grainline.insert(QStringLiteral("arrows"), PolygonsToJson(pieceGeometry.grainline.arrows));
        piece.insert(QStringLiteral("grainline"), grainline);

        QJsonObject foldline;
        foldline.insert(QStringLiteral("type"), pieceGeometry.foldline.type);
        foldline.insert(QStringLiteral("visible"), pieceGeometry.foldline.visible);
        foldline.insert(QStringLiteral("line"), LineToJson(pieceGeometry.foldline.line));
        piece.insert(QStringLiteral("foldline"), foldline);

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

    geometry->pieces.clear();
    const QJsonArray pieces = json.value(QStringLiteral("pieces")).toArray();
    for (const QJsonValue &value : pieces)
    {
        const QJsonObject piece = value.toObject();
        const quint32 id = static_cast<quint32>(piece.value(QStringLiteral("id")).toDouble());

        VGradedPieceGeometry pieceGeometry;
        pieceGeometry.name = piece.value(QStringLiteral("name")).toString();
        pieceGeometry.anchorId = static_cast<quint32>(piece.value(QStringLiteral("anchorId")).toDouble());
        const QJsonArray anchor = piece.value(QStringLiteral("anchor")).toArray();
        if (anchor.size() == 2)
        {
            pieceGeometry.anchor = QPointF(anchor.at(0).toDouble(), anchor.at(1).toDouble());
        }
        pieceGeometry.seam = PolygonsFromJson(piece.value(QStringLiteral("seam")));
        pieceGeometry.allowance = PolygonsFromJson(piece.value(QStringLiteral("allowance")));

        const QJsonArray passmarks = piece.value(QStringLiteral("passmarks")).toArray();
        pieceGeometry.passmarks.reserve(passmarks.size());
        for (const QJsonValue &passmark : passmarks)
        {
            pieceGeometry.passmarks.append(PassmarkFromJson(passmark.toObject()));
        }

        const QJsonObject grainline = piece.value(QStringLiteral("grainline")).toObject();
        pieceGeometry.grainline.enabled = grainline.value(QStringLiteral("enabled")).toBool();
        pieceGeometry.grainline.visible = grainline.value(QStringLiteral("visible")).toBool();
        pieceGeometry.grainline.arrowType = grainline.value(QStringLiteral("arrowType")).toString();
        pieceGeometry.grainline.mainLine = LineFromJson(grainline.value(QStringLiteral("mainLine")));
        pieceGeometry.grainline.arrows = PolygonsFromJson(grainline.value(QStringLiteral("arrows")));

        const QJsonObject foldline = piece.value(QStringLiteral("foldline")).toObject();
        pieceGeometry.foldline.type = foldline.value(QStringLiteral("type")).toString();
        pieceGeometry.foldline.visible = foldline.value(QStringLiteral("visible")).toBool();
        pieceGeometry.foldline.line = LineFromJson(foldline.value(QStringLiteral("line")));

        geometry->pieces.insert(id, pieceGeometry);
    }

    return not geometry->pieces.isEmpty();
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedGeometry::ErrorFromJson(const QJsonObject &json) -> QString
{
    return json.value(QStringLiteral("error")).toString();
}
