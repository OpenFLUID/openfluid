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
  @file WareTasks.cpp

  @author Jean-Christophe FABRE <jean-christophe.fabre@inrae.fr>
  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#include <algorithm>
#include <fstream>
#include <memory>

#include <openfluid/base/IOListener.hpp>
#include <openfluid/base/Environment.hpp>
#include <openfluid/base/WorkspaceManager.hpp>
#include <openfluid/config.hpp>
#include <openfluid/fluidx/FluidXIO.hpp>
#include <openfluid/ware/TypeDefs.hpp>
#include <openfluid/waresdev/WareSrcFactory.hpp>
#include <openfluid/waresdev/GhostsHelpers.hpp>
#include <openfluid/waresdev/WareSetManager.hpp>
#include <openfluid/waresdev/SimulatorSignatureSerializer.hpp>
#include <openfluid/waresdev/ObserverSignatureSerializer.hpp>
#include <openfluid/waresdev/BuilderextSignatureSerializer.hpp>
#include <openfluid/waresdev/WareSrcMigrator.hpp>
#include <openfluid/waresdev/WareSrcChecker.hpp>
#include <openfluid/waresdev/WareSrcDocalyzer.hpp>
#include <openfluid/waresdev/WareSrcHelpers.hpp>
#include <openfluid/waresdev/FragmentStatusManager.hpp>
#include <openfluid/waresdev/DefaultFragmentStatusListener.hpp>
#include <openfluid/utils/Process.hpp>
#include <openfluid/utils/CMakeProxy.hpp>
#include <openfluid/utils/GitProxy.hpp>
#include <openfluid/tools/Filesystem.hpp>
#include <openfluid/tools/FilesystemPath.hpp>
#include <openfluid/tools/StringHelpers.hpp>
#include <openfluid/tools/IDHelpers.hpp>
#include <openfluid/thirdparty/JSON.hpp>

#include "WareTasks.hpp"
#include "DefaultMigrationListener.hpp"
#include "DefaultDocalyzeListener.hpp"


void WareTasks::postWareCreation(const std::string& WarePath) const
{
  std::cout << "Ware successfully created at path " << WarePath << std::endl;
  if (m_Cmd.isOptionActive("set-remote"))
  {
    if (!openfluid::utils::GitProxy::isAvailable() || openfluid::utils::GitProxy::setRemote(WarePath, 
                                                       m_Cmd.getOptionValue("set-remote")) != 0)
    {
      std::cout << "A warning was issued during ware creation, check OpenFLUID log file for details." << std::endl;
      openfluid::base::log::warning("Ware creation", "set-remote failed");
    }
  }
}


// =====================================================================
// =====================================================================


