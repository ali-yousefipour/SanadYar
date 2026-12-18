#include "presentation.hpp"
#include <stdexcept>

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

int main() {
    using namespace sy;
    const Region noise{32, 64, 32, 32, "noise", 5.2};
    const auto noiseText = describeFinding(noise);
    CHECK(noiseText.title.find("نویز") != std::string::npos);
    CHECK(noiseText.explanation.find("تفاوت") != std::string::npos);
    CHECK(noiseText.caution.find("به‌تنهایی") != std::string::npos);

    const Region copy{64, 96, 32, 32, "exact-copy", 1.0};
    const auto copyText = describeFinding(copy);
    CHECK(copyText.title.find("تکراری") != std::string::npos);
    CHECK(copyText.caution.find("مهرها") != std::string::npos);

    const Region sift{128, 160, 64, 48, "copy-move-sift-v1-pair-b", 0.75};
    CHECK(describeFinding(sift).explanation.find("مبدأ را مشخص نمی‌کند") != std::string::npos);
    CHECK(engineDisplayName("jpeg-dct-histogram-periodicity").find("آزمایشی") != std::string::npos);
    CHECK(engineSummary("jpeg-exif-metadata").find("احراز نشده") != std::string::npos);
    CHECK(engineDisplayName("pdf-revision-chain").find("بازنگری PDF") != std::string::npos);
    CHECK(engineSummary("pdf-revision-chain").find("بازسازی نمی‌شوند") != std::string::npos);
    CHECK(engineDisplayName("pdf-signature-byte-range").find("بایت امضای PDF") != std::string::npos);
    CHECK(engineSummary("pdf-signature-byte-range").find("اعتبارسنجی نمی‌شود") != std::string::npos);
    CHECK(engineStatusLabel(EngineStatus::insufficient_input).find("کافی") != std::string::npos);
    CHECK(localizeNote("Editor-related string in JPEG APP1 metadata (not proof of forgery).")
              .find("به‌تنهایی نشانهٔ جعل نیست") != std::string::npos);
    CHECK(localizeNote("OCR not requested.").find("درخواست نشده") != std::string::npos);
    CHECK(localizeNote("Copy-move SIFT v1 unavailable: test reason").find("در دسترس نبود") != std::string::npos);
    return 0;
}
