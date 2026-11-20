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
 @file WareSrcExplorer.hpp
 @brief Header of ...

 @author Aline LIBRES <aline.libres@gmail.com>
 */


#ifndef __OPENFLUID_UIWARESDEV_WARESRCEXPLORER_HPP__
#define __OPENFLUID_UIWARESDEV_WARESRCEXPLORER_HPP__


#include <QTreeView>
#include <QContextMenuEvent>
#include <QThread>

#include <openfluid/base/WorkspaceManager.hpp>
#include <openfluid/waresdev/FragmentStatusManager.hpp>
#include <openfluid/waresdev/WareSrcEnquirer.hpp>
#include <openfluid/ui/waresdev/FragmentStatusUIListener.hpp>

#include <openfluid/dllexport.hpp>


namespace openfluid { namespace ui { namespace waresdev {


class FragmentStatusWorker : public QObject
{
  Q_OBJECT

  private:

    QString m_CurrentPath;

    QString m_FragmentID;

    QString m_Target;

    bool m_Verbose;

    bool m_UniqueFragment;

  signals:

    void finished(bool Ok, const QString& Message);

    void info(const QString& Message);

  public slots :
    
    void run()
    {
      try
      {
        auto Listener = std::make_unique<FragmentStatusUIListener>(m_UniqueFragment);
        Listener->setVerbose(m_Verbose);

        connect(Listener.get(), &FragmentStatusUIListener::info, this, &FragmentStatusWorker::info);
        connect(Listener.get(), &FragmentStatusUIListener::finished, this, &FragmentStatusWorker::finished);

        auto WorkspacePath = openfluid::tools::Path(openfluid::base::WorkspaceManager::instance()->getWorkspacePath());
        auto WareInfo = openfluid::waresdev::WareSrcEnquirer::getWareInfoFromPath(m_CurrentPath.toStdString());
        std::string WareID = WareInfo.WareDirName;
        openfluid::ware::WareType WareType = WareInfo.WareType;

        openfluid::waresdev::FragmentStatusManager StatusManager(WorkspacePath, WareID, m_FragmentID.toStdString(), 
                                                                 WareType, std::move(Listener), m_Target.toStdString());
        StatusManager.processStatus();
      }
      catch (const openfluid::base::FrameworkException& E)
      {
        emit finished(false, E.what());
      }
    }

  public:

    explicit FragmentStatusWorker(const QString& Path, const QString& FragmentID, const QString& Target,
                                  bool Verbose=true, bool UniqueFragment=false): 
      m_CurrentPath(Path), m_FragmentID(FragmentID), m_Target(Target), 
      m_Verbose(Verbose), m_UniqueFragment(UniqueFragment)
    { }

};


class WareSrcExplorerModel;


class OPENFLUID_API WareSrcExplorer: public QTreeView
{
  Q_OBJECT


  private slots:

    void onDoubleClicked(const QModelIndex& Index);

    void onClicked(const QModelIndex& Index);

    void onCurrentChanged(const QModelIndex& Current);

    void createFragment(std::string WarePath, std::string FragmentID, bool IsFileCreation);

    void onOpenExplorerAsked();

    void onOpenTerminalAsked();

    void onOpenExternalToolAsked();

    void onCopyFullPathAsked();
    
    void onCopyRelativePathAsked();

    void scrollToCurrent();

    void onCustomContextMenuRequested(const QPoint& Point);

    void onNewFileAsked();

    void onNewFolderAsked();

    void onNewFragmentAsked();

    void onRemoteFragmentAsked();

    void onFragmentRemovalAsked();

    void onFragmentStatusAsked();

    void onAllFragmentStatusAsked();

    void onDeleteFolderAsked();

    void onDeleteFileAsked();

    void onGitInitAsked();
    
    void onGitStatusAsked();

    void onGitLogAsked();


  private:

    WareSrcExplorerModel* mp_Model;

    QString m_TopDirectoryPath;

    QString getCurrentDir();

    void startFragmentStatus(QString FragmentID, bool UniqueFragment);


  signals:

    void doubleClicked(const QString& FilePath);

    void clicked(const QString& FilePath);

    void fileOpeningAsked(const QString& FilePath);

    void currentChanged(const QString& FilePath);

    void openExplorerAsked(const QString& FilePath);

    void openTerminalAsked(const QString& FilePath);

    void openExternalToolAsked(const QString& FilePath, const QString& Command);

    void openPathAsked(const QString& FilePath);

    void duplicateWareAsked();

    void deleteWareAsked();

    void fileDeleted(const QString& Path);

    void folderDeleted(const QString& WarePath, const QString& FolderPath, const bool Confirm);

    void wareChanged(const QString& WarePath);


  public:

    explicit WareSrcExplorer(QWidget* Parent = nullptr);

    virtual ~WareSrcExplorer();

    void configure(const QString& TopDirectoryPath, bool WithContextMenu);

    bool setCurrentPath(const QString& Path);

    QString getCurrentPath();

    QString getWarePath();

    void updateExplorerModel(const QString& Path);

};


} } }  // namespaces


#endif /* __OPENFLUID_UIWARESDEV_WARESRCEXPLORER_HPP__ */
