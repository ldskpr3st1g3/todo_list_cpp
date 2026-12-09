#include "filters/AuthFilter.h"
#include "utils/ResponseBuilder.h"
#include <drogon/drogon.h>
#include <jwt-cpp/jwt.h>

auto AuthFilter::myFilter(const drogon::HttpRequestPtr& request)
    -> drogon::Task<std::optional<drogon::HttpResponsePtr>> {
  auto param = request->getHeader("Authorization");
  if (param.empty() || param.find("Bearer ") != 0)
    co_return ResponseBuilder::createError("Missing or invalid Authorization header",
                                           drogon::HttpStatusCode::k401Unauthorized);
  auto token = param.substr(7);
  try {

    auto decoded = jwt::decode(token);

    auto verifier = jwt::verify()
                        .allow_algorithm(jwt::algorithm::hs256{
                            drogon::app().getCustomConfig()["jwt"]["secret_key"].asString()})
                        .with_issuer("DEFECT");

    verifier.verify(decoded);
    int32_t user_id = std::stoi(decoded.get_payload_claim("sub").as_string());
    request->attributes()->insert("sub", user_id);
    co_return std::nullopt;
  } catch (jwt::error::token_verification_exception& error) {
    LOG_ERROR << "JWT ERROR: " << error.what();
    co_return ResponseBuilder::createError("Expired or invalid jwt",
                                           drogon::HttpStatusCode::k401Unauthorized);

  } catch (const std::exception& error) {
    LOG_ERROR << "JWT ERROR: " << error.what();
    co_return ResponseBuilder::createError("Malformed jwt", drogon::HttpStatusCode::k403Forbidden);
  }
}