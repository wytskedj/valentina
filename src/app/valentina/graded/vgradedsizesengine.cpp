/************************************************************************
 **
 **  @file   vgradedsizesengine.cpp
 **  @author Valentina project
 **  @date   15 6, 2025
 **
 **  @brief  Evaluates a pattern once per graded size, in a helper process, and hands the geometry
 **          back to the window that stacks it.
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

#include "vgradedsizesengine.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainterPath>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QVector>

#include "../ifc/xml/vabstractpattern.h"
#include "../vformat/vsizechart.h"
#include "../vgeometry/vpointf.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiece.h"

namespace
{
const int helperTimeoutMs = 10 * 60 * 1000; // ten minutes per size

auto ReadJsonFile(const QString &path, QJsonObject *json, QString *error) -> bool
{
    QFile file(path);
    if (not file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "The geometry file '%1' could not be read.")
                         .arg(path);
        }
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || not document.isObject())
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "The geometry file '%1' is not valid JSON: %2")
                         .arg(path, parseError.errorString());
        }
        return false;
    }

    *json = document.object();
    return true;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizes::MissingValues(const VSizeChart &chart, const QStringList &rows, const QString &size) -> QStringList
{
    QStringList missing;
    for (const QString &row : rows)
    {
        if (not chart.Formula(row).simplified().isEmpty())
        { // A row computed from the other rows needs no value of its own.
            continue;
        }

        if (not chart.HasValue(row, size))
        {
            missing.append(row);
        }
    }
    return missing;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizes::GeometryForCurrentSize(const VAbstractPattern *doc, const VContainer *data, const QString &size,
                                          quint32 anchorId, QString *error) -> QJsonObject
{
    Q_UNUSED(doc)

    QJsonObject root;
    const QSharedPointer<VPointF> anchor = VAbstractPattern::GeometricPoint(data, anchorId);
    if (anchor.isNull())
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "The anchor point %1 is not a point of the pattern.")
                         .arg(anchorId);
        }
        return {};
    }

    VGradedSizeGeometry geometry;
    geometry.size = size;
    geometry.anchor = anchor->toQPointF();

    const QHash<quint32, VPiece> *pieces = data->DataPieces();
    for (auto it = pieces->constBegin(); it != pieces->constEnd(); ++it)
    {
        const VPiece &piece = it.value();

        VGradedPieceGeometry pieceGeometry;
        pieceGeometry.seam = VGradedGeometry::PathPolygons(piece.FullMainPathPath(data));

        if (piece.IsSeamAllowance() && not piece.IsSeamAllowanceBuiltIn())
        {
            pieceGeometry.allowance = VGradedGeometry::PathPolygons(piece.FullSeamAllowancePath(data));
        }

        geometry.pieces.insert(it.key(), pieceGeometry);
    }

    if (geometry.pieces.isEmpty())
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "The pattern has no pieces to draw.");
        }
        return {};
    }

    return VGradedGeometry::ToJson(geometry);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizes::Evaluate(const QString &patternPath, const QStringList &sizes, quint32 anchorId, QString *error,
                            const std::function<bool(const QString &size)> &progress)
    -> QVector<VGradedSizeGeometry>
{
    QVector<VGradedSizeGeometry> result;
    if (sizes.isEmpty())
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "No size was chosen.");
        }
        return result;
    }

    const QString executable = QCoreApplication::applicationFilePath();

    for (const QString &size : sizes)
    {
        QTemporaryDir dir;
        if (not dir.isValid())
        {
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "No temporary directory is available.");
            }
            return {};
        }

        const QString outputPath = dir.filePath(QStringLiteral("graded-size.json"));

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(VGradedGeometry::EnvOutput(), outputPath);
        environment.insert(VGradedGeometry::EnvSize(), size);
        environment.insert(VGradedGeometry::EnvAnchor(), QString::number(anchorId));
        // The helper only draws geometry; no window, no display, no focus stealing.
        environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));

        QProcess process;
        process.setProcessEnvironment(environment);
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.start(executable, QStringList{patternPath});

        if (not process.waitForStarted(helperTimeoutMs))
        {
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "Size %1: the helper process did not start.")
                             .arg(size);
            }
            return {};
        }

        if (not process.waitForFinished(helperTimeoutMs))
        {
            process.kill();
            process.waitForFinished();
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "Size %1: the helper process did not finish.")
                             .arg(size);
            }
            return {};
        }

        if (not QFileInfo::exists(outputPath))
        {
            if (error != nullptr)
            {
                const QString log = QString::fromUtf8(process.readAll()).simplified();
                *error = QCoreApplication::translate("VGradedSizes",
                                                     "Size %1: the helper process wrote no geometry.\n%2")
                             .arg(size, log.right(800));
            }
            return {};
        }

        QJsonObject json;
        QString readError;
        if (not ReadJsonFile(outputPath, &json, &readError))
        {
            if (error != nullptr)
            {
                *error = readError;
            }
            return {};
        }

        if (const QString helperError = VGradedGeometry::ErrorFromJson(json); not helperError.isEmpty())
        {
            if (error != nullptr)
            {
                *error = helperError;
            }
            return {};
        }

        VGradedSizeGeometry geometry;
        if (not VGradedGeometry::FromJson(json, &geometry))
        {
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "Size %1: the geometry is empty.").arg(size);
            }
            return {};
        }

        result.append(geometry);

        if (progress && not progress(size))
        {
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "Cancelled.");
            }
            return {};
        }
    }

    return result;
}
