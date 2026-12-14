/*
  Copyright (C) 2021-2026  Selwin van Dijk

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

#ifndef GROUPV2STATUSMESSAGEPROTO_TYPEDEF_H_
#define GROUPV2STATUSMESSAGEPROTO_TYPEDEF_H_

//#include "../protobufparser/protobufparser.h"

#include "../groupstatusmessageproto_typedef/groupstatusmessageproto_typedef.h"
struct ZigZag32;
struct ZigZag64;
struct Fixed32;
struct Fixed64;
struct SFixed32;
struct SFixed64;
struct Enum;
struct Dummy;
namespace protobuffer
{
  struct DUMMY;

  template <int num>
  struct SKIP;

  namespace optional
  {
    typedef double DOUBLE;
    typedef float FLOAT;
    typedef int32_t INT32;
    typedef Enum ENUM;
    typedef int64_t INT64;
    typedef uint32_t UINT32;
    typedef uint64_t UINT64;
    typedef ZigZag32 SINT32;
    typedef ZigZag64 SINT64;
    typedef Fixed32 FIXED32;
    typedef Fixed64 FIXED64;
    typedef SFixed32 SFIXED32;
    typedef SFixed64 SFIXED64;
    typedef bool BOOL;
    typedef std::string STRING;
    typedef unsigned char *BYTES;
  }
  namespace repeated
  {
    typedef std::vector<double> DOUBLE;
    typedef std::vector<float> FLOAT;
    typedef std::vector<int32_t> INT32;
    typedef std::vector<Enum> ENUM;
    typedef std::vector<int64_t> INT64;
    typedef std::vector<uint32_t> UINT32;
    typedef std::vector<uint64_t> UINT64;
    typedef std::vector<ZigZag32> SINT32;
    typedef std::vector<ZigZag64> SINT64;
    typedef std::vector<Fixed32> FIXED32;
    typedef std::vector<Fixed64> FIXED64;
    typedef std::vector<SFixed32> SFIXED32;
    typedef std::vector<SFixed64> SFIXED64;
    typedef std::vector<bool> BOOL;
    typedef std::vector<std::string> STRING;
    typedef std::vector<unsigned char *> BYTES;
  }
}
template <typename... Spec>
class ProtoBufParser;

/*
 * For GroupV2 status messages
 *
 * /Signal-Android/libsignal/service/src/main/proto/Groups.proto
 * /Signal-Android/libsignal/service/src/main/proto/DecryptedGroups.proto
 * /Signal-Android/libsignal/service/src/main/proto/SignalService.proto
 * /Signal-Android/app/src/main/proto/Database.proto
 */


/*
message AccessControl {
  enum AccessRequired {
    UNKNOWN       = 0;
    ANY           = 1;
    MEMBER        = 2;
    ADMINISTRATOR = 3;
    UNSATISFIABLE = 4;
  }

  AccessRequired attributes        = 1;
  AccessRequired members           = 2;
  AccessRequired addFromInviteLink = 3;
  AccessRequired memberLabel       = 4;
}
*/
typedef ProtoBufParser<protobuffer::optional::ENUM, protobuffer::optional::ENUM,
                       protobuffer::optional::ENUM, protobuffer::optional::ENUM> AccessControl;

