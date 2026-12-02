#include "app_component.hpp"

#include "config/config.hpp"

namespace glyphbird::di {

AppComponent::AppComponent(const config::ConfigValues& profile) : config_(profile) {}

config::Config& AppComponent::GetConfig() & noexcept { return config_; }

}  // namespace glyphbird::di
