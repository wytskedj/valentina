/************************************************************************
 **
 **  @file   vsizechartconverter.h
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

#ifndef VSIZECHARTCONVERTER_H
#define VSIZECHARTCONVERTER_H

#include <QCoreApplication>
#include <QHash>
#include <QString>
#include <QtGlobal>

#include "../vmisc/projectversion.h"
#include "vabstractconverter.h"

class VSizeChartConverter final : public VAbstractConverter
{
    Q_DECLARE_TR_FUNCTIONS(VSizeChartConverter) // NOLINT

public:
    explicit VSizeChartConverter(const QString &fileName);
    ~VSizeChartConverter() override = default;

    static const QString SizeChartMaxVerStr;
    static const QString CurrentSchema;
    static constexpr const unsigned SizeChartMinVer = FormatVersion(0, 1, 0);
    static constexpr const unsigned SizeChartMaxVer = FormatVersion(0, 1, 0);

    static auto XSDSchemas() -> QHash<unsigned, QString>;

protected:
    auto MinVer() const -> unsigned override;
    auto MaxVer() const -> unsigned override;

    auto MinVerStr() const -> QString override;
    auto MaxVerStr() const -> QString override;

    void ApplyPatches() override;
    void DowngradeToCurrentMaxVersion() override;
    auto IsReadOnly() const -> bool override;

    auto Schemas() const -> QHash<unsigned, QString> override;

private:
    Q_DISABLE_COPY_MOVE(VSizeChartConverter) // NOLINT
    static const QString SizeChartMinVerStr;
};

//---------------------------------------------------------------------------------------------------------------------
inline auto VSizeChartConverter::MinVer() const -> unsigned
{
    return SizeChartMinVer;
}

//---------------------------------------------------------------------------------------------------------------------
inline auto VSizeChartConverter::MaxVer() const -> unsigned
{
    return SizeChartMaxVer;
}

//---------------------------------------------------------------------------------------------------------------------
inline auto VSizeChartConverter::MinVerStr() const -> QString
{
    return SizeChartMinVerStr;
}

//---------------------------------------------------------------------------------------------------------------------
inline auto VSizeChartConverter::MaxVerStr() const -> QString
{
    return SizeChartMaxVerStr;
}

#endif // VSIZECHARTCONVERTER_H
