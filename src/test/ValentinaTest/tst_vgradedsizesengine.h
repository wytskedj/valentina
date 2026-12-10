/************************************************************************
 **
 **  @file   tst_vgradedsizesengine.h
 **  @author Valentina project
 **  @date   8 12, 2025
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

#ifndef TST_VGRADEDSIZESENGINE_H
#define TST_VGRADEDSIZESENGINE_H

#include <QObject>

class TST_VGradedSizesEngine : public QObject
{
    Q_OBJECT // NOLINT

public:
    explicit TST_VGradedSizesEngine(QObject *parent = nullptr);

private slots:
    // The pattern's own size is what every other size is laid against, so a chart without it grades nothing.
    void TheOwnColumnIsJudgedFirst();
    // A pattern that carries no column at all is not judged on one.
    void NoColumnMeansNoVerdict();
    // A chosen size the chart cannot fill is still refused, and the own column has to be in order first.
    void AMissingRowIsStillRefused();
};

#endif // TST_VGRADEDSIZESENGINE_H
