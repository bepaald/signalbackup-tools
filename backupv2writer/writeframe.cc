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

#include <array>

#include "../common_bytes.h"
#include "../backupv2proto_typedef/backupv2proto_typedef.h"
#include "../protobufparser/protobufparser.h"

#define HEADER -1

bool BackupV2Writer::writeHeader(unsigned char *data, uint64_t datasize)
{
  return writeFrame(data, datasize, HEADER, false);
}

bool BackupV2Writer::writeFrame(unsigned char *data, uint64_t datasize, int frametype, bool last)
{
  //bool flushed = false;

  if (!d_chatitemregion_started && frametype == CHATITEM_FRAMENUMBER)
  {
    d_chatitemregion_started = true;
    if (!d_compressor.compress(nullptr, 0, Z_FULL_FLUSH))
    {
      Logger::error("error chatitem flush");
      return false;
    }
  }

  auto toVarInt = [](uint64_t in) STATICLAMBDA
  {
    std::array<unsigned char, 8> out;
    int size = 0;
    while (in > 127)
    {
      out[size] = ((static_cast<uint8_t>(in & 127)) | 128);
      in >>= 7;
      ++size;
    }
    out[size++] = (static_cast<uint8_t>(in)) & 127;
    return std::make_tuple(out, size);
  };

  auto [framesize, framesize_size] = toVarInt(datasize);

  if (!d_compressor.compress(framesize.data(), framesize_size, Z_NO_FLUSH) ||
      !d_compressor.compress(data, datasize, last ? Z_FINISH : Z_NO_FLUSH)) [[unlikely]]
  {
    Logger::error("Error compress");
    return false;
  }

  if ((frametype == ACCOUNTDATA_FRAMENUMBER ||
       frametype == RECIPIENT_FRAMENUMBER ||
       frametype == HEADER) &&
      !last)
  {
    if (!d_compressor.compress(nullptr, 0, Z_FULL_FLUSH))
    {
      Logger::error("error account/contact flush");
      return false;
    }
  }

  auto [gzdata, gzdata_size] = d_compressor.getAvailable();
  if (gzdata_size)
  {
    //char endblock[5] = {'\x00', '\x00', '\x00', '\xff', '\xff'};
    bool res = d_fe->write(gzdata, gzdata_size);
    // if (flushed)
    //   tmpout.write(endblock, 5);
    //std::cout << "ZIPPART: " << bepaald::bytesToHexString(gzdata, gzdata_size) <<
    //  (flushed ? bepaald::bytesToHexString(reinterpret_cast<unsigned char *>(endblock), 5) : "") <<
    //  " (" << gzdata_size + (flushed ? 5 : 0) << " bytes total)" << std::endl;

    // if (flushed && frametype != HEADER)
    // {
    //   BackupV2::Frame f(data, datasize);
    //   std::cout << "FRAME: " << bepaald::bytesToHexString(data, datasize) << " (" << datasize << ")" << " " << bepaald::bytesToHexString(framesize.data(), framesize_size) << " "; f.print();
    // }

    if (last)
      return d_fe->finish();
    return res;
  }

  //std::cout <<

  // get compressed data

  // encrypt it

  // write it

  return true;
}
