#include "controller/nvme/Maxio.h"

#include "common/Text.h"

namespace {
    const char* const kSignature = ",MAP1";
}

bool CMaxio::Probe(CNvmeDevice* pDevice) const {
    CBuffer buffer(4096);
    return pDevice->Read(Command(0xC2, 0), buffer) && buffer.Find(kSignature) >= 0;
}

CResult CMaxio::Request(CNvmeDevice* pDevice, uint8_t subcommand, uint8_t channel, uint8_t ce) {
    const CBuffer request = CBuffer::Request({0xFF, 0xE5, subcommand, channel, ce}, 512);
    return pDevice->Write(Command(0xC1, 0x80, 0x001234FF, 0x01), request);
}

CResult CMaxio::ReadFlashId(CNvmeDevice* pDevice, const SReadOptions&, SFlashResult& result) const {
    if (CResult r = Request(pDevice, 0x86, 0, 0); !r) {
        return r;
    }

    CBuffer info(4096);
    if (CResult r = pDevice->Read(Command(0xC2, 0x400, 0x123486, 0x08), info); !r) {
        return r;
    }

    const ptrdiff_t name = info.Find(kSignature);
    if (name >= 0) {
        result.controller = info.Token(static_cast<size_t>(name) + 1, 7);
    }

    size_t number = 0;
    int failures = 0;
    for (uint8_t channel = 0; channel < 8; ++channel) {
        for (uint8_t ce = 0; ce < 8; ++ce) {
            CBuffer buffer(512);
            CResult r = Request(pDevice, 0x36, channel, ce);
            if (r) {
                r = pDevice->Read(Command(0xC2, 0x80, 0x123436, 0x01), buffer);
            }
            if (!r) {
                ++failures;
                if (failures >= 3 && result.banks.empty()) { // do not sit through 64 timeouts
                    return r;
                }
                continue;
            }
            AddBank(result, number, buffer.Data(), 8, CText::Format("CH%u CE%u", static_cast<unsigned>(channel), static_cast<unsigned>(ce)));
            ++number;
        }
    }

    if (result.banks.empty()) {
        return NoBanks();
    }

    result.method = "NVMe C1h/C2h 36h";
    return CResult::Ok();
}
