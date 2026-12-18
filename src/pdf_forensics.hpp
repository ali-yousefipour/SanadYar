#pragma once

#include "core.hpp"

#include <span>
#include <vector>

class QPDFObjectHandle;

namespace sy {

// Add bounded structural PDF revision-chain and signature ByteRange findings.
// This does not verify CMS signatures, certificates, or signer trust.
void inspectPdfForensics(QPDFObjectHandle trailer,
                         QPDFObjectHandle root,
                         std::span<const std::uint8_t> originalBytes,
                         std::vector<EngineResult>& results);

} // namespace sy