/*
message Member {
  enum Role {
    UNKNOWN       = 0;
    DEFAULT       = 1;
    ADMINISTRATOR = 2;
  }

  bytes  userId           = 1;
  Role   role             = 2;
  bytes  profileKey       = 3;
  bytes  presentation     = 4;
  uint32 joinedAtRevision = 5;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM,
                       protobuffer::optional::BYTES, protobuffer::optional::BYTES,
                       protobuffer::optional::UINT32> Member;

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
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM,
                       protobuffer::optional::BYTES, protobuffer::DUMMY,
                       protobuffer::optional::UINT32, protobuffer::optional::BYTES,
                       protobuffer::optional::STRING, protobuffer::optional::STRING> DecryptedMember;

/*
message DecryptedPendingMember {
  bytes       uuid           = 1;
  Member.Role role           = 2;
  bytes       addedByUuid    = 3;
  uint64      timestamp      = 4;
  bytes       uuidCipherText = 5;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM,
                       protobuffer::optional::BYTES, protobuffer::optional::UINT64,
                       protobuffer::optional::BYTES> DecryptedPendingMember;

/*
message DecryptedRequestingMember {
  bytes  uuid       = 1;
  bytes  profileKey = 2;
  uint64 timestamp  = 4;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES,
                       protobuffer::DUMMY, protobuffer::optional::UINT64> DecryptedRequestingMember;


/*
message DecryptedBannedMember {
  bytes  uuid      = 1;
  uint64 timestamp = 2;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::UINT64> DecryptedBannedMember;


/*
message DecryptedPendingMemberRemoval {
  bytes uuid           = 1;
  bytes uuidCipherText = 2;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES,  protobuffer::optional::BYTES> DecryptedPendingMemberRemoval;

/*
message DecryptedApproveMember {
  bytes       uuid = 1;
  Member.Role role = 2;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM> DecryptedApproveMember;

/*
message DecryptedModifyMemberRole {
  bytes       uuid = 1;
  Member.Role role = 2;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM> DecryptedModifyMemberRole;

/*
message DecryptedString {
  string value = 1;
}
*/
typedef ProtoBufParser<protobuffer::optional::STRING> DecryptedString;

/*
message DecryptedModifyMemberLabel {
  bytes  aciBytes    = 1;
  string labelEmoji  = 2;
  string labelString = 3;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::STRING, protobuffer::optional::STRING> DecryptedModifyMemberLabel;

/*
message ModifyMemberLabelAction {
  bytes userId = 1;
  bytes labelEmoji = 2; // decrypts to a UTF-8 string
  bytes labelString = 3; // decrypts to a UTF-8 string
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES, protobuffer::optional::BYTES> ModifyMemberLabelAction;

/*
message DecryptedTimer {
  uint32 duration = 1;
}
*/
typedef ProtoBufParser<protobuffer::optional::UINT32> DecryptedTimer;

