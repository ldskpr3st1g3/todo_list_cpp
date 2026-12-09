#include "filters/JsonParserFilter.h"
#include "utils/JsonBuilder.h"
#include "utils/JsonKeys.h"
#include "utils/ResponseBuilder.h"
#include <drogon/HttpTypes.h>

auto JsonParserFilter::myFilter(const drogon::HttpRequestPtr& request)
    -> drogon::Task<std::optional<drogon::HttpResponsePtr>> {
  auto json_ptr = request->getJsonObject();
  if (!json_ptr)
    co_return ResponseBuilder::createError("Invalid json",
                                           drogon::HttpStatusCode::k400BadRequest);
  std::vector<std::string> errors;
  for (auto it = json_ptr->begin(); it != json_ptr->end(); ++it) {
    if (!isValidKey(it.key().asString()))
      errors.push_back(std::format("key '{}' is not allowed or has wrong type", it.key().asString()));
  }
  if (errors.empty())
    co_return std::nullopt;
  co_return ResponseBuilder::createError("Invalid json", drogon::HttpStatusCode::k400BadRequest,
                                         JsonBuilder::createErrorJsonByVector(std::move(errors)));
}
