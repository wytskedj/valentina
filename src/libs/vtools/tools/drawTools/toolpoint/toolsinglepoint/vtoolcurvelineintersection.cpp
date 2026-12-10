/************************************************************************
 **
 **  @file   vtoolcurvelineintersection.cpp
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

#include "vtoolcurvelineintersection.h"

#include <QLineF>
#include <QSharedPointer>
#include <QUndoStack>

#include "../../../../dialogs/tools/dialogcurvelineintersection.h"
#include "../../../../dialogs/tools/dialogtool.h"
#include "../../../../undocommands/renameobject.h"
#include "../../../../undocommands/savetooloptions.h"
#include "../../../../visualization/path/vistoolcurvelineintersection.h"
#include "../../../vabstracttool.h"
#include "../ifc/exception/vexceptionobjecterror.h"
#include "../ifc/ifcdef.h"
#include "../ifc/xml/vpatternblockmapper.h"
#include "../ifc/xml/vpatterngraph.h"
#include "../vgeometry/vabstractcurve.h"
#include "../vgeometry/vgobject.h"
#include "../vgeometry/vpointf.h"
#include "../vmisc/vabstractapplication.h"
#include "../vmisc/vabstractvalapplication.h"
#include "../vpatterndb/variables/vcurvelength.h"
#include "../vpatterndb/vcontainer.h"
#include "../vwidgets/vmaingraphicsscene.h"
#include "vtoolsinglepoint.h"

#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
#include "../vmisc/compatibility.h"
#endif

using namespace Qt::Literals::StringLiterals;

template <class T> class QSharedPointer;

const QString VToolCurveLineIntersection::ToolType = QStringLiteral("curveLineIntersection");

namespace
{
// The suffix a curve length gets in a variable name, so the point A5 gives A5_l.
const QString lengthSuffix = QStringLiteral("_l");
constexpr int maxLengthNameTries = 100;
} // namespace

//---------------------------------------------------------------------------------------------------------------------
VToolCurveLineIntersection::VToolCurveLineIntersection(const VToolCurveLineIntersectionInitData &initData,
                                                       QGraphicsItem *parent)
  : VToolSinglePoint(initData.doc, initData.data, initData.id, initData.notes, parent),
    firstPointId(initData.firstPointId),
    secondPointId(initData.secondPointId),
    curveId(initData.curveId),
    m_solution(initData.solution)
{
    SetSolution(initData.solution);
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::FirstPointId() const -> quint32
{
    return firstPointId;
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::SecondPointId() const -> quint32
{
    return secondPointId;
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::CurveId() const -> quint32
{
    return curveId;
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::FirstPointName() const -> QString
{
    const QSharedPointer<VPointF> point = VAbstractTool::data.GeometricObject<VPointF>(firstPointId);
    return point->name();
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::SecondPointName() const -> QString
{
    const QSharedPointer<VPointF> point = VAbstractTool::data.GeometricObject<VPointF>(secondPointId);
    return point->name();
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::CurveName() const -> QString
{
    const QSharedPointer<VAbstractCurve> curve = VAbstractTool::data.GeometricObject<VAbstractCurve>(curveId);
    return curve->name();
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::GetSolution() const -> int
{
    return m_solution;
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::SetSolution(int solution)
{
    m_solution = solution < 1 ? 1 : solution;

    auto obj = VAbstractTool::data.GetGObject(m_id);
    SaveOption(obj);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::SetDialog()
{
    SCASSERT(not m_dialog.isNull())
    auto *dialogTool = qobject_cast<DialogCurveLineIntersection *>(m_dialog);
    SCASSERT(dialogTool != nullptr)

    const QSharedPointer<VPointF> p = VAbstractTool::data.GeometricObject<VPointF>(m_id);
    dialogTool->CheckDependencyTreeComplete();
    dialogTool->SetFirstPointId(firstPointId);
    dialogTool->SetSecondPointId(secondPointId);
    dialogTool->SetCurveId(curveId);
    dialogTool->SetSolution(m_solution);
    dialogTool->SetPointName(p->name());
    dialogTool->SetNotes(m_notes);
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::Create(const QPointer<DialogTool> &dialog, VMainGraphicsScene *scene,
                                        VAbstractPattern *doc, VContainer *data) -> VToolCurveLineIntersection *
{
    SCASSERT(not dialog.isNull())
    const QPointer<DialogCurveLineIntersection> dialogTool = qobject_cast<DialogCurveLineIntersection *>(dialog);
    SCASSERT(not dialogTool.isNull())

    QT_WARNING_PUSH
    QT_WARNING_DISABLE_GCC("-Wnoexcept")

    VToolCurveLineIntersectionInitData initData;

    QT_WARNING_POP

    initData.firstPointId = dialogTool->GetFirstPointId();
    initData.secondPointId = dialogTool->GetSecondPointId();
    initData.curveId = dialogTool->GetCurveId();
    initData.solution = dialogTool->GetSolution();
    initData.name = dialogTool->GetPointName();
    initData.scene = scene;
    initData.doc = doc;
    initData.data = data;
    initData.parse = Document::FullParse;
    initData.typeCreation = Source::FromGui;
    initData.notes = dialogTool->GetNotes();

    VToolCurveLineIntersection *point = Create(initData);
    if (point != nullptr)
    {
        point->m_dialog = dialog;
    }
    return point;
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::Create(VToolCurveLineIntersectionInitData initData) -> VToolCurveLineIntersection *
{
    QPointF fPoint;
    if (not ComputePoint(initData.data, initData.curveId, initData.firstPointId, initData.secondPointId,
                         initData.solution, &fPoint))
    {
        const QSharedPointer<VAbstractCurve> curve = initData.data->GeometricObject<VAbstractCurve>(initData.curveId);
        const QString errorMsg =
            tr("Error calculating point '%1'. Curve '%2' has no point of intersection number %3 with the line")
                .arg(initData.name, curve->name())
                .arg(initData.solution);
        VAbstractApplication::VApp()->IsPedantic()
            ? throw VExceptionObjectError(errorMsg)
            : qWarning() << VAbstractValApplication::warningMessageSignature + errorMsg;
    }

    auto *p = new VPointF(fPoint, initData.name, initData.mx, initData.my);
    p->SetShowLabel(initData.showLabel);

    if (initData.typeCreation == Source::FromGui)
    {
        initData.id = initData.data->AddGObject(p);
    }
    else
    {
        initData.data->UpdateGObject(initData.id, p);
    }

    VPatternGraph *patternGraph = initData.doc->PatternGraph();
    SCASSERT(patternGraph != nullptr)

    patternGraph->AddVertex(initData.id, VNodeType::TOOL, initData.doc->PatternBlockMapper()->GetActiveId());

    patternGraph->AddEdge(initData.firstPointId, initData.id);
    patternGraph->AddEdge(initData.secondPointId, initData.id);
    patternGraph->AddEdge(initData.curveId, initData.id);

    AddLengthVariable(initData.data, initData.id, initData.curveId, fPoint);

    if (initData.typeCreation != Source::FromGui && initData.parse != Document::FullParse)
    {
        initData.doc->UpdateToolData(initData.id, initData.data);
    }

    if (initData.parse == Document::FullParse)
    {
        VAbstractTool::AddRecord(initData.id, Tool::CurveLineIntersection, initData.doc);
        auto *point = new VToolCurveLineIntersection(initData);
        initData.scene->addItem(point);
        InitPointToolConnections(initData.scene, point);
        VAbstractPattern::AddTool(initData.id, point);
        return point;
    }

    return nullptr;
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::FindSolutions(const QVector<QPointF> &curvePoints, const QLineF &line)
    -> QVector<QPointF>
{
    return VAbstractCurve::CurveIntersectInfiniteLine(curvePoints, line);
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::FindPoint(const QVector<QPointF> &curvePoints, const QLineF &line, int solution,
                                           QPointF *point) -> bool
{
    const QVector<QPointF> solutions = FindSolutions(curvePoints, line);

    if (solution < 1 || solution > solutions.size())
    {
        return false;
    }

    *point = solutions.at(solution - 1);
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::ShowVisualization(bool show)
{
    ShowToolVisualization<VisToolCurveLineIntersection>(show);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::ShowContextMenu(QGraphicsSceneContextMenuEvent *event, quint32 id)
{
    try
    {
        ContextMenu<DialogCurveLineIntersection>(event, id);
    }
    catch (const VExceptionToolWasDeleted &e)
    {
        Q_UNUSED(e)
        return; // Leave this method immediately!!!
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::SetVisualization()
{
    if (not vis.isNull())
    {
        auto *visual = qobject_cast<VisToolCurveLineIntersection *>(vis);
        SCASSERT(visual != nullptr)

        visual->SetFirstPointId(firstPointId);
        visual->SetSecondPointId(secondPointId);
        visual->SetCurveId(curveId);
        visual->SetSolution(m_solution);
        visual->SetMode(Mode::Show);
        visual->RefreshGeometry();
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::SaveDialog(QDomElement &domElement)
{
    SCASSERT(not m_dialog.isNull())
    const QPointer<DialogCurveLineIntersection> dialogTool = qobject_cast<DialogCurveLineIntersection *>(m_dialog);
    SCASSERT(not dialogTool.isNull())

    doc->SetAttribute(domElement, AttrName, dialogTool->GetPointName());
    doc->SetAttribute(domElement, AttrP1Line, QString().setNum(dialogTool->GetFirstPointId()));
    doc->SetAttribute(domElement, AttrP2Line, QString().setNum(dialogTool->GetSecondPointId()));
    doc->SetAttribute(domElement, AttrCurve, QString().setNum(dialogTool->GetCurveId()));
    doc->SetAttribute(domElement, AttrSolution, dialogTool->GetSolution());
    doc->SetAttributeOrRemoveIf<QString>(domElement, AttrNotes, dialogTool->GetNotes(),
                                         [](const QString &notes) noexcept { return notes.isEmpty(); });
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::SaveOptions(QDomElement &tag, QSharedPointer<VGObject> &obj)
{
    VToolSinglePoint::SaveOptions(tag, obj);

    doc->SetAttribute(tag, AttrType, ToolType);
    doc->SetAttribute(tag, AttrP1Line, firstPointId);
    doc->SetAttribute(tag, AttrP2Line, secondPointId);
    doc->SetAttribute(tag, AttrCurve, curveId);
    doc->SetAttribute(tag, AttrSolution, m_solution);
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::ReadToolAttributes(const QDomElement &domElement)
{
    VToolSinglePoint::ReadToolAttributes(domElement);

    firstPointId = VAbstractPattern::GetParametrUInt(domElement, AttrP1Line, NULL_ID_STR);
    secondPointId = VAbstractPattern::GetParametrUInt(domElement, AttrP2Line, NULL_ID_STR);
    curveId = VAbstractPattern::GetParametrUInt(domElement, AttrCurve, NULL_ID_STR);
    m_solution = static_cast<int>(VAbstractPattern::GetParametrUInt(domElement, AttrSolution, QChar('1')));
    if (m_solution < 1)
    {
        m_solution = 1;
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::MakeToolTip() const -> QString
{
    const QSharedPointer<VPointF> firstPoint = VAbstractTool::data.GeometricObject<VPointF>(firstPointId);
    const QSharedPointer<VPointF> secondPoint = VAbstractTool::data.GeometricObject<VPointF>(secondPointId);
    const QSharedPointer<VAbstractCurve> curve = VAbstractTool::data.GeometricObject<VAbstractCurve>(curveId);
    const QSharedPointer<VPointF> current = VAbstractTool::data.GeometricObject<VPointF>(m_id);

    const QLineF firstToCur(static_cast<QPointF>(*firstPoint), static_cast<QPointF>(*current));
    const QLineF curToSecond(static_cast<QPointF>(*current), static_cast<QPointF>(*secondPoint));

    const QLocale locale;
    const QString unit = UnitsToStr(VAbstractValApplication::VApp()->patternUnits(), true);

    const QString toolTip = u"<table>"_s
                            + u"<tr> <td><b>%1:</b> %2</td> </tr>"_s.arg(tr("Label"), current->name())
                            + u"<tr> <td><b>%1:</b> %2</td> </tr>"_s.arg(tr("Curve"), curve->name())
                            + u"<tr> <td><b>%1:</b> %2</td> </tr>"_s.arg(tr("Solution"), QString::number(m_solution))
                            + u"<tr> <td><b>%1:</b> %2 %3</td> </tr>"_s.arg(
                                  u"%1->%2"_s.arg(firstPoint->name(), current->name()),
                                  locale.toString(VAbstractValApplication::VApp()->fromPixel(firstToCur.length())),
                                  unit)
                            + u"<tr> <td><b>%1:</b> %2 %3</td> </tr>"_s.arg(
                                  u"%1->%2"_s.arg(current->name(), secondPoint->name()),
                                  locale.toString(VAbstractValApplication::VApp()->fromPixel(curToSecond.length())),
                                  unit)
                            + u"</table>"_s;
    return toolTip;
}

//---------------------------------------------------------------------------------------------------------------------
void VToolCurveLineIntersection::ApplyToolOptions(const QDomElement &oldDomElement, const QDomElement &newDomElement)
{
    SCASSERT(not m_dialog.isNull())
    const QPointer<DialogCurveLineIntersection> dialogTool = qobject_cast<DialogCurveLineIntersection *>(m_dialog);
    SCASSERT(not dialogTool.isNull())

    const QString oldLabel = VAbstractTool::data.GetGObject(m_id)->name();
    const QString newLabel = dialogTool->GetPointName();

    if (oldLabel == newLabel)
    {
        VToolSinglePoint::ApplyToolOptions(oldDomElement, newDomElement);
        return;
    }

    QUndoStack *undoStack = VAbstractApplication::VApp()->getUndoStack();
    auto *newGroup = new QUndoCommand();
    newGroup->setText(tr("save tool options"));

    auto *saveOptions = new SaveToolOptions(oldDomElement, newDomElement, doc, m_id, newGroup);
    saveOptions->SetInGroup(true);
    connect(saveOptions, &SaveToolOptions::NeedLiteParsing, doc, &VAbstractPattern::LiteParseTree);

    const auto *renameLabel = new RenameLabel(oldLabel, newLabel, doc, m_id, newGroup);
    connect(renameLabel, &RenameLabel::NeedLiteParsing, doc, &VAbstractPattern::LiteParseTree);

    undoStack->push(newGroup);
}

//---------------------------------------------------------------------------------------------------------------------
auto VToolCurveLineIntersection::ComputePoint(const VContainer *data, quint32 curveId, quint32 firstPointId,
                                              quint32 secondPointId, int solution, QPointF *point) -> bool
{
    const QSharedPointer<VAbstractCurve> curve = data->GeometricObject<VAbstractCurve>(curveId);
    const QSharedPointer<VPointF> firstPoint = data->GeometricObject<VPointF>(firstPointId);
    const QSharedPointer<VPointF> secondPoint = data->GeometricObject<VPointF>(secondPointId);

    const QLineF line(static_cast<QPointF>(*firstPoint), static_cast<QPointF>(*secondPoint));
    return FindPoint(curve->GetPoints(), line, solution, point);
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief LengthVariableName the name of the length variable that belongs to the new point.
 *
 * The suffix follows the length of a curve, so the point A5 gives A5_l. A free name is picked the same way
 * the default names of tools are: the plain name first, then a number.
 */
