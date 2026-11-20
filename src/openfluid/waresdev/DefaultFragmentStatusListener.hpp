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
  @file DefaultFragmentStatusListener.hpp

  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#ifndef __OPENFLUID_WARESDEV_DEFAULTFRAGMENTSTATUSLISTENER_HPP__
#define __OPENFLUID_WARESDEV_DEFAULTFRAGMENTSTATUSLISTENER_HPP__


#include <iostream>
#include <iomanip>
#include <algorithm>

#include <openfluid/waresdev/FragmentStatusListener.hpp>
#include <openfluid/waresdev/DefaultWareSrcOpsListener.hpp>
#include <openfluid/tools/Console.hpp>


namespace openfluid { namespace waresdev {

class DefaultFragmentStatusListener : public openfluid::waresdev::FragmentStatusListener, 
                                      public DefaultWareSrcOpsListener
{
  public:

    CPPCLASS_DEFAULT_FIVE(DefaultFragmentStatusListener);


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
      std::cout << std::string(m_Currentindent, ' ') << Msg;
      if (NewLine)
      {
        std::cout << std::endl;
      }
    }


    // =====================================================================
    // =====================================================================


    void onWareTypeStart(const std::string& WareType)
    {
      displayMessage(WareType + ":");
      addIndent();
    }


    // =====================================================================
    // =====================================================================


    void onWareTypeEnd()
    { 
      removeIndent();
    }


    // =====================================================================
    // =====================================================================


    void onWareStatusStart(const std::string& WareName)
    { 
      displayMessage("* " + WareName);
      addIndent();
    }


    // =====================================================================
    // =====================================================================


    void onWareStatusEnd()
    { 
      std::cout << std::endl;
      removeIndent();
    }


    // =====================================================================
    // =====================================================================


    void onFragmentStatusStart(const std::string& FragmentName)
    { 
      displayMessage("- " + FragmentName + ":", false);
    }


    // =====================================================================
    // =====================================================================


    void onFragmentStatusEnd(openfluid::base::Listener::Status Status, std::vector<std::string> FragmentInfos)
    { 
      displayStatus(Status);
      addIndent();
      if (m_Verbose)
      {
        for(const auto& Info : FragmentInfos)
        {
          displayMessage("* " + Info);
        }
      }
      removeIndent();
    }


    // =====================================================================
    // =====================================================================


    void onStatusEnd()
    { }

};

} } //namespaces

#endif /* __OPENFLUID_WARESDEV_DEFAULTFRAGMENTSTATUSLISTENER_HPP__ */
