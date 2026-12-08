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
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineF>
#include <QPainterPath>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QVector>

#include "../ifc/xml/vabstractpattern.h"
#include "../vformat/vsizechart.h"
#include "../vgeometry/vpointf.h"
#include "../vlayout/vlayoutpiece.h"
#include "../vlayout/vlayoutpoint.h"
#include "../vmisc/commandoptions.h"
#include "../vmisc/def.h"
#include "../vmisc/exception/vexception.h"
#include "../vmisc/vabstractvalapplication.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/floatItemData/vgrainlinedata.h"
#include "../vpatterndb/floatItemData/vpatternlabeldata.h"
#include "../vpatterndb/floatItemData/vpiecelabeldata.h"
#include "../vpatterndb/vpassmark.h"
#include "../vpatterndb/vpiece.h"

#include <exception>

namespace
{
const int helperTimeoutMs = 10 * 60 * 1000; // ten minutes per size

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief GrainlineShapePolygons turns the grainline's line and arrow ends into plain polygons.
 */
auto GrainlineShapePolygons(const GrainlineShape &shape) -> QVector<QPolygonF>
{
    QVector<QPolygonF> polygons;
    polygons.reserve(shape.size());
    for (const QVector<QPointF> &part : shape)
    {
        if (part.size() < 2)
        {
            continue;
        }

        QPolygonF polygon;
        polygon.reserve(part.size());
        for (const QPointF &point : part)
        {
            polygon.append(point);
        }
        polygons.append(polygon);
    }
    return polygons;
}

//---------------------------------------------------------------------------------------------------------------------
// One short number for a status label: a stack overflow is 0xC00000FD, not an essay of Qt warnings.
auto HelperExitDescription(const QProcess &process) -> QString
{
    if (process.exitStatus() == QProcess::CrashExit)
    {
        const quint32 code = static_cast<quint32>(process.exitCode());
        return QStringLiteral("0x%1").arg(code, 8, 16, QChar('0')).toUpper();
    }

    return QString::number(process.exitCode());
}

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

//---------------------------------------------------------------------------------------------------------------------
// The person has the pattern open, so it carries a lock, and a second process asking for that lock is refused.
// The helper therefore works on a copy under the same relative names: the pattern itself and everything the
// pattern links to by a relative path (size chart, measurement file). An absolute companion path is left alone,
// a pattern never locks it.
auto CopyToWorkDirectory(const QString &source, const QString &destination, QString *error) -> bool
{
    if (not QFile::exists(source))
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "'%1' does not exist any more.").arg(source);
        }
        return false;
    }

    const QFileInfo info(destination);
    if (not QDir().mkpath(info.absolutePath()))
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "The folder '%1' could not be created.")
                         .arg(info.absolutePath());
        }
        return false;
    }

    if (QFile::exists(destination) && not QFile::remove(destination))
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "'%1' could not be replaced.").arg(destination);
        }
        return false;
    }

    if (not QFile::copy(source, destination))
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "'%1' could not be copied to '%2'.")
                         .arg(source, destination);
        }
        return false;
    }

    return true;
}