/*
message DecryptedGroupChange {
           bytes                         editor                      = 1;
  reserved                                                             25; // groupId used only during verification + decrypt, only provided by server
           uint32                        revision                    = 2;
  repeated DecryptedMember               newMembers                  = 3;
  repeated bytes                         deleteMembers               = 4;
  repeated DecryptedModifyMemberRole     modifyMemberRoles           = 5;
  repeated DecryptedMember               modifiedProfileKeys         = 6;
  repeated DecryptedPendingMember        newPendingMembers           = 7;
  repeated DecryptedPendingMemberRemoval deletePendingMembers        = 8;
  repeated DecryptedMember               promotePendingMembers       = 9;
           DecryptedString               newTitle                    = 10;
           DecryptedString               newAvatar                   = 11;
           DecryptedTimer                newTimer                    = 12;
           AccessControl.AccessRequired  newAttributeAccess          = 13;
           AccessControl.AccessRequired  newMemberAccess             = 14;
           AccessControl.AccessRequired  newInviteLinkAccess         = 15;
  repeated DecryptedRequestingMember     newRequestingMembers        = 16;
  repeated bytes                         deleteRequestingMembers     = 17;
  repeated DecryptedApproveMember        promoteRequestingMembers    = 18;
           bytes                         newInviteLinkPassword       = 19;
           DecryptedString               newDescription              = 20;
           EnabledState                  newIsAnnouncementGroup      = 21;
  repeated DecryptedBannedMember         newBannedMembers            = 22;
  repeated DecryptedBannedMember         deleteBannedMembers         = 23;
  repeated DecryptedMember               promotePendingPniAciMembers = 24;
  repeated DecryptedModifyMemberLabel    modifyMemberLabels          = 26;
           AccessControl.AccessRequired  newMemberLabelAccess        = 27;
           bool                          terminateGroup              = 28;
  repeated bytes                         deleteMembersDeleteData     = 64; // ACIs in deleteMembers whose removal requested deleteData
           bool                          terminateGroupDeleteData    = 65;
}

enum EnabledState {
  UNKNOWN  = 0;
  ENABLED  = 1;
  DISABLED = 2;
}

*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::UINT32,
                       std::vector<DecryptedMember>, protobuffer::repeated::BYTES,
                       std::vector<DecryptedModifyMemberRole>, std::vector<DecryptedMember>,
                       std::vector<DecryptedPendingMember>, std::vector<DecryptedPendingMemberRemoval>,
                       std::vector<DecryptedMember>, DecryptedString,
                       DecryptedString, DecryptedTimer,
                       protobuffer::optional::ENUM, protobuffer::optional::ENUM,
                       protobuffer::optional::ENUM, std::vector<DecryptedRequestingMember>,
                       protobuffer::repeated::BYTES, std::vector<DecryptedApproveMember>,
                       protobuffer::optional::BYTES, DecryptedString, protobuffer::optional::ENUM,
                       std::vector<DecryptedBannedMember>, std::vector<DecryptedBannedMember>,
                       std::vector<DecryptedMember>, protobuffer::optional::BYTES,
                       std::vector<DecryptedModifyMemberLabel>, protobuffer::optional::ENUM,
                       protobuffer::optional::BOOL, // 28, terminategroup
                       protobuffer::SKIP<35>, // 29-63
                       protobuffer::repeated::BYTES, // 64
                       protobuffer::optional::BOOL // 65, terminategroupdeletedata
                       > DecryptedGroupChange;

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
           bool                      isPlaceholderGroup        = 64;
           bool                      needsServerSnapshot       = 65;
           bool                      isDeletedDataTombstone    = 66;
}

enum EnabledState {
  UNKNOWN  = 0;
  ENABLED  = 1;
  DISABLED = 2;
}

*/
typedef ProtoBufParser<protobuffer::DUMMY, protobuffer::optional::STRING,
                       protobuffer::optional::STRING, DecryptedTimer,
                       AccessControl, protobuffer::optional::UINT32,
                       std::vector<DecryptedMember>, std::vector<DecryptedPendingMember>,
                       std::vector<DecryptedRequestingMember>, protobuffer::optional::BYTES,
                       protobuffer::optional::STRING, protobuffer::optional::ENUM,
                       std::vector<DecryptedBannedMember>, protobuffer::optional::BOOL,
                       protobuffer::optional::BOOL, // 14, terminated
                       protobuffer::SKIP<49>,       // 15-63
                       protobuffer::optional::BOOL, // 64, isplaceholder
                       protobuffer::optional::BOOL, // 65
                       protobuffer::optional::BOOL  // 66
                       > DecryptedGroup;
/* message Member {
     enum Role {
       UNKNOWN       = 0;
       DEFAULT       = 1;
       ADMINISTRATOR = 2;
     }
     bytes  userId           = 1;
     Role   role             = 2;
     bytes  profileKey       = 3;
     bytes  presentation     = 4; // Only set when sending to server
     uint32 joinedAtRevision = 5;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM,
                       protobuffer::optional::BYTES, protobuffer::optional::BYTES,
                       protobuffer::optional::UINT32> Member;

/* message PendingMember {
     Member member        = 1;
     bytes  addedByUserId = 2;
     uint64 timestamp     = 3;
}
*/
typedef ProtoBufParser<Member, protobuffer::optional::BYTES, protobuffer::optional::UINT64> PendingMember;

