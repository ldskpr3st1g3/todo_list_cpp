#include "repositories/UserRepository.h"
#include "models/Users.h"
#include <drogon/orm/CoroMapper.h>

using drogon_model::notes_db::Users;

auto UserRepository::getUserByLogin(const std::string& login)
    -> drogon::Task<std::optional<Users>> {
  try {

    drogon::orm::CoroMapper<Users> user_mapper(this->db_);
    auto needed_user = co_await user_mapper.findBy(drogon::orm::Criteria(
        Users::Cols::_login, drogon::orm::CompareOperator::EQ, login));
    if (needed_user.empty())
      co_return std::nullopt;
    co_return needed_user.front();
  } catch (...) {
    throw;
  }
}

auto UserRepository::getUserByEmail(const std::string& email)
    -> drogon::Task<std::optional<Users>> {
  try {
    drogon::orm::CoroMapper<Users> user_mapper(this->db_);
    auto needed_user = co_await user_mapper.findBy(drogon::orm::Criteria(
        Users::Cols::_email, drogon::orm::CompareOperator::EQ, email));
    if (needed_user.empty())
      co_return std::nullopt;
    co_return needed_user.front();
  } catch (...) {
    throw;
  }
}
