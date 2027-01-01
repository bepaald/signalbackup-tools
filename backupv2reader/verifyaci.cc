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

#include "backupv2reader.h"

#include "../common_crypto.h"

bool BackupV2Reader::verifyAci(std::string const &aci_str) const
{
  //std::cout << "verifying aci : " << aci_str << std::endl;

  int constexpr backupid_info_size = 26;
  unsigned char backupid_info[backupid_info_size] = {'2', '0', '2', '4', '1', '0', '2', '4', '_', 'S', 'I', 'G', 'N', 'A', 'L', '_', 'B', 'A', 'C', 'K', 'U', 'P', '_', 'I', 'D', ':'};
  int constexpr aci_size = 16;
  std::unique_ptr<unsigned char[]> aci_bytes(new unsigned char[aci_size]);
  if (!bepaald::hexStringToBytes(aci_str, aci_bytes.get(), aci_size)) [[unlikely]]
    return false;

  unsigned char backupid_material[backupid_info_size + aci_size];
  std::memcpy(backupid_material, backupid_info, backupid_info_size);
  std::memcpy(backupid_material + backupid_info_size, aci_bytes.get(), aci_size);

  auto derived = bepaald::hkdf_sha256(d_backupkey.first.get(), d_backupkey.second,
                                      backupid_material, backupid_info_size + aci_size,
                                      16);

  //std::cout << bepaald::bytesToHexString(derived.first, derived.second) << std::endl;
  //std::cout << bepaald::bytesToHexString(d_backupid.first, d_backupid.second) << std::endl;

  return derived.second == d_backupid.second &&
    (std::memcmp(derived.first.get(), d_backupid.first.get(), derived.second) == 0);
}