int WareTasks::processCreate() const
{
  if (!m_Cmd.isOptionActive("id"))
  {
    return error("missing ware ID");
  }
  
  const auto ID = m_Cmd.getOptionValue("id");

  if (!openfluid::tools::isValidWareID(ID))
  {
    return error("invalid ware ID");
  }

  const auto ParentPath = (m_Cmd.getOptionValue("parent-path").empty() ? openfluid::tools::Filesystem::currentPath() : 
                                                                          m_Cmd.getOptionValue("parent-path"));

  openfluid::waresdev::WareSrcFactory::Configuration Config;
  Config.WithParamsUI = m_Cmd.isOptionActive("with-paramsui");
  Config.ParamsUIClassName = (m_Cmd.getOptionValue("paramsui-class").empty() ? Config.ParamsUIClassName : 
                                                                               m_Cmd.getOptionValue("paramsui-class"));

  Config.MainClassName = (m_Cmd.getOptionValue("main-class").empty() ? Config.MainClassName : 
                                                                           m_Cmd.getOptionValue("main-class"));

  if (m_Cmd.isOptionActive("from"))
  {
    const std::string ReferenceWarePath = m_Cmd.getOptionValue("from");
    if (!openfluid::tools::Path(ReferenceWarePath).exists() || (
          !openfluid::tools::Path(ReferenceWarePath).fromThis(openfluid::config::WARESDEV_WAREMETA_FILE).exists() && 
          !openfluid::tools::Path(ReferenceWarePath).fromThis(openfluid::config::WARESDEV_WARESHUB_FILE).exists()))
    {
      return error("invalid reference ware path");
    }
    try
    {
      const std::string WarePath = openfluid::waresdev::WareSrcFactory::duplicateWare(ID, ParentPath, 
                                                                                    m_Cmd.getOptionValue("from"), 
                                                                                    m_Cmd.isOptionActive("accept-all"));
      postWareCreation(WarePath);
      return 0;
    }
    catch(const std::exception& e)
    {
      return error(e.what());
    }
  }

  if (!m_Cmd.isOptionActive("type"))
  {
    return error("missing ware type");
  }
  const auto TypeStr = m_Cmd.getOptionValue("type");

  if (TypeStr == "simulator")
  {
    openfluid::ware::SimulatorSignature Sign;
    Sign.ID = ID;
    try
    {
      const std::string WarePath = openfluid::waresdev::WareSrcFactory::createSimulator(Sign,Config,ParentPath);
      postWareCreation(WarePath);
      return 0;
    }
    catch(const openfluid::base::FrameworkException& E)
    {
      return error("problem occurred during creation of simulator sources. " + std::string(E.what()));
    }
  }
  else if (TypeStr == "observer")
  {
    openfluid::ware::ObserverSignature Sign;
    Sign.ID = ID;
    try
    {
      const std::string WarePath = openfluid::waresdev::WareSrcFactory::createObserver(Sign,Config,ParentPath);
      postWareCreation(WarePath);
      return 0;
    }
    catch(const openfluid::base::FrameworkException& E)
    {
      return error("problem occurred during creation of observer sources. " + std::string(E.what()));
    }
  }
  else if (TypeStr == "builderext")
  {
    openfluid::builderext::BuilderExtensionSignature Sign;
    Sign.ID = ID;

    // Mode
    Sign.Mode = openfluid::builderext::ExtensionMode::MODAL;
    auto Mode = m_Cmd.getOptionValue("bext-mode");

    if (Mode == "modeless")
    {
      Sign.Mode = openfluid::builderext::ExtensionMode::MODELESS;
    }
    else if (Mode == "workspace")
    {
      Sign.Mode = openfluid::builderext::ExtensionMode::WORKSPACE;
    }

    // Category
    Sign.Category = openfluid::builderext::ExtensionCategory::OTHER;
    auto Cat = m_Cmd.getOptionValue("bext-category");

    if (Cat == "spatial")
    {
      Sign.Category = openfluid::builderext::ExtensionCategory::SPATIAL;
    }
    else if (Cat == "model")
    {
      Sign.Category = openfluid::builderext::ExtensionCategory::MODEL;
    }
    if (Cat == "results")
    {
      Sign.Category = openfluid::builderext::ExtensionCategory::RESULTS;
    }

    // MenuText
    Sign.MenuText = (m_Cmd.getOptionValue("bext-menutext").empty() ? 
                     "NewExtension" : m_Cmd.getOptionValue("bext-menutext"));

    try
    {
      const std::string WarePath = openfluid::waresdev::WareSrcFactory::createBuilderext(Sign,Config,ParentPath);
      postWareCreation(WarePath);
      return 0;
    }
    catch(const openfluid::base::FrameworkException& E)
    {
      return error("problem occurred during creation of builder-extension sources. " + std::string(E.what()));
    }
  }
  else
  {
    return error("unknown ware type");
  }

  return error();
}


// =====================================================================
// =====================================================================


int WareTasks::processImport() const
{
  const auto ParentPath = (m_Cmd.getOptionValue("parent-path").empty() ? openfluid::tools::Filesystem::currentPath() : 
                                                                          m_Cmd.getOptionValue("parent-path"));

  std::string ID = m_Cmd.getOptionValue("id");
  std::string SourceType = "hub";
  std::string SourceURL = "";
  std::string WareType = "";

  if (m_Cmd.isOptionActive("hub") && m_Cmd.isOptionActive("git"))
  {
    return error("extra remote URL: --git=<url> or --hub[=<url>] must be provided, not both");
  }
  if (m_Cmd.isOptionActive("git"))
  {
    SourceType = "git";
    SourceURL = m_Cmd.getOptionValue("git");
    if (m_Cmd.isOptionActive("id"))
    { 
      ID = m_Cmd.getOptionValue("id");
      if (!openfluid::tools::isValidWareID(ID))
      {
        return error("invalid ware ID");
      }
    }
  }
  else if (m_Cmd.isOptionActive("hub"))
  {
    if (!m_Cmd.isOptionActive("id"))
    {
      return error("missing ware ID");
    }
    ID = m_Cmd.getOptionValue("id");

    if (!openfluid::tools::isValidWareID(ID))
    {
      return error("invalid ware ID");
    }
    if (!m_Cmd.isOptionActive("type"))
    {
      return error("missing ware type");
    }
    SourceURL = m_Cmd.getOptionValue("hub");
    WareType = m_Cmd.getOptionValue("type");
    std::vector<std::string> ValidWareTypes = {"simulator", "observer", "builderext"};
    if(std::find(ValidWareTypes.begin(), ValidWareTypes.end(), WareType) == ValidWareTypes.end())
    {
      return error("invalid ware type");
    }
  }
  else
  {
    return error("remote URL missing: --git=<url> or --hub[=<url>] must be provided");
  }
  if (openfluid::waresdev::cloneWare(SourceURL, SourceType, ParentPath, ID, WareType) != 0)
  {
    return error("Error while cloning ware");
  }
  return success("Ware import successfully completed");
}