/* message RequestingMember {
     bytes  userId       = 1;
     bytes  profileKey   = 2;
     bytes  presentation = 3; // Only set when sending to server
     uint64 timestamp    = 4;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES,
                       protobuffer::optional::BYTES, protobuffer::optional::UINT64> RequestingMember;

/* message BannedMember {
  bytes  userId    = 1;
  uint64 timestamp = 2;
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::UINT64> BannedMember;

/* message AddMemberAction {
     Member added              = 1;
     bool   joinFromInviteLink = 2;
   }
*/
typedef ProtoBufParser<Member, protobuffer::optional::BOOL> AddMemberAction;

/* message DeleteMemberAction {
     bytes deletedUserId = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> DeleteMemberAction;

/* message ModifyMemberRoleAction {
     bytes       userId = 1;
     Member.Role role   = 2;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM> ModifyMemberRoleAction;

/* message ModifyMemberProfileKeyAction {
     bytes presentation = 1; // Only set when sending to server
     bytes user_id      = 2; // Only set when receiving from server
     bytes profile_key  = 3; // Only set when receiving from server
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES,
                       protobuffer::optional::BYTES> ModifyMemberProfileKeyAction;

/* message AddPendingMemberAction {
     PendingMember added = 1;
   }
*/
typedef ProtoBufParser<PendingMember> AddPendingMemberAction;

/* message DeletePendingMemberAction {
     bytes deletedUserId = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> DeletePendingMemberAction;

/* message PromotePendingMemberAction {
     bytes presentation = 1; // Only set when sending to server
     bytes user_id      = 2; // Only set when receiving from server
     bytes profile_key  = 3; // Only set when receiving from server
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES,
                       protobuffer::optional::BYTES> PromotePendingMemberAction;


/* message PromotePendingPniAciMemberProfileKeyAction {
     bytes presentation = 1; // Only set when sending to server
     bytes userId       = 2; // Only set when receiving from server
     bytes pni          = 3; // Only set when receiving from server
     bytes profileKey   = 4; // Only set when receiving from server
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES,
                       protobuffer::optional::BYTES, protobuffer::optional::BYTES> PromotePendingPniAciMemberProfileKeyAction;

/* message AddRequestingMemberAction {
     RequestingMember added = 1;
   }
*/
typedef ProtoBufParser<RequestingMember> AddRequestingMemberAction;

/* message DeleteRequestingMemberAction {
     bytes deletedUserId = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> DeleteRequestingMemberAction;

/* message PromoteRequestingMemberAction {
     bytes       userId = 1;
     Member.Role role   = 2;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM> PromoteRequestingMemberAction;

/* message AddBannedMemberAction {
     BannedMember added = 1;
   }
*/
typedef ProtoBufParser<BannedMember> AddBannedMemberAction;

/* message DeleteBannedMemberAction {
     bytes deletedUserId = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> DeleteBannedMemberAction;

/* message ModifyTitleAction {
     bytes title = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> ModifyTitleAction;

/* message ModifyDescriptionAction {
     bytes description = 1;
  }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> ModifyDescriptionAction;

/* message ModifyAvatarAction {
     string avatar = 1;
}
*/
typedef ProtoBufParser<protobuffer::optional::STRING> ModifyAvatarAction;

/* message ModifyDisappearingMessagesTimerAction {
     bytes timer = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> ModifyDisappearingMessagesTimerAction;

/* message ModifyAttributesAccessControlAction {
    AccessControl.AccessRequired attributesAccess = 1;
  }
*/
typedef ProtoBufParser<protobuffer::optional::ENUM> ModifyAttributesAccessControlAction;

