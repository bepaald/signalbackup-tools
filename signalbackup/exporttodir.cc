/*
  Copyright (C) 2019-2026  Selwin van Dijk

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

#ifdef BEPAALD_BV2OUTPUT_TEST
#include "../backupv2writer/backupv2writer.h"
#include "../bv2framedata/bv2framedata.h"
#endif

bool SignalBackup::exportBackupToDir(std::string const &directory, std::string const &passphrase [[maybe_unused]], bool overwrite,
                                     bool keepattachmentdatainmemory, bool onlydb, bool raw [[maybe_unused]])
{
  Logger::message("\nExporting backup to '", directory, "'");

  if (!prepareOutputDirectory(directory, overwrite))
    return false;

#ifdef BEPAALD_BV2OUTPUT_TEST
  if (d_isbackupv2 && !raw)
  {
    std::string newpw = passphrase;
    if (newpw.empty())
      newpw = d_passphrase;
    if (newpw.empty())
    {
      Logger::error("Need password to create encrypted backup file.");
      return false;
    }
    BackupV2Writer bv2writer(directory, newpw, newpw != d_passphrase,
                             d_bv2framedata.backupid_b64, "",//d_selfuuid,
                             d_verbose);
    if (!bv2writer.ok()) [[unlikely]]
    {
      Logger::error("Error creating BackupV2Writer");
      return false;
    }

    // generate frames here, retrieve what's missing from BV2FrameData
    // order of frames is important!
    // when the input is something with an attachment, get the data and
    // the localkey from d_attachments[]->attachmentData() and
    // d_attachments[]->reader()->getKey()

    // first BackupInfo frame
    if (!bv2writer.writeHeader(d_bv2framedata.backupinfo_frame.data(), d_bv2framedata.backupinfo_frame.size())) [[unlikely]]
    {
      Logger::error("Failed to write BackupInfo frame");
      return false;
    }

    std::vector<decltype(d_attachments.begin())> writtenattachments;

    for (auto &f : d_bv2framedata.frames)
    {
      //Logger::message("OUTPUT HANDLING FRAME:");
      //f.print();

      // just for testing, change the localkey for attachments...
      // !note this is technically not correct! multiple different
      // attachments could have the same localkey
      // get attachment... (for standard message?)
      // frame -(4)> chatitem -(11)> standard message -(3)> messageattachment -(1)> LocatorInfo -(13)> FilePointer -(9/10)> 'LocalKey'/'PlainTextHash'
      auto standardmessage = f.getField<4, 11>();
      if (standardmessage.has_value())
      {
        auto msg_attachments = standardmessage->getFieldView<3>();
        std::vector<BackupV2::MessageAttachment> new_msg_attachments;
        for (unsigned int i = 0; i < msg_attachments.size(); ++i)
        {
          //Logger::message(" *** ", msg_attachments.size(), " Attachments");
          auto locator_info_field = msg_attachments[i].getField<1, 13>();
          if (!locator_info_field.has_value())
            continue;

          auto localkey_field = locator_info_field->getField<9>();
          if (!localkey_field.has_value())
            continue;

          std::string localkey_b64 = Base64::bytesToBase64String(localkey_field.value().first.get(), localkey_field.value().second);


          for (auto it = d_attachments.begin(); it != d_attachments.end(); it++)
          {
            if (it->second->reader()->getKey() == localkey_b64)
            {
              bool badmac = false;
              auto data = it->second->attachmentData(d_verbose, &badmac);
              auto data_size = it->second->length();

              auto [localkey, localkey_size] = Base64::base64StringToBytes(localkey_b64);
              localkey[0] += 1;

              if (!bv2writer.writeAttachment(data, data_size, localkey, localkey_size))
              {
                Logger::error("writing attachment");
                if (localkey)
                  delete[] localkey;
                continue;
              }
              writtenattachments.push_back(it);

              // change the localkey in the frame...
              BackupV2::MessageAttachment new_msg_attachment(msg_attachments[i].data(), msg_attachments[i].size());
              //new_msg_attachment.print();
              auto locatorinfo = msg_attachments[i].getField<1>();
              auto filepointer = locatorinfo->getField<13>();
              filepointer->deleteFields(9);
              filepointer->addField<9>({localkey, localkey_size});
              locatorinfo->deleteFields(13);
              locatorinfo->addField<13>(filepointer.value());
              new_msg_attachment.deleteFields(1);
              new_msg_attachment.addField<1>(locatorinfo.value());
              new_msg_attachments.push_back(new_msg_attachment);
              //new_msg_attachment.print();

              //std::cout << "NEW LOCALKEY: " << bepaald::bytesToHexString(localkey, localkey_size) << std::endl;

              if (localkey)
                delete[] localkey;
            }
          }
        }

        if (new_msg_attachments.size())
        {
          standardmessage->deleteFields(3);
          for (unsigned int i = 0; i < new_msg_attachments.size(); ++i)
            standardmessage->addField<3>(new_msg_attachments[i]);
          auto field4 = f.getField<4>();
          field4->deleteFields(11);
          field4->addField<11>(standardmessage.value());
          f.deleteFields(4);
          f.addField<4>(field4.value());
        }

      }

      //f.print();

      int32_t frame_type = f.getFirstFieldNumber();
      if (!bv2writer.writeFrame(f.data(), f.size(), frame_type)) [[unlikely]]
      {
        Logger::error("Failed to write frame:");
        f.print();
        return false;
      }
    }

    // write attachments not in standardmessage/messageattachment:
    for (auto it = d_attachments.begin(); it != d_attachments.end(); it++)
    {
      if (std::find(writtenattachments.begin(), writtenattachments.end(), it) == writtenattachments.end())
      {
        bool badmac = false;
        auto data = it->second->attachmentData(d_verbose, &badmac);
        auto data_size = it->second->length();
        std::string localkey_b64 = it->second->reader()->getKey();
        auto [localkey, localkey_size] = Base64::base64StringToBytes(localkey_b64);
        if (!bv2writer.writeAttachment(data, data_size, localkey, localkey_size))
        {
          Logger::error("writing attachment");
          if (localkey)
            delete[] localkey;
          continue;
        }
        //else
          //std::cout << "Wrote attachment, localkey: " << localkey_b64 << std::endl;

        if (localkey)
          delete[] localkey;
      }
    }

    return bv2writer.finish();
  }
#endif

  // else, not backupv2, or raw requested

  bool exportok = true;

  // export headerframe:
  if (!onlydb)
  {
    Logger::message("Writing HeaderFrame...");
    if (!writeRawFrameDataToFile(directory + "/Header.sbf", d_headerframe)) [[unlikely]]
    {
      Logger::error("Failed to write headerframe");
      exportok = false;
    }

    // export databaseversionframe
    Logger::message("Writing DatabaseVersionFrame...");
    if (!writeRawFrameDataToFile(directory + "/DatabaseVersion.sbf", d_databaseversionframe)) [[unlikely]]
    {
      Logger::error("Failed to write databaseversionframe");
      exportok = false;
    }

    // export attachments
    Logger::message("Writing Attachments...");
    for (auto const &aframe : d_attachments)
    {
      AttachmentFrame *a = aframe.second.get();
      uint64_t rowid = a->rowId();
      int64_t uniqueid = a->attachmentId();
      if (uniqueid == 0)
        uniqueid = -1;
      std::string attachment_basefilename = directory + "/Attachment_" + bepaald::toString(rowid) + "_" + bepaald::toString(uniqueid);

      // write frame
      if (!writeRawFrameDataToFile(attachment_basefilename + ".sbf", a)) [[unlikely]]
      {
        Logger::error("Failed to write attachmentframe");
        exportok = false;
        continue;
      }

      // write actual attachment:
      std::ofstream attachmentstream(attachment_basefilename + ".bin", std::ios_base::binary);
      if (!attachmentstream.is_open()) [[unlikely]]
      {
        Logger::error("Failed to open file for writing: ", directory, attachment_basefilename, ".bin");
        exportok = false;
        continue;
      }
      else
      {
        unsigned char const *data = a->attachmentData(d_verbose);
        if (!data) [[unlikely]]
        {
          Logger::error("Failed to retrieve attachment data for attachment (rowid: ", rowid, " uniqueid: ", uniqueid, ")");
          exportok = false;
          continue;
        }
        if (!attachmentstream.write(reinterpret_cast<char const *>(data), a->attachmentSize())) [[unlikely]]
        {
          Logger::error("Failed write attachmentdata");
          exportok = false;
          continue;
        }
      }

      if (!keepattachmentdatainmemory && a)
      {
        MEMINFO("BEFORE DROPPING ATTACHMENT DATA");
        a->clearData();
        MEMINFO("AFTER DROPPING ATTACHMENT DATA");
      }
    }

    // export avatars
    Logger::message("Writing Avatars...");
#if __cplusplus > 201703L
    for (int count = 1; auto const &aframe : d_avatars)
#else
    int count = 1;
    for (auto const &aframe : d_avatars)
#endif
    {
      AvatarFrame *a = aframe.second.get();
      std::string avatar_basefilename = directory + "/Avatar_" +
        std::string(bepaald::numDigits(d_avatars.size()) - bepaald::numDigits(count), '0') + bepaald::toString(count)
        + "_" + ((d_databaseversion < 33) ? a->name() : a->recipient());
      ++count;

      // write frame
      if (!writeRawFrameDataToFile(avatar_basefilename + ".sbf", a)) [[unlikely]]
      {
        Logger::error("Failed to write avatarframe");
        exportok = false;
        continue;
      }

      // write actual avatar:
      std::ofstream avatarstream(avatar_basefilename + ".bin", std::ios_base::binary);
      if (!avatarstream.is_open()) [[unlikely]]
      {
        Logger::error("Failed to open file for writing: ", directory, avatar_basefilename, ".bin");
        exportok = false;
        continue;
      }
      else
        if (!avatarstream.write(reinterpret_cast<char *>(a->attachmentData(d_verbose)), a->attachmentSize())) [[unlikely]]
        {
          Logger::error("Failed to write avatar data");
          exportok = false;
          continue;
        }
    }

    // export sharedpreferences
    Logger::message("Writing SharedPrefFrame(s)...");
#if __cplusplus > 201703L
    for (int count = 1; auto const &spframe : d_sharedpreferenceframes)
#else
    count = 1;
    for (auto const &spframe : d_sharedpreferenceframes)
#endif
      if (!writeRawFrameDataToFile(directory + "/SharedPreference_" + bepaald::toString(count++) + ".sbf", spframe)) [[unlikely]]
      {
        Logger::error("Failed to write sharedpreferenceframe");
        exportok = false;
        continue;
      }

    // export keyvalues
    Logger::message("Writing KeyValueFrame(s)...");
#if __cplusplus > 201703L
    for (int count = 1; auto const &kvframe : d_keyvalueframes)
#else
    count = 1;
    for (auto const &kvframe : d_keyvalueframes)
#endif
      if (!writeRawFrameDataToFile(directory + "/KeyValue_" + bepaald::toString(count++) + ".sbf", kvframe)) [[unlikely]]
      {
        Logger::error("Failed to write keyvalueframe");
        exportok = false;
        continue;
      }

    // export stickers
    Logger::message("Writing StickerFrames...");
#if __cplusplus > 201703L
    for (int count = 1; auto const &sframe : d_stickers)
#else
    count = 1;
    for (auto const &sframe : d_stickers)
#endif
    {
      StickerFrame *s = sframe.second.get();
      std::string sticker_basefilename = directory + "/Sticker_" + bepaald::toString(count++) + "_" + bepaald::toString(s->rowId());

      // write frame
      if (!writeRawFrameDataToFile(sticker_basefilename + ".sbf", s)) [[unlikely]]
      {
        Logger::error("Failed to write stickerframe");
        exportok = false;
        continue;
      }

      // write actual sticker data
      std::ofstream stickerstream(sticker_basefilename + ".bin", std::ios_base::binary);
      if (!stickerstream.is_open()) [[unlikely]]
      {
        Logger::error("Failed to open file for writing: ", directory, sticker_basefilename, ".bin");
        exportok = false;
        continue;
      }
      else
        if (!stickerstream.write(reinterpret_cast<char *>(s->attachmentData(d_verbose)), s->attachmentSize())) [[unlikely]]
        {
          Logger::error("Failed to write sticker data");
          exportok = false;
          continue;
        }
    }

    // export endframe
    Logger::message("Writing EndFrame...");
    if (!writeRawFrameDataToFile(directory + "/End.sbf", d_endframe)) [[unlikely]]
    {
      Logger::error("Failed to write endframe");
      exportok = false;
    }
  }

  // export database
  Logger::message("Writing database...");
  if (!d_database.saveToFile(directory + "/database.sqlite")) [[unlikely]]
  {
    Logger::error("Failed to write SQLite database");
    exportok = false;
  }

#ifdef BUILT_FOR_TESTING
  // if d_found_sqlite_sequence_in_database
  //   write('BUILT_FOR_TESTING_FOUND_SQLITE_SEQUENCE');
  if (d_found_sqlite_sequence_in_backup)
  {
    std::ofstream bft(directory + "/BUILT_FOR_TESTING_FOUND_SQLITE_SEQUENCE", std::ios_base::binary);
    bft.close();
  }
#endif

  Logger::message("Done!");
  return exportok;
}
