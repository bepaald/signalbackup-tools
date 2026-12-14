/*
  Copyright (C) 2026  Selwin van Dijk

  This file is part of signalbackup-tools.

  signalbackup-tools is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  signalbackup-tools is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with signalbackup-tools.  If not, see <https://www.gnu.org/licenses/>.
*/

#include "signalbackup.ih"

#include "../common_filesystem.h"

bool SignalBackup::isBackupV2(std::string const &dir) const
{
  /*
    V2 backup:

    inputdir
    |- files/
    |  |- XX/ [probably many directories with 2 char hex names]
    |- signal-backup-YYYY-MM-DD-hh:mm:ss/ [possibly multiple]
    |  |- files
    |  |- main
    |  |- metadata

   */

  auto isBackupV2Part = [](std::string const &d) STATICLAMBDA
  {
    return bepaald::fileOrDirExists(d + "/files") && !bepaald::isDir(d + "/files") &&
      bepaald::fileOrDirExists(d + "/main") && !bepaald::isDir(d + "/main") &&
      bepaald::fileOrDirExists(d + "/metadata") && !bepaald::isDir(d + "/metadata");
  };

  if (bepaald::isDir(dir + "/files"))
  {
    // find any directory named 'signal-backup-*'
    std::error_code ec;
    std::filesystem::directory_iterator dirit(dir, ec);
    for (auto const &p : dirit)
      if (STRING_STARTS_WITH(p.path().filename().string(), "signal-backup-") &&
          bepaald::isDir(p.path().string()) &&
          isBackupV2Part(p.path().string()))
        return true;
  }
  else
    return isBackupV2Part(dir); // wrong directory was passed, but stil...

  return false;
}
