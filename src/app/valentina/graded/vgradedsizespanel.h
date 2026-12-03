/************************************************************************
 **
 **  @file   vgradedsizespanel.h
 **  @author Valentina project
 **  @date   15 6, 2025
 **
 **  @brief  The detail view's dock for the graded stack: which sizes, which pieces, and the point each
 **          piece is lined up on.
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

#ifndef VGRADEDSIZESPANEL_H
#define VGRADEDSIZESPANEL_H

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include <QtGlobal>

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QVBoxLayout;

/**
 * @brief The VGradedAnchor struct names one candidate point the sizes can be lined up on.
 */
struct VGradedAnchor
{
    quint32 id{0};
    QString name{};
};

/**
 * @brief The VGradedPieceChoice struct is one row of the dock: a piece, whether it is graded, the points of
 * that piece the sizes can be lined up on, and the one that is chosen.
 */
struct VGradedPieceChoice
{
    quint32 pieceId{0};
    QString name{};
    QVector<VGradedAnchor> anchors{};
    quint32 selectedAnchor{0};
    bool graded{false};
};

/**
 * @brief The VGradedSizesPanel class is the detail view's dock for the graded stack. It only collects the
 * choice; drawing and evaluating belong to the window that owns the pattern.
 */
class VGradedSizesPanel final : public QWidget
{
    Q_OBJECT // NOLINT

public:
    explicit VGradedSizesPanel(QWidget *parent = nullptr);
    ~VGradedSizesPanel() override = default;

    void SetSizes(const QStringList &sizes, const QString &current, const QStringList &selected);
    void SetPieces(const QVector<VGradedPieceChoice> &pieces);
    void SetStatus(const QString &message);
    void SetDrawing(bool drawing);

    auto SelectedSizes() const -> QStringList;

    /** @brief SelectedPieces the graded pieces and the point each one is lined up on. */
    auto SelectedPieces() const -> QHash<quint32, quint32>;

    /** @brief IncludeInLayout whether the graded sizes go onto the layout sheet as extra details. */
    auto IncludeInLayout() const -> bool;

signals:
    void DrawRequested();
    void ClearRequested();

private slots:
    void SizeToggled();

private:
    Q_DISABLE_COPY_MOVE(VGradedSizesPanel) // NOLINT

    struct Row
    {
        quint32 pieceId{0};
        QCheckBox *check{nullptr};
        QComboBox *anchor{nullptr};
    };

    void ClearRows();

    QListWidget *m_sizes{nullptr};
    QPushButton *m_draw{nullptr};
    QCheckBox *m_layout{nullptr};
    QLabel *m_status{nullptr};
    QVBoxLayout *m_piecesLayout{nullptr};
    QVector<Row> m_rows{};

    QString m_hint{};
};

#endif // VGRADEDSIZESPANEL_H
