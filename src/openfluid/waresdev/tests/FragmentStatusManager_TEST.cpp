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
  @file FragmentStatusManager_TEST.cpp

  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#define BOOST_TEST_MAIN
#define BOOST_AUTO_TEST_MAIN
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MODULE unittest_fragmentstatusmanager


#include <fstream>

#include <boost/test/unit_test.hpp>

#include <openfluid/tools/FilesystemPath.hpp>
#include <openfluid/utils/Process.hpp>
#include <openfluid/utils/GitProxy.hpp>
#include <openfluid/waresdev/FragmentStatusManager.hpp>
#include <openfluid/waresdev/DefaultFragmentStatusListener.hpp>
#include <openfluid/base/WorkspaceManager.hpp>
#include <openfluid/config.hpp>

#include "tests-config.hpp"


// =====================================================================
// =====================================================================


openfluid::utils::GitProxy Git;


// =====================================================================
// =====================================================================


openfluid::tools::Path getFragmentRelativePath(const std::string& FragmentID)
{
  return openfluid::tools::Path({openfluid::config::WARESDEV_SRC_DIR, openfluid::config::WARESDEV_FRAGMENTS_DIR, 
                                 FragmentID});
}


// =====================================================================
// =====================================================================


int gitInit(const openfluid::tools::Path& WorkDir)
{
  return Git.launchLocalCommand(WorkDir.toGeneric(), {"init"});
}


// =====================================================================
// =====================================================================


int gitConfig(const openfluid::tools::Path& WorkDir)
{
  return Git.launchLocalCommand(WorkDir.toGeneric(), {"config", "user.email", "you@example.com"}) +
         Git.launchLocalCommand(WorkDir.toGeneric(), {"config", "user.name", "Your name"});
}


// =====================================================================
// =====================================================================


int gitAddSubmodule(const openfluid::tools::Path& WorkDir, const openfluid::tools::Path& FragmentPath,
                    const std::string& FragmentID)
{
  openfluid::tools::Path RelativeFragmentPath = getFragmentRelativePath(FragmentID);
  return Git.launchLocalCommand(WorkDir.toGeneric(), {"-c", "protocol.file.allow=always",
                                   "submodule", "add", FragmentPath.toGeneric(), RelativeFragmentPath.toGeneric()});
}


// =====================================================================
// =====================================================================


int gitCommit(const openfluid::tools::Path& WorkDir, const std::string& Message)
{
  return Git.launchLocalCommand(WorkDir.toGeneric(), {"commit", "-m", Message});
}


// =====================================================================
// =====================================================================


int gitAddFile(const openfluid::tools::Path& WorkDir, const std::string& FileName)
{
  std::ofstream File;
  File.open(WorkDir.fromThis(FileName).toGeneric());
  File.close();

  return Git.launchLocalCommand(WorkDir.toGeneric(), {"add", "-A"});
}


// =====================================================================
// =====================================================================


