#pragma once
#include "models/UsersNotes.h"
#include <json/json.h>
#include <models/Notes.h>
#include <optional>
#include <string>

class NoteDto {
public:
  std::optional<int32_t> id_;
  std::optional<std::string> title_;
  std::optional<std::string> content_;
  std::optional<trantor::Date> updated_at_;
  std::optional<trantor::Date> created_at_;
  std::optional<int32_t> owner_id_;
  std::optional<std::string> owner_username_;
  std::optional<std::string> owner_role_;
  std::optional<trantor::Date> owner_role_granted_at_;

  explicit NoteDto(std::shared_ptr<Json::Value> json_ptr);
  explicit NoteDto(const drogon_model::notes_db::Notes &note);
  auto toJson() const & -> Json::Value;
  auto toJson() && -> Json::Value;
  auto addOwnersInfo(const drogon_model::notes_db::UsersNotes& extra_info) -> void;
  auto toCreationModel() && -> drogon_model::notes_db::Notes;
};
