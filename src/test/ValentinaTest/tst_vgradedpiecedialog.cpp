/************************************************************************
 **
 **  @file   tst_vgradedpiecedialog.cpp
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

#include "tst_vgradedpiecedialog.h"

#include "../../app/valentina/graded/vgradedpiecedialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QtTest>

namespace
{
//---------------------------------------------------------------------------------------------------------------------
auto ColumnOf(const QCheckBox *box) -> QString
{
    return box->property("gradedSize").toString();
}

//---------------------------------------------------------------------------------------------------------------------
auto SizeBoxes(const VGradedPieceDialog &dialog) -> QVector<QCheckBox *>
{
    QVector<QCheckBox *> boxes;
    const QList<QCheckBox *> all = dialog.findChildren<QCheckBox *>();
    for (QCheckBox *box : all)
    {
        if (not ColumnOf(box).isEmpty())
        {
            boxes.append(box);
        }
    }
    return boxes;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
TST_VGradedPieceDialog::TST_VGradedPieceDialog(QObject *parent)
  : QObject(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
// A box used to store its column under "size", a property QWidget already declares as a QSize, so the write was
// dropped and every box answered with an empty name. The dialog then asked the chart about size "" and refused
// every draw with "Size '' has no value for: ...".
void TST_VGradedPieceDialog::EveryBoxCarriesItsColumn()
{
    const QVector<VGradedAnchor> anchors = {{5, QStringLiteral("A")}};
    VGradedPieceDialog const dialog(QStringLiteral("Detail"), {QStringLiteral("1"), QStringLiteral("2")},
                                    QStringLiteral("1"), {}, anchors, 5, false);

    const QVector<QCheckBox *> boxes = SizeBoxes(dialog);
    QCOMPARE(boxes.size(), 2);

    QStringList columns;
    for (const QCheckBox *box : boxes)
    {
        const QString column = ColumnOf(box);
        QVERIFY2(not column.isEmpty(), "A size box lost its column name.");
        columns.append(column);
    }

    QCOMPARE(columns, (QStringList{QStringLiteral("1"), QStringLiteral("2")}));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedPieceDialog::SelectedSizesKeepsTheColumnNames()
{
    const QVector<VGradedAnchor> anchors = {{5, QStringLiteral("A")}, {11, QStringLiteral("B")}};
    VGradedPieceDialog dialog(QStringLiteral("Detail"), {QStringLiteral("1"), QStringLiteral("2"),
                                                        QStringLiteral("3")},
                              QStringLiteral("1"), {QStringLiteral("2")}, anchors, 11, true);

    // The pattern's own size is ticked and disabled, so it is always part of the stack, in chart order.
    QCOMPARE(dialog.SelectedSizes(), (QStringList{QStringLiteral("1"), QStringLiteral("2")}));
    QVERIFY(not dialog.SelectedSizes().contains(QString()));
    QCOMPARE(dialog.SelectedAnchor(), 11U);
    QVERIFY(dialog.SeamAllowance());
    QVERIFY(not dialog.Cleared());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedPieceDialog::TickingASecondSizeFillsTheStack()
{
    const QVector<VGradedAnchor> anchors = {{5, QStringLiteral("A")}};
    VGradedPieceDialog dialog(QStringLiteral("Detail"), {QStringLiteral("1"), QStringLiteral("2")},
                              QStringLiteral("1"), {}, anchors, 5, false);

    auto *buttons = dialog.findChild<QDialogButtonBox *>();
    QVERIFY(buttons != nullptr);
    QPushButton *ok = buttons->button(QDialogButtonBox::Ok);
    QVERIFY(ok != nullptr);

    // One size alone is not a stack.
    QVERIFY(not ok->isEnabled());
    QCOMPARE(dialog.SelectedSizes(), QStringList{QStringLiteral("1")});

    QCheckBox *second = nullptr;
    const QVector<QCheckBox *> boxes = SizeBoxes(dialog);
    for (QCheckBox *box : boxes)
    {
        if (ColumnOf(box) == QStringLiteral("2"))
        {
            second = box;
        }
    }

    QVERIFY(second != nullptr);
    second->setChecked(true);

    QVERIFY(ok->isEnabled());
    QCOMPARE(dialog.SelectedSizes(), (QStringList{QStringLiteral("1"), QStringLiteral("2")}));

    second->setChecked(false);
    QVERIFY(not ok->isEnabled());
    QCOMPARE(dialog.SelectedSizes(), QStringList{QStringLiteral("1")});
}
