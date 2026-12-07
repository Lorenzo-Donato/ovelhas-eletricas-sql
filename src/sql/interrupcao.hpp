#pragma once

#include <atomic>

namespace pg {
// O terminal sinaliza daqui; só o laço que possui a conexão chama a libpq.
inline std::atomic<bool> interrupcaoSolicitada{false};
static_assert(decltype(interrupcaoSolicitada)::is_always_lock_free);

inline void pedirInterrupcao() noexcept {
    interrupcaoSolicitada.store(true, std::memory_order_relaxed);
}

inline bool consumirInterrupcao() noexcept {
    return interrupcaoSolicitada.exchange(false, std::memory_order_relaxed);
}
}
