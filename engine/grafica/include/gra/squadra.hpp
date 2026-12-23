#pragma once
// Un gruppo di fili sempre pronti: `insieme(n, f)` divide n pezzi fra loro e il chiamante, e torna quando sono finiti.
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace gra {
class Squadra {
 public:
  explicit Squadra(int fili) { for (int k = 0; k < fili; ++k) v_.emplace_back([this] { attende(); }); }
  ~Squadra() { { const std::lock_guard g(m_); chiudi_ = true; } via_.notify_all(); for (auto& t : v_) t.join(); }
  Squadra(const Squadra&) = delete;
  Squadra& operator=(const Squadra&) = delete;
  void insieme(size_t n, const std::function<void(size_t)>& f) {
    if (!n) return;
    if (n == 1 || v_.empty()) { for (size_t k = 0; k < n; ++k) f(k); return; }
    const std::lock_guard uno(turno_);
    { const std::lock_guard g(m_); f_ = &f; n_ = n; prossimo_ = 0; aperto_ = true; ++giro_; } via_.notify_all();
    for (size_t k; (k = prossimo_.fetch_add(1)) < n;) f(k);
    std::unique_lock g(m_); aperto_ = false; fine_.wait(g, [this] { return dentro_ == 0; }); f_ = nullptr;      // chi non si è ancora svegliato non si aspetta
  }
 private:
  void attende() {
    unsigned visto = 0;
    for (std::unique_lock g(m_);;) {
      via_.wait(g, [&] { return chiudi_ || giro_ != visto; }); if (chiudi_) return;
      visto = giro_; if (!aperto_) continue;
      ++dentro_; const auto* f = f_; const size_t n = n_; g.unlock();
      for (size_t k; (k = prossimo_.fetch_add(1)) < n;) (*f)(k);
      g.lock(); if (--dentro_ == 0) fine_.notify_one();
    }
  }
  std::vector<std::thread> v_; std::mutex m_, turno_; std::condition_variable via_, fine_;
  const std::function<void(size_t)>* f_ = nullptr; size_t n_ = 0; std::atomic<size_t> prossimo_{0}; int dentro_ = 0; unsigned giro_ = 0; bool chiudi_ = false, aperto_ = false;
};
}  // namespace gra
