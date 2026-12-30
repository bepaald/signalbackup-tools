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

#include "compressor.ih"

#include "../common_bytes.h"

using bepaald::operator""_MiB;

Compressor::Compressor(int compressionlevel)
  :
  d_buffersize(1_MiB),
  d_outbuffer(new unsigned char[d_buffersize]),
  d_outbuffer_pos(0),
  d_ok(false)
{

  // create outputfile
  //std::ofstream file("name", std::ios_base::binary);
  // if (!file.is_open())
  //   return;

  d_zstream.zalloc = Z_NULL;
  d_zstream.zfree = Z_NULL;
  d_zstream.opaque = Z_NULL;
  d_ok = (deflateInit2(&d_zstream,
                       compressionlevel,
                       Z_DEFLATED,
                       MAX_WBITS + 16, // window bits. +16 to force gzip
                       8, // memory usage (8 = default)
                       Z_DEFAULT_STRATEGY) == Z_OK);
}

bool Compressor::compress(unsigned char *data, long long int datasize, int flush)
{

  int ret;
  //do {
  d_zstream.avail_in = datasize;
  d_zstream.next_in = data;

  //std::cout << "COMPRESS : " << datasize << " bytes" << std::endl;

  //int flush = finish ? Z_FINISH : Z_SYNC_FLUSH;//Z_NO_FLUSH;
  do
  {
    d_zstream.avail_out = d_buffersize - d_outbuffer_pos;
    d_zstream.next_out = d_outbuffer.get() + d_outbuffer_pos;

    // std::cout << "availout_pre = " << d_buffersize - d_outbuffer_pos << std::endl;
    // std::cout << "outppos = " << d_outbuffer_pos << std::endl;

    if ((ret = deflate(&d_zstream, flush)) == Z_STREAM_ERROR) [[unlikely]]
      return false;
    if (ret == Z_BUF_ERROR) [[unlikely]] // output buffer was too small
    {
      //if (d_buffersize < datasize)
      {
        //std::cout << "Increasing buffer (avail out: " << d_zstream.avail_out << ")" << std::endl;
        [[indeterminate]] unsigned char *tmp = new unsigned char[d_buffersize * 2];
        std::memcpy(tmp, d_outbuffer.get(), d_buffersize);
        d_buffersize *= 2;
        d_outbuffer.reset(tmp);
        continue;
      }
    }

    //auto available = d_buffersize - d_zstream.avail_out;
    d_outbuffer_pos = d_buffersize - d_zstream.avail_out;

    // std::cout << "availout_post = " << d_zstream.avail_out << std::endl;
    // std::cout << "outppos_post = " << d_outbuffer_pos << " (" << ret << ")" << std::endl << std::endl;

    // //if (available)
    //   std::cout << "ZIPPART: " << bepaald::bytesToHexString(d_outbuffer, available) << " (" << available << " bytes total)" << std::endl;

  } while (d_zstream.avail_out == 0);

  if (d_zstream.avail_in != 0) [[unlikely]]
    return false;
  //} while (flush != Z_FINISH);


  return (flush == Z_FINISH) ? ret == Z_STREAM_END : ret == Z_OK;
}