/* message ModifyMembersAccessControlAction {
     AccessControl.AccessRequired membersAccess = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::ENUM> ModifyMembersAccessControlAction;

/* message ModifyAddFromInviteLinkAccessControlAction {
     AccessControl.AccessRequired addFromInviteLinkAccess = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::ENUM> ModifyAddFromInviteLinkAccessControlAction;

/* message ModifyInviteLinkPasswordAction {
     bytes inviteLinkPassword = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BYTES> ModifyInviteLinkPasswordAction;

/* message ModifyAnnouncementsOnlyAction {
     bool announcementsOnly = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::BOOL> ModifyAnnouncementsOnlyAction;


/* message ModifyMemberLabelAccessControlAction {
     AccessControl.AccessRequired memberLabelAccess = 1;
   }
*/
typedef ProtoBufParser<protobuffer::optional::ENUM> ModifyMemberLabelAccessControlAction;

/* message TerminateGroupAction {
      bool clearMembership = 1;
    }
*/
typedef ProtoBufParser<protobuffer::optional::BOOL> TerminateGroupAction;

/* message Action {
             bytes                                      sourceServiceId                 = 1;
             uint32                                     revision                        = 2;
    repeated AddMemberAction                            addMembers                      = 3;
    repeated DeleteMemberAction                         deleteMembers                   = 4;
    repeated ModifyMemberRoleAction                     modifyMemberRoles               = 5;
    repeated ModifyMemberProfileKeyAction               modifyMemberProfileKeys         = 6;
    repeated AddPendingMemberAction                     addPendingMembers               = 7;
    repeated DeletePendingMemberAction                  deletePendingMembers            = 8;
    repeated PromotePendingMemberAction                 promotePendingMembers           = 9;
             ModifyTitleAction                          modifyTitle                     = 10;
             ModifyAvatarAction                         modifyAvatar                    = 11;
             ModifyDisappearingMessagesTimerAction      modifyDisappearingMessagesTimer = 12;
             ModifyAttributesAccessControlAction        modifyAttributesAccess          = 13;
             ModifyMembersAccessControlAction           modifyMemberAccess              = 14;
             ModifyAddFromInviteLinkAccessControlAction modifyAddFromInviteLinkAccess   = 15;
    repeated AddRequestingMemberAction                  addRequestingMembers            = 16;
    repeated DeleteRequestingMemberAction               deleteRequestingMembers         = 17;
    repeated PromoteRequestingMemberAction              promoteRequestingMembers        = 18;
             ModifyInviteLinkPasswordAction             modifyInviteLinkPassword        = 19;
             ModifyDescriptionAction                    modifyDescription               = 20;
             ModifyAnnouncementsOnlyAction              modifyAnnouncementsOnly         = 21;
    repeated AddBannedMemberAction                      addBannedMembers                = 22;
    repeated DeleteBannedMemberAction                   deleteBannedMembers             = 23;
    repeated PromotePendingPniAciMemberProfileKeyAction promotePendingPniAciMembers     = 24;

    // clients should not provide this value; the server will provide it in the response buffer to ensure the signature is binding to a particular group
    // if clients set it during a request the server will respond with 400.
             bytes                                      group_id                        = 25;
    repeated ModifyMemberLabelAction                    modifyMemberLabels              = 26;
             ModifyMemberLabelAccessControlAction       modifyMemberLabelAccess         = 27;
             TerminateGroupAction                       terminate_group                 = 28; // change epoch = 7
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::UINT32,
                       std::vector<AddMemberAction>, std::vector<DeleteMemberAction>,
                       std::vector<ModifyMemberRoleAction>, std::vector<ModifyMemberProfileKeyAction>,
                       std::vector<AddPendingMemberAction>, std::vector<DeletePendingMemberAction>,
                       std::vector<PromotePendingMemberAction>, ModifyTitleAction,
                       ModifyAvatarAction, ModifyDisappearingMessagesTimerAction,
                       ModifyAttributesAccessControlAction, ModifyMembersAccessControlAction,
                       ModifyAddFromInviteLinkAccessControlAction, std::vector<AddRequestingMemberAction>,
                       std::vector<DeleteRequestingMemberAction>, std::vector<PromoteRequestingMemberAction>,
                       ModifyInviteLinkPasswordAction, ModifyDescriptionAction, ModifyAnnouncementsOnlyAction,
                       std::vector<AddBannedMemberAction>, std::vector<DeleteBannedMemberAction>,
                       std::vector<PromotePendingPniAciMemberProfileKeyAction>, protobuffer::optional::BYTES,
                       std::vector<ModifyMemberLabelAction>, ModifyMemberLabelAccessControlAction,
                       TerminateGroupAction> Action;

/*
message GroupChange {
  bytes  actions         = 1; // bytes = Action
  bytes  serverSignature = 2;
  uint32 changeEpoch     = 3;
}
*/
typedef ProtoBufParser<Action, protobuffer::optional::BYTES, protobuffer::optional::UINT32> GroupChange;

