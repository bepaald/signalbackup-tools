/*
  Copyright (C) 2023-2026  Selwin van Dijk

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

#include <openssl/rand.h>

#include <tuple>

#include "../scopeguard/scopeguard.h"
#include "../groupv2statusmessageproto_typedef/groupv2statusmessageproto_typedef.h"
#include "../protobufparser/protobufparser.h"

long long int SignalBackup::dtCreateRecipient(SqliteDB const &ddb,
                                              std::string const &id, std::string const &phone, std::string const &groupidb64,
                                              std::string const &databasedir,
                                              std::map<std::string, long long int, std::less<>> *recipient_info,
                                              bool create_valid_contacts, bool generatestoragekeys, bool *was_warned)
{
  std::string printable_uuid(makePrintable(id));
  std::string printable_phone(makePrintable(phone));
  Logger::message("Creating new recipient for id: ", printable_uuid, " e164: ", printable_phone);

  bool update_existing = false;

  SqliteDB::QueryResults res;
  if (!ddb.exec("SELECT "
                "type, TRIM(name) AS name, profileName, profileFamilyName, "
                "profileFullName, "
                "COALESCE(e164, json_extract(conversations.json, '$.e164')) AS e164, "
                + d_dt_c_uuid + " AS uuid, "
                "json_extract(conversations.json,'$.color') AS color, "
                "COALESCE(json_extract(conversations.json, '$.profileAvatar.path'), json_extract(conversations.json, '$.avatar.path')) AS avatar, " // 'profileAvatar' for persons, 'avatar' for groups
                "IFNULL(COALESCE(json_extract(conversations.json, '$.profileAvatar.localKey'), json_extract(conversations.json, '$.avatar.localKey')), '') AS localKey, "
                "IFNULL(COALESCE(json_extract(conversations.json, '$.profileAvatar.size'), json_extract(conversations.json, '$.avatar.size')), 0) AS size, "
                "IFNULL(COALESCE(json_extract(conversations.json, '$.profileAvatar.version'), json_extract(conversations.json, '$.avatar.version')), 0) AS version, "
                "groupId, IFNULL(json_extract(conversations.json,'$.groupId'),'') AS 'json_groupId', "
                "IFNULL(json_extract(conversations.json,'$.terminated'),false) AS 'group_terminated', "
                "IFNULL(json_extract(conversations.json,'$.description'),'') AS 'description', "

                "IFNULL(json_extract(conversations.json, '$.expireTimer'), 0) AS 'expireTimer', "
                "IFNULL(json_extract(conversations.json, '$.expireTimerVersion'), 1) AS 'expireTimerVersion', "
                "json_extract(conversations.json, '$.storageID') AS 'storageID', "
                "json_extract(conversations.json, '$.pni') AS 'pni', "
                "IFNULL(json_extract(conversations.json, '$.profileSharing'), '0') AS 'profileSharing', "
                "json_extract(conversations.json, '$.firstUnregisteredAt') AS 'firstUnregisteredAt', "
                "IFNULL(json_extract(conversations.json, '$.sealedSender'), 0) AS 'sealedSender', "

                "json_extract(identityKeys.json, '$.publicKey') AS 'publicKey', "
                "IFNULL(json_extract(identityKeys.json, '$.verified'), 0) AS 'verified', "
                "IFNULL(json_extract(identityKeys.json, '$.firstUse'), 0) AS 'firstUse', "
                "IFNULL(json_extract(identityKeys.json, '$.timestamp'), 0) AS 'timestamp', "
                "IFNULL(json_extract(identityKeys.json, '$.nonblockingApproval'), 0) AS 'nonblockingApproval', "

                "IFNULL(json_extract(conversations.json,'$.groupVersion'), 1) AS groupVersion, "
                "NULLIF(json_extract(conversations.json,'$.nicknameGivenName'), '') AS nick_first, "
                "NULLIF(json_extract(conversations.json,'$.nicknameFamilyName'), '') AS nick_last, "
                "TOKENCOUNT(members) AS nummembers, json_extract(conversations.json, '$.masterKey') AS masterKey, "
                "IFNULL((" + d_dt_c_uuid + " = ?), 0) AS match_uuid, "
                "IFNULL((e164 = ?), 0) AS match_e164, "
                "IFNULL((groupId = ?), 0) AS match_gid "
                "FROM conversations "
                "LEFT JOIN identityKeys ON conversations." + d_dt_c_uuid + " = identityKeys.id "
                "WHERE " + d_dt_c_uuid + " = ? OR e164 = ? OR groupId = ? OR (SUBSTR(?, 1, 3) == 'pni' AND pni = ?) "
                "ORDER BY match_uuid DESC",
                {id, phone, groupidb64, id, phone, groupidb64, id, id}, &res))
  {
    // std::cout << bepaald::bold_on << "Error" << bepaald::bold_off << ": ." << std::endl;
    return -1;
  }
  //res.prettyPrint(d_truncate);

  if (res.rows() == 0)
  {
    Logger::error("No results trying to get new recipient data.");
    return -1;
  }

  if (res.rows() > 1) [[unlikely]]
  {
    Logger::warning("Multiple results returned retrieving new recipient data. Using first...");
  }

  if (was_warned && *was_warned == false)
  {
    Logger::warning("Chat partner was not found in recipient-table. Attempting to create.");
    Logger::warning_indent(Logger::Control::BOLD, "NOTE THE RESULTING BACKUP CAN MOST LIKELY NOT BE RESTORED");
    Logger::warning_indent("ON SIGNAL ANDROID. IT IS ONLY MEANT TO EXPORT TO HTML.", Logger::Control::NORMAL);
    *was_warned = true;
  }

  if (res("type") == "group")
  {
    if (res.getValueAs<long long int>(0, "groupVersion") < 2)
    {
      // group v1 not yet....
      Logger::error("Old style groups (v1) not supported for creation...");
      return -1;
    }
    std::pair<unsigned char *, size_t> groupid_data = Base64::base64StringToBytes(res("json_groupId"));
    if (!groupid_data.first || groupid_data.second == 0) // json data was not valid base64 string, lets try the other one
      groupid_data = Base64::base64StringToBytes(res("groupId"));
    if (!groupid_data.first || groupid_data.second == 0)
    {
      // maybe, just create out own id here? we don't care
      Logger::error("Failed to get group_id");
      return -1;
    }
    std::string group_id = "__signal_group__v2__!" + bepaald::bytesToHexString(groupid_data, true);
    bepaald::destroyPtr(&groupid_data.first, &groupid_data.second);

    if (res("name").empty())
    {
      Logger::warning("Group name of new recipient is empty. Here is the data from the Desktop db:");
      ddb.printLineMode("SELECT * FROM conversations WHERE " + d_dt_c_uuid + " = ? OR e164 = ? OR groupId = ?", {id, phone, groupidb64});
    }

    std::string storageId(res("storageID"));

    // it seems groups (v2) _must_ have storage id, or Signal Android will crash (#341)...
    // it may actually suffice to just generate a random 16 byte key (base64 encoded)...
    if (storageId.empty())
    {
      if (!create_valid_contacts) // ...but we don't care
        Logger::warning("No storage id found for group-recipient.");
      else
      {
        if (generatestoragekeys)
        {
          Logger::message("No storage id found for group-recipient. Generating...");
          int count = 0;
          while (true)
          {
            ++count;
            [[indeterminate]] unsigned char sid[16];
            if (RAND_bytes(sid, 16) != 1)
            {
              Logger::error("Failed to generate random storage key for group contact (1)");
              return -1;
            }
            storageId = Base64::bytesToBase64String(sid, 16);
            if (storageId.empty()) [[unlikely]]
            {
              Logger::error("Failed to generate random storage key for group contact (2)");
              return -1;
            }
            long long int exists = d_database.getSingleResultAs<long long int>("SELECT EXISTS(SELECT 1 FROM recipient WHERE storage_service_id = ?)", storageId, 1);
            if (exists == 1) [[unlikely]]
              continue;
            break;
          }

          if (count >= 10) [[unlikely]]
          {
            Logger::error("Failed to generate random storage key for group contact (3)");
            return -1;
          }
        }
        else
        {
          Logger::error("No storage id found for group-recipient. Skipping group-creation");
          return -1;
        }
      }
    }

    d_database.exec("BEGIN TRANSACTION"); // things could still go bad...
    // note this scopeguard is just for added safety, the transactionState() function
    // might not work on all machines since it requires SQLITE >= 3.34 (= dec 2020),
    // this is _very_ old, but has been erported being used in the past.
    ScopeGuard rollback_transaction_if_not_committed([&]() { if (d_database.transactionState(!d_verbose /*quiet*/) > 0) d_database.exec("ROLLBACK TRANSACTION"); });

    std::any new_rid;
    if (!insertRow("recipient",
                   {{"group_id", group_id},
                    {d_recipient_type, 3}, // group type
                    {((storageId.empty() && !create_valid_contacts) ? "" : "storage_service_id"), storageId},
                    {"message_expiration_time_version", res.value(0, "expireTimerVersion")},
                    {"message_expiration_time", res.value(0, "expireTimer")},
                    {d_recipient_avatar_color, res.value(0, "color")}}, "_id", &new_rid))
    {
      Logger::error("Failed to insert new (group) recipient into database.");
      d_database.exec("ROLLBACK TRANSACTION");
      return -1;
    }
    if (new_rid.type() != typeid(long long int))
    {
      Logger::error("New (group) recipient _id has unexpected type.");
      d_database.exec("ROLLBACK TRANSACTION");
      return -1;
    }
    long long int new_rec_id = std::any_cast<long long int>(new_rid);

    std::pair<unsigned char *, size_t> masterkey = Base64::base64StringToBytes(res("masterKey"));
    if (!insertRow("groups",
                   {{"title", res.value(0, "name")},
                    {"group_id", group_id},
                    {"recipient_id", new_rec_id},
                    {"avatar_id", 0},
                    {"master_key", masterkey},
                    // {"decrypted_group",},
                    // {"distribution_id",},
                    {res.valueAsInt(0, "group_terminated", 0) ? "terminated_by" : "", -1}, // Note, -1 is a valid value for 'terminated_by' if terminator is unknown.
                    {"revision", 0}}))
    {
      Logger::error("Failed to insert new group into database.");
      d_database.exec("ROLLBACK TRANSACTION");
      bepaald::destroyPtr(&masterkey.first, &masterkey.second);
      return -1;
    }
    bepaald::destroyPtr(&masterkey.first, &masterkey.second);

    // get group members:
    std::string oldstyle_members;
    // I suspect members can occur double in the list? or maybe my tokenizer is no good?, this is just to check
    std::set<std::string> members_processed;
    // the actual UUID of the member returned by getRecipientIdFromUuidMapped may differ from the input id, since it may
    // exist in the Android database under a different uuid. Normally the database only referes to recipient._id so it's
    // no problem, but member roles use the uuid, so we need the correct one...
    std::map<std::string, std::string> member_uuids; // [ ddb_uuid -> android_uuid ]

    for (unsigned int i = 0; i < res.getValueAs<long long int>(0, "nummembers"); ++i)
    {
      SqliteDB::QueryResults mem;
      if (!ddb.exec("SELECT members,TOKEN(members, ?) AS member FROM conversations WHERE groupId = ?", {i, groupidb64}, &mem))
        continue;

      //std::cout << "Got members: " << mem("member") << std::endl;
      if (bepaald::contains(members_processed, mem("member")))
      {
        Logger::warning("Asked to process same member again. Skipping.");
        Logger::warning_indent("Here is is raw members-list:");
        Logger::warning_indent("'", mem("members"), "'");
        continue;
      }
      members_processed.insert(mem("member"));

      long long int member_rid = getRecipientIdFromUuidMapped(mem("member"), recipient_info, was_warned);

      if (member_rid == -1)
      {
        if (d_verbose) [[unlikely]]
          Logger::message("Creating group member...");
        member_rid = dtCreateRecipient(ddb, mem("member"), std::string(), std::string(), databasedir, recipient_info,
                                       create_valid_contacts, generatestoragekeys, was_warned);
        if (member_rid == -1)
        {
          Logger::error("Failed to get new groups members uuid.");
          d_database.exec("ROLLBACK TRANSACTION");
          return -1;
        }
      }

      // save the actual uuid of this recipient in map
      std::string android_uuid = d_database.getSingleResultAs<std::string>("SELECT " + d_recipient_aci + " FROM recipient WHERE _id = ?", member_rid, std::string());
      if (!android_uuid.empty())
        member_uuids[mem("member")] = android_uuid;

      if (d_database.containsTable("group_membership"))
      {
        if (!insertRow("group_membership",
                       {{"group_id", group_id},
                        {"recipient_id", member_rid}}))
        {
          Logger::error("Failed to set new groups membership.");
          d_database.exec("ROLLBACK TRANSACTION");
          return -1;
        }
      }
      else
        oldstyle_members += ((oldstyle_members.empty() ? "" : ",") + bepaald::toString(member_rid));
    }

    // set old-style members
    if (d_database.tableContainsColumn("groups", "members"))
    {
      if (!d_database.exec("UPDATE groups SET members = ? WHERE _id = ?", {oldstyle_members, new_rec_id}))
      {
        Logger::error("Failed to set new groups membership (old style).");
        d_database.exec("ROLLBACK TRANSACTION");
        return -1;
      }
    }

    // set member roles:
    if (d_database.containsTable("group_membership") &&
        d_database.tableContainsColumn("groups", "decrypted_group"))
    {
      std::map<std::string, std::tuple<long long int, std::string, std::string>> memberdata; // [ uuid -> [Role, lebalemoji, labelstring] ]
      for (unsigned int i = 0; i < res.getValueAs<long long int>(0, "nummembers"); ++i)
      {
        // get member role (0 = unknown, 1 = normal, 2 = admin)
        SqliteDB::QueryResults memberrole_results;
        if (ddb.exec("SELECT COALESCE(json_extract(json, '$.membersV2[' || ?1 || '].aci'), json_extract(json, '$.membersV2[' || ?1 || '].uuid')) AS uuid, "
                     "json_extract(json, '$.membersV2[' || ?1 || '].role') AS role, "
                     "json_extract(json, '$.membersV2[' || ?1 || '].labelEmoji') AS labelemoji, "
                     "json_extract(json, '$.membersV2[' || ?1 || '].labelString') AS labelstring "
                     "FROM conversations WHERE groupId = ?2", {i, groupidb64}, &memberrole_results))
        {
          //memberrole_results.prettyPrint(false);
          for (unsigned int mr = 0; mr < memberrole_results.rows(); ++mr)
          {
            if (!memberrole_results.valueHasType<std::string>(mr, "uuid")) [[unlikely]]
              continue;

            // get the Android-specific uuid if we have it mapped...
            std::string uuid = bepaald::contains(member_uuids, memberrole_results(mr, "uuid")) ?
              member_uuids[memberrole_results(mr, "uuid")] :
              memberrole_results(mr, "uuid");

            // check if uuid is an actual member:
            if (d_database.getSingleResultAs<long long int>("SELECT COUNT(*) FROM group_membership WHERE "
                                                            "recipient_id IS (SELECT _id FROM recipient WHERE " + d_recipient_aci + " = ?) AND "
                                                            "group_id = ?", {uuid, group_id}, 0) == 0)
              continue;

            std::tuple<long long int, std::string, std::string> mdata{-1, std::string(), std::string()};
            // set role:
            if (memberrole_results.valueHasType<long long int>(mr, "role"))
              std::get<0>(mdata) = memberrole_results.getValueAs<long long int>(mr, "role");

            // set label:
            std::pair<std::string, std::string> label;
            if (memberrole_results.valueHasType<std::string>(mr, "labelemoji"))
              std::get<1>(mdata) = memberrole_results(mr, "labelemoji");
            if (memberrole_results.valueHasType<std::string>(mr, "labelstring"))
              std::get<2>(mdata) = memberrole_results(mr, "labelstring");
            if (std::get<0>(mdata) > -1 || !std::get<1>(mdata).empty() || !std::get<2>(mdata).empty())
              memberdata.emplace(uuid, std::move(mdata));
          }
        }
      }

      // now create a GroupV2Context and add it
      /*
        message DecryptedGroup {
        string                    title                     = 2;
        string                    avatar                    = 3;
        DecryptedTimer            disappearingMessagesTimer = 4;
        AccessControl             accessControl             = 5;
        uint32                    revision                  = 6;
        repeated DecryptedMember           members                   = 7;
        repeated DecryptedPendingMember    pendingMembers            = 8;
        repeated DecryptedRequestingMember requestingMembers         = 9;
        bytes                     inviteLinkPassword        = 10;
        string                    description               = 11;
        EnabledState              isAnnouncementGroup       = 12;
        repeated DecryptedBannedMember     bannedMembers             = 13;
        bool                      terminated                = 14;
        }
      */
      std::string title = res("name");
      std::string description = res("description");

      DecryptedGroup group_info;
      group_info.addField<2>(title);

      if (!description.empty())
        group_info.addField<11>(description);

      if (res.valueAsInt(0, "group_terminated", 0))
        group_info.addField<14>(true);

      //group_info.print();

      for (auto const &m : memberdata)
      {
        /*
          message DecryptedMember {
          bytes       uuid             = 1;
          Member.Role role             = 2;
          bytes       profileKey       = 3;
          uint32      joinedAtRevision = 5;
          bytes       pni              = 6;
          string      labelEmoji       = 7;
          string      labelString      = 8;
          }
          enum Role {
          UNKNOWN       = 0;
          DEFAULT       = 1;
          ADMINISTRATOR = 2;
          }
        */
        DecryptedMember mem;
        [[indeterminate]] unsigned char rawuuid[16];
        uint64_t rawuuid_size = 16;
        if (bepaald::hexStringToBytes(m.first, rawuuid, rawuuid_size))
        {
          mem.addField<1>({rawuuid, rawuuid_size});

          long long int role = std::get<0>(m.second);
          std::string labelemoji(std::get<1>(m.second));
          std::string labelstring(std::get<2>(m.second));
          bool add = false;

          if (role > -1)
          {
            mem.addField<2>(role);
            add = true;
          }

          if (!labelemoji.empty())
          {
            mem.addField<7>(labelemoji);
            add = true;
          }

          if (!labelstring.empty())
          {
            mem.addField<8>(labelstring);
            add = true;
          }

          if (add)
          {
            group_info.addField<7>(mem);
            //group_info.print();
          }
        }
      }
      // add it
      std::pair<unsigned char *, uint64_t> groupdetails = {group_info.data(), group_info.size()};
      d_database.exec("UPDATE groups SET decrypted_group = ? WHERE recipient_id = ?", {groupdetails, new_rid});
    }

    d_database.exec("COMMIT TRANSACTION");
    (*recipient_info)[groupidb64] = new_rec_id;

    // set avatar
    if (!dtSetAvatar(res("avatar"), res("localKey"), res.valueAsInt(0, "size"), res.valueAsInt(0, "version"), new_rec_id, databasedir))
      Logger::warning("Failed to set avatar for new recipient.");

    Logger::message("Successfully created new recipient for group (id: ", new_rec_id, ").");
    return new_rec_id; //-1;
  }






  // type != group :

  long long int new_rec_id = -1;

  if (res("profileName").empty() && res("profileFamilyName").empty() &&
      res("profileFullName").empty() && res("e164").empty() &&
      res("uuid").empty())
  {
    Logger::warning("All relevant info on new recipient is empty. Here is the data from the Desktop db:");
    ddb.printLineMode("SELECT * FROM conversations WHERE " + d_dt_c_uuid + " = ? OR e164 = ? OR groupId = ?", {id, phone, groupidb64});
  }

  // it is possible the contacts exists already, but not as a valid Signal contact (with uuid and keys)
  // (maybe should check for username and email as well, both are also unique in the recipient table)
  SqliteDB::QueryResults existing_recipient;
  if (!d_database.exec("SELECT _id, " + d_recipient_aci + " FROM recipient "
                       "WHERE pni = ? COLLATE NOCASE "
                       "OR " + d_recipient_e164 + " = ? "
//                     "OR " + d_recipient_aci + " = ?"
                       , {res.value(0, "pni"), res.value(0, "e164")
                       //, id.empty() ? res("uuid") : id
                       }, &existing_recipient))
    return -1;

  if (existing_recipient.rows() > 1)
  {
    Logger::error("Unexpected number of results for query (existing_recipient");
    return -1;
  }

  if (existing_recipient.rows() == 1) // update existing recipient
  {
    long long int existing_recipient_id = existing_recipient.getValueAs<long long int>(0, "_id");
    std::string existing_recipient_uuid = existing_recipient(d_recipient_aci);
    update_existing = true;

    // if the existing recipient already has a uuid and a indentity key, just use it???
    if (!existing_recipient_uuid.empty())
    {
      if (d_database.getSingleResultAs<long long int>("SELECT _id FROM identities WHERE address = ? AND identity_key IS NOT NULL", existing_recipient_uuid, -1) != -1)
      {
        Logger::message("Found existing valid contact under different uuid (1) [", printable_uuid, " -> ", makePrintable(existing_recipient_uuid), "] "
                        "(id: ", existing_recipient_id, ").");

        (*recipient_info)[id.empty() ? phone : id] = existing_recipient_id;
        return existing_recipient_id;
      }
      else // the existing contact does not have a valid identity_key
      {
        if (!create_valid_contacts) // ...but we don't care
        {
          Logger::message("Found existing valid contact under different uuid (2) [", printable_uuid, " -> ", makePrintable(existing_recipient_uuid), "] "
                          "(id: ", existing_recipient_id, ").");

          (*recipient_info)[id.empty() ? phone : id] = existing_recipient_id;
          return existing_recipient_id;
        }
        else
        {
          Logger::error("Contact already exists with a different uuid, but no valid identity key. not sure what to do here yet...");
          return -1;
        }
      }
    }
    else // contact uuid == NULL in Android db, lets update it with Desktop data if we have it
    {
      if (id.empty() && res.isNull(0, "uuid")) [[unlikely]]
        Logger::warning("Updating recipient with no UUID");

      if (!d_database.exec("UPDATE recipient SET " +
                           d_recipient_aci  + " = ?, " +
                           d_recipient_e164 + " = COALESCE(" + d_recipient_e164 + ", ?), " +
                           "pni = COALESCE(pni, ?), "
                           "storage_service_id = COALESCE(storage_service_id, ?), "
                           "registered = ? "
                           "WHERE _id = ?",
                           {id.empty() ? res("uuid") : id, res.value(0, "e164"), res.value(0, "pni"), // !!!NOTE!!! res.value(0, "uuid") MAY BE NULL HERE!!!
                            res.value(0, "storageID"), res.isNull(0, "firstUnregisteredAt") ? 1 : 0, existing_recipient_id}))
        return -1;
      Logger::message("Found existing contact without uuid, Updating... (id: ", existing_recipient_id, ").");
      new_rec_id = existing_recipient_id;
    }
  }
  else // insert new recipient
  {
    std::any new_rid;
    if (!insertRow("recipient",
                   {{d_recipient_profile_given_name, res.value(0, "profileName")},
                    {"profile_family_name", res.value(0, "profileFamilyName")},
                    {"profile_joined_name", res.value(0, "profileFullName")},
                    {"nickname_given_name", res.value(0, "nick_first")},
                    {"nickname_family_name", res.value(0, "nick_last")},
                    {(!res.isNull(0, "nick_first") || !res.isNull(0, "nick_last")) ?
                     "nickname_joined_name" :
                     "", (res("nick_first").empty() ? res("nick_last") :
                          (res("nick_last").empty() ? res("nick_first") :
                           res("nick_first") + " " + res("nick_last")))},
                    {d_recipient_e164, res.value(0, "e164")},
                    {d_recipient_aci, id.empty() ? res.value(0, ("uuid")) : id},
                    {"pni", res.value(0, "pni")},
                    {"message_expiration_time_version", res.value(0, "expireTimerVersion")},
                    {"message_expiration_time", res.value(0, "expireTimer")},
                    {"storage_service_id", res.value(0, "storageID")},
                    {"profile_sharing", res.value(0, "profileSharing")},
                    {"registered", res.isNull(0, "firstUnregisteredAt") ? 1 : 0},   // registered if no Unregister-timestamp is found, unknown otherwise
                    {d_recipient_sealed_sender, res.value(0, "sealedSender")},

                    // {d_database.tableContainsColumn("recipient", "blocked") ? // blocked recipients do not exist in Desktop?
                    //  "blocked" : "", res.value(0, "blocked")},
                    {d_recipient_avatar_color, res.value(0, "color")}}, "_id", &new_rid))
    {
      Logger::error("Failed to insert new recipient into database.");
      return -1;
    }
    if (new_rid.type() != typeid(long long int))
    {
      Logger::error("New recipient _id has unexpected type.");
      d_database.exec("DELETE FROM recipient WHERE _id = ?", new_rid);
      return -1;
    }
    new_rec_id = std::any_cast<long long int>(new_rid);

    if (res.isNull(0, "uuid") && id.empty()) // phone number-only contact -> mark as unregistered!
    {
      d_database.exec("UPDATE recipient SET registered = 2 WHERE _id = ?", new_rec_id);
      Logger::message("Marking new recipient as unregistered");
    }

    // set avatar
    dtSetAvatar(res("avatar"), res("localKey"), res.valueAsInt(0, "size"), res.valueAsInt(0, "version"), new_rec_id, databasedir);
  }

  std::string uuid_of_new_or_updated_recipient(id.empty() ? res("uuid") : id);

  if (!uuid_of_new_or_updated_recipient.empty())
  {
    // the keys could already present, since we are not always creating a new recipient here, sometimes we are updating an existing one (even then it's unlikely)...
    long long int keys_present = 0;
    keys_present = d_database.getSingleResultAs<long long int>("SELECT COUNT(*) FROM identities WHERE address = (SELECT " + d_recipient_aci + " FROM recipient WHERE _id = ?)",
                                                               uuid_of_new_or_updated_recipient, 0);
    if (keys_present == 0)
    {
      std::string identity_key = res("publicKey");
      if (identity_key.empty() && create_valid_contacts)
      {
        Logger::warning("No publicKey found for new recipient, inserting fake key...");
        identity_key = "BUZBS0VLRVkgRkFLRUtFWSBGQUtFS0VZIEZBS0VLRVkh";

        /// keys always start with 0x05 for some reason...
        // $ echo "BUZBS0VLRVkgRkFLRUtFWSBGQUtFS0VZIEZBS0VLRVkh" | base64 -d | xxd -g 1 -c 33
        // 00000000: 05 46 41 4b 45 4b 45 59 20 46 41 4b 45 4b 45 59 20 46 41 4b 45 4b 45 59 20 46 41 4b 45 4b 45 59 21  .FAKEKEY FAKEKEY FAKEKEY FAKEKEY!
      }
      if (!insertRow("identities",
                     {{"address", uuid_of_new_or_updated_recipient},
                      {"identity_key", identity_key},
                      {"first_use", res("firstUse")},
                      {"timestamp", res.value(0, "timestamp")},
                      {"verified", res.value(0, "verified")},
                      {"nonblocking_approval", res("nonblockingApproval")}}))
      {
        if (create_valid_contacts)
        {
          Logger::error("Failed to insert identity key for newly created recipient entry.");
          // this may be problematic, maybe go all out and delete any messages already inserted
          // from_/to_ this recipient, and any threads with this rec as rec_id...
          d_database.exec("DELETE FROM recipient WHERE _id = ?", new_rec_id);
          return -1;
        }
        else
          Logger::warning("Failed to insert identity key for newly created recipient entry.");
      }
      else
        Logger::message("Successfully updated identity-key for contact (", new_rec_id, ", ", makePrintable(uuid_of_new_or_updated_recipient), ")");
    }
    else
      if (d_verbose)
        Logger::message("Identity keys of new recipient appear to already exist in Android database");
  }


  Logger::message("Successfully ", update_existing ? "updated" : "created new", " recipient (id: ", new_rec_id, ").");
  //d_database.printLineMode("SELECT * FROM recipient WHERE _id = ?", new_rec_id);

  (*recipient_info)[id.empty() ? phone : id] = new_rec_id;
  return new_rec_id;
}

/*
ANDROID

system_display_name =
signal_profile_name = John
profile_family_name = Doe
profile_joined_name = John Doe
              title =
              phone = +316xxxxxxxx
               uuid = 9372xxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
           username =
              color = A110


DESKTOP

                type = private
         profileName = John
   profileFamilyName = Doe
     profileFullName = John Doe
                e164 = +316xxxxxxxx
                uuid = 9372xxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
       json'$.color' = A130



ANDROID

system_display_name =
profile_joined_name =
signal_profile_name =
              title = Test group
              phone =
               uuid =
           username =
              color = A120
           group_id = __signal_group__v2__!e57ccxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx


DESKTOP

                type = group
                name = Test group
         profileName =
   profileFamilyName =
     profileFullName =
                e164 =
                uuid =
       json'$.color' = A130
             groupId = 5XzCxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
             members = 0d70xxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx 9372xxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx 09efxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx ???
             (note: $ echo 5XzCxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx | base64 -d | xxd -plain -c 0
                    e57cxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx)
*/
