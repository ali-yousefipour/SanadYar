#include "group_analysis.hpp"
#include "document.hpp"
#include "presentation.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <iomanip>
#include <map>
#include <new>
#include <set>
#include <sstream>
#ifdef _WIN32
#include "worker_windows.hpp"
#endif

namespace sy {
namespace {
std::string pathUtf8(const std::filesystem::path& path) {
    const auto value = path.filename().u8string();
    return {reinterpret_cast<const char*>(value.data()), value.size()};
}

std::optional<std::uint64_t> differenceHash(const Image& image) {
    if (image.w <= 1 || image.h <= 0 || image.rgb.size() != std::size_t(image.w) * image.h * 3)
        return std::nullopt;
    auto luminance = [&](int x, int y) {
        const auto sx = x * (image.w - 1) / 8;
        const auto sy = y * (image.h - 1) / 7;
        const auto offset = (std::size_t(sy) * image.w + sx) * 3;
        return 299u * image.rgb[offset] + 587u * image.rgb[offset + 1] + 114u * image.rgb[offset + 2];
    };
    std::uint64_t hash = 0;
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            hash <<= 1;
            if (luminance(x, y) > luminance(x + 1, y)) hash |= 1;
        }
    }
    return hash;
}

void extractEvidence(const Document& document, GroupImageSummary& summary) {
    if (!document.pages.empty()) {
        summary.width = document.pages.front().width;
        summary.height = document.pages.front().height;
    }
    if (!document.previews.empty()) summary.difference_hash = differenceHash(document.previews.front());
    std::map<std::string, std::string> selected;
    for (const auto& engine : document.engine_results) {
        if (engine.id == "jpeg-exif-metadata") {
            for (const auto& line : engine.evidence) {
                const auto begin = line.find("] ");
                if (line.rfind("APP1[", 0) != 0 || begin == std::string::npos) continue;
                const auto equals = line.find('=', begin + 2);
                const auto end = line.find(" (entry-byte-offset=", equals);
                if (equals == std::string::npos || end == std::string::npos) continue;
                const auto key = line.substr(begin + 2, equals - begin - 2);
                if (key == "Make" || key == "Model" || key == "Software" || key == "DateTime" ||
                    key == "DateTimeOriginal" || key == "DateTimeDigitized")
                    selected.try_emplace(key, line.substr(equals + 1, end - equals - 1));
            }
        } else if (engine.id == "jpeg-quantization-tables") {
            for (const auto& line : engine.evidence)
                if (line.rfind("DQT id=", 0) == 0) summary.jpeg_quantization.push_back(line);
        }
    }
    summary.metadata.assign(selected.begin(), selected.end());
}

std::string fieldValue(const GroupImageSummary& image, const std::string& key) {
    const auto found = std::find_if(image.metadata.begin(), image.metadata.end(), [&](const auto& item) { return item.first == key; });
    return found == image.metadata.end() ? std::string{} : found->second;
}

std::string hexHash(std::uint64_t value) {
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << value;
    return out.str();
}
}

GroupComparison compareGroup(const std::vector<std::filesystem::path>& paths,
                             const std::filesystem::path& tessdata,
                             const std::filesystem::path& model,
                             const AnalysisControl& control) {
    constexpr std::size_t maxGroupImages = 32;
    if (paths.size() < 2 || paths.size() > maxGroupImages)
        throw std::runtime_error("Group comparison accepts 2 to 32 files");
    GroupComparison result;
    result.images.reserve(paths.size());
    for (std::size_t index = 0; index < paths.size(); ++index) {
        control.notify(static_cast<unsigned>(index), static_cast<unsigned>(paths.size()));
        GroupImageSummary summary;
        summary.filename = pathUtf8(paths[index]);
        try {
            const AnalysisControl fileControl{control.stop, [](unsigned, unsigned) {}};
#ifdef _WIN32
            auto document = inspectIsolated(paths[index], tessdata, model, fileControl);
#else
            auto document = inspect(paths[index], tessdata, model, fileControl);
#endif
            summary.hash = std::move(document.hash);
            summary.format = std::move(document.format);
            extractEvidence(document, summary);
        } catch (const AnalysisCancelled&) {
            throw;
        } catch (const std::bad_alloc&) {
            throw;
        } catch (const std::exception&) {
            summary.error = "analysis-unavailable";
        }
        result.images.push_back(std::move(summary));
    }
    control.notify(static_cast<unsigned>(paths.size()), static_cast<unsigned>(paths.size()));
    return result;
}

