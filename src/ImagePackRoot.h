#pragma once

#include <filesystem>

namespace silica::imagepack {
// One generated resource pack per Silica installation, not per consumer.
void SetPackRoot(std::filesystem::path const& root);
}
