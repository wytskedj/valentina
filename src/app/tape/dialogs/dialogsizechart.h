/************************************************************************
 **
 **  @file   dialogsizechart.h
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

#ifndef DIALOGSIZECHART_H
#define DIALOGSIZECHART_H

#include <QDialog>
#include <QHash>
#include <QString>

#include "../../../libs/vformat/vsizechart.h"
#include "../../../libs/vmisc/def.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;
class QTableWidgetItem;

/**
 * @brief The DialogSizeChart class edits a brand's size chart: rows of measurements, free-text size
 * headers, and one formula column whose rows are computed from the other rows.
 */
class DialogSizeChart final : public QDialog
{
    Q_OBJECT // NOLINT

public:
    explicit DialogSizeChart(QWidget *parent = nullptr);
    explicit DialogSizeChart(const QString &fileName, QWidget *parent = nullptr);
    ~DialogSizeChart() override = default;

    auto ChartFileName() const -> QString;

    auto OpenChart(const QString &fileName) -> bool;

    static auto DefaultFilter() -> QString;

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void AddRow();
    void RemoveRow();
    void AddSize();
    void RemoveSize();
    // A size column's header is its key, so a rename is a document change like a typed value.
    void RenameSizeColumn(int column);
    void RenameSelectedSize();
    void ItemChanged(QTableWidgetItem *item);
    void Save();
    void SaveAs();
    void CurrentSizeChanged(int index);

private:
    Q_DISABLE_COPY_MOVE(DialogSizeChart) // NOLINT

    enum Column : int
    {
        ColName = 0,
        ColFullName = 1,
        ColFormula = 2,
        ColFirstSize = 3
    };

    QString m_fileName{};
    QScopedPointer<VSizeChart> m_chart{};

    QTableWidget *m_table{nullptr};
    QComboBox *m_sizePreview{nullptr};
    QComboBox *m_units{nullptr};
    QCheckBox *m_readOnly{nullptr};
    QLabel *m_status{nullptr};

    bool m_filling{false};
    bool m_refreshing{false};        // re-entry guard for the computed cells
    QHash<int, QString> m_rowNames{}; // table row to chart row name

    void InitChart();
    void InitControls();
    void FillTable();
    void RefreshComputedCells();
    void RestoreTablePosition(int row, int column, bool hadFocus);
    void UpdateButtonsState();
    void ShowEvaluationStatus(const QString &size);
    auto CurrentSizeHeader(int column) const -> QString;

    auto SaveChart(const QString &fileName) -> bool;
};

#endif // DIALOGSIZECHART_H
