#include "presentation.hpp"
#include <set>

namespace sy {

namespace {
bool startsWith(std::string_view value, std::string_view prefix) {
    return value.size() >= prefix.size() && value.substr(0, prefix.size()) == prefix;
}
} // namespace

FindingDescription describeFinding(const Region& region) {
    if (region.engine == "noise-context-cluster" || region.engine == "noise") {
        return {"ناهمخوانی بافت نویز (نشانهٔ کمکی)",
                "چند بلوک مجاور با الگوی نویز متفاوت در یک محدوده گروه‌بندی شده‌اند؛ مقدار خام، بیشترین انحراف میان بلوک‌های آن محدوده است.",
                "این اختلاف ممکن است از بافت کاغذ، نور، اسکن یا فشرده‌سازی ناشی شود. نویز به‌تنهایی یافتهٔ موضعیِ دستکاری نیست و باید همراه شواهد مستقل بررسی شود."};
    }
    if (region.engine == "chroma") {
        return {"تفاوت رنگ (نشانهٔ دستکاری نیست)",
                "این ناحیه فقط از نظر رنگ با بخش‌های قابل‌مقایسه تفاوت دارد.",
                "در موتور فعلی اختلاف رنگ به‌تنهایی یافتهٔ دستکاری محسوب نمی‌شود؛ مهر، جوهر، چاپ رنگی، نور و اسکنر می‌توانند این تفاوت را به‌طور طبیعی ایجاد کنند."};
    }
    if (region.engine == "jpeg-ela") {
        return {"ناهمخوانی در بازفشرده‌سازی JPEG",
                "پس از بازفشرده‌سازی کنترل‌شده، تغییر پیکسل‌های این ناحیه با نواحی هم‌ردهٔ تصویر فرق دارد.",
                "ELA به کیفیت و تاریخچهٔ ذخیره‌سازی وابسته است؛ اختلاف آن نه محل ویرایش را ثابت می‌کند و نه اصالت بخش‌های دیگر را."};
    }
    if (region.engine == "exact-copy") {
        return {"بلوک پیکسلی تکراری",
                "یک بلوک ۳۲×۳۲ پیکسلی روی شبکهٔ ثابت، با بلوک دیگری از همین تصویر دقیقاً یکسان است.",
                "جدول‌ها، متن چاپی، مهرها و نقش‌های تکراری ممکن است طبیعی باشند. این روش جابه‌جایی، چرخش یا تغییر مقیاس را پیدا نمی‌کند."};
    }
    if (region.engine == "zxing-barcode") {
        return {"کد QR یا بارکد رمزگشایی‌شده",
                "این ناحیه به‌عنوان یک نماد قابل‌خواندن شناسایی شد و محتوای رمزگذاری‌شده از تصویر استخراج شد.",
                "رمزگشایی، امضای دیجیتال یا اعتبار شناسه را بررسی نمی‌کند و با مرجع صادرکننده تطبیق نمی‌دهد؛ کد معتبر هم می‌تواند روی سند جعلی کپی شود. این نشانگر امتیاز دستکاری ندارد. payload ممکن است خصوصی باشد و در گزارش محلی ثبت می‌شود."};
    }
    if (startsWith(region.engine, "copy-move-sift-v1-pair-")) {
        return {"جفت ناحیهٔ مشابه (SIFT)",
                "ویژگی‌های تصویری دو ناحیه با تبدیل هندسی محدود، جفت مشابهی ساخته‌اند؛ ترتیب A و B مبدأ را مشخص نمی‌کند.",
                "بافت یا اجزای تکرارشونده ممکن است جفت مشابه ایجاد کنند. این نشانگر به‌تنهایی کپی‌شدن یا جعل را اثبات نمی‌کند."};
    }
    if (region.engine == "onnx-patch-model") {
        return {"خروجی مدل محلی آزمایشی",
                "مدل محلی برای این ناحیه یک مقدار خام برگردانده است.",
                "مدل آموزشی معتبر همراه برنامه نیست و این مقدار کالیبره نشده است؛ آن را احتمال یا حکم تلقی نکنید."};
    }
    return {"نشانگر فنی تصویر",
            "یک روش فنی در این ناحیه تفاوتی دیده است. جزئیات فنی در گزارش ثبت می‌شود.",
            "این نشانگر به‌تنهایی اثبات دستکاری یا جعل نیست و باید با شواهد مستقل بررسی شود."};
}

ScreeningAssessment assessScreening(const std::vector<Page>& pages) {
    std::set<std::string> methodFamilies;
    std::size_t findingCount = 0;
    for (const auto& page : pages) {
        for (const auto& region : page.regions) {
            std::string family;
            if (region.engine == "jpeg-ela") family = "jpeg-ela";
            else if (region.engine == "exact-copy") family = "exact-copy";
            else if (startsWith(region.engine, "copy-move-sift-v1-pair-")) family = "copy-move-sift";
            else if (region.engine == "onnx-patch-model" || region.engine == "external-model") family = "external-model";
            else continue; // QR, color and contextual noise regions are not forgery cues.
            methodFamilies.insert(std::move(family));
            ++findingCount;
        }
    }
    ScreeningAssessment result;
    result.localizedFindingCount = findingCount;
    result.methodFamilyCount = methodFamilies.size();
    if (methodFamilies.empty()) {
        result.label = "سرنخ موضعیِ دستکاری ثبت نشد";
        result.explanation = "نبود سرنخ در این بررسی، اصالت سند را ثابت نمی‌کند.";
    } else if (methodFamilies.size() == 1) {
        result.label = "یک خانوادهٔ سرنخ؛ بازبینی موردی";
        result.explanation = "یک روشِ ناحیه‌ای دست‌کم یک علامت ثبت کرده است؛ عوامل عادی نیز می‌توانند آن را ایجاد کنند.";
    } else {
        result.label = "چند خانوادهٔ سرنخ؛ بازبینی تخصصی";
        result.explanation = "چند روشِ ناحیه‌ای علامت ثبت کرده‌اند؛ هم‌پوشانی و علت‌های عادی باید بررسی شوند.";
    }
    return result;
}

std::string engineDisplayName(std::string_view id) {
    if (id == "jpeg-quantization-tables") return "جدول‌های کوانتیزه‌سازی JPEG";
    if (id == "jpeg-exif-metadata") return "فرادادهٔ EXIF در JPEG";
    if (id == "jpeg-dct-histogram-periodicity") return "آمار تناوب ضرایب DCT در JPEG (آزمایشی)";
    if (id == "noise-context-cluster" || id == "noise") return "ناهمخوانی بافت نویز (نشانهٔ کمکی)";
    if (id == "chroma") return "تفاوت رنگ (نشانهٔ دستکاری نیست)";
    if (id == "jpeg-ela") return "ناهمخوانی بازفشرده‌سازی JPEG";
    if (id == "exact-copy") return "بلوک پیکسلی تکراری";
    if (id == "zxing-barcode-reader") return "خوانش QR و بارکد (ZXing-C++)";
    if (id == "zxing-barcode") return "کد QR یا بارکد رمزگشایی‌شده";
    if (startsWith(id, "copy-move-sift-v1-pair-")) return "جفت ناحیهٔ مشابه (SIFT)";
    return std::string(id);
}

std::string engineSummary(std::string_view id) {
    if (id == "jpeg-quantization-tables")
        return "جدول‌های فشرده‌سازیِ موجود در بایت‌های JPEG اصلی را ثبت می‌کند. این روش به‌تنهایی فشرده‌سازیِ چندباره یا اصالت تصویر را تشخیص نمی‌دهد.";
    if (id == "jpeg-exif-metadata")
        return "چند فیلد منتخب EXIF و محل بایتی آن‌ها را استخراج می‌کند. فراداده احراز نشده است و می‌تواند حذف، تغییر یا از فایل دیگری کپی شده باشد.";
    if (id == "jpeg-dct-histogram-periodicity")
        return "یک آمارهٔ خام و بی‌واحد از تناوب ضرایب JPEG را ثبت می‌کند. این آماره classifier، آستانهٔ تصمیم یا احتمال جعل نیست.";
    if (id == "zxing-barcode-reader")
        return "خوانش آفلاین QR و قالب‌های پشتیبانی‌شدهٔ بارکد را انجام می‌دهد و محل نماد و اندازهٔ payload را ثبت می‌کند. پیش‌نمایش متن و هش payload به‌طور پیش‌فرض از گزارش حذف می‌شوند و فقط با انتخاب صریح کاربر درج خواهند شد؛ هیچ استعلام یا سنجش اصالتی انجام نمی‌شود.";
    return "روش فنی، نتیجهٔ خام و محدودیت‌های آن را برای بازبینی ثبت می‌کند.";
}

std::string engineStatusLabel(EngineStatus status) {
    switch (status) {
    case EngineStatus::analyzed: return "بررسی انجام شد";
    case EngineStatus::not_applicable: return "برای این ورودی کاربرد ندارد";
    case EngineStatus::insufficient_input: return "دادهٔ کافی در دسترس نبود";
    case EngineStatus::unavailable: return "موتور در دسترس نبود";
    }
    return "وضعیت نامشخص";
}

std::string localizeNote(std::string_view note) {
    constexpr std::string_view noiseGrouped = "Noise tile deviations grouped into ";
    if (startsWith(note, noiseGrouped)) {
        const auto separator = note.find(" contextual regions from ", noiseGrouped.size());
        const auto ending = note.find(" tiles;", separator == std::string_view::npos ? 0 : separator + 1);
        if (separator != std::string_view::npos && ending != std::string_view::npos) {
            const auto regions = note.substr(noiseGrouped.size(), separator - noiseGrouped.size());
            const auto tiles = note.substr(separator + std::string_view(" contextual regions from ").size(),
                                           ending - (separator + std::string_view(" contextual regions from ").size()));
            return "انحراف نویزِ " + std::string(tiles) + " بلوک در " + std::string(regions) +
                   " ناحیهٔ پیوسته گروه‌بندی شد؛ نویز به‌تنهایی یافتهٔ موضعیِ دستکاری نیست.";
        }
    }
    if (note == "Color-only variation is not listed as a localized manipulation indicator; stamps, ink and colored printing can be normal.")
        return "اختلاف رنگ به‌تنهایی به‌عنوان ناحیهٔ دستکاری علامت‌گذاری نمی‌شود؛ مهر، جوهر و چاپ رنگی می‌توانند طبیعی باشند.";
    constexpr std::string_view barcodePayload = "ZXing QR/barcode payload (unverified): ";
    if (startsWith(note, barcodePayload))
        return "محتوای رمزگشایی‌شدهٔ QR/بارکد (اعتبارسنجی‌نشده): " + std::string(note.substr(barcodePayload.size()));
    constexpr std::string_view barcodePayloadWithFormat = "ZXing QR/barcode payload (unverified) [";
    if (startsWith(note, barcodePayloadWithFormat)) {
        const auto separator = note.find("]: ", barcodePayloadWithFormat.size());
        if (separator != std::string_view::npos)
            return "محتوای رمزگشایی‌شدهٔ QR/بارکد (اعتبارسنجی‌نشده؛ قالب " +
                   std::string(note.substr(barcodePayloadWithFormat.size(), separator - barcodePayloadWithFormat.size())) +
                   "): " + std::string(note.substr(separator + 3));
    }
    constexpr std::string_view barcodeDecoded = "ZXing QR/barcode symbol decoded [";
    if (startsWith(note, barcodeDecoded)) {
        const auto separator = note.find("];", barcodeDecoded.size());
        if (separator != std::string_view::npos)
            return "کد QR/بارکد رمزگشایی شد؛ قالب: " + std::string(note.substr(barcodeDecoded.size(), separator - barcodeDecoded.size())) +
                   ". متن کد فقط با انتخاب صریح در گزارش درج می‌شود.";
    }
    if (note == "ZXing barcode scan skipped because the document symbol cap was reached.")
        return "به‌دلیل رسیدن به سقف تعداد کدها، این صفحه اسکن نشد.";
    if (note == "ZXing barcode decoding could not complete on this page.")
        return "خواندن QR/بارکد در این صفحه کامل نشد.";
    if (note == "Indicators are not a verdict. Repeated forms, stamps, compression, scanner and paper variations may cause alerts.")
        return "نشانگرها حکم قطعی نیستند. فرم‌های تکراری، مهر، فشرده‌سازی و تفاوت اسکنر یا کاغذ ممکن است هشدار ایجاد کنند.";
    if (note == "No alert does not establish authenticity. Rescanning and low resolution can erase evidence.")
        return "نبود هشدار، اصالت سند را ثابت نمی‌کند. اسکن مجدد یا وضوح پایین ممکن است آثار را از بین ببرد.";
    if (note == "Resolution insufficient for tile comparisons.")
        return "وضوح تصویر برای مقایسهٔ ناحیه‌ای کافی نیست.";
    if (note == "Insufficient comparable image areas.")
        return "تعداد نواحی قابل‌مقایسه برای این تحلیل کافی نبود.";
    if (note == "JPEG ELA not applicable to this input.")
        return "تحلیل ELA فقط برای ورودی JPEG به‌کار می‌رود و برای این فایل اجرا نشد.";
    if (note == "Display capped at 300 indicators.")
        return "برای کنترل حجم نمایش، تعداد نشانگرهای فهرست‌شده به ۳۰۰ مورد محدود شد.";
    if (startsWith(note, "Copy-move SIFT v1 candidate "))
        return "موتور SIFT دو ناحیهٔ جفت را با تطبیق ویژگی‌ها و RANSAC پیدا کرده است. جزئیات فنیِ تطبیق در بخش شواهد خام گزارش آمده است؛ ترتیب دو ناحیه مبدأ را مشخص نمی‌کند.";
    if (startsWith(note, "Copy-move SIFT v1 found no displaced keypoint pair"))
        return "جفت ناحیهٔ جابه‌جا‌شده‌ای از آستانه‌های فعلی عبور نکرد؛ این نتیجه وجود محتوای تکراری را رد نمی‌کند.";
    constexpr std::string_view siftElapsed = "Copy-move SIFT v1 elapsed_ms=";
    if (startsWith(note, siftElapsed))
        return "زمان اجرای موتور جفت‌یابی SIFT (میلی‌ثانیه): " + std::string(note.substr(siftElapsed.size()));
    constexpr std::string_view siftUnavailable = "Copy-move SIFT v1 unavailable: ";
    if (startsWith(note, siftUnavailable))
        return "موتور SIFT در این اجرا در دسترس نبود. جزئیات فنی در متن خام گزارش حفظ شده است: " + std::string(note.substr(siftUnavailable.size()));
    if (startsWith(note, "Copy-move SIFT v1: "))
        return "محدوده و آستانه‌های فعلی موتور جفت‌یابی SIFT در یادداشت فنی آمده‌اند؛ مقدار سیگنال این موتور احتمال نیست.";
    if (note == "OpenCV could not complete the bounded feature analysis.")
        return "موتور ویژگی‌ها نتوانست تحلیل محدودشده را کامل کند.";
    if (note == "External model scores are uncalibrated unless independently validated; border patches may be omitted.")
        return "مقدار مدل خارجی بدون ارزیابی مستقل کالیبره نیست؛ ممکن است وصله‌های لبهٔ تصویر هم کنار گذاشته شوند.";
    if (note == "OCR output truncated at 1 MiB per page.")
        return "برای محدودکردن مصرف منابع، متن OCR هر صفحه پس از یک مگابایت بریده شده است.";
    if (note == "PDF pages rendered at up to 300 DPI / 3508px. Pixel findings refer to rendered pages, not original embedded image pixels.")
        return "صفحه‌های PDF حداکثر با ۳۰۰ DPI یا ضلع ۳۵۰۸ پیکسل رندر می‌شوند؛ مختصات یافته‌ها به تصویر رندرشده اشاره دارد، نه تصویر تعبیه‌شدهٔ اصلی.";
    if (startsWith(note, "OCR unavailable: "))
        return "موتور OCR در دسترس نیست. جزئیات فنی در متن خام گزارش حفظ شده است: " + std::string(note.substr(17));
    if (note == "OCR not requested.")
        return "در این اجرا استخراج متن OCR درخواست نشده است.";
    constexpr std::string_view onnxHash = "External ONNX SHA-256: ";
    if (startsWith(note, onnxHash))
        return "هش SHA-256 مدل ONNX واردشده: " + std::string(note.substr(onnxHash.size()));
    if (note == "AI model not supplied; no AI inference performed.")
        return "مدل هوش مصنوعی ارائه نشده است؛ هیچ استنتاج مدلی انجام نشد.";
    if (note == "Only first TIFF page analyzed.")
        return "در این نسخه فقط صفحهٔ نخست TIFF تحلیل می‌شود.";
    if (note == "Image metadata is not authenticated or fully parsed; JPEG reports only selected EXIF fields. Alpha and high bit depth are converted to 8-bit RGB.")
        return "فرادادهٔ تصویر احراز یا به‌طور کامل تحلیل نمی‌شود؛ برای JPEG فقط فیلدهای منتخب EXIF ثبت می‌شوند. آلفا و عمق رنگ بالا هنگام تحلیل به RGB هشت‌بیتی تبدیل می‌شوند.";
    if (note == "JPEG EXIF marker present; metadata is not authenticated.")
        return "نشانگر EXIF در JPEG وجود دارد؛ مقدارهای فراداده احراز نشده‌اند.";
    if (note == "JPEG XMP marker present; metadata is not authenticated.")
        return "نشانگر XMP در JPEG وجود دارد؛ مقدارهای فراداده احراز نشده‌اند.";
    if (note == "Editor-related string in JPEG APP1 metadata (not proof of forgery).")
        return "در بخشی از فرادادهٔ JPEG نامی مرتبط با نرم‌افزار ویرایش دیده شد؛ این به‌تنهایی نشانهٔ جعل نیست.";
    if (note == "PDF contains an AcroForm. Digital signatures are not cryptographically validated by this version.")
        return "PDF دارای فرم AcroForm است. امضای دیجیتال در این نسخه از نظر رمزنگاری اعتبارسنجی نمی‌شود.";
    if (note == "PDF parser emitted structural warnings; not proof of tampering.")
        return "مفسر PDF هشدار ساختاری ثبت کرده است؛ این هشدار به‌تنهایی دستکاری را ثابت نمی‌کند.";
    if (startsWith(note, "PDF metadata "))
        return "فرادادهٔ اعلام‌شده در PDF (مقدار خام): " + std::string(note.substr(13));
    return std::string(note);
}

} // namespace sy
