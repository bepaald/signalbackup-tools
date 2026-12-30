/*
  Copyright (C) 2024-2026  Selwin van Dijk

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

bool SignalBackup::exportBackup(std::string const &filename, std::string const &passphrase, bool overwrite,
                                bool keepattachmentdatainmemory, bool onlydb, bool raw)
{
  // if output is existing directory, or doesn't exist but ends in directory delim. -> output to dir
  if (d_isbackupv2 ||
      (bepaald::fileOrDirExists(filename) && bepaald::isDir(filename)) ||
      (!bepaald::fileOrDirExists(filename) &&
      (filename.back() == '/' || filename.back() == std::filesystem::path::preferred_separator)))
    return exportBackupToDir(filename, passphrase, overwrite, keepattachmentdatainmemory, onlydb, raw);

  // export to file // unreachable
  if (d_isbackupv2) [[unlikely]]
  {
    Logger::error("Creating a V1 backup file from a Backup V2 is not (yet?) supported. The result would not be a complete,");
    Logger::error_indent("restorable backup. Exporting (HTML/TXT/...) or writing to a directory does work.");
    return false;
  }
  return exportBackupToFile(filename, passphrase, overwrite, keepattachmentdatainmemory);
}
