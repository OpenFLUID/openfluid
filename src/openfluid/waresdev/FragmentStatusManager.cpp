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
 @file FragmentStatusManager.cpp

 @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#include <openfluid/base/FrameworkException.hpp>
#include <openfluid/base/WorkspaceManager.hpp>
#include <openfluid/tools/StringHelpers.hpp>
#include <openfluid/tools/Filesystem.hpp>
#include <openfluid/waresdev/FragmentStatusManager.hpp>
#include <openfluid/config.hpp>


namespace openfluid { namespace waresdev {


FragmentStatusManager::FragmentStatusManager(const openfluid::tools::Path& WorkspacePath, const std::string& WareID, 
                          const std::string& FragmentID, openfluid::ware::WareType WareType, 
                          std::unique_ptr<FragmentStatusListener> Listener, const std::string& Target) :
    m_WorkspacePath(WorkspacePath), m_WareID(WareID), m_FragmentID(FragmentID), m_WareType(WareType), 
    mp_Listener(std::move(Listener)), m_Target(Target)
{

}


// =====================================================================
// =====================================================================


FragmentStatusManager::~FragmentStatusManager()
{

}


// =====================================================================
// =====================================================================


FragmentStatusManager::FragmentStatus 
FragmentStatusManager::statusByFragment(const openfluid::tools::Path& WarePath, 
                                        const openfluid::tools::Path& FragmentPath)
{
  m_Git.fetch(FragmentPath.toGeneric());
  FragmentStatus Status;
  if (m_Target.empty())
  {
    Status.TargetPos = m_Git.getPinnedFragmentPosition(WarePath.toGeneric(), FragmentPath.toGeneric(), true);
  }
  else
  {
    Status.TargetPos = m_Git.getTargetPosition(FragmentPath.toGeneric(), m_Target, true);
  }

  Status.CurrentPos = m_Git.getCurrentPosition(FragmentPath.toGeneric(), m_Git.GIT_POSITION::COMMIT, true);

  // Check commits count between current position and target
  std::string AheadCountOutput = m_Git.getProcessOutputStr(FragmentPath.toGeneric(), 
                                                           {"rev-list", "--count", 
                                                           Status.TargetPos + ".." + Status.CurrentPos},
                                                           "Count commit included in " + Status.CurrentPos + 
                                                           " but not in " + Status.TargetPos);

  std::string BehindCountOutput = m_Git.getProcessOutputStr(FragmentPath.toGeneric(), 
                                                            {"rev-list", "--count",
                                                            Status.CurrentPos + ".." + Status.TargetPos},
                                                            "Count commit included in " + Status.TargetPos + 
                                                            " but not in " + Status.CurrentPos);
  
  Status.AheadCount = std::stoul(AheadCountOutput);
  Status.BehindCount = std::stoul(BehindCountOutput);

  if (Status.AheadCount == 0 && Status.BehindCount == 0)
  {
    Status.Alignment = FragmentAlignment::ALIGNED;
  }
  else if (Status.BehindCount == 0)
  {
    Status.Alignment = FragmentAlignment::AHEAD;
  }
  else if (Status.AheadCount == 0)
  {
    Status.Alignment = FragmentAlignment::BEHIND;
  }
  else
  {
    Status.Alignment = FragmentAlignment::DIVERGED;
  }

  return Status;
}


// =====================================================================
// =====================================================================


std::string FragmentStatusManager::commitInfo(const std::string& Label, const std::string& Pos, 
                                              const std::string& Ref)
{
  std::ostringstream OutStm;
  OutStm << Label << ": " << Pos;
  if (!Ref.empty())
  {
    OutStm << " (" << Ref << ")";
  }

  return OutStm.str();
}


// =====================================================================
// =====================================================================


std::string FragmentStatusManager::getCommitReferences(const std::string& Path, const std::string& CommitHash)
{
  return m_Git.getProcessOutputStr(Path, {"log", "-1", "--format=%D", CommitHash}, "Git commit reference for commit " +
                                   CommitHash + " in " + Path);
}


// =====================================================================
// =====================================================================


void FragmentStatusManager::handleFragmentStatus(const openfluid::tools::Path& WarePath, 
                                                  const openfluid::tools::Path& FragmentPath)
{
  std::string FragmentGitDir = m_Git.getProcessOutputStr(FragmentPath.toGeneric(), {"rev-parse", "--absolute-git-dir"}, 
                                                         "Check absolute git dir for fragment: " + 
                                                         FragmentPath.toGeneric());
  std::string WareModulesDir = WarePath.fromThis(".git").fromThis("modules").toGeneric();
  
  std::string FragmentMode = m_IntegratedMode;
  if (!openfluid::tools::startsWith(FragmentGitDir, WareModulesDir))
  {
    FragmentMode = m_ExternalizedMode;
  }

  mp_Listener->onFragmentStatusStart(FragmentPath.filename() + " (" + FragmentMode + ")");

  FragmentStatus FragStatus = statusByFragment(WarePath, FragmentPath);
  if (FragStatus.Alignment == FragmentStatusManager::FragmentAlignment::ALIGNED)
  {
    mp_Listener->onFragmentStatusEnd(openfluid::base::Listener::Status::OK_STATUS);
  }
  else
  {
    std::vector<std::string> Infos;
    std::string Status;

    if (FragStatus.Alignment == FragmentStatusManager::FragmentAlignment::AHEAD)
    {
      Status = "Ahead by " + std::to_string(FragStatus.AheadCount) + " commit(s)";
    }
    else if (FragStatus.Alignment == FragmentStatusManager::FragmentAlignment::BEHIND)
    {
      Status = "Behind by " + std::to_string(FragStatus.BehindCount) + " commit(s)";
    }
    else
    {
      Status = "Diverged (" + std::to_string(FragStatus.AheadCount) + " commit(s) ahead, " + 
                std::to_string(FragStatus.BehindCount) + " commit(s) behind)";
    }

    Infos.push_back("Status: " + Status);
    Infos.push_back(commitInfo("Current", FragStatus.CurrentPos, 
                    getCommitReferences(FragmentPath.toGeneric(), FragStatus.CurrentPos)));
    Infos.push_back(commitInfo("Target", FragStatus.TargetPos, 
                    getCommitReferences(FragmentPath.toGeneric(), FragStatus.TargetPos)));

    mp_Listener->onFragmentStatusEnd(openfluid::base::Listener::Status::WARNING_STATUS, Infos);
  }
}


// =====================================================================
// =====================================================================


void FragmentStatusManager::statusByWare(const openfluid::tools::Path& WarePath)
{
  const auto FragmentsDir = WarePath.fromThis(openfluid::config::WARESDEV_SRC_DIR)
                                    .fromThis(openfluid::config::WARESDEV_FRAGMENTS_DIR);
  
  const auto FragmentsDirsList = openfluid::tools::Filesystem::findDirectories(FragmentsDir.toGeneric(), true);
  mp_Listener->onWareStatusStart(WarePath.filename());

  if (m_FragmentID == openfluid::config::CHAR_JOKER)
  {
    for (const auto& FragmentDir : FragmentsDirsList)
    {
      handleFragmentStatus(WarePath, FragmentDir);
    }
  }
  else
  {
    const auto FragmentPath = FragmentsDir.fromThis(m_FragmentID);
    if (!FragmentPath.exists())
    {
      throw openfluid::base::FrameworkException("Fragment path does not exists: " + FragmentPath.toGeneric());
    }
    handleFragmentStatus(WarePath, FragmentPath);
  }

  mp_Listener->onWareStatusEnd();
}


// =====================================================================
// =====================================================================


void FragmentStatusManager::processStatus()
{
  try
  {
    std::vector<openfluid::ware::WareType> CheckWareTypes;
    if (m_WareType == openfluid::ware::WareType::UNDEFINED)
    {
      CheckWareTypes = {openfluid::ware::WareType::SIMULATOR, openfluid::ware::WareType::OBSERVER, 
                        openfluid::ware::WareType::BUILDEREXT};
    }
    else
    {
      CheckWareTypes = {m_WareType};
    }
    if (m_WareID == openfluid::config::CHAR_JOKER)
    {
      for (const openfluid::ware::WareType WareType : CheckWareTypes)
      {
        const auto WaresDirStr = openfluid::base::WorkspaceManager::getWaresPath(m_WorkspacePath.toGeneric(), WareType);
        if (!openfluid::tools::Path(WaresDirStr).exists())
        {
          continue;
        }
        else
        {
          mp_Listener->onWareTypeStart(openfluid::ware::stringifyWareType(WareType) + "s");
          const auto WaresDirsList = openfluid::tools::Filesystem::findDirectories(WaresDirStr, true);
          for (const auto& WareDir : WaresDirsList)
          {
            if (!m_Git.isPathGitRepo(WareDir))
            {
              continue;
            }
            statusByWare(WareDir);
          }
        }
        mp_Listener->onWareTypeEnd();
      }
    }
    else
    { 
      for (const openfluid::ware::WareType WareType : CheckWareTypes)
      {
        mp_Listener->onWareTypeStart(openfluid::ware::stringifyWareType(WareType) + "s");
        const auto WarePath = openfluid::base::WorkspaceManager::getWarePath(m_WorkspacePath.toGeneric(), WareType, 
                                                                             m_WareID);
        if (!openfluid::tools::Path(WarePath).exists())
        {
          mp_Listener->onWareTypeEnd();
          continue;
        }
        statusByWare(WarePath);
        mp_Listener->onWareTypeEnd();
      }
    }

    mp_Listener->onStatusEnd();
  }
  catch (const openfluid::base::FrameworkException& FE)
  {
    throw FE;
  }
  catch (const openfluid::utils::GitOperationException& E)
  {
    throw openfluid::base::FrameworkException(E.what());
  }
}


} } // namespaces
