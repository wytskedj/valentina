/************************************************************************
 **
 **  @file   vistoolcurvelineintersection.h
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
#ifndef VISTOOLCURVELINEINTERSECTION_H
#define VISTOOLCURVELINEINTERSECTION_H

#include <QGraphicsItem>
#include <QMetaObject>
#include <QObject>
#include <QtGlobal>

#include "../ifc/xml/vabstractpattern.h"
#include "../vmisc/def.h"
#include "vispath.h"

class VScaledLine;

class VisToolCurveLineIntersection : public VisPath
{
    Q_OBJECT // NOLINT

public:
    explicit VisToolCurveLineIntersection(const VContainer *data, QGraphicsItem *parent = nullptr);
    ~VisToolCurveLineIntersection() override = default;

    void RefreshGeometry() override;
    void VisualMode(quint32 id) override;

    void SetFirstPointId(quint32 value);
    void SetSecondPointId(quint32 value);
    void SetCurveId(quint32 value);
    void SetSolution(int solution);

    auto type() const -> int override { return Type; }
    enum
    {
        Type = UserType + static_cast<int>(Vis::ToolCurveLineIntersection)
    };

private:
    Q_DISABLE_COPY_MOVE(VisToolCurveLineIntersection) // NOLINT

    quint32 m_firstPointId{NULL_ID};
    quint32 m_secondPointId{NULL_ID};
    quint32 m_curveId{NULL_ID};
    int m_solution{1};
    VScaledEllipse *m_visPoint1{nullptr};
    VScaledEllipse *m_visPoint2{nullptr};
    VScaledLine *m_visLine{nullptr};
    VScaledEllipse *m_point{nullptr};
};

//---------------------------------------------------------------------------------------------------------------------
inline void VisToolCurveLineIntersection::SetFirstPointId(quint32 value)
{
    m_firstPointId = value;
}

//---------------------------------------------------------------------------------------------------------------------
inline void VisToolCurveLineIntersection::SetSecondPointId(quint32 value)
{
    m_secondPointId = value;
}

//---------------------------------------------------------------------------------------------------------------------
inline void VisToolCurveLineIntersection::SetCurveId(quint32 value)
{
    m_curveId = value;
}

//---------------------------------------------------------------------------------------------------------------------
inline void VisToolCurveLineIntersection::SetSolution(int solution)
{
    m_solution = solution < 1 ? 1 : solution;
}

#endif // VISTOOLCURVELINEINTERSECTION_H
