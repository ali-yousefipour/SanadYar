#pragma once

#include "core.hpp"

#include <span>
#include <vector>

class QPDFObjectHandle;
class QPDF;

namespace sy {

// Add bounded structural PDF revision-chain and signature ByteRange findings.
// This does not verify CMS signatures, certificates, or signer trust.
void inspectPdfForensics(QPDFObjectHandle trailer,
                         QPDFObjectHandle root,
                         QPDF* parserContext,
                         std::span<const std::uint8_t> originalBytes,
                         std::vector<EngineResult>& results);

} // namespace sy