// =====================================================================
// =====================================================================


#define RETURN_ERROR_OR_PRINT(M)                      \
{                                          \
  if (IsStrict) \
  { \
    WareSetMgr.displayStatus(); \
    return error(M); \
  } \
  else \
  { \
    openfluid::tools::Console::setErrorColor(); \
    std::cout << M; \
    openfluid::tools::Console::resetAttributes(); \
    std::cout << std::endl; \
    openfluid::base::log::error("Wareset setup", M); \
    Problems++; \
  } \
}


// =====================================================================
// =====================================================================


int WareTasks::processSetupWareset() const
{
  unsigned int Problems = 0;

  const auto WorkPathStr = (m_Cmd.getOptionValue("userdata-path").empty() ? 
                                openfluid::tools::Filesystem::currentPath() : m_Cmd.getOptionValue("userdata-path"));
  const auto WorkspaceStr = (m_Cmd.getOptionValue("workspace").empty() ? 
                                openfluid::config::WORKSPACE_PATH : m_Cmd.getOptionValue("workspace"));

  std::string WaresOrigin = m_Cmd.getOptionValue("wares-origin");
  std::string SetOption = m_Cmd.getOptionValue("set");

  bool IsStrict = !m_Cmd.isOptionActive("tolerant");
  bool CanOverwrite = m_Cmd.isOptionActive("overwrite");
  
  // set source is deduced from name, starting with http means a wareset distant resource
  std::string WaresetSourceType = "dataset";
  std::string WareSourceType = "local";
  
  if (SetOption.empty())
  {
    return error("Set URL or path required");
  }
  if ((SetOption.size() > 4 && SetOption.substr(0,4) == "http") || SetOption.find("/") == std::string::npos)
  {
    WaresetSourceType = "hub";
  }
  else if (SetOption.size() > 10 && SetOption.substr(SetOption.length()-10, 10) == "-lock.json")
  {
    WaresetSourceType = "lockfile";
  }
  else if (SetOption.size() > 4 && SetOption.substr(SetOption.length()-4, 4) == ".txt")
  {
    WaresetSourceType = "listfile";
  }

  if (WaresOrigin.size() > 4 && WaresOrigin.substr(0,4) == "http")
  {
    WareSourceType = "remote";
  }

  openfluid::base::log::info("Wareset setup", "** Setup triggered with set "+SetOption+" **");
  std::string ID = "wareset";

  std::string WaresetName;
  std::string WaresetListJson;
  std::map<std::string, std::map<std::string, std::string>> WareStatus;
  openfluid::waresdev::WareSetManager WareSetMgr;

  try
  {
    WareSetMgr = openfluid::waresdev::WareSetManager(WareSourceType, WaresetSourceType, SetOption, WaresOrigin, ID);
  } 
  catch(openfluid::base::FrameworkException& E)
  {
    return error("Wareset initializing failed. "+std::string(E.what()));
  }
  
  // 0- Setup userdata
  std::cout << "Setup userdata at " << WorkPathStr << std::endl;
  
  openfluid::tools::Path WorkPath(WorkPathStr);
  if (!WorkPath.exists())
  {
    std::error_code ErrorCode;
    if (!WorkPath.makeDirectory("", ErrorCode))
    {
      return error("Userdata creation failed: "+ErrorCode.message());
    }
  }
  else if (!CanOverwrite)
  {
    return error("Destination already exists");
  }

  if (!WorkPath.exists(WorkspaceStr))
  {
    std::error_code ErrorCode;
    if (!WorkPath.makeDirectory(WorkspaceStr, ErrorCode))
    {
      return error("Workspace creation failed: "+ErrorCode.message());
    }
  }
  else if (!CanOverwrite)
  {
    return error("Workspace already exists");
  }
  openfluid::base::WorkspaceManager::prepareWorkspace(WorkPath.fromThis(WorkspaceStr).toGeneric());
  
  // 1- Fetching wares 
  std::string WareSourceURL = WaresOrigin;
  
  unsigned int JobsNbr = openfluid::base::Environment::getIdealJobsCount();

  if (m_Cmd.isOptionActive("jobs") && !m_Cmd.getOptionValue("jobs").empty())
  {
    JobsNbr = std::stoi(m_Cmd.getOptionValue("jobs"));
  }
  bool NoBuild = m_Cmd.isOptionActive("no-build");
  bool BuildTogether = m_Cmd.isOptionActive("multi-builds");
  try
  {
    WareSetMgr.scaffoldWareset(WorkPathStr, WareSourceURL, WorkspaceStr, IsStrict, 
                  NoBuild, JobsNbr, BuildTogether, CanOverwrite);
  }
  catch (openfluid::base::FrameworkException& E)
  {
    WareSetMgr.displayStatus();
    return error(E.what());
  }
  
  if (NoBuild)
  {
    std::cout << "Skipping build based on option." << std::endl;
  }
  else
  {
    if (m_Cmd.isOptionActive("run"))
    {
      if (WaresetSourceType == "dataset")
      {
        // run simulation
        std::cout << "Running dataset..." << std::endl;
        openfluid::utils::Process::Environment Env;
        Env.Vars["OPENFLUID_USERDATA_PATH"] = WorkPathStr;
        int ReturnCode = openfluid::utils::Process::system(
          openfluid::tools::Filesystem::joinPath({openfluid::base::Environment::getInstallPrefix(),
                                                  openfluid::config::INSTALL_BIN_PATH,
                                                  openfluid::base::Environment::getBinName()}), 
          {"run", SetOption, openfluid::tools::Filesystem::joinPath({WorkPathStr, "OUT"}), "-s"}, Env);
          std::cout << "--- End of simulation output ---" << std::endl;
        if (ReturnCode == 0)
        {
          WareSetMgr.setStatus(openfluid::waresdev::MULTIBUILD_STR, "run", openfluid::waresdev::OK_STRING);
        }
        else
        {
          WareSetMgr.setStatus(openfluid::waresdev::MULTIBUILD_STR, "run", openfluid::waresdev::KO_STRING);
          RETURN_ERROR_OR_PRINT("Simulation error (return code: "+std::to_string(ReturnCode)+")");  
        }
      }
      else
      {
        RETURN_ERROR_OR_PRINT("Can't run simulation since set provided is not a dataset");
      }
    }
    else
    {
      std::cout << std::endl;
      std::cout << "A simulation can be launched using this setup by adjusting and launching following command:" << 
                   std::endl;
      std::cout << "OPENFLUID_USERDATA_PATH="+WorkPathStr+" ";
      std::cout << openfluid::tools::Filesystem::joinPath({openfluid::base::Environment::getInstallPrefix(),
                                                  openfluid::config::INSTALL_BIN_PATH,
                                                  openfluid::base::Environment::getBinName()});
      std::string INLocation = "</path/to/IN>";
      if (SetOption.find("IN") != SetOption.npos)
      {
        INLocation = SetOption;
      }
      std::cout << " run "+INLocation+" "+openfluid::tools::Filesystem::joinPath({WorkPathStr, "OUT"}) << "\n" << 
                   std::endl;
    }
  }
  Problems += WareSetMgr.m_Problems;

  if (Problems > 0)
  {
    openfluid::tools::Console::setWarningColor();
    std::cout << Problems << " potential problems detected during wareset setup, "
            "check OpenFLUID logs (" << openfluid::base::log::path() << ") for more details" << std::endl;
    openfluid::tools::Console::resetAttributes();
  }

  WareSetMgr.displayStatus();
  
  return success("Wareset setup finished");
}

