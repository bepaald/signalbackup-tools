/*
  Copyright (C) 2024-2026  Selwin van Dijk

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

#ifndef BASEATTACHMENTREADER_H_
#define BASEATTACHMENTREADER_H_

#include <cstdint>
#include <string>

class FrameWithAttachment;

class BaseAttachmentReader
{
 public:
  enum class ReturnCode : std::uint8_t
  {
    BADMAC,
    OK,
    ERROR // note, windows defines 'ERROR' and error macro in wingdi.h. This is disabled by #define NOGDI in this tool
  };

  BaseAttachmentReader() = default;
  BaseAttachmentReader(BaseAttachmentReader const &other) = default;
  BaseAttachmentReader(BaseAttachmentReader &&other) = default;
  BaseAttachmentReader &operator=(BaseAttachmentReader const &other) = default;
  BaseAttachmentReader &operator=(BaseAttachmentReader &&other) = default;
  virtual ~BaseAttachmentReader() = default;
  virtual BaseAttachmentReader *clone() const = 0;

  inline virtual ReturnCode getAttachment(FrameWithAttachment *frame, bool verbose) = 0;
  // this can be overridden in attachment readers to do more cleanup if needed
  inline virtual void clearData() {}
  inline virtual std::string getKey() const { return std::string(); }
};

template <typename T>
class AttachmentReader : public BaseAttachmentReader
{
 private:
  AttachmentReader() = default;
 public:
  virtual BaseAttachmentReader *clone() const override
  {
    return new T(static_cast<T const &>(*this));
  }

  friend T;
};

#endif
