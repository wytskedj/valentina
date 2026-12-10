/************************************************************************
 **
 **  @file   vgradedpiecedialog.h
 **  @author Valentina project
 **  @date   3 12, 2025
 **
 **  @brief  The dialog behind "Grade..." in a detail's own context menu: which size chart columns this
 **          piece is graded in, the point of the piece they are lined up on, and whether the stack draws a
 **          seam allowance.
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

#ifndef VGRADEDPIECEDIALOG_H
#define VGRADEDPIECEDIALOG_H

#include <QDialog>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QPushButton;

/**
 * @brief The VGradedAnchor struct is one point of the piece that the stack can be lined up on.
 */
struct VGradedAnchor
{
    quint32 id{0};
    QString name{};
};

/**
 * @brief The VGradedPieceDialog class asks for one piece's grading: the size chart columns to stack, the point
 * of the piece they line up on, and whether the seam allowance is drawn with them.
 *
 * The pattern's own size is always part of the stack, because it is the outline the others are laid against, so
 * its box is shown ticked and disabled. OK stays disabled until at least one other size is ticked.
 */
class VGradedPieceDialog final : public QDialog
{
    Q_OBJECT // NOLINT

public:
    VGradedPieceDialog(const QString &pieceName, const QStringList &sizes, const QString &currentSize,
                       const QStringList &selectedSizes, const QVector<VGradedAnchor> &anchors, quint32 anchorId,
                       bool seamAllowance, QWidget *parent = nullptr);
    ~VGradedPieceDialog() override = default;

    /** @brief SelectedSizes the ticked columns, the pattern's own size included. */
    auto SelectedSizes() const -> QStringList;

    auto SelectedAnchor() const -> quint32;

    auto SeamAllowance() const -> bool;

    /** @brief Cleared true when the person asked for the grading to be removed instead. */
    auto Cleared() const -> bool;

private:
    Q_DISABLE_COPY_MOVE(VGradedPieceDialog) // NOLINT

    /** @brief GradedSizeProperty names the column on a size box. QWidget already owns a "size" property. */
    static constexpr auto GradedSizeProperty = "gradedSize";

    QVector<QCheckBox *> m_boxes{};
    QStringList m_sizes{};
    QString m_currentSize{};
    QComboBox *m_anchor{nullptr};
    QCheckBox *m_allowance{nullptr};
    QDialogButtonBox *m_buttons{nullptr};
    bool m_cleared{false};

    void UpdateOkState();
};

#endif // VGRADEDPIECEDIALOG_H
