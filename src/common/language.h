#pragma once

#include <atomic>

namespace i18n {
// The launcher can change languages while a download is running. The mod also
// displays messages from the network thread. Both languages use static strings.
inline std::atomic<bool> english{false};

template <typename Char>
inline const Char* tr(const Char* ru, const Char* en) {
  return english.load(std::memory_order_relaxed) ? en : ru;
}
}  // namespace i18n
