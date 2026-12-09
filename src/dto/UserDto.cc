#include "dto/UserDto.h"
#include "models/Users.h"
#include <json/value.h>

using drogon_model::notes_db::Users;

auto UserDto::toJson() const & -> Json::Value {
  Json::Value json;
  json["email"] = *email_;
  json["login"] = *login_;
  json["id"] = *id_;
  if (phone_)
    json["phone"] = *phone_;
  if (age_)
    json["age"] = *age_;
  if (username_)
    json["username"] = *username_;

  return json;
}

auto UserDto::toJson() && -> Json::Value {
  Json::Value json;
  json["email"] = std::move(*email_);
  json["login"] = std::move(*login_);
  json["id"] = std::move(*id_);
  if (phone_)
    json["phone"] = std::move(*phone_);
  if (age_)
    json["age"] = std::move(*age_);
  if (username_)
    json["username"] = std::move(*username_);
  return json;
}

UserDto::UserDto(const Users &user)
    : login_(user.getValueOfLogin()), email_(user.getValueOfEmail()) {
  if (user.getUsername())
    username_ = user.getValueOfUsername();
  if (user.getAge())
    age_ = user.getValueOfAge();
  if (user.getPhone())
    phone_ = user.getValueOfPhone();
  if (user.getId())
    id_ = user.getValueOfId();
}

UserDto::UserDto(std::shared_ptr<Json::Value> json) {
  auto &j = *json;
  if (j.isMember("id") && j["id"].isInt())
    id_ = j["id"].asInt();
  if (j.isMember("email") && j["email"].isString())
    email_ = j["email"].asString();
  if (j.isMember("login") && j["login"].isString())
    login_ = j["login"].asString();
  if (j.isMember("username") && j["username"].isString())
    username_ = j["username"].asString();
  if (j.isMember("age") && j["age"].asInt())
    age_ = j["age"].asInt();
  if (j.isMember("phone") && j["phone"].isString())
    phone_ = j["phone"].asString();
  if (j.isMember("password"))
    password_ = j["password"].asString();
  if(j.isMember("new_password")) new_password_ = j["new_password"].asString();
}

