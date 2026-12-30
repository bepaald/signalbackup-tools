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

#ifndef BV2FRAMEDATA_H_
#define BV2FRAMEDATA_H_

#ifdef BEPAALD_BV2OUTPUT_TEST

#include "../protobufparser/protobufparser.h"
#include "../backupv2proto_typedef/backupv2proto_typedef.h"

struct BV2FrameData
{
  /*
    the backupid is derived from your ACI + the backupkey
    (which is derived from the passphrase).
    If the backupid is not what would be expected when
    deriving from ACI, Signal will believe the backup is
    from another account, and you get a warning about
    losing access to group threads + all your contacts get
    a notification about your safety number changing.

    we may not technically have the users ACI

    1) if we reencrypt with a _new_ passphrase, we _have_ to
    derive a new backupid from it, and the ACI. If we do not
    have the ACI, we warn the user.

    2) if we reencrypt with the same passphrase, we could derive
    the backupid if we have the ACI. But if we dont have the ACI
    we need to re-use the input backupid (so we might as well
    use that if the passphrase is not changed).
   */
  std::string backupid_b64;

  /*
    for testing, I am here just saving all frames.
    eventually, frames should be generated from the
    SQLite database and other imported data as much as
    possible.

    If some data (protobuf message) from a frame cant be
    regenerated from imported data, save it here and
    add it to the generated frame with addField<>().

    If nearly all data from a (sub)message can not be
    generated, just save the entire parent protobuf message
    and use deleteField()+addField<>() to replace
    anything that needs replacing
  */

  BackupV2::BackupInfo backupinfo_frame;
  std::vector<BackupV2::Frame> frames;
};

#endif

#endif
