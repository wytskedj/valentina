/************************************************************************
 **
 **  @file   vsizechartconverter.cpp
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

#include "vsizechartconverter.h"

#include <QDomElement>
#include <QString>

#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
#include "../vmisc/compatibility.h"
#endif

using namespace Qt::Literals::StringLiterals;

/*
 * Version rules:
 * 1. Version have three parts "major.minor.patch";
 * 2. major part only for stable releases;
 * 3. minor - 10 or more patch changes, or one big change;
 * 4. patch - little change.
 */

const QString VSizeChartConverter::SizeChartMinVerStr = QStringLiteral("0.1.0");
const QString VSizeChartConverter::SizeChartMaxVerStr = QStringLiteral("0.1.0");
const QString VSizeChartConverter::CurrentSchema = QStringLiteral("://schema/size_chart/v0.1.0.xsd");

// VSizeChartConverter::SizeChartMinVer; // <== DON'T FORGET TO UPDATE TOO!!!!
// VSizeChartConverter::SizeChartMaxVer; // <== DON'T FORGET TO UPDATE TOO!!!!

//---------------------------------------------------------------------------------------------------------------------
VSizeChartConverter::VSizeChartConverter(const QString &fileName)
  : VAbstractConverter(fileName)
{
    m_ver = GetFormatVersion(GetFormatVersionStr());
    ValidateInputFile(CurrentSchema);
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChartConverter::XSDSchemas() -> QHash<unsigned int, QString>
{
    static auto schemas = QHash<unsigned, QString>{
        std::make_pair(FormatVersion(0, 1, 0), CurrentSchema),
    };

    return schemas;
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChartConverter::ApplyPatches()
{
    switch (m_ver)
    {
        case FormatVersion(0, 1, 0):
            ValidateXML(CurrentSchema);
            break;
        default:
            InvalidVersion(m_ver);
            break;
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChartConverter::DowngradeToCurrentMaxVersion()
{
    SetVersion(SizeChartMaxVerStr);
    Save();
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChartConverter::IsReadOnly() const -> bool
{
    // Check if attribute read-only was not changed in file format
    Q_STATIC_ASSERT_X(VSizeChartConverter::SizeChartMaxVer == FormatVersion(0, 1, 0), "Check attribute read-only.");

    return UniqueTagText(QStringLiteral("read-only"), QStringLiteral("false")) == QStringLiteral("true");
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChartConverter::Schemas() const -> QHash<unsigned int, QString>
{
    return XSDSchemas();
}
