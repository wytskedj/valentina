/************************************************************************
 **
 **  @file   dialognewmeasurements.cpp
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   12 7, 2015
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2015 Valentina project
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

#include "dialognewmeasurements.h"
#include "ui_dialognewmeasurements.h"

#include <QShowEvent>

//---------------------------------------------------------------------------------------------------------------------
DialogNewMeasurements::DialogNewMeasurements(QWidget *parent)
  : QDialog(parent),
    ui(new Ui::DialogNewMeasurements),
    m_isInitialized(false)
{
    ui->setupUi(this);

    InitMTypes();
    InitUnits();

    connect(ui->comboBoxMType,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            [this]()
            {
                UpdateUnitState();
            });
    UpdateUnitState();
}

//---------------------------------------------------------------------------------------------------------------------
DialogNewMeasurements::~DialogNewMeasurements()
{
    delete ui;
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogNewMeasurements::SelectedDocument() const -> Document
{
    return static_cast<Document>(ui->comboBoxMType->currentData().toInt());
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogNewMeasurements::Type() const -> MeasurementsType
{
    switch (SelectedDocument())
    {
        case Document::Individual:
            return MeasurementsType::Individual;
        case Document::Multisize:
            return MeasurementsType::Multisize;
        case Document::SizeChart:
            break; // No measurement type: the chart editor has its own document
    }

    return MeasurementsType::Unknown;
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogNewMeasurements::MUnit() const -> Unit
{
    return static_cast<Unit>(ui->comboBoxUnit->currentData().toInt());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogNewMeasurements::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange)
    {
        // retranslate designer form (single inheritance approach)
        ui->retranslateUi(this);
        InitMTypes();
        InitUnits();
        UpdateUnitState();
    }

    // remember to call base class implementation
    QDialog::changeEvent(event);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogNewMeasurements::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    if (event->spontaneous())
    {
        return;
    }

    if (m_isInitialized)
    {
        return;
    }
    // do your init stuff here

    setMaximumSize(size());
    setMinimumSize(size());

    m_isInitialized = true; // first show windows are held
}

//---------------------------------------------------------------------------------------------------------------------
void DialogNewMeasurements::InitMTypes()
{
    // -1 matches no item, so a dialog that has no selection yet keeps its first row selected, as it
    // always did.
    auto val = -1;
    if (ui->comboBoxMType->currentIndex() != -1)
    {
        val = ui->comboBoxMType->currentData().toInt();
    }

    {
        const QSignalBlocker blocker(ui->comboBoxMType);
        ui->comboBoxMType->clear();
        ui->comboBoxMType->addItem(tr("Individual"), static_cast<int>(Document::Individual));
        ui->comboBoxMType->addItem(tr("Multisize"), static_cast<int>(Document::Multisize));
        // The third document File > New can make: a brand's size chart, which opens the chart editor
        // instead of a measurement table.
        ui->comboBoxMType->addItem(tr("Size chart"), static_cast<int>(Document::SizeChart));
    }

    int const index = ui->comboBoxMType->findData(val);
    if (index != -1)
    {
        ui->comboBoxMType->setCurrentIndex(index);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogNewMeasurements::InitUnits()
{
    auto val = static_cast<int>(Unit::Cm);
    if (ui->comboBoxUnit->currentIndex() != -1)
    {
        val = ui->comboBoxUnit->currentData().toInt();
    }

    {
        const QSignalBlocker blocker(ui->comboBoxUnit);
        ui->comboBoxUnit->clear();

        ui->comboBoxUnit->addItem(tr("Centimeters"), static_cast<int>(Unit::Cm));
        ui->comboBoxUnit->addItem(tr("Millimiters"), static_cast<int>(Unit::Mm));
        ui->comboBoxUnit->addItem(tr("Inches"), static_cast<int>(Unit::Inch));

        ui->comboBoxUnit->setCurrentIndex(-1);
    }

    int index = ui->comboBoxUnit->findData(val);
    if (index != -1)
    {
        ui->comboBoxUnit->setCurrentIndex(index);
    }
    else
    {
        index = ui->comboBoxUnit->findData(static_cast<int>(Unit::Cm));
        ui->comboBoxUnit->setCurrentIndex(index);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogNewMeasurements::UpdateUnitState()
{
    // A size chart carries the unit in the chart itself, so asking for one here would be a question
    // with no effect. Only the measurement files need it.
    const bool measurements = SelectedDocument() != Document::SizeChart;
    ui->comboBoxUnit->setEnabled(measurements);
    ui->label_5->setEnabled(measurements);
}
