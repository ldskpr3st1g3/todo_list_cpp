#include "controllers/UserController.h"
#include "utils/JsonBuilder.h"
#include "utils/JsonValidate.h"
#include "utils/ResponseBuilder.h"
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
        "User with this phone already exists",
        drogon::HttpStatusCode::k409Conflict);
  default:
    co_return ResponseBuilder::createError("Internal error", std::move(status));
  }
}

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
