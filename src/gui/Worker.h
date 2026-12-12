#pragma once

#include <atomic>
#include <functional>
#include <thread>

class CWorker { // one background job at a time
public:
    using Completion = std::function<void()>;
    using Job = std::function<Completion()>;

    ~CWorker() {
        Join();
    }

    bool IsBusy() const {
        return m_busy;
    }

    void Start(Job job, std::function<void()> notify) {
        if (m_busy) {
            return;
        }

        m_busy = true;
        m_done = false;
        m_thread = std::thread([this, job = std::move(job), notify = std::move(notify)] {
            m_completion = job();
            m_done = true;
            notify();
        });
    }

    void Poll() { // call from the UI thread, the completion runs there
        if (!m_busy || !m_done) {
            return;
        }

        Join();
        m_busy = false;
        const Completion completion = std::move(m_completion);
        completion();
    }

private:
    void Join() {
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }

    std::thread m_thread;
    std::atomic<bool> m_done{false};
    bool m_busy = false;
    Completion m_completion;
};
