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

#ifndef BACKUPV2WRITER_H_
#define BACKUPV2WRITER_H_

#include <fstream>
#include <memory>

#include <openssl/evp.h>
#include <openssl/sha.h>
#include <openssl/hmac.h>
#include <openssl/aes.h>

#include "../common_bytes.h"
#include "../logger/logger.h"
#include "../backupv2common/backupv2common.h"
#include "../compressor/compressor.h"

class FrameWithAttachment;

class BackupV2Writer : private BackupV2Common
{
  class FileEncryptor
  {
    std::ofstream d_main_out;
    std::unique_ptr<EVP_MAC, decltype(&::EVP_MAC_free)> d_mac;
    std::unique_ptr<EVP_MAC_CTX, decltype(&::EVP_MAC_CTX_free)> d_hmac_ctx;
    std::unique_ptr<EVP_CIPHER_CTX, decltype(&::EVP_CIPHER_CTX_free)> d_aes_ctx;
    bool d_ok;
   public:
    FileEncryptor(std::string const &targetdir,
                  unsigned char *mackey, int mackey_size,
                  unsigned char *aeskey, int aeskey_size [[maybe_unused]],
                  unsigned char *iv, int iv_size [[maybe_unused]])
      :
      d_main_out(targetdir + "/main", std::ios_base::out | std::ios_base::binary),
      d_mac(EVP_MAC_fetch(nullptr, "hmac", nullptr), &::EVP_MAC_free),
      d_hmac_ctx(EVP_MAC_CTX_new(d_mac.get()), &::EVP_MAC_CTX_free),
      d_aes_ctx(EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free),
      d_ok(false)
    {
      if (!d_main_out.is_open())
      {
        Logger::error("opening main for writing");
        return;
      }

      // create+init encryption context
      if (!d_aes_ctx)
      {
        Logger::error("Failed to create aes ctx");
        return;
      }
      //EVP_CIPHER_CTX_set_padding(d_aes_ctx.get(), 0);
      if (EVP_EncryptInit_ex(d_aes_ctx.get(), EVP_aes_256_cbc(), nullptr, aeskey, iv) != 1) [[unlikely]]
      {
        Logger::error("CTX INIT FAILED");
        return;
      }

      // create+init hmac context
      if (!d_hmac_ctx)
      {
        Logger::error("Failed to create hmac ctx");
        return;
      }
      char digest[] = "SHA256";
      OSSL_PARAM params[] = {OSSL_PARAM_construct_utf8_string("digest", digest, 0), OSSL_PARAM_construct_end()};
      if (EVP_MAC_init(d_hmac_ctx.get(), mackey, mackey_size, params) != 1) [[unlikely]]
      {
        Logger::error("Failed to init hmac ctx");
        return;
      }

      setIV(iv, 16);

      d_ok = true;
    }

    FileEncryptor(FileEncryptor const &) = delete;
    FileEncryptor(FileEncryptor &&) = delete;
    FileEncryptor operator=(FileEncryptor const &) = delete;
    FileEncryptor operator=(FileEncryptor &&) = delete;

   private:
    bool setIV(unsigned char *data, int datasize)
    {
      // update hmac with iv
      if (EVP_MAC_update(d_hmac_ctx.get(), data, datasize) != 1)
      {
        Logger::error("Failed to update hmac");
        return false;
      }

      d_main_out.write(reinterpret_cast<char *>(data), datasize);
      return d_main_out.good();
    }

   public:
    bool write(unsigned char *data, int datasize)
    {
      // encrypt data
      std::unique_ptr<unsigned char[]> encryptedframe(new unsigned char[datasize + AES_BLOCK_SIZE]);
      int l = datasize;
      if (EVP_EncryptUpdate(d_aes_ctx.get(), encryptedframe.get(), &l, data, datasize) != 1) [[unlikely]]
      {
        Logger::error("Failed to update encrypt frame");
        return false;
      }

      // update hmac with encrypted data
      if (EVP_MAC_update(d_hmac_ctx.get(), encryptedframe.get(), l) != 1)
      {
        Logger::error("Failed to update hmac");
        return false;
      }

      // write encrypted data
      d_main_out.write(reinterpret_cast<char *>(encryptedframe.get()), l);

      return d_main_out.good();
    }

    auto finish()
    {
      // finalize encryption
      std::unique_ptr<unsigned char[]> encryptedframe(new unsigned char[AES_BLOCK_SIZE]);
      int l = 0;
      if (EVP_EncryptFinal_ex(d_aes_ctx.get(), encryptedframe.get(), &l) != 1)
      {
        Logger::error("Failed to finalize encrypt");
        return false;
      }

      //std::cout << "FINALIZE GOT " << l << " bytes" << std::endl;
      //std::cout << bepaald::bytesToHexString(encryptedframe, l) << std::endl;

      // update hmac with any remaining encrypted data
      if (l > 0)
      {
        d_main_out.write(reinterpret_cast<char *>(encryptedframe.get()), l);
        if (EVP_MAC_update(d_hmac_ctx.get(), encryptedframe.get(), l) != 1)
        {
          Logger::error("Failed to update hmac");
          return false;
        }
      }

      // finalize hmac and write to file
      unsigned char rawhash[SHA256_DIGEST_LENGTH];
      if (EVP_MAC_final(d_hmac_ctx.get(), rawhash, nullptr, SHA256_DIGEST_LENGTH) != 1) [[unlikely]]
      {
        Logger::error("Failed to finalize hmac");
        return false;
      }

      //Logger::message("OUTPUTMAC: ", bepaald::bytesToHexString(rawhash, SHA256_DIGEST_LENGTH));

      d_main_out.write(reinterpret_cast<char *>(rawhash), SHA256_DIGEST_LENGTH);
      d_main_out.close();
      return d_main_out.good();
    }

    bool ok() const
    {
      return d_ok;
    }
  };

  bool d_verbose;
  bool d_ok;
  Compressor d_compressor;
  bool d_chatitemregion_started;
  std::unique_ptr<FileEncryptor> d_fe;
  std::ofstream d_files_out;
  std::string d_rootdir;
  std::string d_snapshotdir;
 public:
  BackupV2Writer(std::string_view outdir, std::string_view passphrase,
                 bool passphrase_is_new, std::string const &backupid_b64,
                 std::string const &aci, bool verbose);
  BackupV2Writer(BackupV2Writer const &other) = delete;
  bool writeFrame(unsigned char *data, uint64_t datasize, int frametype, bool last = false);
  bool writeHeader(unsigned char *data, uint64_t datasize);
  bool writeAttachment(FrameWithAttachment *atframe);
  bool writeAttachment(unsigned char *data, uint64_t datasize,
                       unsigned char *localkey, uint64_t localkey_size,
                       unsigned char *hash = nullptr, uint64_t hashsize = 0);
  inline bool finish();
  inline bool ok() const;
};

inline bool BackupV2Writer::finish()
{
  if (!d_compressor.compress(nullptr, 0, Z_FINISH)) [[unlikely]]
  {
    std::cout << "Error flushing gzip stream" << std::endl;
    return false;
  }
  auto [gzdata, gzdata_size] = d_compressor.getAvailable();
  if (gzdata_size)
  {
    bool res = d_fe->write(gzdata, gzdata_size);
    if (!res)
      return false;
  }
  return d_fe->finish();
}

inline bool BackupV2Writer::ok() const
{
  return d_ok;
}

#endif
