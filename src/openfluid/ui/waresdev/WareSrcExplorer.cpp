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
  @file WareSrcExplorer.cpp

  @author Aline LIBRES <aline.libres@gmail.com>
  @author Jean-Christophe Fabre <jean-christophe.fabre@inra.fr>
  @author Armel THÖNI <armel.thoni@gmail.com>
  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QMessageBox>
#include <QGuiApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QInputDialog>
#include <QCompleter>
#include <QVBoxLayout>
#include <QComboBox>


#include <openfluid/base/Environment.hpp>
#include <openfluid/base/PreferencesManager.hpp>
#include <openfluid/tools/Filesystem.hpp>
#include <openfluid/tools/FilesystemPath.hpp>
#include <openfluid/tools/TemplateProcessor.hpp>
#include <openfluid/ui/waresdev/WareSrcExplorer.hpp>
#include <openfluid/ui/waresdev/WareSrcExplorerModel.hpp>
#include <openfluid/ui/waresdev/WareExplorerDialog.hpp>
#include <openfluid/ui/waresdev/WareGitDialog.hpp>
#include <openfluid/ui/waresdev/EditableComboDialog.hpp>
#include <openfluid/ui/common/DefaultAction.hpp>
#include <openfluid/ui/common/UIHelpers.hpp>
#include <openfluid/ui/waresdev/FragmentCreationDialog.hpp>
#include <openfluid/ui/waresdev/FragmentsSrcImportDialog.hpp>


