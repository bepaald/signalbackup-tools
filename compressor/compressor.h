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

#ifndef COMPRESSOR_H_
#define COMPRESSOR_H_

#include "zlib.h"
#include <memory>

class Compressor
{
  z_stream d_zstream;
  size_t d_buffersize;
  std::unique_ptr<unsigned char[]> d_outbuffer;
  int d_outbuffer_pos;
  bool d_ok;
 public:
  Compressor(int compressionlevel = Z_DEFAULT_COMPRESSION);
  inline ~Compressor();
  inline bool ok() const;
  bool compress(unsigned char *data, long long int datasize, int flush);

  inline auto getAvailable();
};

inline Compressor::~Compressor()
{
  deflateEnd(&d_zstream);
}

inline bool Compressor::ok() const
{
  return d_ok;
}

inline auto Compressor::getAvailable()
{
  d_outbuffer_pos = 0;
  return std::make_tuple(d_outbuffer.get(), d_buffersize - d_zstream.avail_out);
}

#endif
