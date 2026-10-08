#pragma once
namespace SKSE::log {
template<class... Args> void info(const char*, Args...) {}
template<class... Args> void warn(const char*, Args...) {}
}
