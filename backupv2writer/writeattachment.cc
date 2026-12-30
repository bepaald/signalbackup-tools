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

#include "backupv2writer.ih"

#include <openssl/sha.h>
#include <openssl/evp.h>
#include <cmath>

#include "../common_crypto.h"
#include "../common_filesystem.h"
#include "../protobufparser/protobufparser.h"
#include "../backupv2proto_typedef/backupv2proto_typedef.h"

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
  /*
  if (filename == "0b3a455bbf453abeab5e41ca531dc6f84380301d23ebb951344973f2c72b74d5")
    bepaald::hexStringToBytes("dae10eb039cc8514a1bfe5ab0c435fcc", iv, iv_size);
  else if (filename == "13e99aa05363a2194ed37741628bde1a90187611f05f6d89ff085a5370833695")
    bepaald::hexStringToBytes("d89daf4c6322df6c61bd9b1188a46412", iv, iv_size);
  else if (filename == "203c239cfbbe453972c984aa948d391ddf5065b4da338fd2262d0cb934587b66")
    bepaald::hexStringToBytes("85fbf9928f186481fdcb661ced673ae5", iv, iv_size);
  else if (filename == "4348a7864a3421a8fcf816e700ea32e4ee527cfb9de0137cac76946af20476a7")
    bepaald::hexStringToBytes("aa0f32c0cec4cf9aba0b23ebf97f21d9", iv, iv_size);
  else if (filename == "44dc61022da9b880b52b7a3b026693132b9294e0c0bbdd22a4ea84661140825f")
    bepaald::hexStringToBytes("e6cf7df52fc193d37d0a2d8097b1ec6f", iv, iv_size);
  else if (filename == "72bae52b08e902f5e89c1d10c4d24487ae0875856855580e43fbeeaaa9b64847")
    bepaald::hexStringToBytes("0469c8d18b91dd65c48b641e2fb06159", iv, iv_size);
  else if (filename == "7a610770aed1a1703def84c3fb95a7f9aa52f74cfd7a68e99514528e3455c751")
    bepaald::hexStringToBytes("bdb8d2b3be446c4a53c2cbb4b59955b5", iv, iv_size);
  else if (filename == "7eda1f34127fa8ec52b727f50e138d665887f054ed9f81a919d66fdf2db3d659")
    bepaald::hexStringToBytes("43cd17af4ef8d9adde477fad10976f08", iv, iv_size);
  else if (filename == "97af403a513c1d0ecbd2887e3e85657ac91ee023b9b6fe58a8bfdac27f5e41ec")
    bepaald::hexStringToBytes("1c121d35bf7941ba744bfee555da9678", iv, iv_size);
  else if (filename == "b1bf50e96e0ddd68a79d25f9eeaa87253e53344977728ceb9befdc0f1201793c")
    bepaald::hexStringToBytes("af37179ec266e88e8d4c4ee0a86bd44f", iv, iv_size);
  else if (filename == "d0ae62f90ccf4d6032da545efe2c4f8f9492b8f1e3570ba373e2c8a4e85f5891")
    bepaald::hexStringToBytes("5237fc45c4b036e7b9392c7921f8f807", iv, iv_size);
  else
    bepaald::random_bytes(iv, iv_size);
  */
  if (!bepaald::random_bytes(iv, iv_size)) [[unlikely]]
  {
    Logger::error("Failed to generate IV");
    return false;
  }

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


