/************************************************************************
 **
 **  @file   tst_vgradedsizesoverlay.h
 **  @author Valentina project
 **  @date   3 12, 2025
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

#ifndef TST_VGRADEDSIZESOVERLAY_H
#define TST_VGRADEDSIZESOVERLAY_H

#include <QObject>

class TST_VGradedSizesOverlay : public QObject
{
    Q_OBJECT // NOLINT

public:
    explicit TST_VGradedSizesOverlay(QObject *parent = nullptr);

private slots:
    // The stack is extra lines of the piece: it never takes an event, so no click or drag reaches it.
    void StackTakesNoEvents();
    // It moves exactly when the piece it belongs to moves, and never on its own.
    void StackFollowsThePiece();
    // A set of marks the helper wrote for a size is part of what the stack draws, shifted with its lines.
    void MarksArePartOfTheDrawing();
    // The pattern's own size is drawn by the piece, so a stack of one size alone draws nothing.
    void CurrentSizeAloneDrawsNothing();
    // A stack that has no line for the pattern's own size cannot be lined up at all: it says so and stays empty.
    void NoLineForTheOwnSizeDrawsNoStack();
    // A stack that does have the own size is drawn, so its box is real and its paint puts ink on the page.
    void AStackWithTheOwnSizeIsDrawn();
    // A size draws with the dash the legend gives it: the helper's own order, own size included.
    void StylesFollowTheHelperOrder();
    // The legend explains the outlines, so it stands beside the piece and never on it, and it travels with the piece.
    void LegendSitsBesideThePiece();
    // A scene smaller than the legend still gets it as far out as the scene allows, not centred on the piece.
    void LegendStaysOutOfASceneTooSmallForIt();
};

#endif // TST_VGRADEDSIZESOVERLAY_H
