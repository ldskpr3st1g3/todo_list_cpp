#include "services/NoteService.h"
#include "models/Notes.h"
#include "models/UsersNotes.h"
#include "utils/ErrorLogger.h"
#include <algorithm>
#include <drogon/orm/Exception.h>
#include <initializer_list>
#include <trantor/utils/Date.h>

using drogon_model::notes_db::Notes;
using drogon_model::notes_db::UsersNotes;

namespace {

auto hasAllowedRole(const std::string &role,
                    std::initializer_list<std::string_view> allowed_roles)
    -> bool {
  return std::ranges::find(allowed_roles, role) != allowed_roles.end();
}

auto applyNoteUpdates(NoteDto &&note_dto, Notes &note) -> void {
  if (note_dto.title_)
    note.setTitle(std::move(*note_dto.title_));
  if (note_dto.content_)
    note.setContent(std::move(*note_dto.content_));
  note.setUpdatedAt(trantor::Date::now());
}

} // namespace

auto NoteService::createNewNote(NoteDto &&note_dto, int32_t user_id)
    -> drogon::Task<
        std::pair<std::optional<NoteDto>, drogon::HttpStatusCode>> {
  try {
    auto [current_note, conjunction] = co_await note_repo_ptr->createNewNote(
        std::move(note_dto).toCreationModel(), user_id);
    NoteDto result(current_note);
    result.addOwnersInfo(conjunction);
    co_return std::make_pair(std::move(result),
                             drogon::HttpStatusCode::k201Created);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto NoteService::getAllHeadsOfNotes(int32_t user_id) -> drogon::Task<
    std::pair<std::optional<Json::Value>, drogon::HttpStatusCode>> {
  try {
    auto notes_list = co_await note_repo_ptr->getAllHeadsOfNotes(user_id);
    co_return std::make_pair(std::move(notes_list),
                             drogon::HttpStatusCode::k200OK);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto NoteService::getNoteById(int32_t user_id, int32_t note_id)
    -> drogon::Task<
        std::pair<std::optional<Json::Value>, drogon::HttpStatusCode>> {
  try {
    auto note = co_await note_repo_ptr->getNoteWithRoleById(user_id, note_id);
    if (!note)
      co_return std::make_pair(std::nullopt,
                               drogon::HttpStatusCode::k404NotFound);
    co_return std::make_pair(std::move(*note), drogon::HttpStatusCode::k200OK);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto NoteService::deleteNoteById(int32_t note_id, const std::string &user_role)
    -> drogon::Task<std::pair<bool, drogon::HttpStatusCode>> {
  if (!hasAllowedRole(user_role, {"owner"}))
    co_return std::make_pair(false, drogon::HttpStatusCode::k403Forbidden);
  try {
    auto deleted = co_await note_repo_ptr->deleteById(note_id);
    co_return std::make_pair(deleted > 0, drogon::HttpStatusCode::k200OK);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(false,
                             drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto NoteService::editNoteById(NoteDto &&note_dto, int32_t note_id,
                               const std::string &user_role)
    -> drogon::Task<
        std::pair<std::optional<NoteDto>, drogon::HttpStatusCode>> {
  if (!hasAllowedRole(user_role, {"editor", "owner"}))
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k403Forbidden);

  Notes current_note;
  try {
    current_note = co_await note_repo_ptr->getById(note_id);
  } catch (const drogon::orm::UnexpectedRows &) {
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k404NotFound);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k500InternalServerError);
  }

  applyNoteUpdates(std::move(note_dto), current_note);

  try {
    co_await note_repo_ptr->Update(current_note);
    co_return std::make_pair(NoteDto(current_note),
                             drogon::HttpStatusCode::k200OK);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto NoteService::addRoleByUserId(int32_t note_id, const std::string &user_role,
                                  const std::string &target_login,
                                  std::string &&new_role)
    -> drogon::Task<
        std::pair<std::optional<Json::Value>, drogon::HttpStatusCode>> {
  if (!hasAllowedRole(user_role, {"owner"}))
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k403Forbidden);

  try {
    auto user = co_await user_repo_ptr->getUserByLogin(target_login);
    if (!user)
      co_return std::make_pair(std::nullopt,
                               drogon::HttpStatusCode::k404NotFound);

    auto conjunction = co_await note_repo_ptr->upsertUserNoteRole(
        note_id, user->getValueOfId(), std::move(new_role));
    co_return std::make_pair(conjunction.toJson(),
                             drogon::HttpStatusCode::k201Created);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto NoteService::getUserNoteRole(int32_t user_id, int32_t note_id)
    -> drogon::Task<
        std::pair<std::optional<std::string>, drogon::HttpStatusCode>> {
  try {
    auto role = co_await note_repo_ptr->getUserNoteRole(user_id, note_id);
    if (!role)
      co_return std::make_pair(std::nullopt,
                               drogon::HttpStatusCode::k403Forbidden);
    co_return std::make_pair(std::move(*role), drogon::HttpStatusCode::k200OK);
  } catch (const drogon::orm::DrogonDbException &e) {
    ErrorLogger::printDatabaseError(__func__, e);
    co_return std::make_pair(std::nullopt,
                             drogon::HttpStatusCode::k500InternalServerError);
  }
}
