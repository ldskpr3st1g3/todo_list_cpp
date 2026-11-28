#include "UserController.h"
#include "JsonBuilder.h"
#include "JsonValidate.h"
#include "ResponseBuilder.h"
#include "plugins/TokenServicePlugin.h"
#include "plugins/UserServicePlugin.h"
#include <cstdint>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <drogon/orm/CoroMapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/Exception.h>
#include <drogon/utils/coroutine.h>
#include <json/value.h>
#include <jwt-cpp/jwt.h>
#include <string>
#include <trantor/net/EventLoop.h>
#include <trantor/utils/Date.h>

#if 0
auto UserController::Registration(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto* currentLoop = trantor::EventLoop::getEventLoopOfCurrentThread();
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(json_ptr, JsonValidate::required<std::string>("login"),
                                           JsonValidate::required<std::string>("email"),
                                           JsonValidate::required<std::string>("password"));
  if (!errors.empty())
    co_return ResponseBuilder::createError("Invalid json", drogon::HttpStatusCode::k400BadRequest,
                                           JsonBuilder::createErrorJsonByVector(std::move(errors)));
  std::string password = (*json_ptr)["password"].asString();
  std::optional<std::string> password_hash;
  try {
    password_hash = co_await run_in_pool(getGlobalPool(), currentLoop,
                                         [p = std::move(password)]() { return Hasher::hash(p); });
  } catch (std::exception& error) {
    LOG_ERROR << "THREADPOOL ERROR IN HASHER" << error.what() << '\n';
    co_return ResponseBuilder::createError("Something went wrong",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  if (!password_hash.has_value())
    co_return ResponseBuilder::createError("Fatal error",
                                           drogon::HttpStatusCode::k500InternalServerError);

  drogon_model::notes_db::Users newUser;
  newUser.updateByMasqueradedJson((*json_ptr),
                                  {"", "username", "email", "", "", "", "login", "", ""});
  newUser.setPasswordHash(password_hash.value());
  auto db = drogon::app().getDbClient();
  if (!db) {
    LOG_ERROR << "DATABASE CONNECTION ERROR";
    co_return ResponseBuilder::createError("Database connection error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  drogon::orm::CoroMapper<drogon_model::notes_db::Users> mapper(db);
  try {
    auto new_user = co_await mapper.insert(std::move(newUser));
    co_return ResponseBuilder::createSuccess("User created", drogon::k201Created,
                                             std::move(new_user).toJson());
  } catch (drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR: " << error.base().what() << '\n';
    std::string e = error.base().what();
    if (e.find("duplicate key") != std::string::npos)
      co_return ResponseBuilder::createError("User with this email already exists",
                                             drogon::HttpStatusCode::k409Conflict);
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}
#endif

auto UserController::Registration(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::required<std::string>("email"),
      JsonValidate::required<std::string>("password"),
      JsonValidate::required<std::string>("login"));
  if (!errors.empty())
    co_return ResponseBuilder::createError(
        "Invalid Json or no Json provided",
        drogon::HttpStatusCode::k400BadRequest,
        JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto service = drogon::app().getPlugin<UserServicePlugin>()->getService();
  auto [data, status] = co_await service->registerUser(json_ptr);
  switch (status) {
  case drogon::HttpStatusCode::k201Created:
    co_return ResponseBuilder::createSuccess("User created", std::move(status),
                                             std::move(*data).toJson());
  case drogon::HttpStatusCode::k409Conflict:
    co_return ResponseBuilder::createError(
        "User with this email or login already exists",
        drogon::HttpStatusCode::k409Conflict);
  default:
    co_return ResponseBuilder::createError(
        "Server error", drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto UserController::Authorization(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::required<std::string>("password"),
      JsonValidate::required<std::string>("email"));
  if (!errors.empty())
    co_return ResponseBuilder::createError(
        "Invalid Json or no Json provided",
        drogon::HttpStatusCode::k400BadRequest,
        JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto service = drogon::app().getPlugin<UserServicePlugin>()->getService();
  auto [data, status] = co_await service->authorizeUser(json_ptr);
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess(
        "Login successful", std::move(status), std::move(*data));
    break;
  case drogon::HttpStatusCode::k401Unauthorized:
    co_return ResponseBuilder::createError("Wrong email or password",
                                           std::move(status));
    break;
  default:
    co_return ResponseBuilder::createError("Internal error", std::move(status));
  }
}

/*
auto UserController::Authorization(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json = request->getJsonObject();
  auto errors = JsonValidate::validateJson(json,
JsonValidate::required<std::string>("email"),
                                           JsonValidate::required<std::string>("password"));
  if (!errors.empty())
    case drogon::HttpStatusCode::k200OK:
      co_return ResponseBuilder::createSuccess()
    co_return ResponseBuilder::createError("Invalid json or no json provided",
                                           drogon::HttpStatusCode::k400BadRequest,
                                           JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto service = drogon::app().getPlugin<UserServicePlugin>()->getService();
  try {
    auto response = co_await service->authorizeUser(std::move(json));
    if (!response)
      co_return ResponseBuilder::createError("Invalid email or password",
                                             drogon::HttpStatusCode::k401Unauthorized);
    co_return ResponseBuilder::createSuccess("Login successful",
drogon::HttpStatusCode::k200OK, std::move(response)); } catch (const
drogon::orm::DrogonDbException& e) { co_return
ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  } catch (const ThreadPoolException& e) {
    co_return ResponseBuilder::createError("Threadpool error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  } catch (const JwtException& e) {
    co_return ResponseBuilder::createError("Jwt error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  } catch (const std::exception& e) {
    co_return ResponseBuilder::createError("Jwt error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}

*/

#if 0
auto UserController::Authorization(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto* currentLoop = trantor::EventLoop::getEventLoopOfCurrentThread();
  auto json_ptr = request->getJsonObject();
  if (!json_ptr)
    co_return ResponseBuilder::createError("No json provided");
  auto errors = JsonValidate::validateJson(*json_ptr, JsonValidate::required<std::string>("email"),
                                           JsonValidate::required<std::string>("password"));
  if (!errors.empty())
    co_return ResponseBuilder::createError("Invalid json", drogon::HttpStatusCode::k400BadRequest,
                                           JsonBuilder::createErrorJsonByVector(std::move(errors)));
  std::string password = (*json_ptr)["password"].asString();
  auto db = drogon::app().getDbClient();
  if (!db) {
    LOG_ERROR << "DATABASE CONNECTION ERROR";
    co_return ResponseBuilder::createError("Database connection error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  drogon::orm::CoroMapper<drogon_model::notes_db::Users> mapper(db);
  drogon_model::notes_db::Users user;
  try {
    user = co_await mapper.findOne({drogon_model::notes_db::Users::Cols::_email,
                                    drogon::orm::CompareOperator::EQ,
                                    (*json_ptr)["email"].asString()});
  } catch (drogon::orm::UnexpectedRows&) {
    co_return ResponseBuilder::createError("User not found", drogon::HttpStatusCode::k404NotFound);
  } catch (drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR" << error.base().what() << '\n';
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  std::string password_hash = *user.getPasswordHash();
  try {
    bool flag = co_await run_in_pool(
        getGlobalPool(), currentLoop,
        [password = std::move(password), password_hash = std::move(password_hash)]() {
          return Hasher::verify(password, password_hash);
        });
    if (!flag)
      co_return ResponseBuilder::createError("Access denied",
                                             drogon::HttpStatusCode::k403Forbidden);
  } catch (std::exception& error) {
    LOG_ERROR << "THREADPOOL ERROR" << error.what() << '\n';
    co_return ResponseBuilder::createError("Threadpool error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }

  std::string access_token;
  try {
    generateAccessTokenString(access_token, user.getValueOfId());
  } catch (std::exception& error) {
    LOG_ERROR << "JWT ERROR" << error.what() << '\n';
    co_return ResponseBuilder::createError("Jwt error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  std::string newRefreshTokenString = generateRefreshTokenString();
  drogon_model::notes_db::RefreshTokens refresh_token;
  refresh_token.setToken(newRefreshTokenString);
  refresh_token.setUserId(*user.getId());
  refresh_token.setExpiresAt(trantor::Date::now().after(30 * 24 * 3600));
  drogon::orm::CoroMapper<drogon_model::notes_db::RefreshTokens> refreshMapper(db);
  try {
    co_await refreshMapper.insert(std::move(refresh_token));
  } catch (drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR: " << error.base().what() << '\n';
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }

  Json::Value json;
  json["access_token"] = std::move(access_token);
  json["refresh_token"] = std::move(newRefreshTokenString);
  json["token_type"] = "Bearer";
  co_return ResponseBuilder::createSuccess("Login successful", drogon::HttpStatusCode::k201Created,
                                           std::move(json));
}
#endif
// Доделать std::move(json_ptr["refresh_token"].asString());
auto UserController::Refresh(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::required<std::string>("refresh_token"));
  if (!errors.empty())
    co_return ResponseBuilder::createError(
        "Invalid Json or no Json provided",
        drogon::HttpStatusCode::k400BadRequest,
        JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto refresh_token = (*json_ptr)["refresh_token"].asString();
  auto service = drogon::app().getPlugin<TokenServicePlugin>()->getService();
  auto [result, status] =
      co_await service->RotateTokens(std::move(refresh_token));
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess(
        "Successful rotation", std::move(status), std::move(*result));
  case drogon::HttpStatusCode::k401Unauthorized:
    co_return ResponseBuilder::createError("Token not found",
                                           std::move(status));
  case drogon::HttpStatusCode::k403Forbidden:
    co_return ResponseBuilder::createError("Access denied", std::move(status));
  default:
    co_return ResponseBuilder::createError("Internal error", std::move(status));
  }
}

#if 0
auto UserController::Refresh(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto* currentLoop = trantor::EventLoop::getEventLoopOfCurrentThread();
  auto json_ptr = request->getJsonObject();
  auto errors =
      JsonValidate::validateJson(json_ptr, JsonValidate::required<std::string>("refresh_token"));
  if (!errors.empty())
    co_return ResponseBuilder::createError("Invalid json", drogon::HttpStatusCode::k400BadRequest,
                                           JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto db = drogon::app().getDbClient();
  if (!db) {
    LOG_ERROR << "DATABASE CONNECTION ERROR";
    co_return ResponseBuilder::createError("Database connection error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  drogon::orm::CoroMapper<drogon_model::notes_db::RefreshTokens> token_mapper(db);
  drogon_model::notes_db::RefreshTokens dbToken;
  try {
    dbToken = co_await token_mapper.findOne({drogon_model::notes_db::RefreshTokens::Cols::_token,
                                             drogon::orm::CompareOperator::EQ,
                                             (*json_ptr)["refresh_token"].asString()});
    if (*dbToken.getExpiresAt() < trantor::Date::now())
      co_return ResponseBuilder::createError("Token is expired",
                                             drogon::HttpStatusCode::k403Forbidden);
    else if (dbToken.getValueOfIsRevoked())
      co_return ResponseBuilder::createError("Access denied",
                                             drogon::HttpStatusCode::k403Forbidden);

  } catch (drogon::orm::UnexpectedRows& error) {
    co_return ResponseBuilder::createError("Token not found", drogon::HttpStatusCode::k404NotFound);
  } catch (drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR: " << error.base().what() << '\n';
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }

  std::string new_access_token;
  auto user_id = *dbToken.getUserId();
  generateAccessTokenString(new_access_token, *dbToken.getUserId());
  auto trans = co_await db->newTransactionCoro();
  try {
    dbToken.setIsRevoked(true);
    drogon::orm::CoroMapper<drogon_model::notes_db::RefreshTokens> transMapper(trans);
    co_await transMapper.update(dbToken);

    std::string new_refresh_token_string = generateRefreshTokenString();
    drogon_model::notes_db::RefreshTokens new_refresh_token;
    new_refresh_token.setToken(new_refresh_token_string);
    new_refresh_token.setExpiresAt(trantor::Date::now().after(30 * 24 * 3600));
    new_refresh_token.setUserId(user_id);
    co_await transMapper.insert(std::move(new_refresh_token));

    Json::Value json;
    json["access_token"] = std::move(new_access_token);
    json["refresh_token"] = std::move(new_refresh_token_string);
    json["token_type"] = "Bearer";
    co_return ResponseBuilder::createSuccess("New tokens created",
                                             drogon::HttpStatusCode::k201Created, std::move(json));
  } catch (const drogon::orm::DrogonDbException& error) {
    trans->rollback();
    LOG_ERROR << "TOKEN ROTATION DB ERROR: " << error.base().what() << '\n';
    co_return ResponseBuilder::createError("Token rotation db error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}

#endif

auto UserController::Me(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  int32_t user_id = request->attributes()->get<int32_t>("sub");
  auto service = drogon::app().getPlugin<UserServicePlugin>()->getService();
  auto [user, status] = co_await service->getUserById(user_id);
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess("Current user", std::move(status),
                                             UserDto(*user).toJson());
  case drogon::HttpStatusCode::k401Unauthorized:
    co_return ResponseBuilder::createError(
        "User not found", drogon::HttpStatusCode::k401Unauthorized);
  default:
    co_return ResponseBuilder::createError(
        "Database error", drogon::HttpStatusCode::k500InternalServerError);
  }
}
#if 0
auto UserController::Me(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  int32_t user_id = request->attributes()->get<int32_t>("sub");
  auto db = drogon::app().getDbClient();
  if (!db) {
    LOG_ERROR << "DATABASE CONNECTION ERROR";
    co_return ResponseBuilder::createError("Database connection error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  drogon::orm::CoroMapper<drogon_model::notes_db::Users> usersMapper(db);
  try {

    drogon_model::notes_db::Users current_user = co_await usersMapper.findByPrimaryKey(user_id);
    co_return ResponseBuilder::createSuccess("Current user", drogon::HttpStatusCode::k200OK,
                                             std::move(current_user).toJson());
  } catch (drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR: " << error.base().what();
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}
#endif

/*
auto UserController::Me(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto plugin = drogon::app().getPlugin<UserServicePlugin>();
  auto service = plugin->getService();
  auto user_id = request->attributes()->get<int32_t>("sub");
  try {
    auto user = co_await service->getUserById(user_id);
    if (user) {
      co_return ResponseBuilder::createSuccess("Current user",
drogon::HttpStatusCode::k200OK, user->toJson()); } else { co_return
ResponseBuilder::createError("User not found", drogon::k404NotFound);
    }
  } catch (const drogon::orm::DrogonDbException& e) {
    co_return ResponseBuilder::createError("Database error",
drogon::k500InternalServerError);
  }
}
*/

auto UserController::editPublicData(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::optionalNotEmpty<std::string>("phone"),
      JsonValidate::optionalNotEmpty<std::string>("username"),
      JsonValidate::optionalNotEmpty<int32_t>("age"));
  if (!errors.empty())
    co_return ResponseBuilder::createError("Invalid Json or no Json provided");
  auto service = drogon::app().getPlugin<UserServicePlugin>()->getService();
  auto user_id = request->attributes()->get<int32_t>("sub");
  auto user_dto = UserDto(json_ptr);
  user_dto.id_ = user_id;
  auto [result, status] = co_await service->editPublicData(std::move(user_dto));
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess("User edited", std::move(status),
                                             std::move(*result).toJson());
  case drogon::HttpStatusCode::k404NotFound:
    co_return ResponseBuilder::createError(
        "User not found", drogon::HttpStatusCode::k404NotFound);
  case drogon::HttpStatusCode::k409Conflict:
    co_return ResponseBuilder::createError(
        "User with this phone aldready exists",
        drogon::HttpStatusCode::k409Conflict);
  default:
    co_return ResponseBuilder::createError("Internal error", std::move(status));
  }
}

#if 0
auto UserController::editPublicData(const drogon::HttpRequestPtr request)
    -> drogon ::Task<drogon::HttpResponsePtr> {
  auto user_id = request->attributes()->get<int32_t>("sub");
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(json_ptr, JsonValidate::optional<std::string>("phone"),
                                           JsonValidate::optional<std::string>("username"),
                                           JsonValidate::optional<int32_t>("age"));
  if (!errors.empty())
    co_return ResponseBuilder::createError("Invalid json", drogon::HttpStatusCode::k400BadRequest,
                                           JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto db = drogon::app().getDbClient();
  if (!db) {
    LOG_ERROR << "DATABASE CONNECTION ERROR";
    co_return ResponseBuilder::createError("Database connection error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  drogon_model::notes_db::Users user;
  drogon::orm::CoroMapper<drogon_model::notes_db::Users> u_mapper(db);
  try {
    auto user = co_await u_mapper.findByPrimaryKey(user_id);
    if (json_ptr->isMember("username"))
      user.setUsername((*json_ptr)["username"].asString());
    if (json_ptr->isMember("age"))
      user.setAge((*json_ptr)["age"].asInt());
    if (json_ptr->isMember("phone"))
      user.setPhone((*json_ptr)["phone"].asString());
    user.setUpdatedAt(trantor::Date::now());
    co_await u_mapper.update(user);
    co_return ResponseBuilder::createSuccess("User edited", drogon::HttpStatusCode::k200OK,
                                             std::move(user).toJson());
  } catch (const drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR: " << error.base().what();
    std::string e = error.base().what();
    if (e.find("duplicate key") != std::string::npos)
      co_return ResponseBuilder::createError("Duplicate key", drogon::HttpStatusCode::k409Conflict);
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}

#endif

#if 0
// доделать!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
auto UserController::editPrivateData(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto user_id = request->attributes()->get<int32_t>("sub");
  auto json_ptr = request->getJsonObject();

  auto errors =
      JsonValidate::validateJson(json_ptr, JsonValidate::optionalNotEmpty<std::string>("login"),
                                 JsonValidate::optionalNotEmpty<std::string>("email"),
                                 JsonValidate::optionalNotEmpty<std::string>("new_password"),
                                 JsonValidate::required<std::string>("password"));
  if (!errors.empty())
    co_return ResponseBuilder::createError("Invalid json", drogon::HttpStatusCode::k400BadRequest,
                                           JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto current_loop = trantor::EventLoop::getEventLoopOfCurrentThread();
  auto db = drogon::app().getDbClient();
  if (!db) {
    LOG_ERROR << "DATABASE CONNECTION ERROR";
    co_return ResponseBuilder::createError("Database connection error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  drogon::orm::CoroMapper<drogon_model::notes_db::Users> u_mapper(db);
  drogon_model::notes_db::Users user;
  try {
    user = co_await u_mapper.findByPrimaryKey(user_id);
  } catch (const drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR" << error.base().what();
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  std::string password_hash = *user.getPasswordHash();
  std::string password = (*json_ptr)["password"].asString();
  try {
    bool flag =
        co_await run_in_pool(getGlobalPool(), current_loop,
                             [password = std::move(password), psh = std::move(password_hash)]() {
                               return Hasher::verify(password, psh);
                             });
    if (!flag)
      co_return ResponseBuilder::createError("Access denied",
                                             drogon::HttpStatusCode::k403Forbidden);
  } catch (std::exception& error) {
    LOG_ERROR << "THREADPOOL ERROR IN HASHER" << error.what();
    co_return ResponseBuilder::createError("Something went wrong",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }

  try {
    auto current_user = co_await u_mapper.findByPrimaryKey(user_id);
    if (json_ptr->isMember("email"))
      current_user.setEmail((*json_ptr)["email"].asString());
    if (json_ptr->isMember("login"))
      current_user.setLogin((*json_ptr)["login"].asString());
    if (json_ptr->isMember("new_password")) {
      try {
        auto password_hash = co_await run_in_pool(
            getGlobalPool(), current_loop,
            [password = (*json_ptr)["new_password"].asString()]() -> std::optional<std::string> {
              return Hasher::hash(password);
            });
        if (password_hash.has_value())
          current_user.setPasswordHash(password_hash.value());
        else
          co_return ResponseBuilder::createError("Fatal error",
                                                 drogon::HttpStatusCode::k500InternalServerError);
      } catch (const std::exception& error) {
        LOG_ERROR << "THREADPOOL ERROR IN HASHER" << error.what();
        co_return ResponseBuilder::createError("Something went wrong",
                                               drogon::HttpStatusCode::k500InternalServerError);
      }
    }

    co_await u_mapper.update(current_user);
    co_return ResponseBuilder::createSuccess("Data changed", drogon::HttpStatusCode::k200OK,
                                             current_user.toJson());
  } catch (drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR: " << error.base().what();
    std::string e = error.base().what();
    if (e.find("duplicate key") != std::string::npos)
      co_return ResponseBuilder::createError("Duplicate key", drogon::HttpStatusCode::k409Conflict);
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}

#endif

auto UserController::editPrivateData(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::optionalNotEmpty<std::string>("login"),
      JsonValidate::optionalNotEmpty<std::string>("email"),
      JsonValidate::optionalNotEmpty<std::string>("new_password"),
      JsonValidate::required<std::string>("password"));
  if (!errors.empty())
    co_return ResponseBuilder::createError(
        "Invalid Json or no Json provided",
        drogon::HttpStatusCode::k400BadRequest,
        JsonBuilder::createErrorJsonByVector(std::move(errors)));
  auto service = drogon::app().getPlugin<UserServicePlugin>()->getService();
  auto user_dto = UserDto(json_ptr);
  user_dto.id_ = request->attributes()->get<int32_t>("sub");
  auto [result, status] =
      co_await service->editPrivateData(std::move(user_dto));
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess("User edited",
                                             drogon::HttpStatusCode::k200OK,
                                             std::move(*result).toJson());
  case drogon::HttpStatusCode::k403Forbidden:
    co_return ResponseBuilder::createError(
        "Access denied", drogon::HttpStatusCode::k403Forbidden);
  case drogon::HttpStatusCode::k404NotFound:
    co_return ResponseBuilder::createError(
        "User not found", drogon::HttpStatusCode::k404NotFound);
  case drogon::HttpStatusCode::k409Conflict:
    co_return ResponseBuilder::createError(
        "User with this email or login already exists",
        drogon::HttpStatusCode::k409Conflict);
  default:
    co_return ResponseBuilder::createError(
        "Internal error", drogon::HttpStatusCode::k500InternalServerError);
  }
}

auto UserController::SignOutFromAllDevices(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto user_id = request->attributes()->get<int32_t>("sub");
  auto service = drogon::app().getPlugin<TokenServicePlugin>()->getService();
  auto result = co_await service->SignOutFromAllDevices(user_id);
  if (!result)
    co_return ResponseBuilder::createError(
        "Internal error", drogon::HttpStatusCode::k500InternalServerError);
  co_return ResponseBuilder::createSuccess("Log out success",
                                           drogon::HttpStatusCode::k200OK);
}

#if 0
auto UserController::signOutFromAllDevices(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto db = drogon::app().getDbClient();
  if (!db) {
    LOG_ERROR << "DATABASE CONNECTION ERROR";
    co_return ResponseBuilder::createError("Database connection error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
  auto user_id = request->attributes()->get<int32_t>("sub");
  try {
    co_await db->execSqlCoro("update refresh_tokens "
                             "set is_revoked = true "
                             "where user_id = $1",
                             user_id);
    co_return ResponseBuilder::createSuccess("Success log out", drogon::HttpStatusCode::k200OK);
  } catch (const drogon::orm::DrogonDbException& error) {
    LOG_ERROR << "DATABASE ERROR: " << error.base().what();
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}

#endif