#undef RETURN_ERROR_OR_PRINT


// =====================================================================
// =====================================================================


int WareTasks::processConfigure() const
{
  if (!openfluid::utils::CMakeProxy::isAvailable())
  {
    return error("CMake program not found");
  }

  if (!m_Cmd.isOptionActive("src-path") || m_Cmd.getOptionValue("src-path").empty())
  {
    return error("missing or empty source path");
  }

  auto SrcFSP = openfluid::tools::Path(m_Cmd.getOptionValue("src-path"));

  std::string BuildType = openfluid::utils::CMakeProxy::DefaultBuildType;
  if (m_Cmd.isOptionActive("build-type") && !m_Cmd.getOptionValue("build-type").empty())
  {
    BuildType = m_Cmd.getOptionValue("build-type");
  }

  auto BuildFSP = openfluid::tools::Path("");
  if (m_Cmd.isOptionActive("build-path") && !m_Cmd.getOptionValue("build-path").empty())
  {
    BuildFSP = openfluid::tools::Path(m_Cmd.getOptionValue("build-path"));
  }
  else 
  {
    BuildFSP = openfluid::tools::Path({SrcFSP.toGeneric(),openfluid::utils::CMakeProxy::getBuildDir(BuildType)});
  }

  std::string Generator = "";
  if (m_Cmd.isOptionActive("generator") && !m_Cmd.getOptionValue("generator").empty())
  {
    Generator = m_Cmd.getOptionValue("generator");
  }

  if (BuildFSP.isDirectory())
  {
    BuildFSP.removeDirectory();
  }
  BuildFSP.makeDirectory();

  std::map<std::string,std::string> Vars = openfluid::waresdev::initializeConfigureVariables();

  Vars["CMAKE_BUILD_TYPE"] = BuildType;

  auto CMakeCmd = openfluid::utils::CMakeProxy::getConfigureCommand(BuildFSP.toGeneric(),SrcFSP.toGeneric(),
                                                                    Vars,Generator);
  CMakeCmd.Args << m_ThirdPartyArgs;

  return openfluid::utils::Process::system(CMakeCmd);
}


