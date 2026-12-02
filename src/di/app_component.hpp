#pragma once

#include "config/config.hpp"

namespace glyphbird::di {

class AppComponent final {
public:
    explicit AppComponent(const config::ConfigValues& profile);

    AppComponent(const AppComponent&) = delete;
    AppComponent& operator=(const AppComponent&) = delete;

    [[nodiscard]] config::Config& GetConfig() & noexcept;

private:
    config::Config config_;
};

}  // namespace glyphbird::di
