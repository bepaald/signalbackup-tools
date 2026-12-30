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

#ifndef BACKUPV2COMMON_H_
#define BACKUPV2COMMON_H_

#include <string>
#include <string_view>
#include <utility>
#include <memory>

class BackupV2Common
{
 protected:
  std::pair<std::unique_ptr<unsigned char []>, unsigned int> d_backupkey;
  std::pair<std::unique_ptr<unsigned char []>, unsigned int> d_metadatakey;
  std::pair<std::unique_ptr<unsigned char []>, unsigned int> d_hmac_aes_keys;
  unsigned char *d_hmackey;
  unsigned char *d_aeskey;
  static constexpr size_t d_hmackey_size{32};
  static constexpr size_t d_aeskey_size{32};
  bool d_verbose;
  bool d_ok;

  BackupV2Common(std::string_view passphrase, bool verbose);
  std::string readPassphrase(std::string_view passphrase) const;
  bool getEncryptionKeys(std::unique_ptr<unsigned char []> const &backupid, unsigned long backupid_size);
  bool getEncryptionKeys(unsigned char *backupid, unsigned long backupid_size);
  inline bool ok() const;
};

inline bool BackupV2Common::ok() const
{
  return d_ok;
}

#endif
