// No online service implementation is linked in an offline build. Keep these
// inert UI compatibility entry points so local settings/logging still work.
#include <os/log_collection.h>

namespace os::log_collection {
bool Supported() { return false; }
void Initialize() {}
int Consent() { return 0; }
bool Enabled() { return false; }
bool SetConsent(bool) { return false; }
const wchar_t* Label(uint32_t) { return L"Log collection unavailable (offline build)"; }
const wchar_t* Message(uint32_t) { return L"This build has no log uploader."; }
void PromptFirstRun(uint32_t) {}
void StartUpload(const std::filesystem::path&) {}
}