namespace openfluid { namespace ui { namespace waresdev {


WareSrcExplorer::WareSrcExplorer(QWidget* Parent) :
    QTreeView(Parent), mp_Model(0)
{
  connect(this, SIGNAL(activated(const QModelIndex&)), this, SLOT(onDoubleClicked(const QModelIndex&)));

  connect(this, SIGNAL(clicked(const QModelIndex&)), this, SLOT(onClicked(const QModelIndex&)));
}


// =====================================================================
// =====================================================================


WareSrcExplorer::~WareSrcExplorer()
{

}


// =====================================================================
// =====================================================================


void WareSrcExplorer::configure(const QString& TopDirectoryPath, bool WithContextMenu)
{
  m_TopDirectoryPath = TopDirectoryPath;

  mp_Model = new WareSrcExplorerModel(m_TopDirectoryPath);

  setModel(mp_Model);

  hideColumn(1);
  hideColumn(2);
  hideColumn(3);

  setRootIndex(mp_Model->index(m_TopDirectoryPath));

  connect(selectionModel(), SIGNAL(currentChanged(const QModelIndex&, const QModelIndex&)), this,
          SLOT(onCurrentChanged(const QModelIndex&)));
  connect(mp_Model, SIGNAL(directoryLoaded(const QString&)), this, SLOT(scrollToCurrent()));

  if (WithContextMenu)
  {
    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, SIGNAL(customContextMenuRequested(const QPoint&)),
            SLOT(onCustomContextMenuRequested(const QPoint&)));
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onCustomContextMenuRequested(const QPoint& Point)
{
  bool IsValid = currentIndex().isValid();
  bool IsDir = mp_Model->isDir(currentIndex());

  QMenu Menu;

  Menu.addAction(tr("New file"), this, SLOT(onNewFileAsked()));
  Menu.addAction(tr("New folder"), this, SLOT(onNewFolderAsked()));
  Menu.addSeparator();

  bool IsFragment = currentIndex().isValid() && mp_Model->isFragment(currentIndex());
  auto WareInfo = openfluid::waresdev::WareSrcEnquirer::getWareInfoFromPath(getCurrentPath().toStdString());

  if (IsValid)
  {
    if (IsDir)
    {
      if (getCurrentPath().toStdString() == WareInfo.AbsoluteWarePath) 
      {
        Menu.addAction(tr("Duplicate ware"), this, SIGNAL(duplicateWareAsked()));
        Menu.addAction(tr("Delete ware"), this, SIGNAL(deleteWareAsked()));
        
      }
      else if (!IsFragment)  // "delete folder" is hidden when "remove this fragment" already there
      {
        Menu.addAction(tr("Delete folder"), this, SLOT(onDeleteFolderAsked()));
      }
    }
    else
    {
      Menu.addAction(tr("Delete file"), this, SLOT(onDeleteFileAsked()));
    }
  }

  Menu.addSeparator();

  QMenu FragmentMenu;
  FragmentMenu.setTitle(tr("Fragment"));
  
  if (IsFragment)
  {
    FragmentMenu.addAction(tr("Status"), this, SLOT(onFragmentStatusAsked()));
    FragmentMenu.addAction(tr("Remove this fragment"), this, SLOT(onFragmentRemovalAsked()));
  }
  else
  {
    QMenu* AddFragmentMenu = FragmentMenu.addMenu(tr("Add fragment"));
    AddFragmentMenu->addAction(tr("New..."), this, SLOT(onNewFragmentAsked()));
    AddFragmentMenu->addAction(tr("From remote repository..."), this, SLOT(onRemoteFragmentAsked()));
    QDir FragmentsDir(QString::fromStdString(openfluid::tools::FilesystemPath({WareInfo.AbsoluteWarePath, 
    openfluid::config::WARESDEV_SRC_DIR, openfluid::config::WARESDEV_FRAGMENTS_DIR}).toGeneric()));
    if (FragmentsDir.exists() && !FragmentsDir.isEmpty())
    {
      FragmentMenu.addAction(tr("Status of all fragments"), this, SLOT(onAllFragmentStatusAsked()));
    }
  }

  Menu.addMenu(&FragmentMenu);

  Menu.addSeparator();

  Menu.addAction(tr("Open a terminal"), this, SLOT(onOpenTerminalAsked()));
  Menu.addAction(tr("Open a file explorer"), this, SLOT(onOpenExplorerAsked()));

  // Custom tools menu
  QMenu ExtToolMenu;
  ExtToolMenu.setTitle(tr("Open in external tool"));
  ExtToolMenu.setEnabled(false);

  openfluid::base::PreferencesManager* PrefMgr = openfluid::base::PreferencesManager::instance();
  std::list<openfluid::base::PreferencesManager::ExternalTool_t> ExternalTools; 
  openfluid::base::PreferencesManager::ExternalToolContext ExternalToolsCtxt;

  if (IsValid && IsDir)
  {
    ExternalToolsCtxt = openfluid::base::PreferencesManager::ExternalToolContext::WARE;
  }
  else
  {
    ExternalToolsCtxt = openfluid::base::PreferencesManager::ExternalToolContext::FILE;
  }
  
  ExternalTools = PrefMgr->getWaresdevExternalToolsInContext(ExternalToolsCtxt);

  QMap<QString, QAction*> ExternalToolsActions;
  for (auto const& Tool : ExternalTools)
  {
    QString ToolName = QString::fromStdString(Tool.Name);
    ExtToolMenu.setEnabled(true);
    ExternalToolsActions[ToolName] = new openfluid::ui::common::DefaultAction(ToolName, this);
    ExternalToolsActions[ToolName]->setData(QString::fromStdString(Tool.getCommand(ExternalToolsCtxt)));
    ExtToolMenu.addAction(ExternalToolsActions[ToolName]);
    connect(ExternalToolsActions[ToolName], SIGNAL(triggered()), this, SLOT(onOpenExternalToolAsked()));
  }
  Menu.addMenu(&ExtToolMenu);

  Menu.addSeparator();

  Menu.addAction(tr("Copy full path"), this, SLOT(onCopyFullPathAsked()));
  Menu.addAction(tr("Copy relative path"), this, SLOT(onCopyRelativePathAsked()));

  Menu.addSeparator();

  QMenu GitMenu;
  GitMenu.setTitle("Git");

  if(!openfluid::utils::GitProxy::isAvailable())
  {
    QAction* GitMissingAction = new QAction("Git not available", this);
    GitMissingAction->setEnabled(false);
    GitMenu.addAction(GitMissingAction);
  }
  else
  {
    QAction* InitAction = new QAction("Init", this);
    QAction* StatusAction = new QAction("Status", this);
    QAction* LogAction = new QAction("Log", this);
    GitMenu.addAction(InitAction);
    GitMenu.addAction(StatusAction);
    GitMenu.addAction(LogAction);
    connect(InitAction, SIGNAL(triggered()), this, SLOT(onGitInitAsked()));
    connect(StatusAction, SIGNAL(triggered()), this, SLOT(onGitStatusAsked()));
    connect(LogAction, SIGNAL(triggered()), this, SLOT(onGitLogAsked()));

    GitUIProxy Git;
    QString WarePath = getWarePath();
    GitUIProxy::TreeStatusInfo TreeStatus = Git.status(WarePath);

    if (TreeStatus.m_IsGitTracked)
    {
      InitAction->setEnabled(false);
    }
    else
    {
      StatusAction->setEnabled(false);
      LogAction->setEnabled(false);
    }
  }
  
  Menu.addMenu(&GitMenu); 
  Menu.exec(viewport()->mapToGlobal(Point));
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onDoubleClicked(const QModelIndex& Index)
{
  emit doubleClicked(mp_Model->filePath(Index));
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onClicked(const QModelIndex& Index)
{
  emit clicked(mp_Model->filePath(Index));
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onCurrentChanged(const QModelIndex& Current)
{
  emit currentChanged(mp_Model->filePath(Current));
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onOpenExplorerAsked()
{
  emit openExplorerAsked(getCurrentDir());
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onOpenTerminalAsked()
{
  emit openTerminalAsked(getCurrentDir());
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onOpenExternalToolAsked()
{
  QAction* Sender = (QAction*)(QObject::sender());
  if (Sender != nullptr)
  {
    emit openExternalToolAsked(Sender->data().toString(), getCurrentPath());
  }
  
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onCopyFullPathAsked()
{
  QClipboard *Clip = QGuiApplication::clipboard();
  Clip->setText(getCurrentPath());
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onCopyRelativePathAsked()
{  
  QClipboard *Clip = QGuiApplication::clipboard();
  Clip->setText(QDir(m_TopDirectoryPath).relativeFilePath(getCurrentPath()));
}


// =====================================================================
// =====================================================================


QString WareSrcExplorer::getCurrentDir()
{
  if (currentIndex().isValid())
  {
    if (mp_Model->isDir(currentIndex()))
    {
      return mp_Model->filePath(currentIndex());
    }

    return mp_Model->fileInfo(currentIndex()).absolutePath();
  }

  return "";
}


// =====================================================================
// =====================================================================


QString WareSrcExplorer::getWarePath()
{
  if (currentIndex().isValid()) 
  {
    return QString::fromStdString(
           openfluid::waresdev::WareSrcEnquirer::getWareInfoFromPath(getCurrentPath().toStdString()).AbsoluteWarePath
           );
  }

  return "";
}


// =====================================================================
// =====================================================================


QString WareSrcExplorer::getCurrentPath()
{
  if (currentIndex().isValid())
  {
    return mp_Model->filePath(currentIndex());
  }

  return "";
}


// =====================================================================
// =====================================================================


bool WareSrcExplorer::setCurrentPath(const QString& Path)
{
  if (Path.contains(m_TopDirectoryPath))
  {
    setCurrentIndex(mp_Model->index(Path));
    return true;
  }

  return false;
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::scrollToCurrent()
{
  scrollTo(currentIndex());
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onNewFileAsked()
{
  if (!currentIndex().isValid())
  {
    return;
  }

  QString currentPath = getCurrentPath();

  auto PInfo = 
    openfluid::waresdev::WareSrcEnquirer::getWareInfoFromPath(currentPath.toStdString());

  const auto FilePath = openfluid::ui::common::createNewFile(this, currentPath);

  if (!FilePath.isEmpty())
  {
    emit fileOpeningAsked(FilePath);

    QString WarePath = 
      QString::fromStdString(
        openfluid::waresdev::WareSrcEnquirer::getWareInfoFromPath(FilePath.toStdString()).AbsoluteWarePath
      );
    emit wareChanged(WarePath);
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onNewFolderAsked()
{
  if (!currentIndex().isValid())
  {
    return;
  }

  QString CurrentPath = getCurrentPath();
  QFileInfo CurrentFileInfo(CurrentPath);
  QString FocusDirPath;
  if (CurrentFileInfo.isDir())
  {
    FocusDirPath = CurrentPath;
  }
  else
  {
    // Looks for the parent folder if given index is a file
    FocusDirPath = CurrentFileInfo.absoluteDir().absolutePath();
  }

  QString WarePath = 
    QString::fromStdString(
      openfluid::waresdev::WareSrcEnquirer::getWareInfoFromPath(CurrentPath.toStdString()).AbsoluteWarePath
    );

  bool OK;
  QString NewPath = QInputDialog::getText(this, tr("Add a folder"),
                                          tr("Folder name:"),
                                          QLineEdit::Normal,
                                          "",
                                          &OK);

  if (OK && !NewPath.isEmpty())
  {
    QDir(FocusDirPath).mkdir(NewPath);
    setCurrentPath(NewPath);
    emit wareChanged(WarePath);
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::createFragment(std::string WarePath, std::string FragmentID, bool IsFileCreation)
{
  // Create directory
  openfluid::tools::FilesystemPath SrcFragmentsSubPath({openfluid::config::WARESDEV_SRC_DIR, 
                                                        openfluid::config::WARESDEV_FRAGMENTS_DIR});
  openfluid::tools::FilesystemPath NewFragmentPath({WarePath, 
                                                    SrcFragmentsSubPath.toNative(), 
                                                    FragmentID});
  NewFragmentPath.makeDirectory();
  
  // Create default files if wanted
  if (IsFileCreation)
  {
    // Create empty hpp file
    std::string FragmentFilename = FragmentID+".hpp";
    NewFragmentPath.makeFile(FragmentFilename);
    openfluid::tools::FilesystemPath FragmentFilePath({NewFragmentPath.toGeneric(),
                                                       FragmentFilename});

    openfluid::tools::Filesystem::writeFile("// For code fragment use with OpenFLUID: " + \
      openfluid::config::URL_OFFICIAL + "/resources/docs/manuals/en/openfluid/" + \
      openfluid::base::Environment::getVersion() + \
      "/main/html/dev_fragment.html", FragmentFilePath);

    emit fileOpeningAsked(QString::fromStdString(FragmentFilePath.toGeneric()));

    // Create fragment signature
    auto SignTplPath = openfluid::tools::Path({openfluid::base::Environment::getInstallPrefix(),
                                                  openfluid::config::SHARE_WARESDEV_INSTALL_PATH,
                                                  "templates"});

    openfluid::tools::TemplateProcessor TplProc("${","}");
    const openfluid::tools::TemplateProcessor::Data TplData = {{"ID",FragmentID}};
    openfluid::tools::TemplateProcessor::Errors TplErrors;
    NewFragmentPath.makeFile(openfluid::config::WARESDEV_WAREMETA_FILE_FRAGMENT);
    TplProc.renderFile(SignTplPath.fromThis("openfluid-fragment.json.tpl").toGeneric(),
                       NewFragmentPath.fromThis(openfluid::config::WARESDEV_WAREMETA_FILE_FRAGMENT).toGeneric(),
                       TplData, TplErrors);

    // Create fragment README
    std::string ReadmeFilename = "README.md"; // TODO Generalise readme filename
    NewFragmentPath.makeFile(ReadmeFilename);
    openfluid::tools::Filesystem::writeFile("# " + FragmentID + " fragment", NewFragmentPath.fromThis(ReadmeFilename));
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onNewFragmentAsked()
{
  if (!openfluid::utils::GitProxy::isAvailable())
  {
    QMessageBox::warning(this, tr("Import not available"), tr("Git program can not be found."));
    return;
  }
  if (!currentIndex().isValid())
  {
    return;
  }

  QString WarePath = getWarePath();

  openfluid::ui::waresdev::FragmentCreationDialog Dialog(this); 

  if (Dialog.exec() == QDialog::Accepted)
  {
    createFragment(WarePath.toStdString(), Dialog.getFragmentName().toStdString(), Dialog.getIsFileCreation());
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onRemoteFragmentAsked()
{
  if (!openfluid::utils::GitProxy::isAvailable())
  {
    QMessageBox::warning(this, tr("Import not available"), tr("Git program can not be found."));
    return;
  }
  if (!currentIndex().isValid())
  {
    return;
  }

  QString WarePath = getWarePath();

  GitUIProxy Git;
  bool HasWareVersionControl = Git.status(WarePath).m_IsGitTracked;

  openfluid::ui::waresdev::FragmentsSrcImportDialog Dialog(this, WarePath, HasWareVersionControl);
  Dialog.exec();
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onFragmentRemovalAsked()
{
  // TODO several improvements on workflow and display, cf github
  QString CurrentPath = getCurrentPath();
  openfluid::ui::waresdev::GitUIProxy Git;

  openfluid::waresdev::WareSrcEnquirer::WarePathInfo WareInfo = 
    openfluid::waresdev::WareSrcEnquirer::getWareInfoFromPath(CurrentPath.toStdString());

  QString WarePath = 
    QString::fromStdString(
      WareInfo.AbsoluteWarePath
    );

  QString FragmentName = QDir(CurrentPath).dirName();

  QString SubPath = 
    QString::fromStdString(
      WareInfo.RelativePathToWare
    );
  if (QMessageBox::warning(this, tr("Delete fragment"), tr("Are you sure you want to delete the fragment \"%1\"?\n"
        "Any open file of the fragment will be closed and deleted, even unsaved ones.").arg(FragmentName),
        QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Cancel)
  {
    return;
  }
  
  if (Git.status(WarePath).m_IsGitTracked && Git.status(CurrentPath).m_IsGitTracked)
  {
    // IF WARE AND FRAGMENT ARE UNDER VERSION CONTROL AND SUBMODULE HAS BEEN USED: Removing through Git proxy
    openfluid::ui::waresdev::WareGitDialog Dialog;
    Dialog.setWindowTitle("Remove fragment submodule");
    auto GitRmCodeOutput = Git.removeSubmodule(WarePath, SubPath).second;
    emit folderDeleted(WarePath, CurrentPath, false);
    Dialog.setContent(GitRmCodeOutput);
    Dialog.exec();
  }
  else
  {
    // IF WARE NOT UNDER VERSION CONTROL: Simply removing the folder
    if (QDir(CurrentPath).removeRecursively())
    {
      emit folderDeleted(WarePath, CurrentPath, false);
    }
    else
    {
      QMessageBox::critical(0, tr("Error"), tr("Unable to remove the fragment \"%1\"").arg(SubPath));
    }
  }

  QDir FragmentsDir(QString::fromStdString(openfluid::tools::FilesystemPath({WareInfo.AbsoluteWarePath, 
    openfluid::config::WARESDEV_SRC_DIR, openfluid::config::WARESDEV_FRAGMENTS_DIR}).toGeneric()));
  if (FragmentsDir.exists() && FragmentsDir.isEmpty())
  {
    FragmentsDir.removeRecursively();
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::startFragmentStatus(QString FragmentID, bool UniqueFragment)
{
  openfluid::ui::waresdev::WaresSrcIOProgressDialog ProgressDialog(tr("Fragment status"), true, this);

  try
  {
    GitUIProxy Git;
    std::vector<std::string> BranchArgs;
    QString CurrentPath;
    if (UniqueFragment)
    {
      CurrentPath = getCurrentPath();
      BranchArgs = {"for-each-ref", "--format='%(refname:short)'",
                    "refs/heads", "refs/remotes", "refs/tags"};
    }
    else
    {
      CurrentPath = getWarePath();
      BranchArgs = {"submodule", "foreach", "--quiet",
                    Git.getExecutablePath() + " for-each-ref --format='%(refname:short)'"
                    " refs/heads refs/remotes refs/tags"};
    }

    std::string CurrentPathStr = CurrentPath.toStdString();
    auto Branches = Git.getProcessOutput(CurrentPathStr, BranchArgs, 
                                          "Git get all branches in path: " + CurrentPathStr);
    
    QStringList References;
    for (const auto& Branch : Branches)
    {
      References << QString::fromStdString(Branch);
    }
    References.removeDuplicates();
    EditableComboDialog GitRefDialog(this, tr("Select Git reference"),
                                     tr("Select a branch, a tag or a commit:"), References);

    if (GitRefDialog.exec() != QDialog::Accepted)
    {
      return;
    }

    QString selectedReference = GitRefDialog.selectedText();
    FragmentStatusWorker* FSWorker = new FragmentStatusWorker(CurrentPath, FragmentID, selectedReference, true, 
                                                              UniqueFragment);

    QThread* Thread = new QThread();

    FSWorker->moveToThread(Thread);

    connect(Thread, &QThread::started, FSWorker, &FragmentStatusWorker::run);
    connect(Thread, &QThread::finished, Thread, &QObject::deleteLater);
    connect(FSWorker, &FragmentStatusWorker::finished, FSWorker, &QObject::deleteLater);
    connect(FSWorker, &FragmentStatusWorker::finished, Thread, &QThread::quit);

    connect(FSWorker, &FragmentStatusWorker::finished, 
            &ProgressDialog, &openfluid::ui::waresdev::WaresSrcIOProgressDialog::finish);
    connect(FSWorker, &FragmentStatusWorker::info, 
            &ProgressDialog, &openfluid::ui::waresdev::WaresSrcIOProgressDialog::writeInfo);

    Thread->start();
  }
  catch (const openfluid::base::FrameworkException& E)
  {
    ProgressDialog.finish(false, QString::fromStdString(E.what()));
  }
  catch (const openfluid::utils::GitOperationException& E)
  {
    ProgressDialog.finish(false, QString::fromStdString(E.what()));
  }

  ProgressDialog.exec();
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onFragmentStatusAsked()
{
  if (!currentIndex().isValid())
  {
    return;
  }

  startFragmentStatus(QDir(getCurrentPath()).dirName(), true);
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onAllFragmentStatusAsked()
{
  if (!currentIndex().isValid())
  {
    return;
  }

  startFragmentStatus(QString::fromStdString(openfluid::config::CHAR_JOKER), false);
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onDeleteFolderAsked()
{
  if (!currentIndex().isValid())
  {
    return;
  }

  QString CurrentPath = getCurrentPath();

  if (QMessageBox::warning(this, tr("Delete folder"), 
        tr("Are you sure you want to delete \"%1\"?\n"
        "Any open file of the folder will be closed and deleted, even unsaved ones.").arg(CurrentPath),
        QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Cancel)
  {
    return;
  }

  QString WarePath = getWarePath();

  // Ensure that current path is in the current workspace
  if (!openfluid::tools::Path(openfluid::base::WorkspaceManager::instance()->getWorkspacePath()).contains(
        CurrentPath.toStdString()))
  {
    QMessageBox::critical(0, 
      tr("Error"), 
      tr("Removal of the folder \"%1\" cancelled: the folder is not in the current workspace").arg(CurrentPath));
    return;
  }

  emit folderDeleted(WarePath, CurrentPath, false);
  if (QDir(CurrentPath).removeRecursively())
  {
    emit wareChanged(WarePath);
  }
  else
  {
    // TODO reopen tabs? hard to know which one was open
    QMessageBox::critical(0, tr("Error"), tr("Unable to remove the folder \"%1\"").arg(CurrentPath));
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onDeleteFileAsked()
{
  if (!currentIndex().isValid())
  {
    return;
  }

  QString CurrentPath = getCurrentPath();

  if (QMessageBox::warning(this, tr("Delete file"), tr("Are you sure you want to delete \"%1\"?").arg(CurrentPath),
                           QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Cancel)
  {
    return;
  }

  emit fileDeleted(CurrentPath);

  if (QDir().remove(CurrentPath))
  {
    QString WarePath = getWarePath();

    emit wareChanged(WarePath);
  }
  else
  {
    // TODO reopen tab?
    QMessageBox::critical(0, tr("Error"), tr("Unable to remove the file \"%1\"").arg(CurrentPath));
  }
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onGitInitAsked()
{
  GitUIProxy Git;

  QString CurrentPath = getCurrentPath();

  QString WarePath = getWarePath();

  openfluid::ui::waresdev::WareGitDialog Dialog;
  Dialog.setWindowTitle("git init");

  Dialog.setContent(Git.init(WarePath));
  Dialog.exec();

  mp_Model->updateGitStatusInfo(CurrentPath);
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onGitStatusAsked()
{
  GitUIProxy Git;

  QString WarePath = getWarePath();

  openfluid::ui::waresdev::WareGitDialog Dialog;
  Dialog.setWindowTitle("git status");
  Dialog.setContent(Git.statusHtml(WarePath, true));
  Dialog.exec();
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::onGitLogAsked()
{
  GitUIProxy Git;

  QString WarePath = getWarePath();

  openfluid::ui::waresdev::WareGitDialog Dialog;
  Dialog.setWindowTitle("git log");
  Dialog.setContent(Git.logHtml(WarePath, true));
  Dialog.exec();
}


// =====================================================================
// =====================================================================


void WareSrcExplorer::updateExplorerModel(const QString& Path)
{
  mp_Model->updateGitStatusInfo(Path);
}


// =====================================================================
// =====================================================================


} } } // namespaces
