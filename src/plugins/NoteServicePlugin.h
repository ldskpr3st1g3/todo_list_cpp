#pragma once
#include "repositories/NoteRepository.h"
#include "repositories/UserRepository.h"
#include "services/NoteService.h"
#include <drogon/drogon.h>
#include <drogon/plugins/Plugin.h>
#include <json/value.h>

class NoteServicePlugin : public drogon::Plugin<NoteServicePlugin> {
  std::shared_ptr<NoteService> note_service_;

public:
  void initAndStart(const Json::Value& config) override {
    auto db = drogon::app().getDbClient();
    if (!db) {
      LOG_FATAL << "Database client is not initialized";
      exit(1);
    }

    note_service_ = std::make_shared<NoteService>(
        std::make_shared<NoteRepository>(db),
        std::make_shared<UserRepository>(db));
    LOG_INFO << "NoteServicePlugin initialized";
  }

  void shutdown() override { LOG_INFO << "NoteServicePlugin shutdown"; }

  std::shared_ptr<NoteService> getService() const { return note_service_; }
};
