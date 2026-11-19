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
 @file GitProxy.cpp

 @author Aline LIBRES <aline.libres@gmail.com>
 @author Jean-Christophe Fabre <jean-christophe.fabre@inra.fr>
 @author Armel THÖNI <armel.thoni@inrae.fr>
 @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#include <openfluid/utils/GitProxy.hpp>
#include <openfluid/utils/ExternalProgram.hpp>
#include <openfluid/utils/Process.hpp>
#include <openfluid/base/InternalLogger.hpp>
#include <openfluid/tools/MiscHelpers.hpp>
#include <openfluid/tools/FilesystemPath.hpp>
#include <openfluid/tools/StringHelpers.hpp>
#include <openfluid/config.hpp>


namespace openfluid { namespace utils {


GitProxy::GitProxy()
{
  findGitProgram();
  m_LocalGitProgram = m_ExecutablePath;  // Hotfix to avoid issues under windows with static var def by child class
}


// =====================================================================
// =====================================================================


GitProxy::~GitProxy()
{

}


// =====================================================================
// =====================================================================


std::string GitProxy::getExecutablePath()
{
  return m_ExecutablePath;
}


// =====================================================================
// =====================================================================


void GitProxy::findGitProgram()
{
  if (m_ExecutablePath.empty())
  {
    m_ExecutablePath = 
      ExternalProgram::getRegisteredProgram(ExternalProgram::RegisteredPrograms::Git).getFullProgramPath();

    if (!m_ExecutablePath.empty())
    {
      Process P(m_ExecutablePath,{"--version"});
      P.run();
      const auto OutLines = P.stdOutLines();

      if (!OutLines.empty() && openfluid::tools::startsWith(OutLines[0],"git version "))
      {
        m_Version = OutLines[0];
        m_Version.erase(0,12);
      }
    }
  }
}


// =====================================================================
// =====================================================================


bool GitProxy::isAvailable()
{
  findGitProgram();

  return (!m_ExecutablePath.empty() && !m_Version.empty());
}


// =====================================================================
// =====================================================================


int callRemoteProcess(openfluid::utils::Process::Command Cmd, std::string Context)
{
  openfluid::utils::Process P(Cmd);
  P.run();
  if (P.getExitCode() == 0)
  {
    openfluid::base::log::debug("Git", Context+" OK");
  }
  else
  {
    openfluid::base::log::debug("Git", Context+" out: "+openfluid::tools::join(P.stdOutLines(), "\n"));
    openfluid::base::log::error("Git", Context+" err: "+openfluid::tools::join(P.stdErrLines(), "\n"));
  }
  return P.getExitCode();
}


// =====================================================================
// =====================================================================


int GitProxy::launchLocalCommand(const std::string& WorkDir, const std::vector<std::string>& Args)
{
  openfluid::utils::Process::Command Cmd
  {
    .Program = m_ExecutablePath,
    .Args = Args,
    .WorkDir = WorkDir
  };

  return callRemoteProcess(Cmd, "git " + openfluid::tools::join(Args, " "));
}


// =====================================================================
// =====================================================================


bool GitProxy::isPathGitRepo(const std::string& Path)
{
  openfluid::utils::Process::Command Cmd{
    .Program = m_ExecutablePath,
    .Args = {"rev-parse", "--is-inside-work-tree"},
    .WorkDir = Path
  };
  return callRemoteProcess(Cmd, "Check if git repo: " + Path) == 0;
}


// =====================================================================
// =====================================================================


const std::string getProcessOutput(openfluid::utils::Process::Command Cmd, const std::string& Context, 
                                   bool OnlyFirstLine = true)
{
  openfluid::utils::Process P(Cmd);
  P.run();
  const auto& OutLines = P.stdOutLines();
  std::string OutLinesOneLine = openfluid::tools::join(OutLines, "\n");
  if (P.getExitCode() == 0 && !OutLines.empty())
  {
    if (OnlyFirstLine)
    {
      return OutLines.front();
    }
    else
    {
      return OutLinesOneLine;
    }
  }
  else
  {
    openfluid::base::log::debug("Git", Context+" out: " + OutLinesOneLine);
    openfluid::base::log::error("Git", Context+" err: " + openfluid::tools::join(P.stdErrLines(), "\n"));
    throw GitOperationException(openfluid::tools::join(P.stdErrLines(), "\n"));
  }
}


// =====================================================================
// =====================================================================


int GitProxy::clone(const std::string& Path, const std::string& URL, const std::string& LocalName)
{
  openfluid::utils::Process::Command Cmd{
    .Program = m_ExecutablePath,
    .Args = {"clone", "--recurse-submodules", URL, LocalName},
    .WorkDir = Path
  };
  return callRemoteProcess(Cmd, "Git clone "+URL+" at "+Path+" as "+LocalName);
}


// =====================================================================
// =====================================================================


const std::string GitProxy::status(const std::string& Path)
{
  if(isPathGitRepo(Path))
  {
    openfluid::utils::Process::Command Cmd{
      .Program = m_ExecutablePath,
      .Args = {"status"},
      .WorkDir = Path
    };

    try
    {
      return getProcessOutput(Cmd, "Git status for " + Path, false);
    }
    catch (const GitOperationException& GitOpEx)
    {
      std::string ErrorMsg = "Error with git status command in path : " + Path + 
                             "-> " + GitOpEx.what();
      throw GitOperationException(ErrorMsg);
    }
  }
  else 
  {
    throw GitOperationException("Path is not a git repository: " + Path);
  }
}


// =====================================================================
// =====================================================================


int GitProxy::fetch(const std::string& Path)
{
  openfluid::utils::Process::Command Cmd{
    .Program = m_ExecutablePath,
    .Args = {"fetch", "--all"},
    .WorkDir = Path
  };
  return callRemoteProcess(Cmd, "Git fetch for " + Path);
}


// =====================================================================
// =====================================================================


const std::string GitProxy::getCurrentPosition(const std::string& Path, GIT_POSITION Mode)
{
  if (Mode == GIT_POSITION::BRANCH && !canGetBranch())
  {
    std::string ErrorMsg = "Error with git branch command: Git version not supported (" + m_Version + ")";
    openfluid::base::log::error("Git", ErrorMsg);
    throw GitOperationException(ErrorMsg);
  }
  std::vector<std::string> Args = {"branch", "--show-current"};
  if (Mode == GIT_POSITION::COMMIT)
  {
    Args = {"rev-parse", "HEAD"}; // returns commit hash
  }
  else if (Mode == GIT_POSITION::TAG)
  {
    Args = {"tag", "--points-at", "HEAD"};
  }
  openfluid::utils::Process::Command Cmd{
    .Program = m_ExecutablePath,
    .Args = Args,
    .WorkDir = Path
  };
  openfluid::utils::Process Process(Cmd);
  Process.run();
  const auto& OutLines = Process.stdOutLines();
  if (Process.getExitCode() == 0 && OutLines.size() > 0)
  {
    return OutLines[0];
  }
  else
  {
    std::string ErrorMsg = "Error with git current position command in path : " + Path;
    openfluid::base::log::error("Git", ErrorMsg);
    for (const auto& L : Process.stdOutLines())
    {
      openfluid::base::log::debug("Git", L);
    }
    for (const auto& L : Process.stdErrLines())
    {
      openfluid::base::log::debug("Git", L);
    }
    throw GitOperationException(ErrorMsg);
  }
}


// =====================================================================
// =====================================================================


const std::string GitProxy::getPinnedFragmentPosition(const std::string& WarePath, const std::string& FragmentPath)
{
  if(isPathGitRepo(WarePath))
  {
    const auto FragmentPathObj = openfluid::tools::Path(FragmentPath);
    std::string FragmentArg = "HEAD:" + FragmentPathObj.filename();
    openfluid::utils::Process::Command Cmd{
      .Program = m_ExecutablePath,
      .Args = {"rev-parse", FragmentArg},
      .WorkDir = WarePath
    };
    
    try
    {
      return getProcessOutput(Cmd, "Git pinned fragment commit for " + FragmentPathObj.filename() + " in " + WarePath);
    }
    catch (const GitOperationException& GitOpEx)
    {
      std::string ErrorMsg = "Error with git pinned fragment commit command in path : " + WarePath;
      throw GitOperationException(ErrorMsg + " -> " + GitOpEx.what());
    }
  }
  else 
  {
    throw GitOperationException("Ware path is not a git repository: " + WarePath);
  }
}


// =====================================================================
// =====================================================================


const std::string GitProxy::getTargetPosition(const std::string& Path, const std::string& Target)
{
  if(isPathGitRepo(Path))
  {
    std::string TargetArg = Target + "^{commit}";
    openfluid::utils::Process::Command Cmd{
      .Program = m_ExecutablePath,
      .Args = {"rev-parse", TargetArg},
      .WorkDir = Path
    };

    try
    {
      return getProcessOutput(Cmd, "Git target position for "+Target+" in " + Path);
    }
    catch (const GitOperationException& GitOpEx)
    {
      std::string ErrorMsg = "Error with git target position command in path : " + Path;
      throw GitOperationException(ErrorMsg + " | " + GitOpEx.what());
    }
  }
  else 
  {
    throw GitOperationException("Path is not a git repository: " + Path);
  }
}


// =====================================================================
// =====================================================================


int GitProxy::setRemote(const std::string RepoPath, const std::string RemoteUrl)
{
  if(isPathGitRepo(RepoPath))
  {
    // already versioned, use 'set-url'
    openfluid::utils::Process::Command Cmd{
      .Program = m_ExecutablePath,
      .Args = {"remote", "set-url", "origin", RemoteUrl},
      .WorkDir = RepoPath
    };
    return callRemoteProcess(Cmd, "Set remote for "+RepoPath);
  }
  else
  {
    // not versioned, use 'git init+git remote add origin'
    openfluid::utils::Process::Command CmdInit{
      .Program = m_ExecutablePath,
      .Args = {"init"},
      .WorkDir = RepoPath
    };
    int InitReturn = callRemoteProcess(CmdInit, "(Add remote context) Init for "+RepoPath);
    if (InitReturn != 0)
    {
      return InitReturn;
    }
    openfluid::utils::Process::Command Cmd{
      .Program = m_ExecutablePath,
      .Args = {"remote", "add", "origin", RemoteUrl},
      .WorkDir = RepoPath
    };
    return callRemoteProcess(Cmd, "Add remote for "+RepoPath);;
  }

}


} } // namespaces
