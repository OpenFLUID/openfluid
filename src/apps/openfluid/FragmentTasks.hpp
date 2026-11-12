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
  @file FragmentTasks.hpp

  @author Dorian GERARDIN <dorian.gerardin@inrae.fr>
*/


#include "TasksBase.hpp"


#ifndef __OPENFLUID_CMDLINEAPP_FRAGMENTTASKS_HPP__
#define __OPENFLUID_CMDLINEAPP_FRAGMENTTASKS_HPP__


class FragmentTasks : public TasksBase
{
  private:

    int processStatus() const;


  public:

    FragmentTasks() = delete;

    FragmentTasks(const openfluid::utils::CommandLineParser& Parser) : TasksBase(Parser)
    { }

    virtual ~FragmentTasks()
    { }

    int process() const;
};


#endif /* __OPENFLUID_CMDLINEAPP_FRAGMENTTASKS_HPP__ */