// =====================================================================
// =====================================================================


int WareTasks::processBuild() const
{
  if (!openfluid::utils::CMakeProxy::isAvailable())
  {
    return error("CMake program not found");
  }

  auto BuildFSP = openfluid::tools::Path("");

  if (!m_Cmd.isOptionActive("build-path") || m_Cmd.getOptionValue("build-path").empty())
  {
    if (m_Cmd.isOptionActive("src-path") && !m_Cmd.getOptionValue("src-path").empty())
    {
      if(m_Cmd.isOptionActive("build-type") && !m_Cmd.getOptionValue("build-type").empty())
      {
        BuildFSP = openfluid::tools::Path({m_Cmd.getOptionValue("src-path"),
                                      openfluid::utils::CMakeProxy::getBuildDir(m_Cmd.getOptionValue("build-type"))});
      }
      else
      {
        BuildFSP = openfluid::tools::Path({m_Cmd.getOptionValue("src-path"),
                                           openfluid::utils::CMakeProxy::getBuildDir()});
      }
    }
    else
    {
      return error("missing or empty build path or source path");
    }
  }
  else
  {
    BuildFSP = openfluid::tools::Path(m_Cmd.getOptionValue("build-path"));
  }

  std::string Target = "";
  if (m_Cmd.isOptionActive("with-install"))
  {
    Target = "install";
  }
  else if (m_Cmd.isOptionActive("target"))
  {
    Target = m_Cmd.getOptionValue("target");
  }

  unsigned int JobsNbr = 1;
  if (m_Cmd.isOptionActive("jobs"))
  {
    try
    {
      JobsNbr = stoi(m_Cmd.getOptionValue("jobs"));
    }
    catch (...)
    {
      return error("missing or empty jobs number");
    }
  }


  auto CMakeCmd = openfluid::utils::CMakeProxy::getBuildCommand(BuildFSP.toGeneric(),Target,JobsNbr);
  CMakeCmd.Args << m_ThirdPartyArgs;

  return openfluid::utils::Process::system(CMakeCmd);
}


// =====================================================================
// =====================================================================


int WareTasks::processMigrate() const
{
  if (!m_Cmd.isOptionActive("src-path") || m_Cmd.getOptionValue("src-path").empty())
  {
    return error("missing or empty ware sources path");
  }

  try 
  {
    auto Listener = std::make_unique<DefaultMigrationListener>();
    Listener->setVerbose(m_Cmd.isOptionActive("verbose"));

    // Check if dest-path contains files and dest-path different from src-path
    if(!m_Cmd.isOptionActive("force"))
    {
      if(m_Cmd.isOptionActive("dest-path") && !m_Cmd.getOptionValue("dest-path").empty())
      {
        openfluid::tools::Path DestPath(m_Cmd.getOptionValue("dest-path"));
        if(DestPath.toGeneric() != m_Cmd.getOptionValue("src-path"))
        {
          if(DestPath.exists() && !DestPath.empty())
          {
            return error("Destination path is not empty. Use --force to migrate anyway");
          }
        }
      }
    }

    auto Migrator = openfluid::waresdev::WareSrcMigrator(m_Cmd.getOptionValue("src-path"),
                                                         Listener.get(),
                                                         m_Cmd.getOptionValue("dest-path"));
    Migrator.performMigration();
  }
  catch(const openfluid::base::FrameworkException& E)
  {
    return error(E.what());
  }
  catch(...)
  {
    return error("unknown error");
  }

  return success("Ware migration successfully completed");
}


// =====================================================================
// =====================================================================


std::string getReportStatusAsString(openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus Status)
{
  if (Status == openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus::DISABLED)
  {
    return "disabled";
  }
  if (Status == openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus::OK)
  {
    return "ok";
  }
  else if (Status == openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus::WARNING)
  {
    return "warning";
  }
  else if (Status == openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus::ERROR_STATUS)
  {
    return "error";
  }

  return "unknown";
}