//---------------------------------------------------------------------------------------------------------------------
auto PrepareWorkCopy(const QString &patternPath, const QStringList &companionFiles, const QString &tempRoot,
                     const QByteArray &patternXml, QString *error) -> QString
{
    // The copy sits one folder down, so a companion written as "../Basismaten/chart.vszc" lands inside the
    // temporary directory instead of next to it.
    const QString root = QDir::cleanPath(tempRoot);
    const QString workDir = QDir(root).filePath(QStringLiteral("pattern"));
    const QString fileName = QFileInfo(patternPath).fileName();
    const QString copyPath = QDir(workDir).filePath(fileName.isEmpty() ? QStringLiteral("pattern.val") : fileName);

    if (patternXml.isEmpty())
    {
        if (not CopyToWorkDirectory(patternPath, copyPath, error))
        {
            return {};
        }
    }
    else
    { // The document as it stands in memory, unsaved edits and all. The person's own file is never opened.
        QFile copy(copyPath);
        if (not QDir().mkpath(workDir) or not copy.open(QIODevice::WriteOnly) or copy.write(patternXml) != patternXml
                                                                                                             .size())
        {
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "'%1' could not be written.").arg(copyPath);
            }
            return {};
        }
    }

    for (const QString &companion : companionFiles)
    {
        if (companion.isEmpty() || not QDir::isRelativePath(companion))
        {
            continue;
        }

        const QString source = AbsoluteMPath(patternPath, companion);
        if (not QFile::exists(source))
        { // A pattern may link to a file that is gone; the console path reports that as it always did.
            continue;
        }

        const QString destination = QDir::cleanPath(QDir(workDir).filePath(companion));
        if (not destination.startsWith(root + QLatin1Char('/')))
        { // A link that climbs out of the pattern's folder is left alone; it is not the pattern that is locked.
            continue;
        }

        if (not CopyToWorkDirectory(source, destination, error))
        {
            return {};
        }
    }

    return copyPath;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizes::CheckSizes(const VSizeChart &chart, const QStringList &sizes, const QString &currentColumn,
                              const QString &chartName) -> QString
{
    // The pattern's own size is not one of the sizes to draw: it is the outline the others are laid against, and
    // the helper reads every column but the pattern's own from its own chart. A chart that lost the column the
    // pattern was drawn at - the maintainer renamed 32 to A - leaves nothing to lay anything against, and the
    // chosen sizes being in the chart says nothing about it.
    if (not currentColumn.isEmpty() and not chart.Sizes().contains(currentColumn))
    {
        QString message;
        if (chartName.isEmpty())
        {
            message =
                QCoreApplication::translate("VGradedSizes",
                                            "The size chart has no column '%1', the pattern's own size.")
                    .arg(currentColumn);
        }
        else
        {
            message =
                QCoreApplication::translate("VGradedSizes",
                                            "The size chart '%1' has no column '%2', the pattern's own size.")
                    .arg(chartName, currentColumn);
        }

        message += QLatin1Char('\n')
                   + QCoreApplication::translate("VGradedSizes", "The chart holds: %1.")
                         .arg(chart.Sizes().join(QStringLiteral(", ")));
        return message;
    }

    for (const QString &size : sizes)
    {
        // The chart is the only judge of its own rows; a pattern measurement it does not declare is left alone.
        const QStringList missing = chart.MissingRows(size);
        if (not missing.isEmpty())
        {
            return QCoreApplication::translate("VGradedSizes", "Size '%1' has no value for: %2.")
                .arg(size, missing.join(QStringLiteral(", ")));
        }
    }

    return {};
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizes::GeometryForCurrentSize(const VAbstractPattern *doc, const VContainer *data, const QString &size,
                                          const QHash<quint32, quint32> &anchors, QString *error) -> QJsonObject
{
    Q_UNUSED(doc)

    QJsonObject root;
    if (anchors.isEmpty())
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "No piece was picked to grade.");
        }
        return {};
    }

    VGradedSizeGeometry geometry;
    geometry.size = size;

    const QHash<quint32, VPiece> *pieces = data->DataPieces();
    for (auto it = pieces->constBegin(); it != pieces->constEnd(); ++it)
    {
        const quint32 pieceId = it.key();
        if (not anchors.contains(pieceId))
        { // Only the pieces the person ticked are graded, each on its own anchor.
            continue;
        }

        const quint32 anchorId = anchors.value(pieceId);
        const QSharedPointer<VPointF> anchorPoint = VAbstractPattern::GeometricPoint(data, anchorId);
        if (anchorPoint.isNull())
        {
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes",
                                                     "The anchor point %1 of piece '%2' is not a point of the pattern.")
                             .arg(anchorId)
                             .arg(it.value().GetName());
            }
            return {};
        }

        const VPiece &piece = it.value();

        VGradedPieceGeometry pieceGeometry;
        pieceGeometry.name = piece.GetName();
        pieceGeometry.anchorId = anchorId;
        pieceGeometry.anchor = anchorPoint->toQPointF();
        pieceGeometry.seam = VGradedGeometry::PathPolygons(piece.FullMainPathPath(data));

        if (piece.IsSeamAllowance() && not piece.IsSeamAllowanceBuiltIn())
        {
            pieceGeometry.allowance = VGradedGeometry::PathPolygons(piece.FullSeamAllowancePath(data));
        }

        const QVector<VPassmark> passmarks = piece.Passmarks(data);
        pieceGeometry.passmarks.reserve(passmarks.size());
        for (const VPassmark &passmark : passmarks)
        {
            if (passmark.IsNull())
            {
                continue;
            }

            const VPiecePassmarkData passmarkData = passmark.Data();
            VGradedPassmarkGeometry mark;
            mark.type = PassmarkLineTypeToString(passmarkData.passmarkLineType);
            mark.angle = PassmarkAngleTypeToString(passmarkData.passmarkAngleType);
            mark.node = static_cast<quint32>(passmarkData.id);
            mark.lines = passmark.FullPassmark(piece, data);
            pieceGeometry.passmarks.append(mark);
        }

        if (piece.GetFoldLineType() != FoldLineType::None)
        {
            pieceGeometry.foldline.type = FoldLineTypeToString(piece.GetFoldLineType());
            pieceGeometry.foldline.visible = piece.IsShowMirrorLine();
            pieceGeometry.foldline.line = piece.IsHideMainPath() ? piece.SeamAllowanceMirrorLine(data)
                                                                 : piece.SeamMirrorLine(data);
        }

        // The grainline's arrow ends sit on the piece's external contour, which the layout piece computes.
        // Its labels are switched off: they need a document and a settings font, and a helper writing
        // geometry has no use for them.
        if (piece.GetGrainlineGeometry().IsEnabled())
        {
            try
            {
                VPiece plainPiece = piece;
                plainPiece.GetPieceLabelData().SetEnabled(false);
                plainPiece.GetPatternLabelData().SetEnabled(false);

                const VLayoutPiece layoutPiece = VLayoutPiece::Create(plainPiece, it.key(), data);

                const VPieceGrainline grainline = layoutPiece.GetGrainline();
                pieceGeometry.grainline.enabled = layoutPiece.IsGrainlineEnabled();
                pieceGeometry.grainline.visible = layoutPiece.IsGrainlineVisible();
                pieceGeometry.grainline.arrowType = VGradedGeometry::GrainlineArrowName(grainline.GetArrowType());
                pieceGeometry.grainline.mainLine = grainline.GetMainLine();
                pieceGeometry.grainline.arrows = GrainlineShapePolygons(grainline.Shape());
            }
            catch (const VException &e)
            { // A mark that cannot be built must not cost the size its outline.
                qWarning("Graded sizes: piece '%s' keeps only its outline: %s", qUtf8Printable(piece.GetName()),
                         qUtf8Printable(e.ErrorMessage()));
            }
            catch (const std::exception &e)
            {
                qWarning("Graded sizes: piece '%s' keeps only its outline: %s", qUtf8Printable(piece.GetName()),
                         e.what());
            }
        }

        geometry.pieces.insert(pieceId, pieceGeometry);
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
auto VGradedSizes::Evaluate(const QString &patternPath, const QStringList &companionFiles, const QStringList &sizes,
                            const QHash<quint32, quint32> &anchors, QString *error,
                            const std::function<bool(const QString &size)> &progress,
                            const QByteArray &patternXml) -> QVector<VGradedSizeGeometry>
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

    if (anchors.isEmpty())
    {
        if (error != nullptr)
        {
            *error = QCoreApplication::translate("VGradedSizes", "No piece was picked to grade.");
        }
        return result;
    }

    QStringList anchorList;
    anchorList.reserve(anchors.size());
    for (auto it = anchors.constBegin(); it != anchors.constEnd(); ++it)
    {
        anchorList.append(QStringLiteral("%1:%2").arg(it.key()).arg(it.value()));
    }
    const QString anchorValue = anchorList.join(',');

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

        QString copyError;
        const QString workPattern = PrepareWorkCopy(patternPath, companionFiles, dir.path(), patternXml, &copyError);
        if (workPattern.isEmpty())
        {
            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "Size %1: %2").arg(size, copyError);
            }
            return {};
        }

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        // The helper only draws geometry; no window, no display, no focus stealing. It runs the same console
        // path as --export, which does not build a main window at all.
        environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));

        QProcess process;
        process.setProcessEnvironment(environment);
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.start(executable, QStringList{workPattern, QStringLiteral("--") + LONG_OPTION_GRADED_OUT,
                                              outputPath, QStringLiteral("--") + LONG_OPTION_GRADED_SIZE, size,
                                              QStringLiteral("--") + LONG_OPTION_GRADED_ANCHOR, anchorValue});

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
            // The raw log goes to the report, the label gets one line: Qt warnings must not fill a status bar.
            const QString log = QString::fromUtf8(process.readAll());
            qWarning("Graded sizes helper for size %s ended with %s. Output:\n%s",
                     qUtf8Printable(size),
                     qUtf8Printable(HelperExitDescription(process)),
                     qUtf8Printable(log));

            if (error != nullptr)
            {
                *error = QCoreApplication::translate("VGradedSizes", "Size %1: the helper process wrote no geometry "
                                                                   "(exit code %2).")
                             .arg(size)
                             .arg(HelperExitDescription(process));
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

//---------------------------------------------------------------------------------------------------------------------
namespace
{

auto GradedContourFor(const VGradedPieceGeometry &geometry, const QString &size, const QPointF &ownAnchor,
                      bool showAllowance, Qt::PenStyle penStyle) -> VLayoutGradedContour
{
    VLayoutGradedContour contour;
    contour.size = size;
    contour.penStyle = penStyle;

    // The lines stay exactly where this size's own measurements put them, and both anchor points travel with
    // them: the layout turns the pair into the move that pins the size to the piece (VLayoutGradedContour::
    // AnchorShift), so nothing here can be shifted twice or forgotten in one of the consumers.
    contour.ownAnchor = ownAnchor;
    contour.sizeAnchor = geometry.anchor;

    QVector<QPointF> seam;
    if (not geometry.seam.isEmpty())
    { // A piece normally has one seam line; a contour split into several subpaths is not something the layout
      // carries, and a helper writing one polygon per subpath is the case that shows it.
        seam = geometry.seam.constFirst();
    }

    contour.contour.reserve(seam.size());
    for (const QPointF &point : seam)
    {
        contour.contour.append(VLayoutPoint(point));
    }

    if (showAllowance && not geometry.allowance.isEmpty())
    {
        const QPolygonF &polygon = geometry.allowance.constFirst();
        contour.allowance.reserve(polygon.size());
        for (const QPointF &point : polygon)
        {
            contour.allowance.append(VLayoutPoint(point));
        }
    }

    contour.passmarks.reserve(geometry.passmarks.size());
    for (const VGradedPassmarkGeometry &passmark : geometry.passmarks)
    {
        VLayoutPassmark mark;
        mark.type = StringToPassmarkLineType(passmark.type);
        mark.lines = passmark.lines;
        mark.baseLine = mark.lines.isEmpty() ? QLineF() : mark.lines.constFirst();
        contour.passmarks.append(mark);
    }

    if (geometry.grainline.enabled && geometry.grainline.visible)
    {
        contour.grainline = geometry.grainline.mainLine;
    }

    // The fold line is drawn by the piece from its type and the contour, so only the type is needed here; it is
    // the same line for every size, drawn at that size's outline.
    if (not geometry.foldline.line.isNull())
    {
        contour.foldline = geometry.foldline.line;
    }

    return contour;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizes::ApplyGradedContours(QVector<VLayoutPiece> &pieces, const QVector<VGradedSizeGeometry> &geometry,
                                       const QHash<quint32, QPointF> &ownAnchors,
                                       const QHash<quint32, QStringList> &sizesByPiece,
                                       const QHash<quint32, bool> &allowanceByPiece, const QStringList &sizeOrder,
                                       const QString &currentSize)
{
    if (pieces.isEmpty() || geometry.isEmpty())
    {
        return;
    }

    for (VLayoutPiece &piece : pieces)
    {
        const quint32 pieceId = piece.GetId();
        if (not ownAnchors.contains(pieceId) || not sizesByPiece.contains(pieceId))
        { // A piece nobody graded stays exactly the detail it was.
            continue;
        }

        QVector<VLayoutGradedContour> contours;
        for (const VGradedSizeGeometry &size : geometry)
        {
            if (size.size == currentSize || not sizesByPiece.value(pieceId).contains(size.size))
            { // The pattern's own size is the detail itself, and each piece keeps its own list of columns.
                continue;
            }

            const auto it = size.pieces.constFind(pieceId);
            if (it == size.pieces.constEnd())
            { // A piece missing from a size cannot be drawn there.
                continue;
            }

            // Every size is lined up on the same point of the piece. The pair of anchors rides along with the
            // lines and the layout does the moving, so a size lands on the piece's own anchor there and nowhere
            // else.
            contours.append(GradedContourFor(it.value(), size.size, ownAnchors.value(pieceId),
                                             allowanceByPiece.value(pieceId, false),
                                             VGradedGeometry::VGradedSizePenStyle(sizeOrder.indexOf(size.size))));
        }

        if (contours.isEmpty())
        {
            continue;
        }

        piece.SetGradedContours(contours, currentSize);
    }
}