auto VToolCurveLineIntersection::LengthVariableName(const VContainer *data, quint32 pointId,
                                                     const QString &pointName) -> QString
{
    const QString base = pointName + lengthSuffix;
    for (int i = 1; i <= maxLengthNameTries; ++i)
    {
        const QString candidate = i == 1 ? base : base + QString::number(i);
        // A curve's own length variable carries the curve's name, so the variable map is the place to look for
        // a clash; IsUnique only knows the names of geometric objects.
        if (const auto *found = data->DataVariables()->find(candidate))
        {
            // The variable this tool made on an earlier parse: same name, and it points at the same point. Take
            // it again so the value is refreshed instead of a second name appearing beside it.
            if ((*found)->GetReferences().contains(pointId))
            {
                return candidate;
            }
        }
        else if (data->IsUnique(candidate))
        {
            return candidate;
        }
    }
    return {};
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief AddLengthVariable register the length from the start of the curve to the new point.
 *
 * The variable is derived, never stored in the pattern: every parse clears the curve length variables and
 * the tool registers it again, so a rename, a moved line or another solution all give the right number.
 */
void VToolCurveLineIntersection::AddLengthVariable(VContainer *data, quint32 pointId, quint32 curveId,
                                                   const QPointF &point)
{
    const QSharedPointer<VAbstractCurve> curve = data->GeometricObject<VAbstractCurve>(curveId);
    const QSharedPointer<VGObject> current = data->GetGObject(pointId);

    const QString name = LengthVariableName(data, pointId, current->name());
    if (name.isEmpty())
    {
        qWarning() << tr("Can't register the length along curve '%1': no free name for point '%2'.")
                          .arg(curve->name(), current->name());
        return;
    }

    auto *length = new VCurveLength(pointId, pointId, curve.data(), point, *data->GetPatternUnit());
    length->SetName(name);
    length->SetDescription(
        tr("Length along curve '%1' from its start to point '%2'").arg(curve->name(), current->name()));
    data->AddVariable(length);
}
