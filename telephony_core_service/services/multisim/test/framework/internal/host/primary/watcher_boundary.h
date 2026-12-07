#pragma once
#include <functional>
#include <string>
#include <vector>
namespace Sim028Host {
/** @brief One captured parameter watcher callback retained by the Host fake. */
struct WatchedCallback { std::string simKey_; std::function<void()> simInvoke_; };
void EnableWatchBoundary(bool enabled);
std::vector<WatchedCallback> WatchCallbacks();
unsigned ActiveWatchers();
void FailWatcherRegistration(int slot);
void FailWatcherRemoval(bool fail);
/** @brief Enables watcher interception for exactly one fixture lifetime. */
struct WatchBoundaryScope {
    WatchBoundaryScope() {EnableWatchBoundary(true);}
    ~WatchBoundaryScope() {EnableWatchBoundary(false);}
};
}
