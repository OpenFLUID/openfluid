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
  @file FragmentTasks.cpp

  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#include <algorithm>
#include <fstream>
#include <memory>

#include <openfluid/base/IOListener.hpp>
#include <openfluid/base/Environment.hpp>
#include <openfluid/base/WorkspaceManager.hpp>
#include <openfluid/config.hpp>
#include <openfluid/ware/TypeDefs.hpp>
#include <openfluid/utils/Process.hpp>
#include <openfluid/utils/GitProxy.hpp>
#include <openfluid/tools/Filesystem.hpp>
#include <openfluid/tools/FilesystemPath.hpp>
#include <openfluid/tools/StringHelpers.hpp>
#include <openfluid/tools/IDHelpers.hpp>
#include <openfluid/waresdev/FragmentStatusManager.hpp>

#include "FragmentTasks.hpp"


// =====================================================================
// =====================================================================


int FragmentTasks::processStatus() const
{
  if (!m_Cmd.isOptionActive("ware-id"))
  {
    return error("missing ware ID");
  }

  const auto WareID = m_Cmd.getOptionValue("ware-id");

  if (WareID != openfluid::config::CHAR_JOKER && !openfluid::tools::isValidWareID(WareID))
  {
    return error("invalid ware ID");
  }

  if (!m_Cmd.isOptionActive("fragment-id"))
  {
    return error("missing fragment ID");
  }

  if (!m_Cmd.isOptionActive("workspace"))
  {
    return error("missing workspace path");
  }

  std::string Target = "";
  if (m_Cmd.isOptionActive("target"))
  {
    Target = m_Cmd.getOptionValue("target");
  }
  
  const auto FragmentID = m_Cmd.getOptionValue("fragment-id");
  const auto WorkspacePathStr = m_Cmd.getOptionValue("workspace");

  openfluid::tools::Path WorkspacePath(WorkspacePathStr);
  if (!WorkspacePath.exists() || !WorkspacePath.fromThis(openfluid::config::WORKSPACE_CONFIGFILE).exists())
  {
    return error("invalid workspace path");
  }

  const auto WaresdevPath = WorkspacePath.fromThis(openfluid::config::WARESDEV_PATH);
  if (!WaresdevPath.exists())
  {
    return error("wares-dev folder does not exists or is not accessible in workspace: " + WorkspacePathStr);
  }

  std::string Format = "full";
  if (m_Cmd.isOptionActive("format"))
  {
    Format = m_Cmd.getOptionValue("format");
  }

  if (Format != "full" && Format != "simple")
  {
    return error("unknown format");
  }

  try
  {
    openfluid::waresdev::FragmentStatusManager StatusManager(WaresdevPath, WareID, FragmentID, Target, Format);
    StatusManager.processStatus();

    return 0;
  }
  catch(const openfluid::base::FrameworkException& E)
  {
    return error(E.what());
  }

  return error();
}


// =====================================================================
// =====================================================================


int FragmentTasks::process() const
{
  if (m_Cmd.getName() == "status-fragments")
  {
    return processStatus();
  }
  
  return unknownCommand();
}

