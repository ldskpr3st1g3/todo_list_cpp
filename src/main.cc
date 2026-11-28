#include <drogon/drogon.h>
#include <sodium.h>
#include <filesystem>
#include <string>
#include <string_view>

int main(int argc, char* argv[]) {
  if (sodium_init() < 0) {
    LOG_ERROR << "FATAL: failed to initialize Libsodium";
    return 1;
  }
  LOG_INFO << "Libsodium initialized successfully.";

  std::string configPath = "../config/config.json";
  for (int i = 1; i + 1 < argc; ++i) {
    if (std::string_view(argv[i]) == "-c") {
      configPath = argv[i + 1];
      break;
    }
  }
  if (!std::filesystem::exists(configPath) && std::filesystem::exists("config/config.json")) {
    configPath = "config/config.json";
  }

  drogon::app().loadConfigFile(configPath);

  drogon::app().run();
  LOG_INFO << "server is running!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!";
  return 0;
}