// =====================================================================
// =====================================================================


void printCheckReportAsJSON(const openfluid::waresdev::WareSrcChecker::ReportingData& Data)
{
  openfluid::thirdparty::json JSON(openfluid::thirdparty::json::value_t::object);

  for (const auto& Cat : Data.Categories)
  {
    for (const auto& Item : Cat.second.Items)
    {
      JSON[Cat.first][Item.Message] = getReportStatusAsString(Item.Status);
    }
  }

  std::cout << JSON.dump(2)  << std::endl;
}


// =====================================================================
// =====================================================================


void printCheckReportAsText(const openfluid::waresdev::WareSrcChecker::ReportingData& Data, bool FullReport)
{
  for (const auto& Cat : Data.Categories)
  {
    for (const auto& Item : Cat.second.Items)
    {
      if (FullReport || (Item.Status >= openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus::WARNING))
      {
        std::cout << Cat.first << "/" << Item.Message << " : " << getReportStatusAsString(Item.Status) << std::endl;
      }
    }
  }
}


// =====================================================================
// =====================================================================


int WareTasks::processCheck() const
{
  if (!m_Cmd.isOptionActive("src-path") || m_Cmd.getOptionValue("src-path").empty())
  {
    return error("missing or empty ware sources path");
  }

  std::string Format = "text";
  if (m_Cmd.isOptionActive("format"))
  {
    Format = m_Cmd.getOptionValue("format");
  }
  if (Format != "text" && Format != "json")
  {
    return error("unknown format");
  }

  openfluid::waresdev::WareSrcChecker::ChecksList Ignored;

  if (m_Cmd.isOptionActive("ignore") && !m_Cmd.getOptionValue("ignore").empty())
  {
    Ignored = openfluid::tools::split(m_Cmd.getOptionValue("ignore"),",");
  }

  try 
  {
    auto Checker = openfluid::waresdev::WareSrcChecker(m_Cmd.getOptionValue("src-path"),Ignored);
    auto Report = Checker.performCheck(m_Cmd.isOptionActive("pedantic"));

    if (Format =="json")
    {
      printCheckReportAsJSON(Report);
    }
    else
    {
      printCheckReportAsText(Report,m_Cmd.isOptionActive("full-report"));
    }

    bool IsAccepted = 
      (Report.getStatus() <= (m_Cmd.isOptionActive("warnings-as-failures") ? 
                              openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus::OK : 
                              openfluid::waresdev::WareSrcChecker::ReportingData::ReportingStatus::WARNING));

    return (IsAccepted ? success("No issue") : error("failed checks"));
  }
  catch(const openfluid::base::FrameworkException& E)
  {
    return error(E.what());
  }
  catch(...)
  {
    return error("unknown error");
  }

  return success("No issue");
}


// =====================================================================
// =====================================================================


int WareTasks::processDocalyze() const
{
  if (!m_Cmd.isOptionActive("src-path") || m_Cmd.getOptionValue("src-path").empty())
  {
    return error("missing or empty ware sources path");
  }

  std::vector<std::string> InputFormats = {};
  if (m_Cmd.isOptionActive("input-format"))
  {
    InputFormats.push_back(m_Cmd.getOptionValue("input-format"));
  }
  if (!InputFormats.empty() && InputFormats.front() != "tex" && InputFormats.front() != "rmd" && 
      InputFormats.front() != "md" && InputFormats.front() != "readme")
  {
    if(InputFormats.front() == "auto")
    {
      InputFormats = {};
    }
    else 
    {
      return error("unknown input format for documentation sources");
    }
  }

  std::string OutputPath = "";
  if (m_Cmd.isOptionActive("output-path"))
  {
    OutputPath = m_Cmd.getOptionValue("output-path");
  }

  try 
  {
    auto Listener = std::make_unique<DefaultDocalyzeListener>();
    Listener->setVerbose(true); // TODO manage this consistently with ware migration command line
    auto Docalyzer = openfluid::waresdev::WareSrcDocalyzer(m_Cmd.getOptionValue("src-path"),OutputPath,Listener.get(),
                                                           InputFormats);
    Docalyzer.performDocalyze(m_Cmd.isOptionActive("keep-data"),m_Cmd.isOptionActive("include-empty-fields"));
  }
  catch(const openfluid::base::FrameworkException& E)
  {
    if(std::string(E.what()).find(openfluid::config::ERROR_MESSAGE_MISSING_R_PACKAGE) != std::string::npos)
    {
      return errorByCode(openfluid::config::RETURN_CODE_DEPENDENCY_ISSUE, E.what());
    }
    else 
    {
      return error(E.what());
    }
    
  }
  catch(...)
  {
    return error("unknown error");
  }

  return success("Ware docalyze successfully completed");
}


