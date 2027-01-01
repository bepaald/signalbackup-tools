/*
  Copyright (C) 2026-2027  Selwin van Dijk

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

#include "backupv2writer.ih"

#include <chrono>

#include "../common_bytes.h"
#include "../common_crypto.h"
#include "../common_filesystem.h"
#include "../backupv2proto_typedef/backupv2proto_typedef.h"
#include "../protobufparser/protobufparser.h"

BackupV2Writer::BackupV2Writer(std::string_view outdir, std::string_view passphrase,
                               bool passphrase_is_new,  std::string const &backupid_b64,
                               std::string const &aci_str, bool verbose)
  :
  BackupV2Common(passphrase, verbose),
  d_verbose(verbose),
  d_ok(false),
  d_chatitemregion_started(false),
  d_rootdir(outdir)
{
  if (!BackupV2Common::ok())
    return;

  //if (!TEMPTEMP::prepareOutputDirectory(outdir, overwrite, false, false))
  //  return;

  // generate a 12 byte IV (0-pad to 16 bytes)

  // for testing, same as input:
  size_t constexpr iv_size_unpadded = 12;
  size_t constexpr iv_size = iv_size_unpadded + 4;
  [[indeterminate]] unsigned char iv[iv_size];
  if (!bepaald::random_bytes(iv, iv_size_unpadded)) [[unlikely]]
  {
    Logger::error("Creating IV");
    return;
  }
#ifdef BEPAALD_REPRODUCABLE
  std::memset(iv, 0, iv_size);
#endif

  std::memset(iv + iv_size_unpadded, 0, 4);

  std::unique_ptr<unsigned char[]> backupid;
  size_t backupid_size = 0;
  if (!passphrase_is_new) // re-using password -> reuse backupid
  {
    if (!backupid_b64.empty()) [[likely]]
    {
      auto [tmp, tmpsize] = Base64::base64StringToBytes(backupid_b64);
      backupid.reset(tmp);
      backupid_size = tmpsize;
      //std::cout << "Re-using passphrase, using backupid: " << bepaald::bytesToHexString(backupid, backupid_size) << std::endl;
    }
    else // impossible?
    {
      Logger::error("backupid not found");
      return;
    }
  }
  else
  {
    if (aci_str.empty()) [[unlikely]]
    {
      Logger::warning("Encrypting backup with new passphrase, but ACI for self was not found.");
      Logger::warning_indent("This may cause warnings while restoring the backup and your contacts will");
      Logger::warning_indent("likely receive a notification of your safety number changing.");
      Logger::warning_indent("To prevent this, either encrypt with the same passphrase as the input file,");
      Logger::warning_indent("or make sure your ACI can be determined, by being a member of a group (even");
      Logger::warning_indent("an otherwise empty one).");
      if (!bepaald::random_bytes(backupid.get(), backupid_size)) [[unlikely]]
      {
        Logger::error("Generating random backup id");
        return;
      }
    }
    else
    {
      int constexpr backupid_info_size = 26;
      unsigned char backupid_info[backupid_info_size] = {'2', '0', '2', '4', '1', '0', '2', '4', '_', 'S', 'I', 'G', 'N', 'A', 'L', '_', 'B', 'A', 'C', 'K', 'U', 'P', '_', 'I', 'D', ':'};
      int constexpr aci_size = 16;
      std::unique_ptr<unsigned char[]> aci_bytes(new unsigned char[aci_size]);
      if (!bepaald::hexStringToBytes(aci_str, aci_bytes.get(), aci_size)) [[unlikely]]
        return;

      unsigned char backupid_material[backupid_info_size + aci_size];
      std::memcpy(backupid_material, backupid_info, backupid_info_size);
      std::memcpy(backupid_material + backupid_info_size, aci_bytes.get(), aci_size);

      auto derived = bepaald::hkdf_sha256(d_backupkey.first.get(), d_backupkey.second,
                                          backupid_material, backupid_info_size + aci_size,
                                          16);
      backupid = std::move(derived.first);
      backupid_size = derived.second;
      //std::cout << "NEW passphrase, using backupid: " << bepaald::bytesToHexString(backupid, backupid_size) << std::endl;
    }
  }

  if (!backupid || backupid_size == 0) [[unlikely]]
  {
    Logger::error("Creating backup id");
    return;
  }

  // derive hmac and aes key from d_backupkey + backupid
  if (!BackupV2Common::getEncryptionKeys(backupid.get(), backupid_size)) [[unlikely]]
    return;

  // encrypt the backupid with IV & d_metadatakey and save to 'metadata'-file
  auto [encrypted_backupid, encrypted_backupid_size] = bepaald::encrypt_aes_256_ctr(d_metadatakey.first.get(), iv,
                                                                                    backupid.get(), backupid_size);
  if (!encrypted_backupid || encrypted_backupid_size == 0) [[unlikely]]
  {
    Logger::error("Failed to encrypt backupid");
    return;
  }
  if (d_verbose) [[unlikely]]
    Logger::message("Encrypted backupid: ", bepaald::bytesToHexString(encrypted_backupid, encrypted_backupid_size));

  BackupV2::EncryptedBackupId encbuid;
  encbuid.addField<1>({iv, iv_size_unpadded});
  encbuid.addField<2>({encrypted_backupid.get(), encrypted_backupid_size});

  BackupV2::Metadata metadata;
  metadata.addField<1>(1); // version (get from input?)
  metadata.addField<2>(encbuid);

  metadata.print();

  std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
  d_snapshotdir = bepaald::toDateString(now, "signal-backup-%Y-%m-%d-%H-%M-%S");
  if (!bepaald::createDir(d_rootdir + "/" + d_snapshotdir)) [[unlikely]]
  {
    Logger::error("Failed to create directory '", d_rootdir, "/", d_snapshotdir, "'");
    return;
  }

  std::ofstream metadatafileout(d_rootdir + "/" + d_snapshotdir + "/metadata", std::ios_base::binary | std::ios_base::out);
  if (!metadatafileout.is_open())
  {
    Logger::error("Failed to open metadata for writing");
    return;
  }
  metadatafileout.write(reinterpret_cast<char *>(metadata.data()), metadata.size());
  metadatafileout.close();
  if (!metadatafileout) [[unlikely]]
  {
    Logger::error("Failed to write metadata");
    return;
  }

  // generate 16 bytes random(?) main_iv and write it
  size_t constexpr main_iv_size = 16;
  [[indeterminate]] unsigned char main_iv[main_iv_size];
  if (!bepaald::random_bytes(main_iv, main_iv_size)) [[unlikely]]
  {
    Logger::error("Creating IV");
    return;
  }
#ifdef BEPAALD_REPRODUCABLE
  std::memset(main_iv, 0, main_iv_size);
#endif

  d_fe.reset(new FileEncryptor(d_rootdir + "/" + d_snapshotdir,
                               d_hmackey, d_hmackey_size,
                               d_aeskey, d_aeskey_size,
                               main_iv, main_iv_size));
  if (!d_fe->ok())
    return;

  d_files_out.open(d_rootdir + "/" + d_snapshotdir + "/files", std::ios_base::binary | std::ios_base::out);
  if (!d_files_out.is_open())
  {
    Logger::error("Failed to open 'files' for writing.");
    return;
  }

  d_ok = true;
}
