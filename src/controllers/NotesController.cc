#include "controllers/NotesController.h"
#include "dto/NoteDto.h"
#include "plugins/NoteServicePlugin.h"
#include "utils/JsonBuilder.h"
#include "utils/JsonValidate.h"
#include "utils/ResponseBuilder.h"
#include <cstdint>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <json/value.h>
#include <string>

auto NoteController::createNewNote(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::required<std::string>("title"),
      JsonValidate::optional<std::string>("content"));
  if (!errors.empty())
    co_return ResponseBuilder::createError(
        "Invalid json", drogon::HttpStatusCode::k400BadRequest,
        JsonBuilder::createErrorJsonByVector(std::move(errors)));

  auto user_id = request->attributes()->get<int32_t>("sub");
  auto service = drogon::app().getPlugin<NoteServicePlugin>()->getService();
  auto [data, status] =
      co_await service->createNewNote(NoteDto(json_ptr), user_id);
  switch (status) {
  case drogon::HttpStatusCode::k201Created:
    co_return ResponseBuilder::createSuccess("Note created", std::move(status),
                                             std::move(*data).toJson());
  default:
    co_return ResponseBuilder::createError("Database error", std::move(status));
  }
}

auto NoteController::getAllHeadsOfNotes(const drogon::HttpRequestPtr request)
    -> drogon::Task<drogon::HttpResponsePtr> {
  int32_t user_id = request->attributes()->get<int32_t>("sub");
  auto service = drogon::app().getPlugin<NoteServicePlugin>()->getService();
  auto [data, status] = co_await service->getAllHeadsOfNotes(user_id);
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess("Notes list", std::move(status),
                                             std::move(*data));
  default:
    co_return ResponseBuilder::createError("Database error", std::move(status));
  }
}

auto NoteController::getNoteById(const drogon::HttpRequestPtr request,
                                 int32_t note_id)
    -> drogon::Task<drogon::HttpResponsePtr> {
  int32_t user_id = request->attributes()->get<int32_t>("sub");
  auto service = drogon::app().getPlugin<NoteServicePlugin>()->getService();
  auto [data, status] = co_await service->getNoteById(user_id, note_id);
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess("Note details", std::move(status),
                                             std::move(*data));
  case drogon::HttpStatusCode::k404NotFound:
    co_return ResponseBuilder::createError("Note not found", std::move(status));
  default:
    co_return ResponseBuilder::createError("Database error", std::move(status));
  }
}

auto NoteController::deleteNoteById(const drogon::HttpRequestPtr request,
                                    int32_t note_id)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto user_role = request->attributes()->get<std::string>("role");
  auto service = drogon::app().getPlugin<NoteServicePlugin>()->getService();
  auto [deleted, status] =
      co_await service->deleteNoteById(note_id, user_role);
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess(
        deleted ? "Note deleted" : "Note with this id does not exist",
        std::move(status));
  case drogon::HttpStatusCode::k403Forbidden:
    co_return ResponseBuilder::createError("Access denied", std::move(status));
  default:
    co_return ResponseBuilder::createError("Database error", std::move(status));
  }
}

auto NoteController::editNoteById(const drogon::HttpRequestPtr request,
                                  int32_t note_id)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::optionalNotEmpty<std::string>("title"),
      JsonValidate::optional<std::string>("content"));
  if (!errors.empty())
    co_return ResponseBuilder::createError(
        "Invalid json", drogon::HttpStatusCode::k400BadRequest,
        JsonBuilder::createErrorJsonByVector(std::move(errors)));

  auto user_role = request->attributes()->get<std::string>("role");
  auto service = drogon::app().getPlugin<NoteServicePlugin>()->getService();
  auto [data, status] =
      co_await service->editNoteById(NoteDto(json_ptr), note_id, user_role);
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    co_return ResponseBuilder::createSuccess("Note edited", std::move(status),
                                             std::move(*data).toJson());
  case drogon::HttpStatusCode::k403Forbidden:
    co_return ResponseBuilder::createError("Access denied", std::move(status));
  case drogon::HttpStatusCode::k404NotFound:
    co_return ResponseBuilder::createError("Note not found", std::move(status));
  default:
    co_return ResponseBuilder::createError("Database Error", std::move(status));
  }
}

auto NoteController::addRoleByUserId(const drogon::HttpRequestPtr request,
                                     int32_t note_id)
    -> drogon::Task<drogon::HttpResponsePtr> {
  auto json_ptr = request->getJsonObject();
  auto errors = JsonValidate::validateJson(
      json_ptr, JsonValidate::required<std::string>("login"),
      JsonValidate::required<std::string>("role"));
  if (!errors.empty())
    co_return ResponseBuilder::createError(
        "Invalid json", drogon::HttpStatusCode::k400BadRequest,
        JsonBuilder::createErrorJsonByVector(std::move(errors)));

  auto user_role = request->attributes()->get<std::string>("role");
  auto service = drogon::app().getPlugin<NoteServicePlugin>()->getService();
  auto [data, status] = co_await service->addRoleByUserId(
      note_id, user_role, (*json_ptr)["login"].asString(),
      (*json_ptr)["role"].asString());
  switch (status) {
  case drogon::HttpStatusCode::k201Created:
    co_return ResponseBuilder::createSuccess("Role added", std::move(status),
                                             std::move(*data));
  case drogon::HttpStatusCode::k403Forbidden:
    co_return ResponseBuilder::createError("Access denied", std::move(status));
  case drogon::HttpStatusCode::k404NotFound:
    co_return ResponseBuilder::createError("User not found", std::move(status));
  default:
    co_return ResponseBuilder::createError("Database error", std::move(status));
  }
}
