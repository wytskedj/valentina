/************************************************************************
 **
 **  @file   vtoolcurvelineintersection.h
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   28 11, 2026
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
#ifndef VTOOLCURVELINEINTERSECTION_H
#define VTOOLCURVELINEINTERSECTION_H

#include <QDomElement>
#include <QMetaObject>
#include <QObject>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include "../ifc/xml/vabstractpattern.h"
#include "../vmisc/def.h"
#include "vtoolsinglepoint.h"

template <class T> class QSharedPointer;
class QGraphicsItem;
class QGraphicsSceneContextMenuEvent;
class QLineF;
class VContainer;
class VGObject;
class VMainGraphicsScene;

struct VToolCurveLineIntersectionInitData : VToolSinglePointInitData
{
    quint32 firstPointId{NULL_ID};
    quint32 secondPointId{NULL_ID};
    quint32 curveId{NULL_ID};
    /** @brief solution 1-based index of the intersection along the curve */
    int solution{1};
};

/**
 * @brief The VToolCurveLineIntersection class point of intersection of a curve and an infinite line.
 *
 * The line goes through two existing points. The line is infinite: solutions outside the segment between
 * the two points count too. A curve can cross the line more than once, so the tool stores which solution
 * it uses.
 */
class VToolCurveLineIntersection : public VToolSinglePoint
{
    Q_OBJECT // NOLINT

public:
    ~VToolCurveLineIntersection() override = default;

    void SetDialog() override;

    static auto Create(const QPointer<DialogTool> &dialog, VMainGraphicsScene *scene, VAbstractPattern *doc,
                       VContainer *data) -> VToolCurveLineIntersection *;
    static auto Create(VToolCurveLineIntersectionInitData initData) -> VToolCurveLineIntersection *;

    /**
     * @brief FindSolutions all intersections of the curve polyline with the infinite line, in the order
     * along the curve.
     */
    static auto FindSolutions(const QVector<QPointF> &curvePoints, const QLineF &line) -> QVector<QPointF>;

    /**
     * @brief FindPoint pick one intersection by 1-based index. Returns false when the index is out of range.
     */
    static auto FindPoint(const QVector<QPointF> &curvePoints, const QLineF &line, int solution, QPointF *point)
        -> bool;

    static const QString ToolType;
    auto type() const -> int override { return Type; }
    enum
    {
        Type = UserType + static_cast<int>(Tool::CurveLineIntersection)
    };

    auto FirstPointId() const -> quint32;
    auto SecondPointId() const -> quint32;
    auto CurveId() const -> quint32;

    auto FirstPointName() const -> QString;
    auto SecondPointName() const -> QString;
    auto CurveName() const -> QString;

    auto GetSolution() const -> int;
    void SetSolution(int solution);

    void ShowVisualization(bool show) override;

protected slots:
    void ShowContextMenu(QGraphicsSceneContextMenuEvent *event, quint32 id = NULL_ID) override;

protected:
    void SaveDialog(QDomElement &domElement) override;
    void SaveOptions(QDomElement &tag, QSharedPointer<VGObject> &obj) override;
    void ReadToolAttributes(const QDomElement &domElement) override;
    void SetVisualization() override;
    auto MakeToolTip() const -> QString override;
    void ApplyToolOptions(const QDomElement &oldDomElement, const QDomElement &newDomElement) override;

private:
    Q_DISABLE_COPY_MOVE(VToolCurveLineIntersection) // NOLINT

    quint32 firstPointId;
    quint32 secondPointId;
    quint32 curveId;
    int m_solution;

    explicit VToolCurveLineIntersection(const VToolCurveLineIntersectionInitData &initData,
                                        QGraphicsItem *parent = nullptr);

    static auto ComputePoint(const VContainer *data, quint32 curveId, quint32 firstPointId, quint32 secondPointId,
                             int solution, QPointF *point) -> bool;

    static auto LengthVariableName(const VContainer *data, quint32 pointId, const QString &pointName) -> QString;
    static void AddLengthVariable(VContainer *data, quint32 pointId, quint32 curveId, const QPointF &point);
};

#endif // VTOOLCURVELINEINTERSECTION_H
