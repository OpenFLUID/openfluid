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
  @file FragmentStatusUIListener.hpp

  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#ifndef __OPENFLUID_UIWARESDEV_FRAGMENTSTATUSUILISTENER_HPP__
#define __OPENFLUID_UIWARESDEV_FRAGMENTSTATUSUILISTENER_HPP__


#include <iostream>
#include <iomanip>

#include <QObject>

#include <openfluid/waresdev/FragmentStatusListener.hpp>
#include <openfluid/tools/Console.hpp>


namespace openfluid { namespace ui { namespace waresdev {

class FragmentStatusUIListener : public QObject, public openfluid::waresdev::FragmentStatusListener
{
  Q_OBJECT

  private:

    QString m_CurrentMsg;

    bool m_Verbose = false;

    bool m_UniqueFragment = false;

    unsigned int m_StatusFailCount = 0;

    unsigned int m_TotalFragmentCount = 0;

  signals:

    void finished(bool, QString Message);

    void info(QString Status);

  public:

    FragmentStatusUIListener(bool UniqueFragment) : m_UniqueFragment(UniqueFragment)
    { }

    CPPCLASS_DEFAULT_FIVE(FragmentStatusUIListener);


    // =====================================================================
    // =====================================================================


    void setVerbose(bool Enabled)
    {
      m_Verbose = Enabled;
    }


    // =====================================================================
    // =====================================================================


    void displayMessage(const std::string& Msg, bool NewLine=true)
    {
      m_CurrentMsg += QString::fromStdString(std::string(m_Currentindent, ' ') + Msg);
      if (NewLine)
      {
        m_CurrentMsg += "\n";
      }
    }


    // =====================================================================
    // =====================================================================


    void displayStatus(const openfluid::base::Listener::Status& Status, bool NewLine=true)
    {
      m_CurrentMsg += " ";

      switch (Status)
      {
        case openfluid::base::Listener::Status::ERROR_STATUS :
          m_CurrentMsg += "[Error]";
          break;
        case openfluid::base::Listener::Status::OK_STATUS :
          m_CurrentMsg += "[OK]";
          break;
        case openfluid::base::Listener::Status::WARNING_STATUS :
          m_CurrentMsg += "[Warning]";
          break;
      }
      if (NewLine)
      {
        m_CurrentMsg += "\n";
      }
    };


    // =====================================================================
    // =====================================================================


    void onWareTypeStart(const std::string& /*WareType*/)
    {

    }


    // =====================================================================
    // =====================================================================


    void onWareTypeEnd()
    { 

    }


    // =====================================================================
    // =====================================================================


    void onWareStatusStart(const std::string& /*WareName*/)
    { 

    }


    // =====================================================================
    // =====================================================================


    void onWareStatusEnd()
    { 

    }


    // =====================================================================
    // =====================================================================


    void onFragmentStatusStart(const std::string& FragmentName)
    { 
      m_TotalFragmentCount++;
      displayMessage("- " + FragmentName + ":", false);
    }


    // =====================================================================
    // =====================================================================


    void onFragmentStatusEnd(openfluid::base::Listener::Status Status, std::vector<std::string> FragmentInfos)
    { 
      displayStatus(Status, FragmentInfos.size() > 0);
      addIndent();
      if (m_Verbose)
      {
        for(auto it = FragmentInfos.cbegin(); it != FragmentInfos.cend(); ++it)
        {
          displayMessage("* " + *it, std::next(it) != FragmentInfos.cend());
        }
      }
      removeIndent();
      
      emit info(m_CurrentMsg);
      m_CurrentMsg = "";

      if (Status != openfluid::base::Listener::Status::OK_STATUS)
      {
        m_StatusFailCount++;
      }
    }


    // =====================================================================
    // =====================================================================


    void onStatusEnd()
    {
      if (m_StatusFailCount == 0)
      {
        if (m_UniqueFragment)
        {
          emit finished(true, tr("Fragment is aligned with defined target"));
        }
        else
        {
          emit finished(true, tr("All fragments are aligned with defined target"));
        }
      }
      else
      {
        emit finished(false, tr("%1 of %2 fragment(s) not aligned with the defined target")
                              .arg(m_StatusFailCount)
                              .arg(m_TotalFragmentCount));
      }
     
      m_CurrentMsg = "";
      m_TotalFragmentCount = 0;
      m_StatusFailCount = 0;
    }

};

} } } //namespaces

#endif /* __OPENFLUID_UIWARESDEV_FRAGMENTSTATUSUILISTENER_HPP__ */
