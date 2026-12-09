#include "filters/AccessFilter.h"
#include "plugins/NoteServicePlugin.h"
#include "utils/ResponseBuilder.h"
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>
#include <drogon/utils/coroutine.h>
#include <string>

auto AccessFilter::myFilter(const drogon::HttpRequestPtr& request)
    -> drogon::Task<std::optional<drogon::HttpResponsePtr>> {
  auto user_id = request->attributes()->get<int32_t>("sub");
  const auto& path_params = request->getRoutingParameters();
  if (path_params.empty()) {
    LOG_ERROR << "AccessFilter: No path parameters found in request.";
    co_return ResponseBuilder::createError("Bad request", drogon::HttpStatusCode::k400BadRequest);
  }
  int32_t note_id = 0;
  try {
    note_id = std::stoi(path_params[0]);
  } catch (const std::exception& error) {
    LOG_ERROR << "AccessFilter: INT ERROR (invalid id format): " << error.what();
    co_return ResponseBuilder::createError("Invalid note ID format",
                                           drogon::HttpStatusCode::k400BadRequest);
  }

  auto service = drogon::app().getPlugin<NoteServicePlugin>()->getService();
  auto [role, status] = co_await service->getUserNoteRole(user_id, note_id);
  switch (status) {
  case drogon::HttpStatusCode::k200OK:
    request->attributes()->insert("role", std::move(*role));
    co_return std::nullopt;
  case drogon::HttpStatusCode::k403Forbidden:
    co_return ResponseBuilder::createError("Access denied",
                                           drogon::HttpStatusCode::k403Forbidden);
  default:
    co_return ResponseBuilder::createError("Database error",
                                           drogon::HttpStatusCode::k500InternalServerError);
  }
}
