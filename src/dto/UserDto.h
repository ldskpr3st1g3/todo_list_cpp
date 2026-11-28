#pragma once
#include "models/Users.h"
#include <json/json.h>
#include <optional>
#include <string>

class UserDto {
public:
  std::optional<int32_t> id_;
  std::optional<std::string> login_;
  std::optional<std::string> email_;
  std::optional<int32_t> age_;
  std::optional<std::string> phone_;
  std::optional<std::string> username_;
  std::optional<std::string> password_;
  std::optional<std::string> new_password_;

  auto toJson() const & -> Json::Value;
  auto toJson() && -> Json::Value;
  explicit UserDto(std::shared_ptr<Json::Value> json);
  explicit UserDto(const drogon_model::notes_db::Users &user);

};

