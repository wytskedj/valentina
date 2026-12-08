/************************************************************************
 **
 **  @file   vgradedsizesengine.h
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

#ifndef VGRADEDSIZESENGINE_H
#define VGRADEDSIZESENGINE_H

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

#include "vgradedgeometry.h"

#include "../vlayout/vlayoutpiece.h"

class VAbstractPattern;
class VPiece;
class VContainer;
class VSizeChart;

namespace VGradedSizes
{
/**
 * @brief CheckSizes refuses a size the chart cannot fill, and says nothing about the rest. Only the rows the
 * chart declares are judged: a measurement it never heard of keeps whatever the pattern holds for it, so it is
 * not an error. The text is one line, ready for the status bar; empty means every chosen size can be drawn. This
 * is the one place the rule lives, used by the piece dialog and by the layout.
 *
 * @p currentColumn is the size chart column the pattern itself is drawn at. It is judged first, because it is the
 * outline every other size is lined up on: a chart that holds A to G while the pattern still says `32` cannot
 * grade at all, and the chosen sizes being present in the chart would not have caught it. An empty
 * @p currentColumn means the pattern carries no column and is not judged. @p chartName, when given, is the file
 * name the message names. The first line is meant for the status bar; a second line lists the chart's columns.
 */
auto CheckSizes(const VSizeChart &chart, const QStringList &sizes, const QString &currentColumn,
                const QString &chartName = QString()) -> QString;

/**
 * @brief GeometryForCurrentSize reads the seeded geometry out of a parsed pattern. Only a process
 * that just parsed this pattern may call it: it works on the container the parse produced.
 *
 * @p anchors maps a piece id to the point of that piece its sizes are lined up on. A piece without
 * an entry is left out, and every graded piece carries the position of its own anchor at @p size.
 */
auto GeometryForCurrentSize(const VAbstractPattern *doc, const VContainer *data, const QString &size,
                            const QHash<quint32, quint32> &anchors, QString *error) -> QJsonObject;

/**
 * @brief Evaluate runs the helper process once per size. Each run parses the pattern in its own
 * process, so the open document is never written to and its container is never touched. The
 * progress callback runs after each finished size and returns false to stop.
 *
 * The helper must never ask for the lock of a pattern the person has open, so each run works on a
 * copy: the pattern itself, plus every companion file in `companionFiles` (paths as the pattern
 * stores them, relative to the pattern), copied into the run's temporary directory under the same
 * relative names. An absolute companion path is left where it is; only the pattern is locked.
 *
 * @p patternXml, when given, is the document as it stands in memory and is written as the work copy
 * instead of @p patternPath, so a pattern with unsaved changes is graded as the person sees it. The
 * companions still come from the folder of @p patternPath, which is where the person's files are.
 */
auto Evaluate(const QString &patternPath, const QStringList &companionFiles, const QStringList &sizes,
              const QHash<quint32, quint32> &anchors, QString *error,
              const std::function<bool(const QString &size)> &progress = {},
              const QByteArray &patternXml = QByteArray()) -> QVector<VGradedSizeGeometry>;

/**
 * @brief ApplyGradedContours hangs every other chosen size of a piece onto that piece's own layout detail, so one
 * pattern piece stays one detail on the sheet however many sizes it carries, told apart by stroke style. The
 * paths are already computed, so this reads no formula and no container: it may run on the GUI thread before the
 * layout starts, which is the only place those numbers may come from.
 *
 * @p pieces is the pattern's own details as the layout prepared them; a piece without an entry here is not on the
 * sheet and is left alone. @p currentSize names the column the pattern itself is; it is the solid row of every
 * legend and its own contour is the detail, so it is not repeated as a graded contour. @p ownAnchors holds the
 * anchor point of a piece in the pattern's own size, @p sizesByPiece the columns that piece asked for, and
 * @p allowanceByPiece its seam-allowance switch, so a size stacked without one is a seam line and nothing else.
 * @p sizeOrder is the order the sizes were evaluated in; the stroke style comes from it, so the sheet and the
 * detail view always use the same dash for the same size.
 */
void ApplyGradedContours(QVector<VLayoutPiece> &pieces, const QVector<VGradedSizeGeometry> &geometry,
                         const QHash<quint32, QPointF> &ownAnchors, const QHash<quint32, QStringList> &sizesByPiece,
                         const QHash<quint32, bool> &allowanceByPiece, const QStringList &sizeOrder,
                         const QString &currentSize);
} // namespace VGradedSizes

#endif // VGRADEDSIZESENGINE_H
