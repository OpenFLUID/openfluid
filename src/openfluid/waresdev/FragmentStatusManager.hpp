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
 @file FragmentStatusManager.hpp
 
 @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#ifndef __OPENFLUID_WARESDEV_FRAGMENTSTATUSMANAGER_HPP__
#define __OPENFLUID_WARESDEV_FRAGMENTSTATUSMANAGER_HPP__


#include <string>

#include <openfluid/waresdev/FragmentStatusListener.hpp>
#include <openfluid/tools/FilesystemPath.hpp>
#include <openfluid/utils/GitProxy.hpp>
#include <openfluid/ware/TypeDefs.hpp>
#include <openfluid/dllexport.hpp>


namespace openfluid { namespace waresdev {


/**
  Class to check fragments status
*/
class OPENFLUID_API FragmentStatusManager
{
  private:

    const openfluid::tools::Path m_WorkspacePath;

    const std::string m_WareID;

    const std::string m_FragmentID;

    const openfluid::ware::WareType m_WareType;

    std::unique_ptr<FragmentStatusListener> mp_Listener;

    const std::string m_Target;

    const std::string m_Format;

    openfluid::utils::GitProxy m_Git;

    const std::string m_IntegratedMode = "integrated";

    const std::string m_ExternalizedMode = "externalized";

    std::string commitInfo(const std::string& Label, const std::string& Pos, const std::string& Ref);

  public:

    enum class FragmentAlignment
    {
      ALIGNED,
      AHEAD, // ahead of a target position 
      BEHIND, // behind a target position 
      DIVERGED
    };

    struct FragmentStatus
    {
      FragmentAlignment Alignment;
      std::string CurrentPos; // commit hash
      std::string TargetPos; // commit hash
      unsigned int AheadCount = 0;
      unsigned int BehindCount = 0;
    };

    /**
      Constructs a fragment status manager
      @param[in] WorkspacePath The workspace path to search for the fragments
      @param[in] WareID Ware parent ID of the fragment(s) (Can be '*' to check all wares in WorkspacePath) 
      @param[in] FragmentID Fragment ID to status (Can be '*' to status all fragments from WareID) 
      @param[in] Target Fragment target version (branch, commit hash, tag)
    */
    FragmentStatusManager(const openfluid::tools::Path& WorkspacePath, const std::string& WareID, 
                          const std::string& FragmentID, openfluid::ware::WareType WareType, 
                          std::unique_ptr<FragmentStatusListener> Listener, const std::string& Target = "");

    ~FragmentStatusManager();

    void handleFragmentStatus(const openfluid::tools::Path& WarePath, 
                              const openfluid::tools::Path& FragmentPath);

    std::string getCommitReferences(const std::string& Path, const std::string& CommitHash);

    FragmentStatus statusByFragment(const openfluid::tools::Path& WarePath, 
                                    const openfluid::tools::Path& FragmentPath);

    void statusByWare(const openfluid::tools::Path& WarePath);
    
    void processStatus();

};


} }  // namespaces


#endif /* __OPENFLUID_WARESDEV_FRAGMENTSTATUSMANAGER_HPP__ */
