#pragma once
#include "models/Notes.h"
#include "models/UsersNotes.h"
#include "repositories/BasicRepository.h"
#include <drogon/drogon.h>
#include <json/value.h>
#include <optional>
#include <string>
#include <utility>

class NoteRepository : public BasicRepository<drogon_model::notes_db::Notes> {
public:
  using BasicRepository<drogon_model::notes_db::Notes>::BasicRepository;

  auto createNewNote(drogon_model::notes_db::Notes &&new_note, int32_t user_id)
      -> drogon::Task<std::pair<drogon_model::notes_db::Notes,
                                drogon_model::notes_db::UsersNotes>>;

  auto getAllHeadsOfNotes(int32_t user_id) -> drogon::Task<Json::Value>;

  auto getNoteWithRoleById(int32_t user_id, int32_t note_id)
      -> drogon::Task<std::optional<Json::Value>>;

  auto getUserNoteRole(int32_t user_id, int32_t note_id)
      -> drogon::Task<std::optional<std::string>>;

  auto upsertUserNoteRole(int32_t note_id, int32_t target_user_id,
                          std::string &&role)
      -> drogon::Task<drogon_model::notes_db::UsersNotes>;
};