std::string groupReport(const GroupComparison& group) {
    if (group.images.size() < 2 || group.images.size() > 32) throw std::runtime_error("Invalid group comparison size");
    std::ostringstream html;
    html << "<!doctype html><html lang='fa' dir='rtl'><meta charset='utf-8'>"
            "<meta http-equiv='Content-Security-Policy' content=\"default-src 'none'; style-src 'unsafe-inline'\">"
            "<title>گزارش تحلیل تطبیقی سندیار</title><style>"
            "body{font-family:Tahoma,'Segoe UI',sans-serif;max-width:1180px;margin:30px auto;padding:0 22px;line-height:1.8;color:#0f172a;background:#f8fafc}"
            "section{background:#fff;border:1px solid #e2e8f0;border-radius:10px;padding:18px;margin:14px 0}"
            "table{border-collapse:collapse;width:100%;background:#fff}td,th{border:1px solid #cbd5e1;padding:8px;text-align:right;vertical-align:top}th{background:#e8ecf1}"
            "code{direction:ltr;text-align:left;overflow-wrap:anywhere}small{color:#475569}</style><main>"
            "<h1>گزارش تحلیل تطبیقی تصاویر</h1><section><strong>تفسیر کارشناسی لازم است.</strong>"
            " این گزارش مقادیر خام موجود را کنار هم می‌گذارد؛ اختلاف متادیتا، شباهت مدل یا فاصلهٔ hash به‌تنهایی منشأ دستگاه، مکان یا جعل را اثبات نمی‌کند. دادهٔ مفقود، نتیجهٔ منفی نیست.</section>"
            "<section><h2>فایل‌های مجموعه</h2><table><thead><tr><th>فایل</th><th>قالب و raster صفحهٔ اول</th><th>SHA-256</th><th>وضعیت</th></tr></thead><tbody>";
    for (const auto& image : group.images) {
        html << "<tr><td>" << escape(image.filename) << "</td><td>" << escape(image.format);
        if (image.width > 0 && image.height > 0) html << " · " << image.width << " × " << image.height << " px";
        html << "</td><td><code>" << escape(image.hash) << "</code></td><td>"
             << (image.error.empty() ? "تحلیل پایه انجام شد" : "تحلیل این فایل در دسترس نبود") << "</td></tr>";
    }
    html << "</tbody></table></section><section><h2>مقایسهٔ متادیتای منتخب</h2>"
            "<p>زمان‌ها عین رشتهٔ EXIF و بدون تبدیل منطقهٔ زمانی مقایسه می‌شوند. این نسخه GPS را استخراج یا مکان را مقایسه نمی‌کند."
            " یکسان بودن Make/Model به معنی یکسان بودن دستگاه فیزیکی نیست.</p>"
            "<table><thead><tr><th>فیلد</th>";
    for (const auto& image : group.images) html << "<th>" << escape(image.filename) << "</th>";
    html << "</tr></thead><tbody>";
    constexpr std::array<const char*, 6> fields{"Make", "Model", "Software", "DateTime", "DateTimeOriginal", "DateTimeDigitized"};
    for (const auto* key : fields) {
        html << "<tr><th>" << key << "</th>";
        for (const auto& image : group.images) {
            const auto value = fieldValue(image, key);
            html << "<td>" << (value.empty() ? "موجود نیست / استخراج نشد" : escape(value)) << "</td>";
        }
        html << "</tr>";
    }
    html << "</tbody></table></section><section><h2>مقایسهٔ زوجی و تکراری‌های دقیق</h2>"
            "<table><thead><tr><th>فایل اول</th><th>فایل دوم</th><th>محتوای بایتی</th><th>فاصلهٔ dHash خام</th><th>جدول‌های DQT</th></tr></thead><tbody>";
    for (std::size_t left = 0; left < group.images.size(); ++left) {
        for (std::size_t right = left + 1; right < group.images.size(); ++right) {
            const auto& a = group.images[left];
            const auto& b = group.images[right];
            html << "<tr><td>" << escape(a.filename) << "</td><td>" << escape(b.filename) << "</td><td>";
            if (a.hash.empty() || b.hash.empty()) html << "قابل محاسبه نیست";
            else if (a.hash == b.hash) html << "SHA-256 برابر";
            else html << "SHA-256 متفاوت";
            html << "</td><td>";
            if (a.difference_hash && b.difference_hash)
                html << "Hamming=" << std::popcount(*a.difference_hash ^ *b.difference_hash)
                     << " · " << hexHash(*a.difference_hash) << " / " << hexHash(*b.difference_hash);
            else html << "پیش‌نمایش قابل‌مقایسه موجود نیست";
            html << "</td><td>";
            if (a.jpeg_quantization.empty() || b.jpeg_quantization.empty()) html << "در دسترس نیست";
            else html << (a.jpeg_quantization == b.jpeg_quantization ? "رشته‌های DQT یکسان" : "رشته‌های DQT متفاوت");
            html << "</td></tr>";
        }
    }
    html << "</tbody></table><p>dHash فقط یک خلاصهٔ ادراکی ۶۴بیتی از پیش‌نمایش محدودشده است؛ فاصله آستانهٔ تشخیص صحنه یا جعل نیست."
            " DQT شرح جدول‌های JPEG است، نه شناسهٔ یکتای دوربین.</p></section><section><h2>روش‌ها و محدودیت‌های این نسخه</h2><ul>"
            "<li>حداکثر ۳۲ فایل؛ هر فایل جداگانه و با سقف‌های فعلی برنامه خوانده می‌شود.</li>"
            "<li>فقط Make، Model، Software و زمان‌های منتخب از EXIF JPEG استخراج می‌شوند؛ GPS، سریال، XMP/IPTC و MakerNotes اینجا مقایسه نمی‌شوند.</li>"
            "<li>متن زمان محلی است و timezone ندارد؛ تبدیل UTC، پیوستگی زمانی یا تخمین ساعت دستگاه انجام نمی‌شود.</li>"
            "<li>خوشه‌بندی، تعیین outlier، شناسایی فیزیکی دوربین، PRNU، تطبیق هندسی صحنه و داوری دستکاری در این گزارش انجام نمی‌شوند.</li>"
            "<li>محتوای OCR و payload بارکد/QR عمداً در گزارش گروهی درج نمی‌شود.</li>"
            "</ul></section></main></html>";
    return html.str();
}
}
