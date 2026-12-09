#include "repositories/NoteRepository.h"
#include "models/Notes.h"
#include "models/UsersNotes.h"
#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/Exception.h>
#include <trantor/utils/Date.h>

using drogon_model::notes_db::Notes;
using drogon_model::notes_db::UsersNotes;

auto NoteRepository::createNewNote(Notes &&new_note, int32_t user_id)
    -> drogon::Task<std::pair<Notes, UsersNotes>> {
  auto trans = co_await db_->newTransactionCoro();
  try {
    drogon::orm::CoroMapper<Notes> notes_mapper(trans);
    auto current_note = co_await notes_mapper.insert(std::move(new_note));

    UsersNotes new_conjunction;
    new_conjunction.setNoteId(current_note.getValueOfId());
    new_conjunction.setUserId(user_id);

    drogon::orm::CoroMapper<UsersNotes> conjunction_mapper(trans);
    auto conjunction =
        co_await conjunction_mapper.insert(std::move(new_conjunction));

    co_return std::make_pair(std::move(current_note), std::move(conjunction));
  } catch (...) {
    trans->rollback();
    throw;
  }
}

auto NoteRepository::getAllHeadsOfNotes(int32_t user_id)
    -> drogon::Task<Json::Value> {
  try {
    auto notes_info = co_await db_->execSqlCoro(
        "select n.id, n.title, n.updated_at from notes n "
        "join users_notes un on n.id = un.note_id "
        "where un.user_id = $1 order by n.updated_at desc",
        user_id);

    Json::Value note_json(Json::arrayValue);
    for (const auto &row : notes_info) {
      Json::Value json;
      json["id"] = row["id"].as<int32_t>();
      json["title"] = row["title"].as<std::string>();
      note_json.append(std::move(json));
    }
    co_return note_json;
  } catch (...) {
    throw;
  }
}

auto NoteRepository::getNoteWithRoleById(int32_t user_id, int32_t note_id)
    -> drogon::Task<std::optional<Json::Value>> {
  try {
    auto needed_note = co_await db_->execSqlCoro(
        "select n.*, un.role from notes n "
        "join users_notes un on un.note_id = n.id and un.user_id = $1 "
        "where n.id = $2",
        user_id, note_id);
    if (needed_note.empty())
      co_return std::nullopt;

    auto row = needed_note[0];
    Json::Value json;
    json["id"] = row["id"].as<int32_t>();
    json["title"] = row["title"].as<std::string>();
    json["content"] = row["content"].as<std::string>();
    json["created_at"] = row["created_at"].as<std::string>();
    json["updated_at"] = row["updated_at"].as<std::string>();
    json["role"] = row["role"].as<std::string>();
    co_return json;
  } catch (...) {
    throw;
  }
}

auto NoteRepository::getUserNoteRole(int32_t user_id, int32_t note_id)
    -> drogon::Task<std::optional<std::string>> {
  try {
    drogon::orm::CoroMapper<UsersNotes> un_mapper(db_);
    auto conjunction = co_await un_mapper.findBy(
        drogon::orm::Criteria(UsersNotes::Cols::_note_id,
                              drogon::orm::CompareOperator::EQ, note_id) &&
        drogon::orm::Criteria(UsersNotes::Cols::_user_id,
                              drogon::orm::CompareOperator::EQ, user_id));
    if (conjunction.empty())
      co_return std::nullopt;
    co_return conjunction[0].getValueOfRole();
  } catch (...) {
    throw;
  }
}

auto NoteRepository::upsertUserNoteRole(int32_t note_id, int32_t target_user_id,
                                        std::string &&role)
    -> drogon::Task<UsersNotes> {
  try {
    drogon::orm::CoroMapper<UsersNotes> un_mapper(db_);
    auto conjunction = co_await un_mapper.findBy(
        drogon::orm::Criteria(UsersNotes::Cols::_note_id,
                              drogon::orm::CompareOperator::EQ, note_id) &&
        drogon::orm::Criteria(UsersNotes::Cols::_user_id,
                              drogon::orm::CompareOperator::EQ, target_user_id));
    if (conjunction.empty()) {
      UsersNotes new_conjunction;
      new_conjunction.setRole(std::move(role));
      new_conjunction.setNoteId(note_id);
      new_conjunction.setUserId(target_user_id);
      co_return co_await un_mapper.insert(std::move(new_conjunction));
    }

    auto actual_conjunction = std::move(conjunction.front());
    actual_conjunction.setRole(std::move(role));
    actual_conjunction.setGrantedAt(trantor::Date::now());
    co_await un_mapper.update(actual_conjunction);
    co_return actual_conjunction;
  } catch (...) {
    throw;
  }
}
