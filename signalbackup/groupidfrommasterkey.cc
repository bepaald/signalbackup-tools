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

#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/sha.h>

std::string SignalBackup::groupIdFromMasterKey(std::pair<unsigned char *, uint64_t> const &masterkey) const
{
  // Calc sha256 digest from group secret param (label), masterkey, and squeezeinput, each time using the previous sha256 as key for the next (starting with all 0)
  if (!masterkey.first || masterkey.second != 32) [[unlikely]]
    return std::string();

  unsigned char gid[SHA256_DIGEST_LENGTH] = {0}; // for the output
  static std::string_view constexpr label("Signal_ZKGroup_20200424_GroupMasterKey_GroupSecretParams_DeriveFromMasterKey\0", 77); // note! null terminated
  std::unique_ptr<unsigned char []> masterkey_null(new unsigned char[masterkey.second + 1]); // masterkey gets null appended
  std::memcpy(masterkey_null.get(), masterkey.first, masterkey.second);
  masterkey_null[masterkey.second] = 0x00;
  static unsigned char squeezeinput[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0x01}; //finalize
  unsigned int outsize;

  if (!HMAC(EVP_sha256(), gid, SHA256_DIGEST_LENGTH, reinterpret_cast<unsigned char const *>(label.data()), label.size(), gid, &outsize) ||
      !HMAC(EVP_sha256(), gid, SHA256_DIGEST_LENGTH, masterkey_null.get(), masterkey.second + 1, gid, &outsize) ||
      !HMAC(EVP_sha256(), gid, SHA256_DIGEST_LENGTH, squeezeinput, sizeof(squeezeinput), gid, &outsize)) [[unlikely]]
    return std::string();

  return "__signal_group__v2__!" + bepaald::bytesToHexString(gid, SHA256_DIGEST_LENGTH, true);
}
