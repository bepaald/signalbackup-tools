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

#include "backupv2common.ih"

#include "../common_be.h"
#include "../common_bytes.h"
#include "../common_crypto.h"

#define BACKUP_KEY_INFO "20240801_SIGNAL_BACKUP_KEY"
#define LOCAL_BACKUP_METADATA_KEY_INFO "20241011_SIGNAL_LOCAL_BACKUP_METADATA_KEY"

BackupV2Common::BackupV2Common(std::string_view pp, bool verbose)
  :
  d_verbose(verbose),
  d_ok(false)
{
  std::string passphrase = readPassphrase(pp);
  if (passphrase.size() != 64) [[unlikely]]
  {
    if (passphrase.size() > 64)
      Logger::error("Passphrase too long! Expected 64 characters, got: ", passphrase.size());
    else
      Logger::error("Passphrase too short! Expected 64 characters, got: ", passphrase.size());
    return;
  }

  // derive backupkey from passphrase:
  d_backupkey = bepaald::hkdf_sha256(passphrase.data(), passphrase.size(),
                                     BACKUP_KEY_INFO, STRLEN(BACKUP_KEY_INFO),
                                     32);
  if (!d_backupkey.first || d_backupkey.second == 0) [[unlikely]]
    return;

  if (d_verbose) [[unlikely]]
    Logger::message("backupkey: ", bepaald::bytesToHexString(d_backupkey));


  // derive metadatakey from backupkey
  d_metadatakey = bepaald::hkdf_sha256(d_backupkey.first.get(), d_backupkey.second,
                                       LOCAL_BACKUP_METADATA_KEY_INFO, STRLEN(LOCAL_BACKUP_METADATA_KEY_INFO),
                                       32);
  if (!d_metadatakey.first || d_metadatakey.second == 0) [[unlikely]]
    return;

  if (d_verbose) [[unlikely]]
    Logger::message("metadatakey: ", bepaald::bytesToHexString(d_metadatakey));

  d_ok = true;
}
