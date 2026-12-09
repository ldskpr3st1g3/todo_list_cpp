#pragma once
#include "dto/NoteDto.h"
#include "repositories/NoteRepository.h"
#include "repositories/UserRepository.h"
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>
#include <json/value.h>
#include <memory>
#include <optional>
#include <string>
#include <utility>

class NoteService {
  std::shared_ptr<NoteRepository> note_repo_ptr;
  std::shared_ptr<UserRepository> user_repo_ptr;

public:
  explicit NoteService(std::shared_ptr<NoteRepository> nrp,
                       std::shared_ptr<UserRepository> urp)
      : note_repo_ptr(std::move(nrp)), user_repo_ptr(std::move(urp)) {}

  auto createNewNote(NoteDto &&note_dto, int32_t user_id) -> drogon::Task<
      std::pair<std::optional<NoteDto>, drogon::HttpStatusCode>>;

  auto getAllHeadsOfNotes(int32_t user_id) -> drogon::Task<
      std::pair<std::optional<Json::Value>, drogon::HttpStatusCode>>;

  auto getNoteById(int32_t user_id, int32_t note_id) -> drogon::Task<
      std::pair<std::optional<Json::Value>, drogon::HttpStatusCode>>;

  auto deleteNoteById(int32_t note_id, const std::string &user_role)
      -> drogon::Task<std::pair<bool, drogon::HttpStatusCode>>;

  auto editNoteById(NoteDto &&note_dto, int32_t note_id,
                    const std::string &user_role)
      -> drogon::Task<
          std::pair<std::optional<NoteDto>, drogon::HttpStatusCode>>;

  auto addRoleByUserId(int32_t note_id, const std::string &user_role,
                       const std::string &target_login, std::string &&new_role)
      -> drogon::Task<
          std::pair<std::optional<Json::Value>, drogon::HttpStatusCode>>;

  auto getUserNoteRole(int32_t user_id, int32_t note_id) -> drogon::Task<
      std::pair<std::optional<std::string>, drogon::HttpStatusCode>>;
};
