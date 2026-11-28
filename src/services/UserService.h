#pragma once
#include "models/Users.h"
#include "dto/UserDto.h"
#include "repositories/UserRepository.h"
#include "services/TokenService.h"
#include <drogon/drogon.h>
#include <json/value.h>

class UserService {
  std::shared_ptr<UserRepository> user_repo_ptr;
  std::shared_ptr<TokenService> token_service;

public:
  explicit UserService(std::shared_ptr<UserRepository> urp,
                       std::shared_ptr<TokenService> ts)
      : user_repo_ptr(std::move(urp)), token_service(std::move(ts)) {}

  auto deleteUserById(int32_t pk) -> drogon::Task<std::optional<int32_t>>;
  auto authorizeUser(std::shared_ptr<Json::Value> payload) -> drogon::Task<
      std::pair<std::optional<Json::Value>, drogon::HttpStatusCode>>;
  auto getUserById(int pk)
      -> drogon::Task<std::pair<std::optional<drogon_model::notes_db::Users>,
                                drogon::HttpStatusCode>>;
  auto registerUser(std::shared_ptr<Json::Value> payload) -> drogon::Task<
      std::pair<std::optional<UserDto>, drogon::HttpStatusCode>>;
  auto editPublicData(UserDto &&new_user_info) -> drogon::Task<
      std::pair<std::optional<UserDto>, drogon::HttpStatusCode>>;

  auto editPrivateData(UserDto &&new_user_info) -> drogon::Task<
      std::pair<std::optional<UserDto>, drogon::HttpStatusCode>>;
};
