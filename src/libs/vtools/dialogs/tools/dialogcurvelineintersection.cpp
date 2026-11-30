/************************************************************************
 **
 **  @file   dialogcurvelineintersection.cpp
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

#include "dialogcurvelineintersection.h"

#include <QComboBox>
#include <QLineF>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSharedPointer>

#include "../../tools/drawTools/toolpoint/toolsinglepoint/vtoolcurvelineintersection.h"
#include "../../visualization/path/vistoolcurvelineintersection.h"
#include "../../visualization/visualization.h"
#include "../ifc/xml/vabstractpattern.h"
#include "../vgeometry/vabstractcurve.h"
#include "../vgeometry/vpointf.h"
#include "../vmisc/vabstractapplication.h"
#include "../vmisc/vabstractvalapplication.h"
#include "../vmisc/vmodifierkey.h"
#include "../vpatterndb/vcontainer.h"
#include "../vwidgets/global.h"
#include "../vwidgets/vabstractmainwindow.h"
#include "ui_dialogcurvelineintersection.h"

//---------------------------------------------------------------------------------------------------------------------
DialogCurveLineIntersection::DialogCurveLineIntersection(const VContainer *data, VAbstractPattern *doc,
                                                         quint32 toolId, QWidget *parent)
  : DialogTool(data, doc, toolId, parent),
    ui(new Ui::DialogCurveLineIntersection),
    flagName(true),
    flagPoints(false),
    flagCurve(false),
    flagSolution(false)
{
    ui->setupUi(this);

    MakeFilterableComboBox(ui->comboBoxFirstPoint);
    MakeFilterableComboBox(ui->comboBoxSecondPoint);
    MakeFilterableComboBox(ui->comboBoxCurve);

    ui->lineEditNamePoint->setClearButtonEnabled(true);
    ui->lineEditNamePoint->setText(
        VAbstractValApplication::VApp()->getCurrentDocument()->GenerateLabel(LabelType::NewLabel));

    InitOkCancelApply(ui);

    FillComboBoxPoints(ui->comboBoxFirstPoint);
    FillComboBoxPoints(ui->comboBoxSecondPoint);
    FillComboBoxCurves(ui->comboBoxCurve);

    connect(ui->lineEditNamePoint, &QLineEdit::textChanged, this,
            [this]()
            {
                CheckPointLabel(this, ui->lineEditNamePoint, ui->labelEditNamePoint, pointName, &this->data, flagName);
                CheckState();
            });
    connect(ui->comboBoxFirstPoint, &QComboBox::currentTextChanged, this,
            &DialogCurveLineIntersection::PointChanged);
    connect(ui->comboBoxSecondPoint, &QComboBox::currentTextChanged, this,
            &DialogCurveLineIntersection::PointChanged);
    connect(ui->comboBoxCurve, &QComboBox::currentTextChanged, this, &DialogCurveLineIntersection::CurveChanged);
    connect(ui->comboBoxSolution, &QComboBox::currentTextChanged, this,
            &DialogCurveLineIntersection::SolutionChanged);

    vis = new VisToolCurveLineIntersection(&this->data);

    ui->tabWidget->setCurrentIndex(0);
    SetTabStopDistance(ui->plainTextEditToolNotes);

    UpdateSolutions();
}

//---------------------------------------------------------------------------------------------------------------------
DialogCurveLineIntersection::~DialogCurveLineIntersection()
{
    delete ui;
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::GetPointName() const -> QString
{
    return pointName;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SetPointName(const QString &value)
{
    pointName = value;
    ui->lineEditNamePoint->setText(pointName);
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::GetFirstPointId() const -> quint32
{
    return getCurrentObjectId(ui->comboBoxFirstPoint);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SetFirstPointId(quint32 value)
{
    setCurrentPointId(ui->comboBoxFirstPoint, value);
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::GetSecondPointId() const -> quint32
{
    return getCurrentObjectId(ui->comboBoxSecondPoint);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SetSecondPointId(quint32 value)
{
    setCurrentPointId(ui->comboBoxSecondPoint, value);
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::GetCurveId() const -> quint32
{
    return getCurrentObjectId(ui->comboBoxCurve);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SetCurveId(quint32 value)
{
    setCurrentCurveId(ui->comboBoxCurve, value);
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::GetSolution() const -> int
{
    const int solution = ui->comboBoxSolution->currentData().toInt();
    return solution < 1 ? 1 : solution;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SetSolution(int solution)
{
    if (solution < 1)
    {
        solution = 1;
    }

    int index = ui->comboBoxSolution->findData(solution);
    if (index < 0 && ui->comboBoxSolution->count() > 0)
    {
        index = ui->comboBoxSolution->count() - 1;
    }

    if (index >= 0)
    {
        ui->comboBoxSolution->setCurrentIndex(index);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SetNotes(const QString &notes)
{
    ui->plainTextEditToolNotes->setPlainText(notes);
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::GetNotes() const -> QString
{
    return ui->plainTextEditToolNotes->toPlainText();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::CheckDependencyTreeComplete()
{
    const bool ready = m_doc->IsPatternGraphComplete();
    ui->lineEditNamePoint->setEnabled(ready);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::ChosenObject(quint32 id, const SceneObject &type)
{
    if (prepare)
    {
        return;
    }

    auto *visual = qobject_cast<VisToolCurveLineIntersection *>(vis);
    SCASSERT(visual != nullptr)

    if (type == SceneObject::Point)
    {
        switch (number)
        {
            case 0:
                if (SetObject(id, ui->comboBoxFirstPoint, tr("Select second point of line")))
                {
                    number++;
                    visual->VisualMode(id);

                    auto *window =
                        qobject_cast<VAbstractMainWindow *>(VAbstractValApplication::VApp()->getMainWindow());
                    SCASSERT(window != nullptr)
                    connect(visual, &VisToolCurveLineIntersection::ToolTip, window,
                            &VAbstractMainWindow::ShowToolTip);
                }
                break;
            case 1:
                if (getCurrentObjectId(ui->comboBoxFirstPoint) != id
                    && SetObject(id, ui->comboBoxSecondPoint, tr("Select curve")))
                {
                    number++;
                    visual->SetSecondPointId(id);
                    visual->RefreshGeometry();
                }
                break;
            default:
                break;
        }
        return;
    }

    if (number == 2 && (type == SceneObject::Spline || type == SceneObject::Arc || type == SceneObject::ElArc
                        || type == SceneObject::SplinePath))
    {
        if (SetObject(id, ui->comboBoxCurve, QString()))
        {
            number = 0;
            visual->SetCurveId(id);
            visual->RefreshGeometry();
            UpdateSolutions();
            prepare = true;

            if (not VAbstractValApplication::VApp()->Settings()->IsInteractiveTools())
            {
                vis->SetMode(Mode::Show);
                emit ToolTip(QString());
                show();
            }
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::ShowVisualization()
{
    AddVisualization<VisToolCurveLineIntersection>();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SaveData()
{
    pointName = ui->lineEditNamePoint->text();

    auto *visual = qobject_cast<VisToolCurveLineIntersection *>(vis);
    SCASSERT(visual != nullptr)

    visual->SetFirstPointId(GetFirstPointId());
    visual->SetSecondPointId(GetSecondPointId());
    visual->SetCurveId(GetCurveId());
    visual->SetSolution(GetSolution());
    visual->RefreshGeometry();
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::IsValid() const -> bool
{
    return flagName && flagPoints && flagCurve && flagSolution;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::PointChanged()
{
    const quint32 first = GetFirstPointId();
    const quint32 second = GetSecondPointId();

    flagPoints = first != NULL_ID && second != NULL_ID && first != second;

    const QColor color = flagPoints ? OkColor(this) : errorColor;
    ChangeColor(ui->labelFirstPoint, color);
    ChangeColor(ui->labelSecondPoint, color);

    UpdateSolutions();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::CurveChanged()
{
    flagCurve = GetCurveId() != NULL_ID;

    ChangeColor(ui->labelCurve, flagCurve ? OkColor(this) : errorColor);

    UpdateSolutions();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::SolutionChanged()
{
    flagSolution = ui->comboBoxSolution->count() > 0;

    if (auto *visual = qobject_cast<VisToolCurveLineIntersection *>(vis))
    {
        visual->SetSolution(GetSolution());
        visual->RefreshGeometry();
    }

    CheckState();
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogCurveLineIntersection::Solutions() const -> QVector<QPointF>
{
    const quint32 curveId = GetCurveId();
    const quint32 firstId = GetFirstPointId();
    const quint32 secondId = GetSecondPointId();

    if (curveId == NULL_ID || firstId == NULL_ID || secondId == NULL_ID || firstId == secondId)
    {
        return {};
    }

    const QSharedPointer<VAbstractCurve> curve = data.GeometricObject<VAbstractCurve>(curveId);
    const QSharedPointer<VPointF> first = data.GeometricObject<VPointF>(firstId);
    const QSharedPointer<VPointF> second = data.GeometricObject<VPointF>(secondId);

    const QLineF line(static_cast<QPointF>(*first), static_cast<QPointF>(*second));
    return VToolCurveLineIntersection::FindSolutions(curve->GetPoints(), line);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogCurveLineIntersection::UpdateSolutions()
{
    const int selected = GetSolution();
    const QVector<QPointF> solutions = Solutions();

    ui->comboBoxSolution->blockSignals(true);
    ui->comboBoxSolution->clear();

    for (int i = 0; i < solutions.size(); ++i)
    {
        ui->comboBoxSolution->addItem(QString::number(i + 1), i + 1);
    }

    int index = ui->comboBoxSolution->findData(selected);
    if (index < 0)
    {
        index = 0;
    }
    ui->comboBoxSolution->setCurrentIndex(index);
    ui->comboBoxSolution->blockSignals(false);

    flagSolution = not solutions.isEmpty();
    ChangeColor(ui->labelSolution, flagSolution ? OkColor(this) : errorColor);
    CheckState();
}
