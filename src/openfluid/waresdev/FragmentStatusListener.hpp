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
  @file FragmentStatusListener.hpp

  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#ifndef __OPENFLUID_WARESDEV_FRAGMENTSTATUSLISTENER_HPP__
#define __OPENFLUID_WARESDEV_FRAGMENTSTATUSLISTENER_HPP__


#include <openfluid/waresdev/WareSrcOpsListener.hpp>


namespace openfluid { namespace waresdev {


class FragmentStatusListener : virtual public WareSrcOpsListener
{
  protected:

    void addIndent()
    {
      m_Currentindent += m_IndentStep;
    }

    void removeIndent()
    {
      int NewIndent = m_Currentindent - m_IndentStep;
      m_Currentindent = std::max(NewIndent, 0);
    }

    int m_Currentindent = 0;

    int m_IndentStep = 2;

  public:

    CPPCLASS_DEFAULT_FIVE(FragmentStatusListener) 

    virtual void onWareTypeStart(const std::string& /*WareType*/)
    { }

    virtual void onWareTypeEnd()
    { }

    virtual void onWareStatusStart(const std::string& /*WareName*/)
    { }

    virtual void onWareStatusEnd()
    { }

    virtual void onFragmentStatusStart(const std::string& /*FragmentName*/)
    { }

    virtual void onFragmentStatusEnd(openfluid::base::Listener::Status /*Status*/, 
                                     std::vector<std::string> /*FragmentInfos*/ = { })
    { }

    virtual void onStatusEnd()
    { }

};


} } //namespaces


#endif /* __OPENFLUID_WARESDEV_FRAGMENTSTATUSLISTENER_HPP__ */
