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

#include "backupv2reader.h"

#include "../common_be.h"
#include "../common_crypto.h"
#include "../common_filesystem.h"
#include "../backupv2proto_typedef/backupv2proto_typedef.h"
#include "../protobufparser/protobufparser.h"

bool BackupV2Reader::getKeys()
{
  // read metadata-file, get IV and pad it to 16 bytes, get encrypted backupkey
  auto [metadata_data, metadata_size] = bepaald::readFileFully(d_snapshotdir + "/metadata");
  if (!metadata_data || metadata_size == 0) [[unlikely]]
    return false;

  BackupV2::Metadata metadata(metadata_data.get(), metadata_size);
  //metadata.print();
  if (d_verbose) [[unlikely]]
  {
    auto version = metadata.getFieldView<1>();
    if (version.has_value())
      Logger::message("Backup version: ", version.value());
  }

  auto encryptedbackupid = metadata.getFieldView<2>();
  if (!encryptedbackupid.has_value()) [[unlikely]]
  {
    Logger::error("Failed to get encrypted backup_id from metadata");
    return false;
  }
  auto iv_field = encryptedbackupid.value().getFieldView<1>();
  auto encryptedbackupid_field = encryptedbackupid.value().getFieldView<2>();

  if (!iv_field.has_value() ||
      !encryptedbackupid_field.has_value()) [[unlikely]]
  {
    Logger::error("Failed to get required fields from metadata");
    return false;
  }

  auto [metadata_encryptedid, metadata_encryptedid_size] = encryptedbackupid_field.value();
  auto [metadata_iv, metadata_iv_size] = iv_field.value();
  if (metadata_iv_size != 12) [[unlikely]]
  {
    Logger::error("Unexpected IV size in metadata (", metadata_iv_size, ")");
    return false;
  }
  // iv needs to be 16 bytes for CTR mode, but only 12 bytes is in metadata (Signal adds 4 bytes for the counter themselves)
  int constexpr metadata_iv_padded_size = 16;
#if __cpp_lib_smart_ptr_for_overwrite >= 202002L
  std::unique_ptr<unsigned char []> metadata_iv_padded = std::make_unique_for_overwrite<unsigned char []>(metadata_iv_padded_size);
#else
  std::unique_ptr<unsigned char []> metadata_iv_padded = std::make_unique<unsigned char []>(metadata_iv_padded_size);
#endif
  std::memcpy(metadata_iv_padded.get(), metadata_iv, metadata_iv_size);
  std::memset(metadata_iv_padded.get() + metadata_iv_size, 0, 4);

  if (d_verbose) [[unlikely]]
  {
    Logger::message("  Metadata IV (padded): ", bepaald::bytesToHexString(metadata_iv_padded, metadata_iv_padded_size));
    Logger::message("  Metadata encryptedid: ", bepaald::bytesToHexString(metadata_encryptedid, metadata_encryptedid_size));
  }

  // now decrypt the backup_id with the metadatakey and IV:
  d_backupid = bepaald::decrypt_aes_256_ctr(d_metadatakey.first.get(), metadata_iv_padded.get(),
                                            metadata_encryptedid, metadata_encryptedid_size);
  if (!d_backupid.first || d_backupid.second == 0) [[unlikely]]
  {
    Logger::error("Failed to decrypt backupid");
    return false;
  }

  if (d_verbose) [[unlikely]]
    Logger::message("backupId: ", bepaald::bytesToHexString(d_backupid.first, d_backupid.second));

  return getEncryptionKeys(d_backupid.first, d_backupid.second);
}