BOOST_AUTO_TEST_CASE(check_fragment)
{
  auto WorkspacePath = openfluid::tools::Path({CONFIGTESTS_TMP_DIR, "fragment-workspace"});
  auto WaresDevPath = WorkspacePath.fromThis(openfluid::config::WARESDEV_PATH);
  openfluid::base::WorkspaceManager::prepareWorkspace(WorkspacePath.toGeneric());

  std::string SimID = "dummy_repo_with_fragments";
  auto RepoPath = WaresDevPath.fromThis({openfluid::config::SIMULATORS_PATH, SimID});
  // cleaning repo if exists
  RepoPath.removeDirectory();
  RepoPath.makeDirectory();

  std::string FragmentID = "dummy-fragment";
  auto FragmentPath = openfluid::tools::Path({CONFIGTESTS_TMP_DIR, FragmentID});
  FragmentPath.removeDirectory();
  FragmentPath.makeDirectory();

  BOOST_REQUIRE(!Git.isPathGitRepo(RepoPath.toGeneric()));
  BOOST_REQUIRE(!Git.isPathGitRepo(FragmentPath.toGeneric()));

  BOOST_REQUIRE_EQUAL(gitInit(RepoPath), 0);
  BOOST_REQUIRE(Git.isPathGitRepo(RepoPath.toGeneric()));
  std::cout << "Created git repository at " << RepoPath.toGeneric() << std::endl;

  BOOST_REQUIRE_EQUAL(gitInit(FragmentPath), 0);
  BOOST_REQUIRE(Git.isPathGitRepo(FragmentPath.toGeneric()));
  std::cout << "Created fragment git repository at " << FragmentPath.toGeneric() << std::endl;

  BOOST_REQUIRE_EQUAL(gitConfig(RepoPath), 0);
  BOOST_REQUIRE_EQUAL(gitConfig(FragmentPath), 0);

  // Add file and commit in fragment
  BOOST_REQUIRE_EQUAL(gitAddFile(FragmentPath, "a.txt"), 0);
  BOOST_REQUIRE_EQUAL(gitCommit(FragmentPath, "Add of file a"), 0);

  // Add submodule
  BOOST_REQUIRE_EQUAL(gitAddSubmodule(RepoPath, FragmentPath, FragmentID), 0);
  std::cout << "Added submodule " << FragmentPath.toGeneric() << std::endl;

  BOOST_REQUIRE_EQUAL(gitCommit(RepoPath, "Add of fragment"), 0);
  std::cout << "Commit submodule " << FragmentPath.toGeneric() << std::endl;

  openfluid::waresdev::FragmentStatusManager StatusManager(WorkspacePath, SimID, FragmentID, 
                                                           openfluid::ware::WareType::SIMULATOR,
                                              std::make_unique<openfluid::waresdev::DefaultFragmentStatusListener>());
  openfluid::waresdev::FragmentStatusManager::FragmentStatus Status = StatusManager.statusByFragment(RepoPath, 
                                                                                                     FragmentPath);
  // Fragment is aligned
  BOOST_REQUIRE(Status.Alignment == openfluid::waresdev::FragmentStatusManager::FragmentAlignment::ALIGNED);
  BOOST_REQUIRE_EQUAL(Status.AheadCount, 0);
  BOOST_REQUIRE_EQUAL(Status.BehindCount, 0);

  // Update fragment
  BOOST_REQUIRE_EQUAL(gitAddFile(FragmentPath, "b.txt"), 0);
  BOOST_REQUIRE_EQUAL(gitCommit(FragmentPath, "Add of file b"), 0);
  Status = StatusManager.statusByFragment(RepoPath, FragmentPath);
  // Fragment is not aligned
  BOOST_REQUIRE(Status.Alignment != openfluid::waresdev::FragmentStatusManager::FragmentAlignment::ALIGNED);
  BOOST_REQUIRE_EQUAL(Status.AheadCount, 1);
  BOOST_REQUIRE_EQUAL(Status.BehindCount, 0);

  // Clear fragment folder inside repo path
  auto FragmentLocalPath = RepoPath.fromThis(getFragmentRelativePath(FragmentID).toGeneric());
  FragmentLocalPath.removeDirectory();
  FragmentLocalPath.makeDirectory();
  // Redirect the submodule's git to the externalized fragment repo
  {
    std::ofstream GitFile(FragmentLocalPath.fromThis(".git").toGeneric());
    GitFile << "gitdir: " << FragmentPath.fromThis(".git").toGeneric() << "\n";
  }

  BOOST_REQUIRE_EQUAL(gitAddFile(RepoPath, FragmentID), 0);
  BOOST_REQUIRE_EQUAL(gitCommit(RepoPath, "Update of fragment"), 0);
  Status = StatusManager.statusByFragment(RepoPath, FragmentLocalPath);
  // Fragment is aligned again
  BOOST_REQUIRE(Status.Alignment == openfluid::waresdev::FragmentStatusManager::FragmentAlignment::ALIGNED);
  BOOST_REQUIRE_EQUAL(Status.AheadCount, 0);
  BOOST_REQUIRE_EQUAL(Status.BehindCount, 0);

  BOOST_REQUIRE_NO_THROW(StatusManager.processStatus());
}
