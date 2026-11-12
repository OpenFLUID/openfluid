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
#include <openfluid/tools/StringHelpers.hpp>
#include <openfluid/tools/Filesystem.hpp>
#include <openfluid/waresdev/FragmentStatusManager.hpp>
#include <openfluid/config.hpp>


namespace openfluid { namespace waresdev {


FragmentStatusManager::FragmentStatusManager(const openfluid::tools::Path& WaresdevPath, const std::string& WareID, 
                          const std::string& FragmentID, const std::string& Target, const std::string& Format) :
    m_WaresdevPath(WaresdevPath), m_WareID(WareID), m_FragmentID(FragmentID), 
    m_Target(Target), m_Format(Format)
{

}


// =====================================================================
// =====================================================================


FragmentStatusManager::~FragmentStatusManager()
{

}


// =====================================================================
// =====================================================================


bool FragmentStatusManager::statusByFragment(const openfluid::tools::Path& WarePath, 
                                             const openfluid::tools::Path& FragmentPath)
{
  std::string TargetPosition;
  if (m_Target.empty())
  {
    TargetPosition = m_Git.getPinnedFragmentPosition(WarePath.toGeneric(), FragmentPath.toGeneric());
  }
  else
  {
    TargetPosition = m_Git.getTargetPosition(FragmentPath.toGeneric(), m_Target);
  }

  std::string CurrentPosition = m_Git.getCurrentPosition(FragmentPath.toGeneric(), m_Git.GIT_POSITION::COMMIT);

  return CurrentPosition == TargetPosition; // TODO better check rev-parse --verify ?
}


// =====================================================================
// =====================================================================


void FragmentStatusManager::displayFragmentStatus(const openfluid::tools::Path& WarePath, 
                                                  const openfluid::tools::Path& FragmentPath)
{
  std::cout << "  - " << FragmentPath.filename() << ": ";
  bool Aligned = statusByFragment(WarePath, FragmentPath);
  if (Aligned)
  {
    std::cout << "OK" << std::endl;
  }
  else
  {
    std::cout << "KO" << std::endl;
    if (m_Format == "full")
    {
      m_Git.fetch(FragmentPath.toGeneric());
      std::string Status = m_Git.status(FragmentPath.toGeneric());
      std::cout << "    Status: " << Status << std::endl;
    }
  }
}


// =====================================================================
// =====================================================================


void FragmentStatusManager::statusByWare(const openfluid::tools::Path& WarePath)
{
  const auto FragmentsDir = WarePath.fromThis(openfluid::config::WARESDEV_SRC_DIR)
                                    .fromThis(openfluid::config::WARESDEV_FRAGMENTS_DIR);
  
  const auto FragmentsDirsList = openfluid::tools::Filesystem::findDirectories(FragmentsDir.toGeneric(), true);
  std::cout << "* " << WarePath.filename() << std::endl;

  if (m_FragmentID == openfluid::config::CHAR_JOKER)
  {
    for (const auto& FragmentDir : FragmentsDirsList)
    {
      displayFragmentStatus(WarePath, FragmentDir);
    }
  }
  else
  {
    const auto FragmentPath = FragmentsDir.fromThis(m_FragmentID);
    if (!FragmentPath.exists())
    {
      throw openfluid::base::FrameworkException("Fragment path does not exists: " + FragmentPath.toGeneric());
    }
    displayFragmentStatus(WarePath, FragmentPath);
  }
}


// =====================================================================
// =====================================================================


void FragmentStatusManager::processStatus()
{
  try
  {
    if (m_WareID == openfluid::config::CHAR_JOKER)
    {
      for (const std::string WareType : {"simulators", "observers", "builderexts"})
      {
        const auto WaresDir = m_WaresdevPath.fromThis(WareType);
        if (!WaresDir.exists())
        {
          continue;
        }
        else
        {
          std::cout << WareType << ": " << std::endl;
          const auto WaresDirsList = openfluid::tools::Filesystem::findDirectories(WaresDir.toGeneric(), true);
          for (const auto& WareDir : WaresDirsList)
          {
            if (!m_Git.isPathGitRepo(WareDir))
            {
              continue;
            }
            statusByWare(WareDir);
          }
        }
        std::cout << std::endl;
      }
    }
    else
    {
      const auto WarePath = m_WaresdevPath.fromThis(m_WareID); // TODO Know ware type
      if (!WarePath.exists())
      {
        throw openfluid::base::FrameworkException("Ware path does not exists: " + WarePath.toGeneric());
      }
      statusByWare(WarePath);
    }
  }
  catch (const openfluid::base::FrameworkException& FE)
  {
    //throw FE;
    std::cout << "[ERROR] " << FE.what() << std::endl;
  }
  catch (const openfluid::utils::GitOperationException& E)
  {
    //throw openfluid::base::FrameworkException(E.what());
    std::cout << "[ERROR] " << E.what() << std::endl;
  }
}


} } // namespaces
