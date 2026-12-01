/************************************************************************
 **
 **  @file   vistoolcurvelineintersection.cpp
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

#include "vistoolcurvelineintersection.h"

#include <QLineF>
#include <QPainterPath>
#include <QPointF>
#include <QSharedPointer>

#include "../../tools/drawTools/toolpoint/toolsinglepoint/vtoolcurvelineintersection.h"
#include "../vgeometry/vabstractcurve.h"
#include "../vgeometry/vpointf.h"
#include "../visualization.h"
#include "../vmisc/vmodifierkey.h"
#include "../vpatterndb/vcontainer.h"
#include "../vwidgets/scalesceneitems.h"
#include "vispath.h"

//---------------------------------------------------------------------------------------------------------------------
VisToolCurveLineIntersection::VisToolCurveLineIntersection(const VContainer *data, QGraphicsItem *parent)
  : VisPath(data, parent)
{
    SetColorRole(VColorRole::VisSupportColor);

    m_visPoint1 = InitPoint(VColorRole::VisSupportColor, this);
    m_visPoint2 = InitPoint(VColorRole::VisSupportColor, this);
    m_visLine = InitItem<VScaledLine>(VColorRole::VisSupportColor, this);
    m_point = InitPoint(VColorRole::VisMainColor, this);
    m_point->setFlag(QGraphicsItem::ItemStacksBehindParent, false);
    m_point->setZValue(1);
}

//---------------------------------------------------------------------------------------------------------------------
void VisToolCurveLineIntersection::RefreshGeometry()
{
    if (m_firstPointId <= NULL_ID)
    {
        return;
    }

    const QSharedPointer<VPointF> first = GetData()->GeometricObject<VPointF>(m_firstPointId);
    DrawPoint(m_visPoint1, static_cast<QPointF>(*first));

    if (m_secondPointId <= NULL_ID)
    {
        DrawLine(m_visLine, QLineF(static_cast<QPointF>(*first), ScenePos()), Qt::DashLine);
        return;
    }

    const QSharedPointer<VPointF> second = GetData()->GeometricObject<VPointF>(m_secondPointId);
    DrawPoint(m_visPoint2, static_cast<QPointF>(*second));

    const QLineF line(static_cast<QPointF>(*first), static_cast<QPointF>(*second));
    if (line.isNull())
    {
        return;
    }

    qreal extension = 100;
    QSharedPointer<VAbstractCurve> curve;
    if (m_curveId > NULL_ID)
    {
        curve = GetData()->GeometricObject<VAbstractCurve>(m_curveId);
        const QRectF box = curve->GetPath().boundingRect();
        extension += box.width() + box.height();
    }

    // The line the tool uses is infinite, show it that way
    const QLineF unit = line.unitVector();
    const QPointF direction = unit.p2() - unit.p1();
    DrawLine(m_visLine, QLineF(line.p2() + direction * extension, line.p1() - direction * extension), Qt::DashLine);

    if (curve.isNull())
    {
        return;
    }

    DrawPath(this, curve->GetPath(), curve->DirectionArrows(), Qt::SolidLine, Qt::RoundCap);

    QPointF p;
    if (VToolCurveLineIntersection::FindPoint(curve->GetPoints(), line, m_solution, &p))
    {
        DrawPoint(m_point, p);

        if (GetMode() == Mode::Creation)
        {
            SetToolTip(tr("<b>Intersection curve and line</b>: solution %1; <b>%2</b> - finish creation")
                           .arg(m_solution)
                           .arg(VModifierKey::EnterKey()));
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VisToolCurveLineIntersection::VisualMode(quint32 id)
{
    m_firstPointId = id;
    StartVisualMode();
}
