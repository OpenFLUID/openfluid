/*

  This file is part of OpenFLUID software
  Copyright(c) 2021-2026, INRAE


 == GNU General Public License Usage ==

  OpenFLUID is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  OpenFLUID is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with OpenFLUID. If not, see <http://www.gnu.org/licenses/>.


 == Other Usage ==

  Other Usage means a use of OpenFLUID that is inconsistent with the GPL
  license, and requires a written agreement between You and INRA.
  Licensees for Other Usage of OpenFLUID may use this file in accordance
  with the terms contained in the written agreement between You and INRA.

 */

/**
 @file EditableComboDialog.hpp
 @brief A generic dialog to pick an item from a filterable list or type a custom value.

 @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
 */


#ifndef __OPENFLUID_UIWARESDEV_EDITABLECOMBODIALOG_HPP__
#define __OPENFLUID_UIWARESDEV_EDITABLECOMBODIALOG_HPP__


#include <QDialog>
#include <QComboBox>

#include <openfluid/dllexport.hpp>


namespace openfluid { namespace ui { namespace waresdev {


class OPENFLUID_API EditableComboDialog: public QDialog
{
  Q_OBJECT

  private:

    QComboBox* m_Combo;

  public:

    explicit EditableComboDialog(QWidget* Parent, const QString& Title, const QString& Label, 
                                 const QStringList& Items);

    QString selectedText() const;

};


} } } // namespaces


#endif /* __OPENFLUID_UIWARESDEV_EDITABLECOMBODIALOG_HPP__ */
