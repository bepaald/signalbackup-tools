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

#include <openssl/sha.h>
#include <openssl/evp.h>
#include <cmath>

#include "../common_crypto.h"
#include "../common_filesystem.h"
#include "../protobufparser/protobufparser.h"
#include "../backupv2proto_typedef/backupv2proto_typedef.h"
#include "../framewithattachment/framewithattachment.h"

bool BackupV2Writer::writeAttachment(FrameWithAttachment *atframe)
{
  bool badmac = false;
  auto data = atframe->attachmentData(d_verbose, &badmac);
  auto data_size = atframe->attachmentSize();
  std::string localkey_b64 = atframe->reader()->getKey();
  auto [localkey, localkey_size] = Base64::base64StringToBytes(localkey_b64);
  if (!writeAttachment(data, data_size, localkey, localkey_size))
  {
    Logger::error("writing attachment");
    if (localkey)
      delete[] localkey;
    return false;
  }
  if (localkey)
    delete[] localkey;
  return true;
}

bool BackupV2Writer::writeAttachment(unsigned char *data, uint64_t data_size,
                                     unsigned char *localkey, uint64_t localkey_size,
                                     unsigned char *hash, uint64_t hash_size)
{
  // get hash of data (maybe pass this from database?)
  std::unique_ptr<unsigned char []> plaintexthash;
  if (!hash || hash_size != SHA256_DIGEST_LENGTH)
  {
    if (d_verbose) [[unlikely]]
      Logger::message("Calculating hash...");

    plaintexthash.reset(new unsigned char[SHA256_DIGEST_LENGTH]);
    if (!SHA256(data, data_size, plaintexthash.get())) [[unlikely]]
    {
      Logger::error("Failed to get attachment data hash");
      return false;
    }
    hash = plaintexthash.get();
    hash_size = SHA256_DIGEST_LENGTH;
  }

  if (d_verbose) [[unlikely]]
    Logger::message("Attachment file hash: ", bepaald::bytesToHexString(hash, hash_size));

  // concat with localkey and sha256 that concatination to generate filename
  std::unique_ptr<unsigned char[]> tmp(new unsigned char[localkey_size + hash_size]);
  std::memcpy(tmp.get(), hash, hash_size);
  std::memcpy(tmp.get() + hash_size, localkey, localkey_size);
  std::unique_ptr<unsigned char []> filename_bytes(new unsigned char[SHA256_DIGEST_LENGTH]);
  if (!SHA256(tmp.get(), localkey_size + SHA256_DIGEST_LENGTH, filename_bytes.get())) [[unlikely]]
  {
    Logger::error("Failed to get filename");
    return false;
  }
  std::string filename = bepaald::bytesToHexString(filename_bytes, SHA256_DIGEST_LENGTH, true);
  if (d_verbose) [[unlikely]]
    Logger::message("Attachment file name: ", filename);

  if (bepaald::fileOrDirExists(d_rootdir + "/files/" + filename.substr(0, 2) + "/" + filename))
  {
    if (d_verbose)
      Logger::message("Skipping writing of attachment. Already exists: '", d_rootdir, "/files/", std::string_view(filename.data(), 2), "/", filename, "'");
    return true;
  }

  // create directory rootdir/files/filename[0:2]/
  if (!bepaald::createDir(d_rootdir + "/files/" + filename.substr(0, 2)))
  {
    Logger::error("Failed to create directory for attachment: '", d_rootdir, "/files/", std::string_view(filename.data(), 2), "'");
    return false;
  }

  if (localkey_size != 64) [[unlikely]]
  {
    Logger::error("bad localkey-size");
    return false;
  }

  // generate iv, encrypt file, add padding at end
  int constexpr mackey_size = 32;
  unsigned char *mackey = localkey + 32;
  //[[maybe_unused]] int constexpr aeskey_size = 32;
  unsigned char *aeskey = localkey;

  int iv_size = 16;
  [[indeterminate]] unsigned char iv[16];
  if (!bepaald::random_bytes(iv, iv_size)) [[unlikely]]
  {
    Logger::error("Failed to generate IV");
    return false;
  }
#ifdef BEPAALD_REPRODUCABLE
  std::memset(iv, 0, iv_size);
#endif

  int zeropadded_size = std::max(541., std::floor(std::pow(1.05, std::ceil(std::log(data_size) / std::log(1.05)))));
  int zeropadding_size = zeropadded_size - (data_size);
  std::unique_ptr<unsigned char[]> zeropadding;
  if (zeropadding_size)
  {
    zeropadding.reset(new unsigned char[zeropadding_size]);
    std::memset(zeropadding.get(), 0, zeropadding_size);
  }

  std::unique_ptr<EVP_CIPHER_CTX, decltype(&::EVP_CIPHER_CTX_free)> ctx(EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free);
  if (EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_cbc(), nullptr, aeskey, iv) != 1) [[unlikely]]
  {
    Logger::error("CTX INIT FAILED");
    return false;
  }

  int cipher_size = (((data_size + zeropadding_size) - 1) | 15) + 1; // next multiple of 16 above total size of input to encrypt

  std::pair<std::unique_ptr<unsigned char []>, size_t> ciphertext{new unsigned char[cipher_size + iv_size], cipher_size + iv_size};
  std::memcpy(ciphertext.first.get(), iv, iv_size);

  int written = 0;
  int total = iv_size;
  if (EVP_EncryptUpdate(ctx.get(), ciphertext.first.get() + total, &written, data, data_size) != 1) [[unlikely]]
  {
    Logger::error("Failed to encrypt data");
    return false;
  }
  total += written;

  if (zeropadding_size  == 0 ||
      EVP_EncryptUpdate(ctx.get(), ciphertext.first.get() + total, &written, zeropadding.get(), zeropadding_size) != 1) [[unlikely]]
  {
    Logger::error("Failed to encrypt padding");
    return false;
  }
  total += written;

  if (EVP_EncryptFinal_ex(ctx.get(), ciphertext.first.get() + total, &written) != 1) [[unlikely]]
  {
    Logger::error("Failed to finalize decrypt");
    return false;
  }
  ciphertext.second = total + written;

  //std::cout << "Wrote " << ciphertext.second << " bytes ciphertext+iv (" << cipher_size << " expected, TOTAL WITH IV AND MAC: " << ciphertext.second + 32 << std::endl;

  // calculate HMAC
  auto hmac = bepaald::getHmac_sha256(mackey, mackey_size, ciphertext.first.get(), ciphertext.second);
  if (!hmac.first || hmac.second != SHA256_DIGEST_LENGTH) [[unlikely]]
  {
    Logger::error("Failed to calculate HMAC from attachment data");
    return false;
  }

  // write ciphertext (iv+data) + hmac to rootdir/files/filename[0:2]/filename
  std::ofstream out(d_rootdir + "/files/" + filename.substr(0, 2) + "/" + filename, std::ios_base::out | std::ios_base::binary);
  if (!out.is_open()) [[unlikely]]
  {
    Logger::error("Failed to open file '", d_rootdir, "/files/", std::string_view(filename.data(), 2), "/", filename, "' for writing");
    return false;
  }
  if (!out.write(reinterpret_cast<char *>(ciphertext.first.get()), ciphertext.second) ||
      !out.write(reinterpret_cast<char *>(hmac.first.get()), hmac.second))  [[unlikely]]
  {
    Logger::error("Failed to write attachment data to file '", d_rootdir, "/files/", std::string_view(filename.data(), 2), "/", filename, "'");
    return false;
  }

  // append filename (as FilesFrame protobuf) to d_files_out
  // the 'files' file, is a list of 'filesframe' protobuf messages,
  // prepended with the message size as a varint32. The filesframe in
  // practice is always a filename (= 32 byte hash as hexstring) so
  // is 64 bytes, so the varint length is always 66 ('B');
  BackupV2::FilesFrame ff;
  ff.addField<1>(filename);
  unsigned char fieldsize_varint[4] = {static_cast<unsigned char>(ff.size() & 0xff), 0, 0, 0};
  uint32_t fieldsize_varint_size = 1;
  if (ff.size() != 66) [[unlikely]]
  {
    auto fsize = ff.size();
    fieldsize_varint_size = 0;
    while (fsize >= 0x80)
    {
      fieldsize_varint[fieldsize_varint_size++] = 0x80 | (fsize & 0x7f);
      fsize >>= 7;
    }
    fieldsize_varint[fieldsize_varint_size++] = fsize;
  }

  if (!d_files_out.write(reinterpret_cast<char *>(fieldsize_varint), fieldsize_varint_size) ||
      !d_files_out.write(reinterpret_cast<char *>(ff.data()), ff.size())) [[unlikely]]
  {
    Logger::error("Failed to write FilesFrame to file");
    return false;
  }

  return true;
}