// =====================================================================
// =====================================================================


int WareTasks::processInfo2Build() const
{
  if (!m_Cmd.isOptionActive("src-path") || m_Cmd.getOptionValue("src-path").empty())
  {
    return error("missing or empty source path");
  }

  if (!m_Cmd.isOptionActive("dest-path") || m_Cmd.getOptionValue("dest-path").empty())
  {
    return error("missing or empty destination path");
  }

  openfluid::tools::Path SrcFilehObj({m_Cmd.getOptionValue("src-path"),openfluid::config::WARESDEV_WAREMETA_FILE});
  openfluid::tools::Path DestDirObj(m_Cmd.getOptionValue("dest-path"));

  if (SrcFilehObj.isFile())
  {
    const auto Type = openfluid::waresdev::detectWareType(SrcFilehObj.toGeneric());

    if (Type == openfluid::ware::WareType::SIMULATOR)
    {
      const auto Sign = openfluid::waresdev::SimulatorSignatureSerializer().readFromJSONFile(SrcFilehObj.toGeneric());
      openfluid::waresdev::SimulatorSignatureSerializer().writeToBuildFiles(Sign,DestDirObj.toGeneric());
    }
    else if (Type == openfluid::ware::WareType::OBSERVER)
    {
      const auto Sign = openfluid::waresdev::ObserverSignatureSerializer().readFromJSONFile(SrcFilehObj.toGeneric());
      openfluid::waresdev::ObserverSignatureSerializer().writeToBuildFiles(Sign,DestDirObj.toGeneric());
    }
    else if (Type == openfluid::ware::WareType::BUILDEREXT)
    {      
      const auto Sign = openfluid::waresdev::BuilderextSignatureSerializer().readFromJSONFile(SrcFilehObj.toGeneric());
      openfluid::waresdev::BuilderextSignatureSerializer().writeToBuildFiles(Sign,DestDirObj.toGeneric());
    }
    else
    {
      return error("unable to detect ware type in " + 
                   openfluid::config::WARESDEV_WAREMETA_FILE + " file");
    }
  }
  else
  {
    return error(openfluid::config::WARESDEV_WAREMETA_FILE + " file not found in source directory");
  }

  return success("Ware info2build successfully completed");
}


// =====================================================================
// =====================================================================


int WareTasks::processPurge() const
{
  std::string WarePath = m_Cmd.getOptionValue("src-path");

  if (!m_Cmd.isOptionActive("src-path") || WarePath.empty())
  {
    return error("missing or empty ware sources path");
  }

  if (!m_Cmd.isOptionActive("build-type") && !m_Cmd.isOptionActive("build-version"))
  {
    return error("missing build type or build version to purge");
  }

  std::string ReleaseModeStr = "release";
  std::string DebugModeStr = "debug";
  std::string CurrentVersionStr = "current";
  std::string OtherVersionsStr = "other";

  bool ReleaseMode = true;
  bool DebugMode = true;
  bool CurrentVersion = true;
  bool OtherVersions = true;

  if(m_Cmd.isOptionActive("build-type") && !m_Cmd.getOptionValue("build-type").empty())
  {
    std::vector<std::string> BuildTypes = openfluid::tools::split(m_Cmd.getOptionValue("build-type"), "+");
    bool HasReleaseMode = false;
    bool HasDebugMode = false;
    for(auto& BuildType : BuildTypes)
    {
      BuildType = openfluid::tools::toLowerCase(BuildType);
      if(BuildType != ReleaseModeStr && BuildType != DebugModeStr)
      {
        return error("wrong build type");
      }
      if(BuildType == ReleaseModeStr)
      {
        HasReleaseMode = true;
      }
      if(BuildType == DebugModeStr)
      {
        HasDebugMode = true;
      }
    }

    ReleaseMode = HasReleaseMode;
    DebugMode = HasDebugMode;
    if(!ReleaseMode && !DebugMode)
    {
      return error("wrong build type");
    }
  }

  if(m_Cmd.isOptionActive("build-version") && !m_Cmd.getOptionValue("build-version").empty())
  {
    std::vector<std::string> BuildVersions = openfluid::tools::split(m_Cmd.getOptionValue("build-version"), "+");
    bool HasCurrentVersion = false;
    bool HasOtherVersions = false;
    for(auto& BuildVersion : BuildVersions)
    {
      BuildVersion = openfluid::tools::toLowerCase(BuildVersion);
      if(BuildVersion != CurrentVersionStr && BuildVersion != OtherVersionsStr)
      {
        return error("wrong build version");
      }
      if(BuildVersion == CurrentVersionStr)
      {
        HasCurrentVersion = true;
      }
      if(BuildVersion == OtherVersionsStr)
      {
        HasOtherVersions = true;
      }
    }
    
    CurrentVersion = HasCurrentVersion;
    OtherVersions = HasOtherVersions;
    if(!CurrentVersion && !OtherVersions)
    {
      return error("wrong build version");
    }
  }

  openfluid::waresdev::WarePurgeHandler PurgeHandler(CurrentVersion, OtherVersions, ReleaseMode, DebugMode);

  auto WriteMessageFunc = [this](std::string Msg, std::string LevelInfo) -> void
  {
    std::string Color = LevelInfo == "Error" ? "red" : "green";
    LevelInfo == "Error" ? openfluid::tools::Console::setErrorColor() : openfluid::tools::Console::setOKColor();
    std::cout << Msg << std::endl;
    openfluid::tools::Console::resetAttributes();
  };

  PurgeHandler.purge(WarePath, WriteMessageFunc, [](bool /*Status*/) {});

  return success("Ware purge successfully completed");
}


