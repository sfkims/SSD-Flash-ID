#pragma once

#include "common/Buffer.h"

#include <string>
#include <vector>

struct SDump {
    std::string name;
    CBuffer data;
};

class CTracer {
public:
    void Log(std::string line) {
        m_log.push_back(std::move(line));
    }

    void AddDump(std::string name, const CBuffer& data) {
        if (!data.IsBlank()) {
            m_dumps.push_back({std::move(name), data});
        }
    }

    const std::vector<std::string>& Lines() const {
        return m_log;
    }

    const std::vector<SDump>& Dumps() const {
        return m_dumps;
    }

private:
    std::vector<std::string> m_log;
    std::vector<SDump> m_dumps;
};
