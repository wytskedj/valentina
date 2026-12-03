/************************************************************************
 **
 **  @file   tst_vgradedpiecedialog.h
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

#ifndef TST_VGRADEDPIECEDIALOG_H
#define TST_VGRADEDPIECEDIALOG_H

#include <QObject>

class TST_VGradedPieceDialog : public QObject
{
    Q_OBJECT // NOLINT

public:
    explicit TST_VGradedPieceDialog(QObject *parent = nullptr);

private slots:
    // The dialog carries the size column on each box; a name QWidget already owns swallows the value.
    void EveryBoxCarriesItsColumn();
    // The stack is reported in chart order, with the pattern's own size always in it.
    void SelectedSizesKeepsTheColumnNames();
    // OK waits for a second size, and the moment one is ticked the stack reports both.
    void TickingASecondSizeFillsTheStack();
};

#endif // TST_VGRADEDPIECEDIALOG_H