// =====================================================================
// =====================================================================


int WareTasks::processFragmentStatus() const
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

  openfluid::ware::WareType WareType = openfluid::ware::WareType::UNDEFINED;
  if (m_Cmd.isOptionActive("ware-type"))
  {
    const auto WareTypeValue = m_Cmd.getOptionValue("ware-type");
    if (WareTypeValue == "simulators")
    {
      WareType = openfluid::ware::WareType::SIMULATOR;
    }
    else if (WareTypeValue == "observers")
    {
      WareType = openfluid::ware::WareType::OBSERVER;
    }
    else if (WareTypeValue == "builderexts")
    {
      WareType = openfluid::ware::WareType::BUILDEREXT;
    }
    else
    {
      return error("ware type is invalid");
    }
  }

  std::string Target = "";
  if (m_Cmd.isOptionActive("target"))
  {
    Target = m_Cmd.getOptionValue("target");
  }
  
  const auto FragmentID = m_Cmd.getOptionValue("fragment-id");
  const auto WorkspacePathStr = m_Cmd.getOptionValue("workspace");

  openfluid::tools::Path WorkspacePath(WorkspacePathStr);
  if (!WorkspacePath.exists())
  {
    return error("workspace folder does not exists or is not accessible");
  }

  const auto WaresdevPath = WorkspacePath.fromThis(openfluid::config::WARESDEV_PATH);
  if (!WaresdevPath.exists())
  {
    return error(openfluid::config::WARESDEV_PATH + " folder does not exists or is not accessible in workspace: " + 
                                                    WorkspacePathStr);
  }

  try
  {
    bool Verbose = m_Cmd.isOptionActive("verbose");
    auto Listener = std::make_unique<openfluid::waresdev::DefaultFragmentStatusListener>();
    Listener->setVerbose(Verbose);
    openfluid::waresdev::FragmentStatusManager StatusManager(WorkspacePath, WareID, FragmentID, WareType, 
                                                             std::move(Listener),
                                                             Target);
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


int WareTasks::process() const
{
  if (m_Cmd.getName() == "create-ware")
  {
    return processCreate();
  }
  else if (m_Cmd.getName() == "import-ware")
  {
    return processImport();
  }
  else if (m_Cmd.getName() == "setup-wareset")
  {
    return processSetupWareset();
  }
  else if (m_Cmd.getName() == "check")
  {
    return processCheck();
  }
  else if (m_Cmd.getName() == "migrate-ware")
  {
    return processMigrate();
  }
  else if (m_Cmd.getName() == "docalyze")
  {
    return processDocalyze();
  }
  else if (m_Cmd.getName() == "configure")
  {
    return processConfigure();
  }
  else if (m_Cmd.getName() == "build")
  {
    return processBuild();
  }
  else if (m_Cmd.getName() == "purge")
  {
    return processPurge();
  }
  else if (m_Cmd.getName() == "info2build")
  {
    return processInfo2Build();
  }
  else if (m_Cmd.getName() == "migrate-ghostsim")
  {
    if (!m_Cmd.isOptionActive("id"))
    {
      return error("missing ware ID");
    }

    const auto ID = m_Cmd.getOptionValue("id");
    const auto ParentPath = (m_Cmd.getOptionValue("parent-path").empty() ? 
                             openfluid::tools::Filesystem::currentPath() : m_Cmd.getOptionValue("parent-path"));

    if (openfluid::waresdev::migrateGhostSimulator(ParentPath,ID))
    {
      return 0;
    }
    return error();
  }
  else if (m_Cmd.getName() == "status-fragments")
  {
    return processFragmentStatus();
  }
  
  return unknownCommand();
}

