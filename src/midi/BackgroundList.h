// Runs a question that may take long (such as asking Windows for its MIDI
// devices) on its own thread and brings the answer back to the thread that
// asked. One question at a time. Safe to destroy while one is running.
#pragma once

#include <QObject>
#include <QStringList>

#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

namespace lyra::midi {

class BackgroundList {
public:
    using Query  = std::function<QStringList()>;
    using Answer = std::function<void(const QStringList &, qint64 ms)>;

    BackgroundList(Query q, Answer a)
        : query_(std::move(q)), answer_(std::move(a)),
          link_(std::make_shared<Link>()) {
        link_->home = std::make_unique<QObject>();
    }
    ~BackgroundList() { stop(); }

    void ask() {
        if (busy_ || !link_->home) return;
        busy_ = true;
        std::thread([this, q = query_, link = link_]() {
            const auto t0 = std::chrono::steady_clock::now();
            const QStringList list = q();
            const qint64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - t0).count();
            std::lock_guard<std::mutex> lk(link->m);
            if (!link->home) return;      // we were closed meanwhile
            QMetaObject::invokeMethod(link->home.get(), [this, list, ms]() {
                busy_ = false;
                answer_(list, ms);
            }, Qt::QueuedConnection);
        }).detach();
    }
    bool busy() const { return busy_; }
    // No answer arrives after this.
    void stop() {
        std::lock_guard<std::mutex> lk(link_->m);
        link_->home.reset();
    }

private:
    struct Link { std::mutex m; std::unique_ptr<QObject> home; };
    Query  query_;
    Answer answer_;
    std::shared_ptr<Link> link_;
    bool   busy_ = false;
};

} // namespace lyra::midi
