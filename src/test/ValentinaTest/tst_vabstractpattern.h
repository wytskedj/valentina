/************************************************************************
 **
 **  @file   tst_vabstractpattern.h
 **  @author Paco Arjonilla <pacoarjonilla(at)yahoo.es>
 **  @date   15 7, 2026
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

#ifndef TST_VABSTRACTPATTERN_H
#define TST_VABSTRACTPATTERN_H

#include <QObject>

class TST_VAbstractPattern : public QObject
{
    Q_OBJECT // NOLINT

public:
    explicit TST_VAbstractPattern(QObject *parent = nullptr);
    ~TST_VAbstractPattern() override = default;

private slots:
    // CancelFormulaDependencyChecks must stop a running dependency-check worker early
    void CancelStopsRunningWorkers();
    // Clear must not let pending workers leak edges into the next document's graph
    void ClearCancelsPendingWorkers();
    void MaxRecordedIdCountsOrphanedNodes();
    void MaxRecordedIdOnEmptyDocumentIsZero();
    void ListExpressionsIncludesBufferFormulas();
    // Increment rename and the "used" check must see every formula attribute the pattern stores
    void ListExpressionsIncludesAllFormulas();
    // Renaming an object must update every piece formula that refers to it
    void RenameObjectUpdatesAllPieceFormulas();
    void ParsePieceOffsetLinesReadsNames();
    // Old patterns: curves must keep their shape when converted to the new attributes
    void IsOldFormatSplineDetection();
    void IsOldFormatSplinePathDetection();
    void ConvertedSplineKeepsShape();
    void ConvertedSplinePathGetsNewAttributes();
    // The size chart a pattern takes its measurements from survives a reload, and a pattern without one reads as empty
    void SizeChartSourceRoundTrip();
    // A chart on a pattern saved before the chart existed drops the old measurement file and lifts the version
    void ChartOnAnOldFormatPatternIsSavedWithIt();
    // The same pattern without a chart keeps its measurement file and its version
    void APatternWithoutAChartKeepsItsMeasurementFile();
    // The pattern the report came from, converted and given the chart, when this machine holds it
    void TheMaintainersOldPatternTakesTheChart();
    // The chart's row hw feeds the measurement the pattern calls @hw, and A3 stands where the chart puts it
    void TheChartFeedsTheCustomMeasurementsThePatternNames();
    // The graded size stack and its anchor point survive a reload, and a pattern without them reads as empty
    void GradedSizesRoundTrip();

    // A piece label filled in by hand survives a save and reload, and the file still validates.
    void PieceLabelFormRoundTrip();
    void AnOldLabelWithAPictureStillOpens();
    // The anchor list must hold real points only; a curve or a stale record must not end the program
    void GradedAnchorCandidatesSkipNonPoints();
    // A 1.2.4 pattern kept the graded stack on the pattern; 1.2.5 moves it to the piece holding the anchor
    void GradedStackMovesToThePiece();

private:
    Q_DISABLE_COPY_MOVE(TST_VAbstractPattern) // NOLINT
};

#endif // TST_VABSTRACTPATTERN_H
