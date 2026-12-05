/************************************************************************
 **
 **  @file   tst_vsizechart.h
 **  @author Valentina project
 **  @date   24 5, 2025
 **
 **  @brief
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

#ifndef TST_VSIZECHART_H
#define TST_VSIZECHART_H

#include <QObject>

class TST_VSizeChart : public QObject
{
    Q_OBJECT // NOLINT

public:
    explicit TST_VSizeChart(QObject *parent = nullptr);

private slots:
    void RoundTrip();
    void FormulaChain();
    void FormulaCycle();
    void UnknownName();
    void RejectsUndeclaredSize();
    void RejectsDuplicateName();
    void ApplyColumnConvertsUnits();
    // A pattern formula has to resolve against the values a chosen column put in the container
    void FormulaResolvesInPatternContainer();
    // Opening through the converter is the GUI path; a current-version file has to pass it
    void ConverterOpensCurrentVersion();
    void MeasurementFilesStillOpen();
    // Grading judges only the rows the chart declares: a pattern holds far more measurements than a chart has.
    void MissingRowsIgnoresUndeclaredMeasurements();
    // A row of the chart without a value for the chosen size is still an error, and it names the row.
    void MissingRowsNamesAnEmptyCell();
};

#endif // TST_VSIZECHART_H