/*
message GroupContextV2 {
  optional bytes  masterKey   = 1;
  optional uint32 revision    = 2;
  optional bytes  groupChange = 3; // == GroupChange
}
*/
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::UINT32,
                       GroupChange> GroupContextV2;

/*
message DecryptedGroupV2Context {
    signalservice.GroupContextV2 context            = 1;
    DecryptedGroupChange         change             = 2;
    DecryptedGroup               groupState         = 3;
    DecryptedGroup               previousGroupState = 4;
}
*/
typedef ProtoBufParser<GroupContextV2, DecryptedGroupChange,
                       DecryptedGroup, DecryptedGroup> DecryptedGroupV2Context;

/*
  message GroupChangeChatUpdate {
    oneof update {
      GenericGroupUpdate genericGroupUpdate = 1;
      GroupCreationUpdate groupCreationUpdate = 2;
      GroupNameUpdate groupNameUpdate = 3;
      GroupAvatarUpdate groupAvatarUpdate = 4;
      GroupDescriptionUpdate groupDescriptionUpdate = 5;
      GroupMembershipAccessLevelChangeUpdate groupMembershipAccessLevelChangeUpdate = 6;
      GroupAttributesAccessLevelChangeUpdate groupAttributesAccessLevelChangeUpdate = 7;
      GroupAnnouncementOnlyChangeUpdate groupAnnouncementOnlyChangeUpdate = 8;
      GroupAdminStatusUpdate groupAdminStatusUpdate = 9;
      GroupMemberLeftUpdate groupMemberLeftUpdate = 10;
      GroupMemberRemovedUpdate groupMemberRemovedUpdate = 11;
      SelfInvitedToGroupUpdate selfInvitedToGroupUpdate = 12;
      SelfInvitedOtherUserToGroupUpdate selfInvitedOtherUserToGroupUpdate = 13;
      GroupUnknownInviteeUpdate groupUnknownInviteeUpdate = 14;
      GroupInvitationAcceptedUpdate groupInvitationAcceptedUpdate = 15;
      GroupInvitationDeclinedUpdate groupInvitationDeclinedUpdate = 16;
      GroupMemberJoinedUpdate groupMemberJoinedUpdate = 17;
      GroupMemberAddedUpdate groupMemberAddedUpdate = 18;
      GroupSelfInvitationRevokedUpdate groupSelfInvitationRevokedUpdate = 19;
      GroupInvitationRevokedUpdate groupInvitationRevokedUpdate = 20;
      GroupJoinRequestUpdate groupJoinRequestUpdate = 21;
      GroupJoinRequestApprovalUpdate groupJoinRequestApprovalUpdate = 22;
      GroupJoinRequestCanceledUpdate groupJoinRequestCanceledUpdate = 23;
      GroupInviteLinkResetUpdate groupInviteLinkResetUpdate = 24;
      GroupInviteLinkEnabledUpdate groupInviteLinkEnabledUpdate = 25;
      GroupInviteLinkAdminApprovalUpdate groupInviteLinkAdminApprovalUpdate = 26;
      GroupInviteLinkDisabledUpdate groupInviteLinkDisabledUpdate = 27;
      GroupMemberJoinedByLinkUpdate groupMemberJoinedByLinkUpdate = 28;
      GroupV2MigrationUpdate groupV2MigrationUpdate = 29;
      GroupV2MigrationSelfInvitedUpdate groupV2MigrationSelfInvitedUpdate = 30;
      GroupV2MigrationInvitedMembersUpdate groupV2MigrationInvitedMembersUpdate = 31;
      GroupV2MigrationDroppedMembersUpdate groupV2MigrationDroppedMembersUpdate = 32;
      GroupSequenceOfRequestsAndCancelsUpdate groupSequenceOfRequestsAndCancelsUpdate = 33;
      GroupExpirationTimerUpdate groupExpirationTimerUpdate = 34;
    }
    repeated Update updates = 1;
    }
 */