/*
  All media from DEV_ZTE :

  MEDIANAME    : 4348a7864a3421a8fcf816e700ea32e4ee527cfb9de0137cac76946af20476a7
  SIZE         : 599039
  LOCALKEY     : (hex:) 58 0c ba 43 bd 69 7e 1e c5 20 e7 5f d5 81 5e 89 21 52 df 5d 6d 25 75 ec 85 90 f1 2c b0 50 9d d8 bb f6 c4 b2 20 a8 38 aa d2 72 f8 90 60 ba 79 87 67 5c d6 13 71 af e4 28 2c 48 55 b5 da c2 91 a1
  PLAINTEXTHASH: (hex:) c3 83 59 76 f0 fc 9a 71 a2 ae 43 e9 cd 97 29 44 cb 2c 01 93 01 b6 b5 a2 33 70 50 68 19 65 63 f9

  MEDIANAME    : d0ae62f90ccf4d6032da545efe2c4f8f9492b8f1e3570ba373e2c8a4e85f5891
  SIZE         : 816199
  LOCALKEY     : (hex:) 1c d9 92 ba 5a fb 2d e4 ce 59 be 06 b9 ff fd c3 d0 5b 05 b8 d0 4c d7 38 4a 2c 8f e3 61 55 c0 af ff a1 14 1e 6e 6b f2 44 a8 93 1a df f2 16 c9 b2 ff e0 ff 0e 73 6b 91 94 7e 37 ff 5e 11 e4 1f 6e
  PLAINTEXTHASH: (hex:) f6 98 74 5a 0e 93 9e 66 e1 a1 09 09 cd b9 e9 43 19 ba e7 72 22 da 80 f1 97 89 53 08 51 a9 1c c8

  MEDIANAME    : 97af403a513c1d0ecbd2887e3e85657ac91ee023b9b6fe58a8bfdac27f5e41ec
  SIZE         : 283054
  LOCALKEY     : (hex:) d3 e5 20 55 80 4f c4 98 37 00 94 32 ef f5 02 b5 9b 6c aa 2a df fd 7d 68 fe 17 92 d5 a5 6b 18 a7 f8 c0 d4 7d 8f 36 02 77 13 2c b0 ac bc 70 3e a0 e4 31 c7 3e ba ec 32 b5 d1 3e 69 39 ce 5a 69 5c
  PLAINTEXTHASH: (hex:) e6 aa ea ac 56 d4 68 69 b6 13 71 82 e5 ae 27 2c 04 a6 f6 b2 6c 16 64 cd f2 04 b3 ef 83 d4 9d 34

  MEDIANAME    : 7a610770aed1a1703def84c3fb95a7f9aa52f74cfd7a68e99514528e3455c751
  SIZE         : 218987
  LOCALKEY     : (hex:) f5 d9 89 20 ce ce 83 02 f3 e1 39 b7 d0 98 38 d0 d0 2f 38 73 71 31 a7 a0 69 c4 d4 50 47 7c a3 bf c6 ff 3e a4 b9 63 4b 4b 87 c0 0a fc a7 64 2c ff cc 74 f1 24 70 62 08 23 66 50 19 eb 3d 10 c2 f0
  PLAINTEXTHASH: (hex:) fa ff 2d a5 7e c4 dd 4e 43 34 fb 66 3a 7c 52 c6 53 9a 05 c8 51 86 c8 e2 1d b2 47 5d 4d 20 51 9e

  MEDIANAME    : 7a610770aed1a1703def84c3fb95a7f9aa52f74cfd7a68e99514528e3455c751
  SIZE         : 218987
  LOCALKEY     : (hex:) f5 d9 89 20 ce ce 83 02 f3 e1 39 b7 d0 98 38 d0 d0 2f 38 73 71 31 a7 a0 69 c4 d4 50 47 7c a3 bf c6 ff 3e a4 b9 63 4b 4b 87 c0 0a fc a7 64 2c ff cc 74 f1 24 70 62 08 23 66 50 19 eb 3d 10 c2 f0
  PLAINTEXTHASH: (hex:) fa ff 2d a5 7e c4 dd 4e 43 34 fb 66 3a 7c 52 c6 53 9a 05 c8 51 86 c8 e2 1d b2 47 5d 4d 20 51 9e

  MEDIANAME    : b1bf50e96e0ddd68a79d25f9eeaa87253e53344977728ceb9befdc0f1201793c
  SIZE         : 763551
  LOCALKEY     : (hex:) 23 32 9b 33 3a 5b 60 ab 9a 08 25 52 1d c3 d2 5d fb a5 c3 a0 a2 f3 16 60 85 62 b8 88 7d c9 db a0 e7 b1 53 9b 20 8e 95 25 c8 7c 09 b0 4c ee aa 55 0a e1 ae e2 4d 25 73 86 0b 27 e5 c5 6e 26 c3 2c
  PLAINTEXTHASH: (hex:) 3b c4 03 ad c2 e5 49 84 e7 3c 20 c7 07 6d 18 dd 43 88 ec ef ba 69 b4 a2 ca 99 c4 c4 4d 37 36 da

  MEDIANAME    : 7eda1f34127fa8ec52b727f50e138d665887f054ed9f81a919d66fdf2db3d659
  SIZE         : 778774
  LOCALKEY     : (hex:) 3f 86 81 27 54 b1 17 ee 63 0d 0b d3 50 6d 70 33 3d 03 6d c4 e3 8b bd 28 5b 67 c2 63 a5 19 cb f3 96 c9 1c e8 1e a8 22 c5 65 35 97 51 96 70 b2 07 e8 26 96 4f 88 ce 87 23 ec d6 57 b0 40 5d 72 fa
  PLAINTEXTHASH: (hex:) de 00 5a e4 29 fd 79 f1 66 64 7d 1b 06 91 a4 01 c6 49 22 8d 20 36 0b 05 5a c0 98 b8 95 57 5d 5b

  MEDIANAME    : 72bae52b08e902f5e89c1d10c4d24487ae0875856855580e43fbeeaaa9b64847
  SIZE         : 220736
  LOCALKEY     : (hex:) 1f f6 9f c6 1c 18 7a d2 29 de 77 25 f9 0c 32 20 7c 7e e3 91 f4 21 1d e3 f9 8d 67 3d 72 de f0 ca a3 84 3d 7c df 01 d6 ef b5 67 cd fe 6f 16 b6 5b c8 ce 12 07 0e 30 b0 62 8c 04 d6 aa 80 80 fc 7b
  PLAINTEXTHASH: (hex:) 17 c6 ad b9 d6 a0 09 0a 31 97 b7 ca 83 ec da 43 e6 96 50 9a 64 82 29 7c e7 fb e6 cc 3a 3a 49 39

  MEDIANAME    : 0b3a455bbf453abeab5e41ca531dc6f84380301d23ebb951344973f2c72b74d5
  SIZE         : 919348
  LOCALKEY     : (hex:) 8d 0e ff 07 b1 8d 77 cb a4 03 86 4b 55 eb 66 4b 0e a1 b1 00 70 5f a9 06 72 08 bf e3 c9 85 6c 57 d5 55 f5 03 3a b8 f1 a0 fc 08 87 02 4d 2d f1 e9 fd 20 73 81 23 78 45 5d 3f d7 22 fd 7e 61 d3 93
  PLAINTEXTHASH: (hex:) 61 c3 55 c8 c1 dc f1 d3 3f 62 17 4c 41 27 66 d7 57 78 2d 22 1c 52 29 42 6e 49 b8 93 37 a0 51 39

  MEDIANAME    : 44dc61022da9b880b52b7a3b026693132b9294e0c0bbdd22a4ea84661140825f
  SIZE         : 839976
  LOCALKEY     : (hex:) 12 9e 22 20 cf 44 3c d2 41 46 ba 6d a0 f5 37 ad 3f 55 40 7b c9 99 69 7d 7a d9 46 fb a7 d7 23 01 25 e9 f1 ba 13 70 24 80 9a 97 74 aa e2 53 01 35 b2 6b e9 8a cd 78 db 14 66 2d 9e df 92 5a 9f 64
  PLAINTEXTHASH: (hex:) 11 52 19 ff 87 f0 4d 11 77 5e e2 4f 19 4a 29 85 72 47 33 06 a4 86 8d 6f 65 eb 57 b8 68 c8 0c fb

  MEDIANAME    : 13e99aa05363a2194ed37741628bde1a90187611f05f6d89ff085a5370833695
  SIZE         : 1001341
  LOCALKEY     : (hex:) 66 0e b7 a9 a1 01 40 79 02 2d e7 92 b9 72 86 91 ce 6e b7 50 5a 3b 7a 15 4c f4 2a a6 14 16 43 63 1b 51 32 43 ce 57 ea 50 2a f1 3f 8f 7d 80 de 4d b7 b4 71 29 a8 a7 f8 a0 9f c9 af 3f 76 ef a0 86
  PLAINTEXTHASH: (hex:) ff bb fe 61 66 6c 59 7a ef bd c1 c5 c7 1d 50 a7 f2 63 bd 2f 49 cd a1 1c 0d a6 81 8a f4 3b ef 76

  MEDIANAME    : 203c239cfbbe453972c984aa948d391ddf5065b4da338fd2262d0cb934587b66
  SIZE         : 904355
  LOCALKEY     : (hex:) 1a 6b 6b 1f 42 72 77 62 3c 5c bd 76 9d 7b 4e f2 e1 94 14 44 eb 5c ce 63 11 d2 df 73 97 39 bb 48 81 6e 94 99 6e 78 ac a1 de 63 59 1d 9d 21 94 14 d1 1e b2 74 f3 56 c4 a1 b1 58 66 20 41 f8 25 be
  PLAINTEXTHASH: (hex:) e1 7e 4e 12 d8 3a 19 53 86 c9 ce ef e6 4d 27 60 15 83 8c e6 19 26 2f cd b8 cd a3 00 59 b4 d4 bc
*/
