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
 @file EditableComboDialog.cpp

 @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#include <QComboBox>
#include <QCompleter>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <openfluid/ui/waresdev/EditableComboDialog.hpp>


namespace openfluid { namespace ui { namespace waresdev {


// =====================================================================
// =====================================================================


EditableComboDialog::EditableComboDialog(QWidget* Parent, const QString& Title, const QString& Label,
                                         const QStringList& Items) :
  QDialog(Parent)
{
  setWindowTitle(Title);
  setMinimumWidth(350);

  QLabel* LabelWidget = new QLabel(Label);

  m_Combo = new QComboBox();
  m_Combo->setEditable(true);
  m_Combo->setInsertPolicy(QComboBox::NoInsert);
  m_Combo->addItems(Items);
  m_Combo->setCurrentIndex(-1);

  QCompleter* Completer = new QCompleter(Items, m_Combo);
  Completer->setCaseSensitivity(Qt::CaseInsensitive);
  Completer->setFilterMode(Qt::MatchContains);
  Completer->setCompletionMode(QCompleter::PopupCompletion);
  m_Combo->setCompleter(Completer);

  QPushButton* OkBtn = new QPushButton(tr("OK"));
  QPushButton* CancelBtn = new QPushButton(tr("Cancel"));
  OkBtn->setDefault(true);
  OkBtn->setEnabled(false);

  connect(m_Combo->lineEdit(), &QLineEdit::textChanged, OkBtn, [OkBtn](const QString& Text)
  {
    OkBtn->setEnabled(!Text.isEmpty());
  });

  QVBoxLayout* MainLayout = new QVBoxLayout(this);
  MainLayout->addWidget(LabelWidget);
  MainLayout->addWidget(m_Combo);

  QHBoxLayout* BtnLayout = new QHBoxLayout();
  BtnLayout->addStretch();
  BtnLayout->addWidget(OkBtn);
  BtnLayout->addWidget(CancelBtn);
  MainLayout->addLayout(BtnLayout);

  connect(OkBtn, &QPushButton::clicked, this, &QDialog::accept);
  connect(CancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}


// =====================================================================
// =====================================================================


QString EditableComboDialog::selectedText() const
{
  return m_Combo->currentText();
}


// =====================================================================
// =====================================================================


} } } // namespaces