typedef ProtoBufParser<protobuffer::optional::BYTES> GenericGroupUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupCreationUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::STRING> GroupNameUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BOOL> GroupAvatarUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::STRING> GroupDescriptionUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM> GroupMembershipAccessLevelChangeUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM> GroupAttributesAccessLevelChangeUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BOOL> GroupAnnouncementOnlyChangeUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES, protobuffer::optional::BOOL> GroupAdminStatusUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupMemberLeftUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES> GroupMemberRemovedUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> SelfInvitedToGroupUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> SelfInvitedOtherUserToGroupUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::UINT32> GroupUnknownInviteeUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES> GroupInvitationAcceptedUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES> GroupInvitationDeclinedUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupMemberJoinedUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES, protobuffer::optional::BOOL, protobuffer::optional::BYTES> GroupMemberAddedUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupSelfInvitationRevokedUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES, protobuffer::optional::BYTES> Invitee;
typedef ProtoBufParser<protobuffer::optional::BYTES, std::vector<Invitee>> GroupInvitationRevokedUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupJoinRequestUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BYTES, protobuffer::optional::BOOL> GroupJoinRequestApprovalUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupJoinRequestCanceledUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupInviteLinkResetUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BOOL> GroupInviteLinkEnabledUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::BOOL> GroupInviteLinkAdminApprovalUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupInviteLinkDisabledUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupMemberJoinedByLinkUpdate;
typedef ProtoBufParser<> GroupV2MigrationUpdate;
typedef ProtoBufParser<> GroupV2MigrationSelfInvitedUpdate;
typedef ProtoBufParser<protobuffer::optional::UINT32> GroupV2MigrationInvitedMembersUpdate;
typedef ProtoBufParser<protobuffer::optional::UINT32> GroupV2MigrationDroppedMembersUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::UINT32> GroupSequenceOfRequestsAndCancelsUpdate;
typedef ProtoBufParser<protobuffer::optional::UINT32, protobuffer::optional::BYTES> GroupExpirationTimerUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES, protobuffer::optional::ENUM> GroupMemberLabelAccessLevelChangeUpdate;
typedef ProtoBufParser<protobuffer::optional::BYTES> GroupTerminateChangeUpdate;

typedef ProtoBufParser<GenericGroupUpdate, GroupCreationUpdate, GroupNameUpdate, GroupAvatarUpdate, GroupDescriptionUpdate,
  GroupMembershipAccessLevelChangeUpdate, GroupAttributesAccessLevelChangeUpdate, GroupAnnouncementOnlyChangeUpdate, GroupAdminStatusUpdate, GroupMemberLeftUpdate,
  GroupMemberRemovedUpdate, SelfInvitedToGroupUpdate, SelfInvitedOtherUserToGroupUpdate, GroupUnknownInviteeUpdate, GroupInvitationAcceptedUpdate,
  GroupInvitationDeclinedUpdate, GroupMemberJoinedUpdate, GroupMemberAddedUpdate, GroupSelfInvitationRevokedUpdate, GroupInvitationRevokedUpdate, GroupJoinRequestUpdate, GroupJoinRequestApprovalUpdate, GroupJoinRequestCanceledUpdate, GroupInviteLinkResetUpdate, GroupInviteLinkEnabledUpdate,
  GroupInviteLinkAdminApprovalUpdate, GroupInviteLinkDisabledUpdate, GroupMemberJoinedByLinkUpdate, GroupV2MigrationUpdate, GroupV2MigrationSelfInvitedUpdate,
  GroupV2MigrationInvitedMembersUpdate, GroupV2MigrationDroppedMembersUpdate, GroupSequenceOfRequestsAndCancelsUpdate, GroupExpirationTimerUpdate,
  GroupMemberLabelAccessLevelChangeUpdate, GroupTerminateChangeUpdate> Update;
