/************************************************************************
 **
 **  @file   vgradedsizespanel.h
 **  @author Valentina project
 **  @date   3 12, 2025
 **
 **  @brief  The dock that holds the graded sizes controls: which size chart columns to stack, the anchor
 **          point they are lined up on, the action that draws them and one line of status.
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

#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include <QtGlobal>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;

/**
 * @brief The VGradedAnchor struct names one candidate point the sizes can be lined up on.
 */
struct VGradedAnchor
{
    quint32 id{0};
    QString name{};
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
    void SetAnchors(const QVector<VGradedAnchor> &anchors, quint32 selected);
    void SetStatus(const QString &message);
    void SetDrawing(bool drawing);

    auto SelectedSizes() const -> QStringList;
    auto AnchorId() const -> quint32;

signals:
    void DrawRequested();
    void ClearRequested();

private slots:
    void SizeToggled();

private:
    Q_DISABLE_COPY_MOVE(VGradedSizesPanel) // NOLINT

    QListWidget *m_sizes{nullptr};
    QComboBox *m_anchor{nullptr};
    QPushButton *m_draw{nullptr};
    QLabel *m_status{nullptr};

    QString m_hint{};
};

#endif // VGRADEDSIZESPANEL_H
