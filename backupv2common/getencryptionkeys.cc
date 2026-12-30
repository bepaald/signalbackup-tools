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

bool BackupV2Common::getEncryptionKeys(std::unique_ptr<unsigned char []> const &backupid, unsigned long backupid_size)
{
  return getEncryptionKeys(backupid.get(), backupid_size);
}

bool BackupV2Common::getEncryptionKeys(unsigned char *backupid, unsigned long backupid_size)
{
  // this infoblock is always appended with 16 byte backupId, so we reserve 16 bytes at the end
  size_t constexpr ENCRYPT_MESSAGE_INFO_SIZE(STRLEN("20241007_SIGNAL_BACKUP_ENCRYPT_MESSAGE_BACKUP:") + 16);
  unsigned char ENCRYPT_MESSAGE_INFO[ENCRYPT_MESSAGE_INFO_SIZE] = {'2', '0', '2', '4', '1', '0', '0', '7', '_', 'S', 'I', 'G', 'N', 'A', 'L', '_',
                                                                   'B', 'A', 'C', 'K', 'U', 'P', '_', 'E', 'N', 'C', 'R', 'Y', 'P', 'T', '_', 'M',
                                                                   'E', 'S', 'S', 'A', 'G', 'E', '_', 'B', 'A', 'C', 'K', 'U', 'P', ':',
                                                                   '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0',
                                                                   '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0'};
  std::memcpy(ENCRYPT_MESSAGE_INFO + (ENCRYPT_MESSAGE_INFO_SIZE - 16), backupid, backupid_size);
  d_hmac_aes_keys = bepaald::hkdf_sha256(d_backupkey.first.get(), d_backupkey.second,
                                         ENCRYPT_MESSAGE_INFO, ENCRYPT_MESSAGE_INFO_SIZE,
                                         d_hmackey_size + d_aeskey_size);
  if (!d_hmac_aes_keys.first || d_hmac_aes_keys.second != d_hmackey_size + d_aeskey_size) [[unlikely]]
  {
    Logger::error("Failed to derive aes and mac keys from backupid");
    return false;
  }
  d_hmackey = d_hmac_aes_keys.first.get();
  d_aeskey = d_hmac_aes_keys.first.get() + d_hmackey_size;
  if (d_verbose) [[unlikely]]
  {
    Logger::message("hmacKey: ", bepaald::bytesToHexString(d_hmackey, d_hmackey_size));
    Logger::message(" aesKey: ", bepaald::bytesToHexString(d_aeskey, d_aeskey_size));
  }

  return true;
}