typedef ProtoBufParser<std::vector<Update>> GroupChangeChatUpdate;

/*
message GV2UpdateDescription {
    optional DecryptedGroupV2Context gv2ChangeDescription = 1;
    backup.GroupChangeChatUpdate     groupChangeUpdate    = 2;
}
*/
typedef ProtoBufParser<DecryptedGroupV2Context, GroupChangeChatUpdate> GV2UpdateDescription;


/*
message ProfileChangeDetails {
    message StringChange {
        string previous = 1;
        string newValue = 2;
    }
    message LearnedProfileName {
        oneof PreviouslyKnownAs {
            string e164 = 1;
            string username = 2;
        }
    }

    StringChange profileNameChange = 1;
    // Deprecated - Use learnedProfileName instead
    StringChange       deprecatedLearnedProfileName = 2;
    LearnedProfileName learnedProfileName           = 3;
}
*/
typedef ProtoBufParser<protobuffer::optional::STRING, protobuffer::optional::STRING> StringChange;
typedef ProtoBufParser<protobuffer::optional::STRING, protobuffer::optional::STRING> LearnedProfileName;
typedef ProtoBufParser<StringChange, StringChange, LearnedProfileName> ProfileChangeDetails;

/*
message CryptoValue {
  oneof Value {
    MobileCoinValue mobileCoinValue = 1;
  }
  message MobileCoinValue {
    string picoMobileCoin = 1;
  }
}
*/
typedef ProtoBufParser<protobuffer::optional::STRING> MobileCoinValue;
typedef ProtoBufParser<MobileCoinValue> CryptoValue;

/*
message PaymentTombstone {
    optional string note = 1;
    CryptoValue amount = 2;
    CryptoValue fee = 3;
}
*/
typedef ProtoBufParser<protobuffer::optional::STRING, CryptoValue, CryptoValue> PaymentTombstone;

/*
message PollTerminate {
    string question = 1;
    uint64 messageId = 2;
    uint64 targetTimestamp = 3;
}
*/
typedef ProtoBufParser<protobuffer::optional::STRING, protobuffer::optional::UINT64, protobuffer::optional::UINT64> PollTerminate;

/*
message PinnedMessage {
    uint64 pinnedMessageId = 1;
    bytes targetAuthorAci = 2;
    uint64 targetTimestamp = 3;
    uint64 pinDurationInSeconds = 4; // Long.MAX_VALUE if pin is forever
}
*/
typedef ProtoBufParser<protobuffer::optional::UINT64, protobuffer::optional::BYTES, protobuffer::optional::UINT64, protobuffer::optional::UINT64> PinnedMessage;

/*
message MessageExtras {
    oneof extra {
        GV2UpdateDescription gv2UpdateDescription = 1;
        signalservice.GroupContext gv1Context     = 2;
        ProfileChangeDetails profileChangeDetails = 3;
        PaymentTombstone paymentTombstone = 4;
        PollTerminate pollTerminate = 5;
        PinnedMessage pinnedMessage = 6;
    }
}
*/
typedef ProtoBufParser<GV2UpdateDescription, GroupContext, ProfileChangeDetails, PaymentTombstone, PollTerminate, PinnedMessage> MessageExtras;

#endif
