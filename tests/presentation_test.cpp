#include "presentation.hpp"
#include <stdexcept>

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

int main() {
    using namespace sy;
    const Region noise{32, 64, 64, 32, "noise-context-cluster", 5.2};
    const auto noiseText = describeFinding(noise);
    CHECK(noiseText.title.find("نشانهٔ کمکی") != std::string::npos);
    CHECK(noiseText.explanation.find("گروه‌بندی") != std::string::npos);
    CHECK(noiseText.caution.find("به‌تنهایی") != std::string::npos);
    CHECK(engineDisplayName(noise.engine).find("نشانهٔ کمکی") != std::string::npos);
    CHECK(localizeNote("Noise tile deviations grouped into 2 contextual regions from 7 tiles; noise alone is not a localized manipulation finding.")
              .find("7 بلوک در 2 ناحیه") != std::string::npos);

    const Region copy{64, 96, 32, 32, "exact-copy", 1.0};
    const auto copyText = describeFinding(copy);
    CHECK(copyText.title.find("تکراری") != std::string::npos);
    CHECK(copyText.caution.find("مهرها") != std::string::npos);

    const Region sift{128, 160, 64, 48, "copy-move-sift-v1-pair-b", 0.75};
    CHECK(describeFinding(sift).explanation.find("مبدأ را مشخص نمی‌کند") != std::string::npos);
    const Region barcode{120, 80, 90, 90, "zxing-barcode", 0.0};
    CHECK(describeFinding(barcode).title.find("بارکد") != std::string::npos);
    CHECK(describeFinding(barcode).caution.find("تطبیق") != std::string::npos);
    const Region colorOnly{97, 97, 32, 32, "chroma", 9.0};
    CHECK(describeFinding(colorOnly).caution.find("به‌تنهایی یافتهٔ دستکاری محسوب نمی‌شود") != std::string::npos);
    CHECK(engineDisplayName("zxing-barcode-reader").find("ZXing") != std::string::npos);
    CHECK(engineSummary("zxing-barcode-reader").find("استعلام") != std::string::npos);
    CHECK(engineDisplayName("jpeg-dct-histogram-periodicity").find("آزمایشی") != std::string::npos);
    CHECK(engineSummary("jpeg-exif-metadata").find("احراز نشده") != std::string::npos);
    CHECK(engineStatusLabel(EngineStatus::insufficient_input).find("کافی") != std::string::npos);
    CHECK(localizeNote("Editor-related string in JPEG APP1 metadata (not proof of forgery).")
              .find("به‌تنهایی نشانهٔ جعل نیست") != std::string::npos);
    CHECK(localizeNote("OCR not requested.").find("درخواست نشده") != std::string::npos);
    CHECK(localizeNote("Color-only variation is not listed as a localized manipulation indicator; stamps, ink and colored printing can be normal.")
              .find("مهر، جوهر و چاپ رنگی") != std::string::npos);
    CHECK(localizeNote("ZXing QR/barcode payload (unverified): code").find("اعتبارسنجی‌نشده") != std::string::npos);
    CHECK(localizeNote("ZXing QR/barcode symbol decoded [QR_CODE]; payload text is available only by explicit report opt-in.")
              .find("انتخاب صریح") != std::string::npos);
    CHECK(localizeNote("Copy-move SIFT v1 unavailable: test reason").find("در دسترس نبود") != std::string::npos);
    const auto emptyAssessment = assessScreening({Page{120, 90, true, {}, {}}});
    CHECK(emptyAssessment.methodFamilyCount == 0 && emptyAssessment.localizedFindingCount == 0);
    CHECK(emptyAssessment.explanation.find("اصالت سند را ثابت نمی‌کند") != std::string::npos);
    const auto oneFamilyAssessment = assessScreening({Page{120, 90, true,
        {{1, 1, 32, 32, "exact-copy", 1}, {33, 1, 32, 32, "exact-copy", 1},
         {2, 2, 20, 20, "zxing-barcode", 0}, {3, 3, 20, 20, "noise-context-cluster", 5}}, {}}});
    CHECK(oneFamilyAssessment.localizedFindingCount == 2 && oneFamilyAssessment.methodFamilyCount == 1);
    const auto multipleFamiliesAssessment = assessScreening({Page{120, 90, true,
        {{1, 1, 32, 32, "exact-copy", 1}, {33, 1, 32, 32, "copy-move-sift-v1-pair-a", 0.8},
         {2, 2, 20, 20, "jpeg-ela", 0.7}}, {}}});
    CHECK(multipleFamiliesAssessment.methodFamilyCount == 3);
    CHECK(multipleFamiliesAssessment.label.find("بازبینی تخصصی") != std::string::npos);
    return 0;
}
