#pragma once

#include <string>
#include <utility>

class CResult {
public:
    static CResult Ok() {
        return CResult(true, {});
    }

    static CResult Fail(std::string error) {
        return CResult(false, std::move(error));
    }

    bool IsOk() const {
        return m_ok;
    }

    explicit operator bool() const {
        return m_ok;
    }

    const std::string& Error() const {
        return m_error;
    }

private:
    CResult(bool ok, std::string error) : m_ok(ok), m_error(std::move(error)) {
    }

    bool m_ok;
    std::string m_error;
};
