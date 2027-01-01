#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <winrt/base.h>
#include "document.hpp"
#include "presentation.hpp"
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <thread>
#include <string>
#include <string_view>
#include <stdexcept>
#include <iterator>
#include <vector>
#include "worker_windows.hpp"

namespace {
constexpr int OPEN = 100, SAVE = 101, PAGE = 102, OVERLAY = 103, FINDINGS = 104, CANCEL = 105, BARCODE_REPORT = 106;
constexpr int TRAINING = 107, ZOOM_IN = 108, ZOOM_OUT = 109, ZOOM_FIT = 110, ZOOM_ACTUAL = 111;
constexpr int TRAIN_LABEL = 112, TRAIN_REGION = 113, TRAIN_UNDO = 114, TRAIN_SET = 115, TRAIN_SAVE = 116, RISK_SUMMARY = 117;
constexpr int MENU_OPEN = 200, MENU_SAVE = 201, MENU_CANCEL = 202, MENU_EXIT = 203;
constexpr int MENU_TRAINING = 210, MENU_ZOOM_IN = 211, MENU_ZOOM_OUT = 212, MENU_ZOOM_FIT = 213, MENU_ZOOM_ACTUAL = 214;
constexpr int MENU_HELP = 220, MENU_ABOUT = 221;
constexpr UINT DONE = WM_APP + 1, PROGRESS = WM_APP + 2;
constexpr COLORREF APP_BACKGROUND = RGB(243, 246, 250);
constexpr COLORREF PANEL_BORDER = RGB(215, 224, 234);
constexpr COLORREF PRIMARY_TEXT = RGB(25, 39, 57);
constexpr COLORREF MUTED_TEXT = RGB(77, 93, 111);
constexpr COLORREF PRIMARY_COLOR = RGB(30, 58, 95);
constexpr COLORREF SECONDARY_COLOR = RGB(37, 99, 235);
constexpr COLORREF TRAINING_COLOR = RGB(153, 27, 27);
constexpr COLORREF MARK_COLOR = RGB(180, 83, 9);
constexpr COLORREF NOISE_CONTEXT_COLOR = RGB(96, 119, 139);
constexpr COLORREF SELECTED_COLOR = RGB(21, 94, 138);
constexpr COLORREF CANVAS_COLOR = RGB(232, 238, 245);
constexpr COLORREF INFO_TEXT = RGB(30, 58, 95);
constexpr COLORREF WARNING_TEXT = RGB(120, 53, 15);
constexpr COLORREF MULTI_TEXT = RGB(127, 29, 29);

HWND mainWindow{}, openBtn{}, saveBtn{}, trainingBtn{}, combo{}, overlay{}, barcodeReport{}, headerTitle{}, headerSubtitle{};
HWND fileInfo{}, findingHeading{}, findingsList{}, detailHeading{}, detail{}, riskSummary{};
HWND zoomOutBtn{}, zoomInBtn{}, zoomFitBtn{}, zoomActualBtn{}, zoomLabel{};
HWND trainingLabel{}, trainingRegionBtn{}, trainingUndoBtn{}, trainingSetBtn{}, trainingSaveBtn{};
HWND footerStatus{}, canvasNote{};
HFONT bodyFont{}, smallFont{}, headingFont{}, titleFont{};
HBRUSH backgroundBrush{}, cardBrush{};
HBRUSH infoBrush{}, warningBrush{}, multiBrush{};
bool vazirRegularAdded{}, vazirBoldAdded{};
UINT currentDpi = 96;
bool busy = false;
bool trainingMode = false, drawingRegion = false, selectingRegion = false, keyboardRegionMode = false, panning = false;
POINT dragStart{}, dragCurrent{}, lastPointer{};
double zoomFactor = 1.0, panX = 0.0, panY = 0.0;
std::unique_ptr<sy::Document> currentDocument;
sy::ScreeningAssessment documentAssessment;
std::filesystem::path currentPath;
std::filesystem::path trainingDatasetPath;
std::stop_source analysisStop;
std::vector<std::uint32_t> previewBgra;
std::vector<std::vector<sy::Region>> trainingRegionsByPage;
std::vector<int> trainingLabelsByPage;
std::size_t displayedPage = static_cast<std::size_t>(-1);
int selectedFinding = -1;

std::wstring wstr(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0);
    if (n <= 0) return L"متن قابل نمایش نیست";
    std::wstring o(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), o.data(), n);
    return o;
}

std::wstring faDigits(std::wstring text) {
    for (auto& ch : text) {
        if (ch >= L'0' && ch <= L'9') ch = wchar_t(L'\x06f0' + (ch - L'0'));
    }
    return text;
}

std::wstring number(std::uint64_t value) {
    return faDigits(std::to_wstring(value));
}

int scale(int value) {
    return MulDiv(value, static_cast<int>(currentDpi), 96);
}

UINT dpiForWindow(HWND window) {
    using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
    auto user32 = GetModuleHandleW(L"user32.dll");
    auto getDpi = reinterpret_cast<GetDpiForWindowFn>(GetProcAddress(user32, "GetDpiForWindow"));
    if (getDpi) return getDpi(window);
    HDC dc = GetDC(window);
    const auto dpi = dc ? static_cast<UINT>(GetDeviceCaps(dc, LOGPIXELSX)) : 96u;
    if (dc) ReleaseDC(window, dc);
    return dpi ? dpi : 96u;
}

void enablePerMonitorDpi() {
    using SetDpiContextFn = BOOL(WINAPI*)(HANDLE);
    auto user32 = GetModuleHandleW(L"user32.dll");
    auto setContext = reinterpret_cast<SetDpiContextFn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
    // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 is the documented pseudo-handle -4.
    if (setContext && setContext(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) return;
    SetProcessDPIAware();
}

std::filesystem::path appdir() {
    std::wstring buf(32768, L'\0');
    auto n = GetModuleFileNameW(nullptr, buf.data(), DWORD(buf.size()));
    if (!n || n >= buf.size()) throw std::runtime_error("Executable path unavailable");
    buf.resize(n);
    return std::filesystem::path(buf).parent_path();
}

std::filesystem::path file(HWND parent, bool save) {
    wchar_t name[32768]{};
    OPENFILENAMEW of{sizeof(of)};
    of.hwndOwner = parent;
    of.lpstrFile = name;
    of.nMaxFile = DWORD(std::size(name));
    of.lpstrFilter = save
        ? L"گزارش HTML (*.html)\0*.html\0\0"
        : L"اسناد و تصاویر (*.pdf;*.jpg;*.jpeg;*.png;*.tif;*.tiff)\0*.pdf;*.jpg;*.jpeg;*.png;*.tif;*.tiff\0\0";
    of.lpstrDefExt = save ? L"html" : nullptr;
    of.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST |
               (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of)) return name;
    return {};
}

std::filesystem::path chooseTrainingDataset(HWND parent) {
    wchar_t name[32768]{};
    OPENFILENAMEW of{sizeof(of)};
    of.hwndOwner = parent;
    of.lpstrFile = name;
    of.nMaxFile = DWORD(std::size(name));
    of.lpstrFilter = L"مجموعهٔ برچسب سندیار (*.jsonl)\0*.jsonl\0\0";
    of.lpstrDefExt = L"jsonl";
    // Existing JSONL files are append-only; do not show the misleading overwrite prompt.
    of.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&of)) return name;
    return {};
}

std::string utf8FromWide(std::wstring_view value) {
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), int(value.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) throw std::runtime_error("Cannot encode local training path as UTF-8");
    std::string result(static_cast<std::size_t>(size), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), int(value.size()), result.data(), size, nullptr, nullptr) != size)
        throw std::runtime_error("Cannot encode local training path as UTF-8");
    return result;
}

std::string jsonString(std::string_view value) {
    constexpr char hex[] = "0123456789abcdef";
    std::string result = "\"";
    for (unsigned char ch : value) {
        switch (ch) {
        case '"': result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\b': result += "\\b"; break;
        case '\f': result += "\\f"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default:
            if (ch < 0x20) { result += "\\u00"; result += hex[ch >> 4]; result += hex[ch & 0x0f]; }
            else result += static_cast<char>(ch);
        }
    }
    result += '"';
    return result;
}

struct Outcome {
    std::unique_ptr<sy::Document> doc;
    std::filesystem::path path;
    std::wstring error;
};

std::size_t pageIndex() {
    const int p = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
    return p < 0 ? 0u : static_cast<std::size_t>(p);
}

void populateFindings(HWND window);
void show(HWND window);
void layout(HWND window);

void ensureTrainingState() {
    if (!currentDocument) { trainingRegionsByPage.clear(); trainingLabelsByPage.clear(); return; }
    if (trainingRegionsByPage.size() != currentDocument->pages.size())
        trainingRegionsByPage.resize(currentDocument->pages.size());
    if (trainingLabelsByPage.size() != currentDocument->pages.size())
        trainingLabelsByPage.resize(currentDocument->pages.size(), 2);
}

std::vector<sy::Region>& currentTrainingRegions() {
    static std::vector<sy::Region> empty;
    if (!currentDocument || pageIndex() >= currentDocument->pages.size()) return empty;
    ensureTrainingState();
    return trainingRegionsByPage[pageIndex()];
}

std::wstring trainingSummary() {
    if (!currentDocument || pageIndex() >= currentDocument->pages.size())
        return L"برای شروع، تصویر یا سند را از میز تحلیل انتخاب کنید.";
    ensureTrainingState();
    const auto index = pageIndex();
    const auto labelIndex = trainingLabelsByPage[index];
    const wchar_t* labels[] = {L"دستکاری‌شده", L"سالم", L"نامشخص"};
    std::wstring text = L"برچسب صفحه: ";
    text += labels[std::clamp(labelIndex, 0, 2)];
    text += L"\r\nناحیه‌های دستیِ ثبت‌شده: " + number(trainingRegionsByPage[index].size());
    if (!trainingDatasetPath.empty())
        text += L"\r\nفایل مجموعه: " + trainingDatasetPath.filename().wstring();
    else
        text += L"\r\nهنوز فایل مجموعه انتخاب نشده است.";
    text += L"\r\n\r\nهر کادر را روی قسمتِ دستکاری‌شده بکشید. مختصات نسبت به صفحهٔ تحلیل‌شده ذخیره می‌شود.";
    text += L"\r\nجایگزین صفحه‌کلید: پس از شروع کادر، جهت‌ها آن را جابه‌جا می‌کنند؛ Shift+جهت اندازه را تغییر می‌دهد؛ Enter ثبت و Esc لغو می‌کند.";
    text += L"\r\nفایل اصلی کپی یا تغییر نمی‌کند؛ رکورد شامل مسیر، هش، برچسب و کادرهاست.";
    text += L"\r\nاین برچسب‌ها برای توسعهٔ مجموعه‌اند و مدل جاری را خودکار آموزش نمی‌دهند.";
    return text;
}

void showTraining(HWND window) {
    if (!trainingMode) return;
    if (!currentDocument || pageIndex() >= currentDocument->pages.size()) {
        SetWindowTextW(fileInfo, L"برای برچسب‌گذاری، ابتدا یک تصویر یا سند را باز کنید.");
        SetWindowTextW(detail, trainingSummary().c_str());
        SetWindowTextW(footerStatus, L"حالت آموزش محلی · هیچ نمونه‌ای هنوز ثبت نشده است.");
        EnableWindow(trainingLabel, FALSE);
        EnableWindow(trainingRegionBtn, FALSE);
        EnableWindow(trainingUndoBtn, FALSE);
        EnableWindow(trainingSaveBtn, FALSE);
        return;
    }
    ensureTrainingState();
    const auto index = pageIndex();
    SendMessageW(trainingLabel, CB_SETCURSEL, trainingLabelsByPage[index], 0);
    const auto filename = currentPath.filename().wstring();
    SetWindowTextW(fileInfo, (L"پرونده: " + filename + L"  ·  صفحهٔ " + number(index + 1) +
                              L" از " + number(currentDocument->pages.size())).c_str());
    SetWindowTextW(detail, trainingSummary().c_str());
    EnableWindow(trainingLabel, TRUE);
    EnableWindow(trainingRegionBtn, TRUE);
    EnableWindow(trainingUndoBtn, !trainingRegionsByPage[index].empty());
    EnableWindow(trainingSaveBtn, TRUE);
    SetWindowTextW(trainingRegionBtn, drawingRegion ? L"لغو رسم کادر" : L"رسم کادر ناحیهٔ دستکاری");
    InvalidateRect(window, nullptr, FALSE);
}

void setTrainingMode(HWND window, bool enabled) {
    trainingMode = enabled;
    drawingRegion = selectingRegion = keyboardRegionMode = false;
    SetWindowTextW(trainingBtn, enabled ? L"بازگشت به تحلیل" : L"آموزش و توسعه");
    layout(window);
    if (enabled) showTraining(window);
    else { populateFindings(window); show(window); }
}

void saveTrainingRecord(HWND window) {
    if (!currentDocument || pageIndex() >= currentDocument->pages.size()) {
        MessageBoxW(window, L"ابتدا یک تصویر یا سند را بررسی کنید.", L"آموزش و توسعه", MB_OK | MB_ICONINFORMATION);
        return;
    }
    ensureTrainingState();
    const auto index = pageIndex();
    const int label = std::clamp(trainingLabelsByPage[index], 0, 2);
    const auto& regions = trainingRegionsByPage[index];
    if (label == 0 && regions.empty()) {
        MessageBoxW(window, L"برای نمونهٔ دستکاری‌شده، دست‌کم یک ناحیهٔ تغییر‌یافته را روی تصویر مشخص کنید.",
                    L"ناحیهٔ جعل ثبت نشده", MB_OK | MB_ICONWARNING);
        return;
    }
    if (label == 1 && !regions.empty()) {
        MessageBoxW(window, L"برای نمونهٔ سالم، کادرهای جعل را حذف کنید یا برچسب صفحه را تغییر دهید.",
                    L"برچسب و ناحیه سازگار نیست", MB_OK | MB_ICONWARNING);
        return;
    }
    if (regions.size() > 128) {
        MessageBoxW(window, L"برای هر صفحه حداکثر ۱۲۸ ناحیه ثبت می‌شود.", L"سقف ناحیه‌ها", MB_OK | MB_ICONWARNING);
        return;
    }
    try {
        if (trainingDatasetPath.empty()) trainingDatasetPath = chooseTrainingDataset(window);
        if (trainingDatasetPath.empty()) return;
        auto extension = trainingDatasetPath.extension().wstring();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](wchar_t ch) { return std::towlower(ch); });
        if (extension != L".jsonl") {
            MessageBoxW(window, L"فایل مجموعه باید پسوند ‎.jsonl داشته باشد.", L"قالب فایل نامعتبر", MB_OK | MB_ICONWARNING);
            return;
        }
        std::error_code ec;
        if (std::filesystem::exists(trainingDatasetPath, ec) && !ec && std::filesystem::equivalent(trainingDatasetPath, currentPath, ec) && !ec) {
            MessageBoxW(window, L"مسیر فایل مجموعه با سند اصلی یکسان است؛ فایل اصلی انتخاب‌نشده باقی می‌ماند.",
                        L"مسیر نامعتبر", MB_OK | MB_ICONERROR);
            return;
        }
        const auto source = jsonString(utf8FromWide(currentPath.wstring()));
        const char* labelValue = label == 0 ? "forged" : label == 1 ? "genuine" : "uncertain";
        const auto& page = currentDocument->pages[index];
        std::ostringstream record;
        record << "{\"schema\":\"sanadyar-label-v1\",\"group\":" << jsonString(currentDocument->hash)
               << ",\"document_sha256\":" << jsonString(currentDocument->hash)
               << ",\"source_path\":" << source
               << ",\"format\":" << jsonString(currentDocument->format)
               << ",\"page_index\":" << index
               << ",\"page_width\":" << page.width << ",\"page_height\":" << page.height
               << ",\"label\":" << jsonString(labelValue) << ",\"regions\":[";
        for (std::size_t i = 0; i < regions.size(); ++i) {
            if (i) record << ',';
            const auto& region = regions[i];
            record << "{\"x\":" << region.x << ",\"y\":" << region.y
                   << ",\"w\":" << region.w << ",\"h\":" << region.h << '}';
        }
        record << "]}";
        const auto line = record.str();
        constexpr std::uintmax_t maximumDatasetBytes = 64ull * 1024 * 1024;
        constexpr std::size_t maximumRecordBytes = 64 * 1024;
        if (line.size() > maximumRecordBytes) throw std::runtime_error("Training record exceeds the local size limit");
        const auto bytes = std::filesystem::exists(trainingDatasetPath, ec) && !ec
            ? std::filesystem::file_size(trainingDatasetPath, ec) : 0;
        if (ec || bytes > maximumDatasetBytes || line.size() + 1 > maximumDatasetBytes - bytes)
            throw std::runtime_error("Training dataset is unavailable or reached the 64 MiB limit");
        bool needsNewline = false;
        if (bytes) {
            std::ifstream existing(trainingDatasetPath, std::ios::binary);
            existing.seekg(-1, std::ios::end);
            char last = 0;
            if (!existing.get(last)) throw std::runtime_error("Cannot inspect the local training dataset");
            needsNewline = last != '\n';
        }
        std::ofstream output(trainingDatasetPath, std::ios::binary | std::ios::app);
        if (!output) throw std::runtime_error("Cannot open the local training dataset for append");
        if (needsNewline) output.put('\n');
        output.write(line.data(), static_cast<std::streamsize>(line.size()));
        output.put('\n');
        output.flush();
        if (!output) throw std::runtime_error("Writing the local training label failed");
        SetWindowTextW(footerStatus, L"برچسب محلی ثبت شد؛ مدل فعلی تغییر نکرد.");
        SetWindowTextW(detail, trainingSummary().c_str());
        MessageBoxW(window, L"برچسب این صفحه به فایل مجموعهٔ محلی افزوده شد. فایل اصلی دست‌نخورده ماند و مدل فعلی تغییر نکرد.",
                    L"نمونه ثبت شد", MB_OK | MB_ICONINFORMATION);
    } catch (const std::exception& error) {
        const auto text = std::wstring(L"ثبت نمونه انجام نشد:\r\n\r\n") + wstr(error.what());
        MessageBoxW(window, text.c_str(), L"خطای ثبت نمونه", MB_OK | MB_ICONERROR);
    }
}

HWND control(HWND parent, const wchar_t* cls, const wchar_t* title, DWORD style, int id,
             DWORD ex = 0, HFONT assignedFont = nullptr) {
    auto h = CreateWindowExW(ex, cls, title, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0,
                             parent, reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr);
    if (h) SendMessageW(h, WM_SETFONT, WPARAM(assignedFont ? assignedFont : bodyFont), TRUE);
    return h;
}

void addPrivateFonts() {
    const auto fonts = appdir() / L"fonts";
    vazirRegularAdded = AddFontResourceExW((fonts / L"Vazir-Regular.ttf").c_str(), FR_PRIVATE, nullptr) != 0;
    vazirBoldAdded = AddFontResourceExW((fonts / L"Vazir-Bold.ttf").c_str(), FR_PRIVATE, nullptr) != 0;
}

void removePrivateFonts() {
    const auto fonts = appdir() / L"fonts";
    if (vazirBoldAdded) RemoveFontResourceExW((fonts / L"Vazir-Bold.ttf").c_str(), FR_PRIVATE, nullptr);
    if (vazirRegularAdded) RemoveFontResourceExW((fonts / L"Vazir-Regular.ttf").c_str(), FR_PRIVATE, nullptr);
    vazirRegularAdded = vazirBoldAdded = false;
}

void assignFonts() {
    if (bodyFont) DeleteObject(bodyFont);
    if (smallFont) DeleteObject(smallFont);
    if (headingFont) DeleteObject(headingFont);
    if (titleFont) DeleteObject(titleFont);
    const wchar_t* family = vazirRegularAdded ? L"Vazir" : L"Segoe UI";
    bodyFont = CreateFontW(-scale(17), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, family);
    smallFont = CreateFontW(-scale(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, family);
    headingFont = CreateFontW(-scale(18), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, vazirBoldAdded ? L"Vazir" : family);
    titleFont = CreateFontW(-scale(25), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, vazirBoldAdded ? L"Vazir" : family);
    const HWND controls[] = {openBtn, saveBtn, trainingBtn, combo, overlay, barcodeReport, headerSubtitle, fileInfo,
                             findingHeading, findingsList, detailHeading, detail, riskSummary, footerStatus, canvasNote,
                             zoomOutBtn, zoomInBtn, zoomFitBtn, zoomActualBtn, zoomLabel,
                             trainingLabel, trainingRegionBtn, trainingUndoBtn, trainingSetBtn, trainingSaveBtn};
    for (auto h : controls) if (h) SendMessageW(h, WM_SETFONT, WPARAM(bodyFont), TRUE);
    if (headerTitle) SendMessageW(headerTitle, WM_SETFONT, WPARAM(titleFont), TRUE);
    if (findingHeading) SendMessageW(findingHeading, WM_SETFONT, WPARAM(headingFont), TRUE);
    if (detailHeading) SendMessageW(detailHeading, WM_SETFONT, WPARAM(headingFont), TRUE);
    if (riskSummary) SendMessageW(riskSummary, WM_SETFONT, WPARAM(smallFont), TRUE);
    if (fileInfo) SendMessageW(fileInfo, WM_SETFONT, WPARAM(smallFont), TRUE);
    if (canvasNote) SendMessageW(canvasNote, WM_SETFONT, WPARAM(smallFont), TRUE);
}

RECT inspectorRect(HWND window) {
    RECT rc{};
    GetClientRect(window, &rc);
    const int margin = scale(18);
    const int right = static_cast<int>(rc.right);
    const int bottom = static_cast<int>(rc.bottom);
    const int side = std::min(scale(420), std::max(scale(360), right * 34 / 100));
    return RECT{right - margin - side, scale(112), right - margin, bottom - scale(56)};
}

HMENU createAppMenu() {
    const auto menu = CreateMenu();
    const auto fileMenu = CreatePopupMenu();
    AppendMenuW(fileMenu, MF_STRING, MENU_OPEN, L"باز کردن تصویر یا سند…\tCtrl+O");
    AppendMenuW(fileMenu, MF_STRING, MENU_SAVE, L"ذخیرهٔ گزارش…\tCtrl+S");
    AppendMenuW(fileMenu, MF_STRING, MENU_CANCEL, L"لغو عملیات\tEsc");
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, MENU_EXIT, L"خروج");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(fileMenu), L"پرونده");

    const auto viewMenu = CreatePopupMenu();
    AppendMenuW(viewMenu, MF_STRING, MENU_TRAINING, L"آموزش و ثبت برچسب");
    AppendMenuW(viewMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(viewMenu, MF_STRING, MENU_ZOOM_IN, L"بزرگ‌تر کردن پیش‌نمایش\tCtrl++");
    AppendMenuW(viewMenu, MF_STRING, MENU_ZOOM_OUT, L"کوچک‌تر کردن پیش‌نمایش\tCtrl+-");
    AppendMenuW(viewMenu, MF_STRING, MENU_ZOOM_FIT, L"جا دادن در قاب\tCtrl+0");
    AppendMenuW(viewMenu, MF_STRING, MENU_ZOOM_ACTUAL, L"اندازهٔ ۱:۱ پیش‌نمایش\tCtrl+1");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(viewMenu), L"نمایش");

    const auto helpMenu = CreatePopupMenu();
    AppendMenuW(helpMenu, MF_STRING, MENU_HELP, L"راهنمای استفاده\tF1");
    AppendMenuW(helpMenu, MF_STRING, MENU_ABOUT, L"دربارهٔ سندیار");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(helpMenu), L"راهنما");
    return menu;
}

void showHelp(HWND window) {
    constexpr wchar_t help[] =
        L"راهنمای سندیار\r\n\r\n"
        L"۱) تحلیل: از «پرونده > باز کردن» تصویر یا PDF را انتخاب کنید. پردازش روی همین دستگاه انجام می‌شود. از فهرست صفحه‌ها و یافته‌ها برای مرور استفاده کنید. روی هر کادر نشانگر در پیش‌نمایش کلیک کنید تا همان مورد در فهرست انتخاب و توضیحش نمایش داده شود. کادرها محل سرنخ فنی‌اند، نه حکم جعل.\r\n\r\n"
        L"۲) نمایش: با چرخ ماوس یا Ctrl+± بزرگ‌نمایی کنید؛ تصویر بزرگ‌شده را با کشیدن ماوس یا کلیدهای جهت جابه‌جا کنید. Ctrl+0 تصویر را در قاب جا می‌دهد و Ctrl+1 مقیاس ۱:۱ پیکسل‌های پیش‌نمایش را نشان می‌دهد.\r\n\r\n"
        L"۳) ثبت نمونه و ناحیه: «آموزش و توسعه» را باز کنید و برچسب صفحه را انتخاب کنید. برای رسم کادر، برچسب «سند دستکاری‌شده» را بگذارید، «رسم کادر ناحیهٔ دستکاری» را بزنید و روی پیش‌نمایش از گوشهٔ اول تا گوشهٔ مقابل بکشید. با کلیدهای جهت کادر را جابه‌جا کنید؛ Shift+جهت اندازه را تغییر می‌دهد؛ Enter ثبت و Esc لغو می‌کند. «حذف آخرین کادر» برای بازگشت است. اگر ناحیهٔ مشخصی ندارید، برچسب سالم یا نامشخص را انتخاب کنید و کادر نکشید.\r\n\r\n"
        L"۴) «ثبت برچسب این صفحه» رکورد را به فایل JSONL محلی می‌افزاید. این کار فقط دادهٔ نمونه را ذخیره می‌کند و مدل تشخیص را آموزش یا تغییر نمی‌دهد. فایل اصلی دست‌نخورده می‌ماند.\r\n\r\n"
        L"۵) گزارش: «ذخیرهٔ گزارش» خروجی HTML می‌سازد. متن و هش QR/بارکد حساس‌اند و فقط با انتخاب گزینهٔ مربوط به گزارش افزوده می‌شوند. گزارش و OCR را محرمانه نگه دارید.\r\n\r\n"
        L"تفسیر: خلاصهٔ غربالگری فقط تعداد ناحیه‌ها و خانواده‌های روشِ دارای سرنخ را نشان می‌دهد و درصد یا احتمال جعلیت نیست؛ وزن‌ها و آستانه‌ها برای برآورد احتمال کالیبره نشده‌اند. فشرده‌سازی، اسکن، نور و محتوای تکراری می‌توانند نتیجه را تغییر دهند. نبودن نشانگر، اصالت را ثابت نمی‌کند. جزئیات ورودی‌ها، محدودیت‌ها و روش‌ها در راهنمای کامل همراه برنامه آمده است.";
    MessageBoxW(window, help, L"راهنمای استفاده | سندیار", MB_OK | MB_ICONINFORMATION);
}

void showAbout(HWND window) {
    MessageBoxW(window,
        L"سندیار | میز تحلیل جرم‌شناسی دیجیتال تصویر و سند\r\nنسخهٔ Preview — ابزار غربالگری کارشناسی، نه صدور حکم قطعی\r\n\r\n"
        L"برنامه‌نویس: علی یوسفی‌پور\r\nوب‌سایت: yousefipour.ir\r\nتلفن همراه: 09120727133\r\n\r\n"
        L"تحلیل به‌صورت محلی انجام می‌شود. هر نتیجه باید همراه محدودیت همان روش و بازبینی کارشناس تفسیر شود.",
        L"دربارهٔ سندیار", MB_OK | MB_ICONINFORMATION);
}

RECT canvasRect(HWND window) {
    RECT rc{};
    GetClientRect(window, &rc);
    const auto panel = inspectorRect(window);
    const int margin = scale(18);
    const int gap = scale(14);
    return RECT{margin, scale(112), static_cast<int>(panel.left) - gap,
                static_cast<int>(rc.bottom) - scale(56)};
}

void layout(HWND window) {
    RECT rc{};
    GetClientRect(window, &rc);
    const int width = rc.right, height = rc.bottom;
    const int margin = scale(20), openButtonWidth = scale(176), saveButtonWidth = scale(158), trainingButtonWidth = scale(164);
    const int buttonHeight = scale(38);
    MoveWindow(openBtn, margin, scale(14), openButtonWidth, buttonHeight, TRUE);
    MoveWindow(saveBtn, margin + openButtonWidth + scale(10), scale(14), saveButtonWidth, buttonHeight, TRUE);
    MoveWindow(trainingBtn, margin + openButtonWidth + saveButtonWidth + scale(20), scale(14), trainingButtonWidth, buttonHeight, TRUE);
    MoveWindow(headerTitle, width - scale(422), scale(8), scale(402), scale(38), TRUE);
    MoveWindow(headerSubtitle, width - scale(624), scale(48), scale(604), scale(20), TRUE);
    MoveWindow(combo, width - margin - scale(148), scale(72), scale(148), scale(32), TRUE);
    MoveWindow(overlay, width - margin - scale(148) - scale(274) - scale(16), scale(70), scale(274), scale(36), TRUE);
    MoveWindow(barcodeReport, margin, scale(68), scale(390), scale(38), TRUE);

    const auto panel = inspectorRect(window);
    const auto canvas = canvasRect(window);
    const int panelLeft = static_cast<int>(panel.left);
    const int panelTop = static_cast<int>(panel.top);
    const int panelBottom = static_cast<int>(panel.bottom);
    const int sideWidth = static_cast<int>(panel.right) - panelLeft;
    const int inner = scale(16);
    const int contentWidth = sideWidth - inner * 2;
    MoveWindow(fileInfo, panelLeft + inner, panelTop + scale(16), contentWidth, scale(46), TRUE);
    const int panelHeight = panelBottom - panelTop;
    if (trainingMode) {
        ShowWindow(riskSummary, SW_HIDE);
        MoveWindow(findingHeading, panelLeft + inner, panelTop + scale(78), contentWidth, scale(28), TRUE);
        const int rowTop = panelTop + scale(112);
        MoveWindow(trainingLabel, panelLeft + inner, rowTop, contentWidth, scale(36), TRUE);
        MoveWindow(trainingRegionBtn, panelLeft + inner, rowTop + scale(46), contentWidth, scale(40), TRUE);
        MoveWindow(trainingUndoBtn, panelLeft + inner, rowTop + scale(94), contentWidth, scale(40), TRUE);
        MoveWindow(trainingSetBtn, panelLeft + inner, rowTop + scale(142), contentWidth, scale(40), TRUE);
        MoveWindow(trainingSaveBtn, panelLeft + inner, rowTop + scale(190), contentWidth, scale(42), TRUE);
        MoveWindow(detailHeading, panelLeft + inner, rowTop + scale(244), contentWidth, scale(28), TRUE);
        const int detailTop = rowTop + scale(278);
        MoveWindow(detail, panelLeft + inner, detailTop, contentWidth,
                   std::max(scale(70), panelBottom - inner - detailTop), TRUE);
        ShowWindow(findingsList, SW_HIDE);
        ShowWindow(trainingLabel, SW_SHOW);
        ShowWindow(trainingRegionBtn, SW_SHOW);
        ShowWindow(trainingUndoBtn, SW_SHOW);
        ShowWindow(trainingSetBtn, SW_SHOW);
        ShowWindow(trainingSaveBtn, SW_SHOW);
        SetWindowTextW(findingHeading, L"برچسب این صفحه");
        SetWindowTextW(detailHeading, L"راهنمای ثبت نمونه");
    } else {
        ShowWindow(riskSummary, SW_SHOW);
        MoveWindow(riskSummary, panelLeft + inner, panelTop + scale(68), contentWidth, scale(56), TRUE);
        MoveWindow(findingHeading, panelLeft + inner, panelTop + scale(126), contentWidth, scale(28), TRUE);
        const int listTop = panelTop + scale(160);
        const int listHeight = std::min(scale(208), std::max(scale(112), panelHeight * 31 / 100));
        MoveWindow(findingsList, panelLeft + inner, listTop, contentWidth, listHeight, TRUE);
        MoveWindow(detailHeading, panelLeft + inner, listTop + listHeight + scale(12), contentWidth, scale(28), TRUE);
        const int detailTop = listTop + listHeight + scale(44);
        MoveWindow(detail, panelLeft + inner, detailTop, contentWidth,
                   std::max(scale(70), panelBottom - inner - detailTop), TRUE);
        ShowWindow(findingsList, SW_SHOW);
        ShowWindow(trainingLabel, SW_HIDE);
        ShowWindow(trainingRegionBtn, SW_HIDE);
        ShowWindow(trainingUndoBtn, SW_HIDE);
        ShowWindow(trainingSetBtn, SW_HIDE);
        ShowWindow(trainingSaveBtn, SW_HIDE);
        SetWindowTextW(findingHeading, L"یافته‌های فنی");
        SetWindowTextW(detailHeading, L"شرح و محدودیت");
    }
    SendMessageW(detail, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELONG(scale(8), scale(8)));
    const int canvasLeft = static_cast<int>(canvas.left);
    const int canvasRight = static_cast<int>(canvas.right);
    const int canvasBottom = static_cast<int>(canvas.bottom);
    MoveWindow(canvasNote, canvasLeft + scale(18), canvasBottom - scale(38),
               std::max(0, canvasRight - canvasLeft - scale(36)), scale(26), TRUE);
    const int zoomTop = static_cast<int>(canvas.top) + scale(10);
    int zoomLeft = canvasLeft + scale(18);
    MoveWindow(zoomOutBtn, zoomLeft, zoomTop, scale(74), scale(36), TRUE); zoomLeft += scale(82);
    MoveWindow(zoomInBtn, zoomLeft, zoomTop, scale(74), scale(36), TRUE); zoomLeft += scale(82);
    MoveWindow(zoomFitBtn, zoomLeft, zoomTop, scale(78), scale(36), TRUE); zoomLeft += scale(86);
    MoveWindow(zoomActualBtn, zoomLeft, zoomTop, scale(120), scale(36), TRUE); zoomLeft += scale(126);
    MoveWindow(zoomLabel, zoomLeft, zoomTop + scale(3), scale(68), scale(26), TRUE);
    MoveWindow(footerStatus, margin, height - scale(40), width - margin * 2, scale(28), TRUE);
    InvalidateRect(window, nullptr, TRUE);
}

void resetView(HWND window);

void preparePreview() {
    previewBgra.clear();
    displayedPage = static_cast<std::size_t>(-1);
    resetView(mainWindow);
    for (auto h : {zoomOutBtn, zoomInBtn, zoomFitBtn, zoomActualBtn}) if (h) EnableWindow(h, FALSE);
    if (!currentDocument) {
        return;
    }
    const auto index = pageIndex();
    if (index >= currentDocument->previews.size()) return;
    const auto& image = currentDocument->previews[index];
    if (image.w <= 0 || image.h <= 0 || image.rgb.size() != std::size_t(image.w) * image.h * 3) return;
    previewBgra.resize(std::size_t(image.w) * image.h);
    for (std::size_t i = 0; i < previewBgra.size(); ++i) {
        previewBgra[i] = (std::uint32_t(image.rgb[i * 3]) << 16) |
                         (std::uint32_t(image.rgb[i * 3 + 1]) << 8) |
                         std::uint32_t(image.rgb[i * 3 + 2]);
    }
    displayedPage = index;
    for (auto h : {zoomOutBtn, zoomInBtn, zoomFitBtn, zoomActualBtn}) if (h) EnableWindow(h, TRUE);
    ensureTrainingState();
}

std::wstring pageLabel(std::size_t index) {
    return L"صفحهٔ " + number(index + 1);
}

std::wstring findingLabel(const sy::Region& region, std::size_t index) {
    const auto name = wstr(sy::engineDisplayName(region.engine));
    return name + L"  ·  ناحیهٔ " + number(index + 1);
}

void populateFindings(HWND window) {
    SendMessageW(findingsList, LB_RESETCONTENT, 0, 0);
    selectedFinding = -1;
    if (!currentDocument || pageIndex() >= currentDocument->pages.size()) {
        EnableWindow(findingsList, FALSE);
        return;
    }
    const auto& page = currentDocument->pages[pageIndex()];
    if (page.regions.empty()) {
        const auto text = page.evaluable ? L"در این صفحه ناحیه‌ای علامت‌گذاری نشد." : L"برای مقایسهٔ ناحیه‌ای دادهٔ کافی نبود.";
        const auto row = static_cast<int>(SendMessageW(findingsList, LB_ADDSTRING, 0, LPARAM(text)));
        if (row >= 0) SendMessageW(findingsList, LB_SETITEMDATA, WPARAM(row), LPARAM(-1));
        EnableWindow(findingsList, FALSE);
    } else {
        EnableWindow(findingsList, TRUE);
        for (std::size_t i = 0; i < page.regions.size(); ++i) {
            const auto label = findingLabel(page.regions[i], i);
            const auto row = static_cast<int>(SendMessageW(findingsList, LB_ADDSTRING, 0, LPARAM(label.c_str())));
            if (row >= 0) SendMessageW(findingsList, LB_SETITEMDATA, WPARAM(row), LPARAM(i));
        }
        SendMessageW(findingsList, LB_SETCURSEL, 0, 0);
        selectedFinding = 0;
    }
    InvalidateRect(window, nullptr, TRUE);
}

void appendLocalizedNotes(std::wstring& text, const std::vector<std::string>& notes, std::size_t maximum) {
    std::size_t count = 0;
    for (const auto& note : notes) {
        if (count++ >= maximum) break;
        text += L"\r\n• " + wstr(sy::localizeNote(note));
    }
}

void show(HWND window) {
    if (trainingMode) { showTraining(window); return; }
    if (!currentDocument || pageIndex() >= currentDocument->pages.size()) {
        SetWindowTextW(fileInfo, L"یک تصویر یا سند را انتخاب کنید. تحلیل روی همین دستگاه انجام می‌شود.");
        SetWindowTextW(riskSummary, L"پس از تحلیل، سرنخ‌های ناحیه‌ای خلاصه می‌شوند.\r\nاین خلاصه احتمال جعلیت نیست.");
        SetWindowTextW(detail, L"پس از پایان تحلیل، یافته‌های فنی، محدودهٔ آن‌ها و توضیح فارسی در این بخش نمایش داده می‌شود.\r\n\r\nهیچ نشانگری به‌تنهایی حکم اصالت یا جعل نیست.");
        return;
    }
    const auto index = pageIndex();
    const auto& page = currentDocument->pages[index];
    const auto& assessment = documentAssessment;
    const auto filename = currentPath.filename().wstring();
    const auto info = L"پرونده: " + filename + L"\r\nقالب: " + wstr(currentDocument->format) +
                      L"  ·  صفحه: " + number(index + 1) + L" از " + number(currentDocument->pages.size());
    SetWindowTextW(fileInfo, info.c_str());

    const auto riskText = wstr(assessment.label) + L"\r\nناحیه: " + number(assessment.localizedFindingCount) +
        L"  ·  خانواده: " + number(assessment.methodFamilyCount) + L"\r\nاحتمال جعلیت محاسبه نمی‌شود";
    SetWindowTextW(riskSummary, riskText.c_str());

    std::wstring body;
    const bool barcodeDecoded = std::any_of(page.notes.begin(), page.notes.end(), [](const auto& note) {
        return note.rfind("ZXing QR/barcode symbol decoded", 0) == 0;
    });
    if (selectedFinding >= 0 && static_cast<std::size_t>(selectedFinding) < page.regions.size()) {
        const auto& region = page.regions[static_cast<std::size_t>(selectedFinding)];
        const auto explanation = sy::describeFinding(region);
        body = wstr(explanation.title) + L"\r\n\r\nشرح: " + wstr(explanation.explanation) +
               L"\r\n\r\nمحدودیت: " + wstr(explanation.caution) +
               L"\r\n\r\nمحدوده: ستون " + number(region.x) + L"، ردیف " + number(region.y) +
               L"، پهنا " + number(region.w) + L" و ارتفاع " + number(region.h) + L" پیکسل" +
               L"\r\nشناسهٔ موتور: " + wstr(region.engine);
        if (region.engine != "exact-copy" && region.engine != "zxing-barcode") {
            std::ostringstream raw;
            raw.setf(std::ios::fixed);
            raw.precision(3);
            raw << region.signal;
            body += L"\r\nمقدار سیگنال خام: " + wstr(raw.str()) + L" (بی‌واحد؛ احتمال جعل نیست)";
        }
        appendLocalizedNotes(body, page.notes, region.engine == "zxing-barcode" ? 64 : 12);
        body += L"\r\n\r\nارزیابی کلی سند: " + wstr(assessment.label) + L"\r\n" + wstr(assessment.explanation) +
                L"\r\nاین خلاصه گسترهٔ سرنخ‌ها را می‌سنجد؛ احتمال جعلیت نیست.";
    } else {
        body = page.evaluable
            ? L"در این صفحه ناحیه‌ای از آستانه‌های فعلی عبور نکرد. این نتیجه، نبود دستکاری را ثابت نمی‌کند."
            : L"برای مقایسهٔ ناحیه‌ای دادهٔ کافی در دسترس نبود. تصویر کم‌وضوح یا محتوای یکنواخت ممکن است قابل ارزیابی نباشد.";
        body += L"\r\n\r\nارزیابی کلی سند: " + wstr(assessment.label) + L"\r\n" + wstr(assessment.explanation) +
                L"\r\nسرنخ‌های علامت‌خورده: " + number(assessment.localizedFindingCount) + L" ناحیه از " +
                number(currentDocument->pages.size()) + L" صفحه. این عدد احتمال جعل یا درصد جعلیت نیست.";
        appendLocalizedNotes(body, page.notes, 5);
    }
    SetWindowTextW(detail, body.c_str());
    SendMessageW(detail, EM_SETSEL, 0, 0);
    SendMessageW(detail, EM_SCROLLCARET, 0, 0);

    std::wstring statusText = page.evaluable
        ? L"تحلیل صفحه انجام شد  ·  نشانگرهای فنی: " + number(page.regions.size())
        : barcodeDecoded
            ? L"کد QR/بارکد رمزگشایی شد  ·  دادهٔ کافی برای مقایسهٔ پیکسلی نبود."
            : L"دادهٔ کافی برای مقایسهٔ ناحیه‌ای این صفحه موجود نبود.";
    statusText += L"  ·  نتیجه، حکم قطعی نیست.";
    SetWindowTextW(footerStatus, statusText.c_str());
    InvalidateRect(window, nullptr, TRUE);
}

void start(HWND window) {
    auto path = file(window, false);
    if (path.empty()) return;
    busy = true;
    analysisStop = std::stop_source{};
    currentDocument.reset();
    documentAssessment = {};
    currentPath.clear();
    SetWindowTextW(riskSummary, L"در حال تحلیل سند…\r\nدرصد جعلیت محاسبه نمی‌شود");
    previewBgra.clear();
    trainingRegionsByPage.clear();
    trainingLabelsByPage.clear();
    drawingRegion = selectingRegion = keyboardRegionMode = panning = false;
    resetView(window);
    for (auto h : {zoomOutBtn, zoomInBtn, zoomFitBtn, zoomActualBtn}) EnableWindow(h, FALSE);
    SendMessageW(findingsList, LB_RESETCONTENT, 0, 0);
    SetWindowTextW(openBtn, L"لغو تحلیل");
    EnableWindow(openBtn, TRUE);
    EnableWindow(saveBtn, FALSE);
    EnableWindow(combo, FALSE);
    EnableWindow(overlay, FALSE);
    EnableWindow(trainingLabel, FALSE);
    EnableWindow(trainingRegionBtn, FALSE);
    EnableWindow(trainingUndoBtn, FALSE);
    EnableWindow(trainingSaveBtn, FALSE);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    SetWindowTextW(fileInfo, L"در حال خواندن نسخهٔ اصلی فایل…");
    SetWindowTextW(detail, L"تحلیل در پردازهٔ جداگانه و با محدودیت منابع انجام می‌شود.");
    SetWindowTextW(footerStatus, L"در حال آماده‌سازی تحلیل…");
    InvalidateRect(window, nullptr, TRUE);
    try {
        std::thread([window, path = std::move(path), token = analysisStop.get_token()] {
            auto outcome = std::make_unique<Outcome>();
            outcome->path = path;
            try {
                struct Apartment {
                    Apartment() { winrt::init_apartment(); }
                    ~Apartment() { winrt::uninit_apartment(); }
                } apartment;
                sy::AnalysisControl control{token, [window](unsigned completed, unsigned total) {
                    PostMessageW(window, PROGRESS, WPARAM(completed), LPARAM(total));
                }};
                outcome->doc = std::make_unique<sy::Document>(
                    sy::inspectIsolated(path, appdir() / L"tessdata", {}, control));
            } catch (const sy::AnalysisCancelled&) {
                outcome->error = L"تحلیل لغو شد؛ نتیجهٔ ناقص ذخیره نمی‌شود.";
            } catch (const winrt::hresult_error& error) {
                outcome->error = std::wstring(L"تحلیل انجام نشد: ") + error.message().c_str();
            } catch (const std::exception& error) {
                outcome->error = std::wstring(L"تحلیل انجام نشد: ") + wstr(error.what());
            } catch (...) {
                outcome->error = L"خطای پیش‌بینی‌نشده هنگام تحلیل.";
            }
            auto raw = outcome.release();
            if (!PostMessageW(window, DONE, 0, reinterpret_cast<LPARAM>(raw))) delete raw;
        }).detach();
    } catch (const std::exception& error) {
        busy = false;
        SetWindowTextW(openBtn, L"انتخاب تصویر یا سند…");
        EnableWindow(openBtn, TRUE);
        EnableWindow(overlay, TRUE);
        if (trainingMode) showTraining(window);
        SetWindowTextW(footerStatus, (std::wstring(L"شروع تحلیل ممکن نشد: ") + wstr(error.what())).c_str());
    }
}

void cancelAnalysis() {
    if (busy) {
        analysisStop.request_stop();
        EnableWindow(openBtn, FALSE);
        SetWindowTextW(footerStatus, L"درخواست لغو ثبت شد؛ تحلیل در نخستین نقطهٔ امن متوقف می‌شود.");
    }
}

void drawCard(HDC dc, const RECT& rect) {
    HGDIOBJ oldBrush = SelectObject(dc, cardBrush);
    HPEN pen = CreatePen(PS_SOLID, 1, PANEL_BORDER);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, scale(10), scale(10));
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
}

bool drawActionButton(const DRAWITEMSTRUCT& item) {
    if (item.CtlType != ODT_BUTTON) return false;
    const int id = static_cast<int>(item.CtlID);
    const bool primary = id == OPEN || id == TRAIN_SAVE;
    const bool blue = id == SAVE;
    const bool destructive = id == TRAIN_REGION && drawingRegion;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    COLORREF fill = primary ? PRIMARY_COLOR : (destructive ? TRAINING_COLOR : RGB(255, 255, 255));
    COLORREF edge = primary ? PRIMARY_COLOR : (blue ? SECONDARY_COLOR : PANEL_BORDER);
    COLORREF ink = (primary || destructive) ? RGB(255, 255, 255) : (blue ? SECONDARY_COLOR : PRIMARY_TEXT);
    if (disabled) { fill = RGB(241, 244, 247); edge = PANEL_BORDER; ink = MUTED_TEXT; }
    else if (pressed && (primary || destructive)) fill = RGB(19, 45, 76);
    else if (pressed && blue) fill = RGB(231, 240, 250);
    else if (item.itemState & ODS_HOTLIGHT) fill = primary ? RGB(39, 74, 119) : RGB(238, 245, 252);
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, scale(1), edge);
    HGDIOBJ oldBrush = SelectObject(item.hDC, brush);
    HGDIOBJ oldPen = SelectObject(item.hDC, pen);
    RECT face = item.rcItem;
    InflateRect(&face, -scale(1), -scale(1));
    RoundRect(item.hDC, face.left, face.top, face.right, face.bottom, scale(9), scale(9));
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, ink);
    HGDIOBJ oldFont = SelectObject(item.hDC, bodyFont);
    std::wstring text(static_cast<std::size_t>(std::max(0, GetWindowTextLengthW(item.hwndItem))) + 1, L'\0');
    const int count = GetWindowTextW(item.hwndItem, text.data(), static_cast<int>(text.size()));
    text.resize(static_cast<std::size_t>(std::max(0, count)));
    RECT label = face;
    InflateRect(&label, -scale(8), -scale(3));
    DrawTextW(item.hDC, text.c_str(), static_cast<int>(text.size()), &label,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX | DT_RTLREADING);
    SelectObject(item.hDC, oldFont);
    if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT)) {
        RECT focus = face;
        InflateRect(&focus, -scale(4), -scale(4));
        DrawFocusRect(item.hDC, &focus);
    }
    SelectObject(item.hDC, oldPen);
    SelectObject(item.hDC, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
    return true;
}

RECT previewViewportRect(HWND window) {
    const auto canvas = canvasRect(window);
    const int inset = scale(18);
    return RECT{canvas.left + inset, canvas.top + scale(50),
                canvas.right - inset, canvas.bottom - scale(44)};
}

RECT fitPreviewRect(HWND window, const sy::Image& image) {
    const auto area = previewViewportRect(window);
    if (image.w <= 0 || image.h <= 0 || area.right <= area.left || area.bottom <= area.top) return RECT{};
    const double ratio = std::min(double(area.right - area.left) / image.w,
                                  double(area.bottom - area.top) / image.h);
    const int width = std::max(1, int(std::floor(image.w * ratio)));
    const int height = std::max(1, int(std::floor(image.h * ratio)));
    const int left = area.left + (area.right - area.left - width) / 2;
    const int top = area.top + (area.bottom - area.top - height) / 2;
    return RECT{left, top, left + width, top + height};
}

RECT previewRect(HWND window, const sy::Image& image) {
    const auto base = fitPreviewRect(window, image);
    if (base.right <= base.left || base.bottom <= base.top) return RECT{};
    const int width = std::max(1, int(std::lround((base.right - base.left) * zoomFactor)));
    const int height = std::max(1, int(std::lround((base.bottom - base.top) * zoomFactor)));
    const double centerX = (base.left + base.right) / 2.0 + MulDiv(int(std::lround(panX)), int(currentDpi), 96);
    const double centerY = (base.top + base.bottom) / 2.0 + MulDiv(int(std::lround(panY)), int(currentDpi), 96);
    const int left = int(std::lround(centerX - width / 2.0));
    const int top = int(std::lround(centerY - height / 2.0));
    return RECT{left, top, left + width, top + height};
}

void clampPan(HWND window, const sy::Image& image) {
    const auto base = fitPreviewRect(window, image);
    const auto area = previewViewportRect(window);
    if (base.right <= base.left || area.right <= area.left) { panX = panY = 0; return; }
    const double width = (base.right - base.left) * zoomFactor;
    const double height = (base.bottom - base.top) * zoomFactor;
    const double maxX = std::max(0.0, (width - (area.right - area.left)) / 2.0 + scale(24));
    const double maxY = std::max(0.0, (height - (area.bottom - area.top)) / 2.0 + scale(24));
    const double dpiScale = double(currentDpi) / 96.0;
    panX = std::clamp(panX, -maxX / dpiScale, maxX / dpiScale);
    panY = std::clamp(panY, -maxY / dpiScale, maxY / dpiScale);
}

void updateZoomLabel() {
    if (!zoomLabel) return;
    std::wostringstream label;
    label.setf(std::ios::fixed);
    label.precision(1);
    label << zoomFactor << L"×";
    const auto localized = faDigits(label.str());
    SetWindowTextW(zoomLabel, localized.c_str());
}

void resetView(HWND window) {
    zoomFactor = 1.0;
    panX = panY = 0.0;
    updateZoomLabel();
    if (window) InvalidateRect(window, nullptr, FALSE);
}

void zoomAt(HWND window, double nextZoom, POINT anchor) {
    if (!currentDocument || pageIndex() >= currentDocument->previews.size()) return;
    nextZoom = std::clamp(nextZoom, 0.5, 8.0);
    const auto area = previewViewportRect(window);
    const double centerX = (area.left + area.right) / 2.0;
    const double centerY = (area.top + area.bottom) / 2.0;
    const double oldPanX = MulDiv(int(std::lround(panX)), int(currentDpi), 96);
    const double oldPanY = MulDiv(int(std::lround(panY)), int(currentDpi), 96);
    const double ratio = nextZoom / zoomFactor;
    const double relativeX = anchor.x - centerX;
    const double relativeY = anchor.y - centerY;
    const double newPanX = relativeX - (relativeX - oldPanX) * ratio;
    const double newPanY = relativeY - (relativeY - oldPanY) * ratio;
    zoomFactor = nextZoom;
    panX = newPanX * 96.0 / currentDpi;
    panY = newPanY * 96.0 / currentDpi;
    const auto& image = currentDocument->previews[pageIndex()];
    clampPan(window, image);
    updateZoomLabel();
    InvalidateRect(window, nullptr, FALSE);
}

void zoomFromCenter(HWND window, double nextZoom) {
    const auto area = previewViewportRect(window);
    POINT center{(area.left + area.right) / 2, (area.top + area.bottom) / 2};
    zoomAt(window, nextZoom, center);
}

void setPreviewOneToOne(HWND window) {
    if (!currentDocument || pageIndex() >= currentDocument->previews.size()) return;
    const auto& image = currentDocument->previews[pageIndex()];
    const auto base = fitPreviewRect(window, image);
    if (base.right <= base.left || base.bottom <= base.top) return;
    const double fitScale = std::min(double(base.right - base.left) / image.w,
                                     double(base.bottom - base.top) / image.h);
    zoomFromCenter(window, std::clamp(1.0 / fitScale, 0.5, 8.0));
}

RECT visiblePreviewRect(HWND window, const sy::Image& image) {
    RECT visible{};
    const auto target = previewRect(window, image);
    const auto viewport = previewViewportRect(window);
    IntersectRect(&visible, &target, &viewport);
    return visible;
}

int findingAtPoint(HWND window, POINT point) {
    if (!currentDocument || pageIndex() >= currentDocument->pages.size() ||
        pageIndex() >= currentDocument->previews.size()) return -1;
    const auto& page = currentDocument->pages[pageIndex()];
    const auto& image = currentDocument->previews[pageIndex()];
    const auto target = previewRect(window, image);
    if (target.right <= target.left || target.bottom <= target.top || !PtInRect(&target, point)) return -1;
    const int sourceX = int(double(point.x - target.left) * page.width / (target.right - target.left));
    const int sourceY = int(double(point.y - target.top) * page.height / (target.bottom - target.top));
    for (std::size_t i = page.regions.size(); i > 0; --i) {
        const auto& region = page.regions[i - 1];
        if (sourceX >= region.x && sourceX < region.x + region.w &&
            sourceY >= region.y && sourceY < region.y + region.h)
            return static_cast<int>(i - 1);
    }
    return -1;
}

POINT clampPoint(POINT point, const RECT& rect) {
    point.x = std::clamp(point.x, rect.left, std::max(rect.left, rect.right - 1));
    point.y = std::clamp(point.y, rect.top, std::max(rect.top, rect.bottom - 1));
    return point;
}

void commitTrainingRegion(HWND window) {
    if (!currentDocument || pageIndex() >= currentDocument->pages.size() ||
        pageIndex() >= currentDocument->previews.size()) return;
    const auto visible = visiblePreviewRect(window, currentDocument->previews[pageIndex()]);
    const auto target = previewRect(window, currentDocument->previews[pageIndex()]);
    RECT selection{std::min(dragStart.x, dragCurrent.x), std::min(dragStart.y, dragCurrent.y),
                   std::max(dragStart.x, dragCurrent.x), std::max(dragStart.y, dragCurrent.y)};
    IntersectRect(&selection, &selection, &visible);
    if (selection.right - selection.left < scale(8) || selection.bottom - selection.top < scale(8) ||
        target.right <= target.left || target.bottom <= target.top) return;
    const auto& page = currentDocument->pages[pageIndex()];
    const int left = std::clamp(int(std::lround(double(selection.left - target.left) * page.width / (target.right - target.left))), 0, page.width);
    const int top = std::clamp(int(std::lround(double(selection.top - target.top) * page.height / (target.bottom - target.top))), 0, page.height);
    const int right = std::clamp(int(std::lround(double(selection.right - target.left) * page.width / (target.right - target.left))), 0, page.width);
    const int bottom = std::clamp(int(std::lround(double(selection.bottom - target.top) * page.height / (target.bottom - target.top))), 0, page.height);
    if (right <= left || bottom <= top) return;
    auto& regions = currentTrainingRegions();
    if (regions.size() >= 128) {
        MessageBoxW(window, L"برای هر صفحه حداکثر ۱۲۸ ناحیه ثبت می‌شود.", L"سقف ناحیه‌ها", MB_OK | MB_ICONWARNING);
        return;
    }
    regions.push_back({left, top, right - left, bottom - top, "training-region", 0.0});
}

void beginKeyboardRegion(HWND window) {
    if (!currentDocument || pageIndex() >= currentDocument->previews.size()) return;
    const auto visible = visiblePreviewRect(window, currentDocument->previews[pageIndex()]);
    if (visible.right <= visible.left || visible.bottom <= visible.top) return;
    const int visibleWidth = static_cast<int>(visible.right - visible.left);
    const int visibleHeight = static_cast<int>(visible.bottom - visible.top);
    const int width = std::min(scale(96), std::max(scale(8), visibleWidth / 4));
    const int height = std::min(scale(64), std::max(scale(8), visibleHeight / 4));
    const int centerX = (visible.left + visible.right) / 2;
    const int centerY = (visible.top + visible.bottom) / 2;
    dragStart = clampPoint(POINT{centerX - width / 2, centerY - height / 2}, visible);
    dragCurrent = clampPoint(POINT{centerX + width / 2, centerY + height / 2}, visible);
    keyboardRegionMode = true;
    SetFocus(window);
    InvalidateRect(window, nullptr, FALSE);
}

LRESULT CALLBACK proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        mainWindow = window;
        SetMenu(window, createAppMenu());
        currentDpi = dpiForWindow(window);
        backgroundBrush = CreateSolidBrush(APP_BACKGROUND);
        cardBrush = CreateSolidBrush(RGB(255, 255, 255));
        infoBrush = CreateSolidBrush(RGB(231, 240, 250));
        warningBrush = CreateSolidBrush(RGB(255, 247, 221));
        multiBrush = CreateSolidBrush(RGB(254, 237, 237));
        addPrivateFonts();
        assignFonts();

        openBtn = control(window, L"BUTTON", L"انتخاب تصویر یا سند…",
                          BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, OPEN);
        saveBtn = control(window, L"BUTTON", L"ذخیرهٔ گزارش…",
                          BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, SAVE);
        trainingBtn = control(window, L"BUTTON", L"آموزش و توسعه",
                              BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, TRAINING);
        headerTitle = control(window, L"STATIC", L"سندیار | میز تحلیل تصویر",
                              SS_RIGHT | SS_NOPREFIX, 0, WS_EX_RTLREADING, titleFont);
        headerSubtitle = control(window, L"STATIC",
                                 L"پردازش محلی و آفلاین  ·  گزارش همراه منشأ و محدودیت هر شاخص",
                                 SS_RIGHT | SS_NOPREFIX, 0, WS_EX_RTLREADING);
        combo = control(window, L"COMBOBOX", L"",
                        CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, PAGE,
                        WS_EX_RTLREADING | WS_EX_RIGHT);
        overlay = control(window, L"BUTTON", L"نمایش کادرهای نشانگر فنی",
                          BS_AUTOCHECKBOX | WS_TABSTOP, OVERLAY,
                          WS_EX_RTLREADING | WS_EX_RIGHT);
        SendMessageW(overlay, BM_SETCHECK, BST_CHECKED, 0);
        barcodeReport = control(window, L"BUTTON", L"افزودن متن/هش QR و بارکد (حساس)",
                                BS_AUTOCHECKBOX | WS_TABSTOP, BARCODE_REPORT,
                                WS_EX_RTLREADING | WS_EX_RIGHT);
        zoomOutBtn = control(window, L"BUTTON", L"کوچک‌تر",
                             BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, ZOOM_OUT);
        zoomInBtn = control(window, L"BUTTON", L"بزرگ‌تر",
                            BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, ZOOM_IN);
        zoomFitBtn = control(window, L"BUTTON", L"متناسب",
                             BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, ZOOM_FIT);
        zoomActualBtn = control(window, L"BUTTON", L"۱:۱ پیش‌نمایش",
                                BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, ZOOM_ACTUAL);
        zoomLabel = control(window, L"STATIC", L"۱×",
                            SS_CENTER | SS_NOPREFIX, 0, WS_EX_RTLREADING);
        trainingLabel = control(window, L"COMBOBOX", L"",
                                CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, TRAIN_LABEL,
                                WS_EX_RTLREADING | WS_EX_RIGHT);
        SendMessageW(trainingLabel, CB_ADDSTRING, 0, LPARAM(L"سند دستکاری‌شده"));
        SendMessageW(trainingLabel, CB_ADDSTRING, 0, LPARAM(L"سند سالم"));
        SendMessageW(trainingLabel, CB_ADDSTRING, 0, LPARAM(L"نامشخص / نیازمند بررسی"));
        SendMessageW(trainingLabel, CB_SETCURSEL, 2, 0);
        SendMessageW(combo, CB_SETITEMHEIGHT, WPARAM(-1), LPARAM(scale(32)));
        SendMessageW(combo, CB_SETITEMHEIGHT, 0, LPARAM(scale(32)));
        SendMessageW(trainingLabel, CB_SETITEMHEIGHT, WPARAM(-1), LPARAM(scale(36)));
        SendMessageW(trainingLabel, CB_SETITEMHEIGHT, 0, LPARAM(scale(36)));
        for (auto h : {zoomOutBtn, zoomInBtn, zoomFitBtn, zoomActualBtn}) EnableWindow(h, FALSE);
        trainingRegionBtn = control(window, L"BUTTON", L"رسم کادر ناحیهٔ دستکاری",
                                    BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, TRAIN_REGION);
        trainingUndoBtn = control(window, L"BUTTON", L"حذف آخرین کادر",
                                  BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, TRAIN_UNDO);
        trainingSetBtn = control(window, L"BUTTON", L"انتخاب فایل مجموعهٔ محلی…",
                                 BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, TRAIN_SET);
        trainingSaveBtn = control(window, L"BUTTON", L"ثبت برچسب این صفحه",
                                  BS_OWNERDRAW | BS_NOTIFY | WS_TABSTOP, TRAIN_SAVE);
        EnableWindow(saveBtn, FALSE);
        EnableWindow(combo, FALSE);

        fileInfo = control(window, L"STATIC", L"یک تصویر یا سند را انتخاب کنید. تحلیل روی همین دستگاه انجام می‌شود.",
                           SS_RIGHT | SS_NOPREFIX | SS_EDITCONTROL, 0, WS_EX_RTLREADING);
        riskSummary = control(window, L"STATIC", L"پس از تحلیل، گسترهٔ سرنخ‌های ناحیه‌ای در این بخش نمایش داده می‌شود.",
                              SS_RIGHT | SS_NOPREFIX | SS_EDITCONTROL, RISK_SUMMARY, WS_EX_RTLREADING);
        findingHeading = control(window, L"STATIC", L"یافته‌های فنی",
                                 SS_RIGHT | SS_NOPREFIX, 0, WS_EX_RTLREADING, headingFont);
        findingsList = control(window, L"LISTBOX", L"",
                               LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_TABSTOP,
                               FINDINGS, WS_EX_RTLREADING | WS_EX_RIGHT);
        detailHeading = control(window, L"STATIC", L"شرح و محدودیت",
                                SS_RIGHT | SS_NOPREFIX, 0, WS_EX_RTLREADING, headingFont);
        detail = control(window, L"EDIT",
                         L"پس از پایان تحلیل، یافته‌های فنی، محدودهٔ آن‌ها و توضیح فارسی در این بخش نمایش داده می‌شود.\r\n\r\nهیچ نشانگری به‌تنهایی حکم اصالت یا جعل نیست.",
                         ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | ES_RIGHT | WS_TABSTOP,
                         0, WS_EX_CLIENTEDGE | WS_EX_RTLREADING | WS_EX_RIGHT);
        footerStatus = control(window, L"STATIC", L"آمادهٔ بررسی محلی",
                               SS_RIGHT | SS_NOPREFIX, 0, WS_EX_RTLREADING);
        canvasNote = control(window, L"STATIC",
                              L"زوم: چرخ ماوس یا Ctrl+±  ·  جابه‌جایی: کشیدن تصویر یا ←↑↓→  ·  Ctrl+0: تناسب با قاب  ·  پیش‌نمایش محدودشده",
                             SS_RIGHT | SS_NOPREFIX, 0, WS_EX_RTLREADING);
        SendMessageW(findingsList, LB_SETITEMHEIGHT, 0, LPARAM(scale(46)));
        layout(window);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto minimum = reinterpret_cast<MINMAXINFO*>(lParam);
        minimum->ptMinTrackSize = {scale(1040), scale(680)};
        return 0;
    }
    case WM_SIZE:
        if (drawingRegion || selectingRegion || panning) {
            const bool editingRegion = drawingRegion || selectingRegion;
            drawingRegion = selectingRegion = keyboardRegionMode = false;
            panning = false;
            if (GetCapture() == window) ReleaseCapture();
            if (editingRegion) SetWindowTextW(footerStatus, L"به‌دلیل تغییر اندازهٔ پنجره، کادرِ ناتمام لغو شد.");
        }
        layout(window);
        if (currentDocument && pageIndex() < currentDocument->previews.size())
            clampPan(window, currentDocument->previews[pageIndex()]);
        return 0;
    case WM_DPICHANGED: {
        if (drawingRegion || selectingRegion || panning) {
            const bool editingRegion = drawingRegion || selectingRegion;
            drawingRegion = selectingRegion = keyboardRegionMode = false;
            panning = false;
            if (GetCapture() == window) ReleaseCapture();
            if (editingRegion) SetWindowTextW(footerStatus, L"به‌دلیل تغییر مقیاس نمایش، کادرِ ناتمام لغو شد.");
        }
        currentDpi = LOWORD(wParam);
        const auto suggested = reinterpret_cast<RECT*>(lParam);
        SetWindowPos(window, nullptr, suggested->left, suggested->top,
                     suggested->right - suggested->left, suggested->bottom - suggested->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        assignFonts();
        SendMessageW(findingsList, LB_SETITEMHEIGHT, 0, LPARAM(scale(46)));
        SendMessageW(combo, CB_SETITEMHEIGHT, WPARAM(-1), LPARAM(scale(32)));
        SendMessageW(combo, CB_SETITEMHEIGHT, 0, LPARAM(scale(32)));
        SendMessageW(trainingLabel, CB_SETITEMHEIGHT, WPARAM(-1), LPARAM(scale(36)));
        SendMessageW(trainingLabel, CB_SETITEMHEIGHT, 0, LPARAM(scale(36)));
        layout(window);
        if (currentDocument && pageIndex() < currentDocument->previews.size())
            clampPan(window, currentDocument->previews[pageIndex()]);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        const auto hdc = reinterpret_cast<HDC>(wParam);
        const auto controlWindow = reinterpret_cast<HWND>(lParam);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, PRIMARY_TEXT);
        if (controlWindow == riskSummary && currentDocument) {
            if (documentAssessment.methodFamilyCount == 0) {
                SetTextColor(hdc, INFO_TEXT);
                SetBkMode(hdc, OPAQUE);
                return reinterpret_cast<LRESULT>(infoBrush);
            }
            if (documentAssessment.methodFamilyCount == 1) {
                SetTextColor(hdc, WARNING_TEXT);
                SetBkMode(hdc, OPAQUE);
                return reinterpret_cast<LRESULT>(warningBrush);
            }
            SetTextColor(hdc, MULTI_TEXT);
            SetBkMode(hdc, OPAQUE);
            return reinterpret_cast<LRESULT>(multiBrush);
        }
        if (controlWindow == headerSubtitle || controlWindow == canvasNote || controlWindow == footerStatus)
            SetTextColor(hdc, MUTED_TEXT);
        return reinterpret_cast<LRESULT>(cardBrush);
    }
    case WM_CTLCOLOREDIT: {
        const auto hdc = reinterpret_cast<HDC>(wParam);
        SetTextColor(hdc, PRIMARY_TEXT);
        SetBkColor(hdc, RGB(255, 255, 255));
        return reinterpret_cast<LRESULT>(cardBrush);
    }
    case WM_CTLCOLORLISTBOX: {
        const auto hdc = reinterpret_cast<HDC>(wParam);
        SetTextColor(hdc, PRIMARY_TEXT);
        SetBkColor(hdc, RGB(255, 255, 255));
        return reinterpret_cast<LRESULT>(cardBrush);
    }
    case WM_DRAWITEM:
        if (lParam && drawActionButton(*reinterpret_cast<const DRAWITEMSTRUCT*>(lParam))) return TRUE;
        break;
    case WM_MOUSEWHEEL: {
        if (!currentDocument || pageIndex() >= currentDocument->previews.size()) return 0;
        if (drawingRegion || selectingRegion) return 0;
        POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(window, &point);
        const auto viewport = previewViewportRect(window);
        if (!PtInRect(&viewport, point)) return 0;
        const int steps = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
        if (steps) zoomAt(window, zoomFactor * std::pow(1.25, steps), point);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (!currentDocument || pageIndex() >= currentDocument->previews.size()) break;
        POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        const auto& image = currentDocument->previews[pageIndex()];
        const auto visible = visiblePreviewRect(window, image);
        if (!PtInRect(&visible, point)) break;
        SetFocus(window);
        if (trainingMode && drawingRegion && SendMessageW(trainingLabel, CB_GETCURSEL, 0, 0) == 0) {
            keyboardRegionMode = false;
            selectingRegion = true;
            dragStart = dragCurrent = point;
            SetCapture(window);
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        if (!trainingMode && SendMessageW(overlay, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            const int hit = findingAtPoint(window, point);
            if (hit >= 0) {
                selectedFinding = hit;
                SendMessageW(findingsList, LB_SETCURSEL, WPARAM(hit), 0);
                show(window);
                return 0;
            }
        }
        if (zoomFactor > 1.001) {
            panning = true;
            SetFocus(window);
            lastPointer = point;
            SetCapture(window);
            SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
            return 0;
        }
        break;
    }
    case WM_MOUSEMOVE: {
        POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        if (panning && currentDocument && pageIndex() < currentDocument->previews.size()) {
            panX += double(point.x - lastPointer.x) * 96.0 / currentDpi;
            panY += double(point.y - lastPointer.y) * 96.0 / currentDpi;
            lastPointer = point;
            clampPan(window, currentDocument->previews[pageIndex()]);
            SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        if (selectingRegion && currentDocument && pageIndex() < currentDocument->previews.size()) {
            dragCurrent = clampPoint(point, visiblePreviewRect(window, currentDocument->previews[pageIndex()]));
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        break;
    }
    case WM_LBUTTONUP:
        if (selectingRegion) {
            if (currentDocument && pageIndex() < currentDocument->previews.size())
                dragCurrent = clampPoint(POINT{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)},
                                         visiblePreviewRect(window, currentDocument->previews[pageIndex()]));
            commitTrainingRegion(window);
            selectingRegion = false;
            drawingRegion = false;
            keyboardRegionMode = false;
            ReleaseCapture();
            showTraining(window);
            return 0;
        }
        if (panning) {
            panning = false;
            ReleaseCapture();
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
            return 0;
        }
        break;
    case WM_CAPTURECHANGED:
        if (reinterpret_cast<HWND>(lParam) != window) {
            if (selectingRegion) drawingRegion = keyboardRegionMode = false;
            panning = selectingRegion = false;
            if (trainingMode) showTraining(window);
        }
        return 0;
    case WM_CANCELMODE:
        if (drawingRegion || selectingRegion) SetWindowTextW(footerStatus, L"کادر ناتمام لغو شد.");
        panning = drawingRegion = selectingRegion = keyboardRegionMode = false;
        if (GetCapture() == window) ReleaseCapture();
        if (trainingMode) showTraining(window);
        return 0;
    case WM_KEYDOWN:
        if (keyboardRegionMode && drawingRegion && currentDocument && pageIndex() < currentDocument->previews.size()) {
            const auto visible = visiblePreviewRect(window, currentDocument->previews[pageIndex()]);
            const int step = (GetKeyState(VK_CONTROL) & 0x8000) ? scale(1) : scale(5);
            int dx = 0, dy = 0;
            if (wParam == VK_LEFT) dx = -step;
            else if (wParam == VK_RIGHT) dx = step;
            else if (wParam == VK_UP) dy = -step;
            else if (wParam == VK_DOWN) dy = step;
            else if (wParam == VK_RETURN) {
                commitTrainingRegion(window);
                drawingRegion = keyboardRegionMode = false;
                showTraining(window);
                SetWindowTextW(footerStatus, L"کادر آموزشی ثبت شد.");
                return 0;
            } else break;
            if (dx || dy) {
                if (GetKeyState(VK_SHIFT) & 0x8000) {
                    dragCurrent.x += dx;
                    dragCurrent.y += dy;
                    dragCurrent = clampPoint(dragCurrent, visible);
                } else {
                    dragStart.x += dx; dragStart.y += dy;
                    dragCurrent.x += dx; dragCurrent.y += dy;
                    dragStart = clampPoint(dragStart, visible);
                    dragCurrent = clampPoint(dragCurrent, visible);
                }
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
        } else if (zoomFactor > 1.001 && currentDocument && pageIndex() < currentDocument->previews.size()) {
            const int step = (GetKeyState(VK_CONTROL) & 0x8000) ? scale(5) : scale(24);
            if (wParam == VK_LEFT) panX += step * 96.0 / currentDpi;
            else if (wParam == VK_RIGHT) panX -= step * 96.0 / currentDpi;
            else if (wParam == VK_UP) panY += step * 96.0 / currentDpi;
            else if (wParam == VK_DOWN) panY -= step * 96.0 / currentDpi;
            else break;
            clampPan(window, currentDocument->previews[pageIndex()]);
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_COMMAND:
        if (HIWORD(wParam) == 0 || HIWORD(wParam) == 1) {
            switch (LOWORD(wParam)) {
            case MENU_OPEN: SendMessageW(window, WM_COMMAND, MAKEWPARAM(OPEN, 1), 0); return 0;
            case MENU_SAVE: SendMessageW(window, WM_COMMAND, MAKEWPARAM(SAVE, 1), 0); return 0;
            case MENU_CANCEL: SendMessageW(window, WM_COMMAND, MAKEWPARAM(CANCEL, 1), 0); return 0;
            case MENU_EXIT: DestroyWindow(window); return 0;
            case MENU_TRAINING: SendMessageW(window, WM_COMMAND, MAKEWPARAM(TRAINING, 1), 0); return 0;
            case MENU_ZOOM_IN: SendMessageW(window, WM_COMMAND, MAKEWPARAM(ZOOM_IN, 1), 0); return 0;
            case MENU_ZOOM_OUT: SendMessageW(window, WM_COMMAND, MAKEWPARAM(ZOOM_OUT, 1), 0); return 0;
            case MENU_ZOOM_FIT: SendMessageW(window, WM_COMMAND, MAKEWPARAM(ZOOM_FIT, 1), 0); return 0;
            case MENU_ZOOM_ACTUAL: SendMessageW(window, WM_COMMAND, MAKEWPARAM(ZOOM_ACTUAL, 1), 0); return 0;
            case MENU_HELP: showHelp(window); return 0;
            case MENU_ABOUT: showAbout(window); return 0;
            default: break;
            }
        }
        if (LOWORD(wParam) == TRAINING && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (busy) {
                SetWindowTextW(footerStatus, L"حالت آموزش پس از پایان تحلیل در دسترس است.");
            } else {
                setTrainingMode(window, !trainingMode);
            }
            return 0;
        }
        if (LOWORD(wParam) == ZOOM_IN && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (drawingRegion || selectingRegion) { SetWindowTextW(footerStatus, L"ابتدا کادر را ثبت یا لغو کنید، سپس زوم را تغییر دهید."); return 0; }
            zoomFromCenter(window, zoomFactor * 1.25); return 0;
        }
        if (LOWORD(wParam) == ZOOM_OUT && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (drawingRegion || selectingRegion) { SetWindowTextW(footerStatus, L"ابتدا کادر را ثبت یا لغو کنید، سپس زوم را تغییر دهید."); return 0; }
            zoomFromCenter(window, zoomFactor / 1.25); return 0;
        }
        if (LOWORD(wParam) == ZOOM_FIT && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (drawingRegion || selectingRegion) { SetWindowTextW(footerStatus, L"ابتدا کادر را ثبت یا لغو کنید، سپس زوم را تغییر دهید."); return 0; }
            resetView(window); return 0;
        }
        if (LOWORD(wParam) == ZOOM_ACTUAL && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (drawingRegion || selectingRegion) { SetWindowTextW(footerStatus, L"ابتدا کادر را ثبت یا لغو کنید، سپس زوم را تغییر دهید."); return 0; }
            setPreviewOneToOne(window); return 0;
        }
        if (LOWORD(wParam) == TRAIN_LABEL && HIWORD(wParam) == CBN_SELCHANGE) {
            if (currentDocument && pageIndex() < trainingLabelsByPage.size()) {
                const int selected = int(SendMessageW(trainingLabel, CB_GETCURSEL, 0, 0));
                if (selected >= 0 && selected <= 2) trainingLabelsByPage[pageIndex()] = selected;
                drawingRegion = keyboardRegionMode = false;
                showTraining(window);
            }
            return 0;
        }
        if (LOWORD(wParam) == TRAIN_REGION && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (!currentDocument) {
                MessageBoxW(window, L"ابتدا یک تصویر یا سند را باز کنید.", L"آموزش و توسعه", MB_OK | MB_ICONINFORMATION);
            } else {
                const int label = int(SendMessageW(trainingLabel, CB_GETCURSEL, 0, 0));
                if (label != 0) {
                    MessageBoxW(window, L"برای علامت‌گذاری قسمت‌های جعل، ابتدا برچسب «سند دستکاری‌شده» را انتخاب کنید.",
                                L"برچسب صفحه", MB_OK | MB_ICONINFORMATION);
                } else {
                    drawingRegion = !drawingRegion;
                    selectingRegion = false;
                    keyboardRegionMode = false;
                    if (drawingRegion) beginKeyboardRegion(window);
                    SetWindowTextW(footerStatus, drawingRegion
                        ? L"کادر نمونه آماده است: جهت‌ها برای جابه‌جایی، Shift+جهت برای تغییر اندازه، Enter برای ثبت، Esc برای لغو؛ با ماوس هم کادر بکشید."
                        : L"حالت کشیدن کادر لغو شد.");
                    showTraining(window);
                }
            }
            return 0;
        }
        if (LOWORD(wParam) == TRAIN_UNDO && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            auto& regions = currentTrainingRegions();
            if (!regions.empty()) regions.pop_back();
            showTraining(window);
            return 0;
        }
        if (LOWORD(wParam) == TRAIN_SET && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            const auto selected = chooseTrainingDataset(window);
            if (!selected.empty()) {
                trainingDatasetPath = selected;
                SetWindowTextW(footerStatus, L"فایل مجموعه انتخاب شد؛ نمونه‌ها به انتهای آن افزوده می‌شوند.");
                showTraining(window);
            }
            return 0;
        }
        if (LOWORD(wParam) == TRAIN_SAVE && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            saveTrainingRecord(window); return 0;
        }
        if (LOWORD(wParam) == OPEN && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (busy) cancelAnalysis(); else start(window);
            return 0;
        }
        if (LOWORD(wParam) == CANCEL) {
            if (drawingRegion || selectingRegion) {
                drawingRegion = selectingRegion = keyboardRegionMode = false;
                if (GetCapture() == window) ReleaseCapture();
                showTraining(window);
                SetWindowTextW(footerStatus, L"عملیات کشیدن کادر لغو شد.");
            } else cancelAnalysis();
            return 0;
        }
        if (LOWORD(wParam) == SAVE && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1) && currentDocument) {
            const auto path = file(window, true);
            if (!path.empty()) {
                try {
                    const bool includePayload = SendMessageW(barcodeReport, BM_GETCHECK, 0, 0) == BST_CHECKED;
                    sy::saveReport(path, sy::report(*currentDocument, includePayload));
                    MessageBoxW(window, L"گزارش HTML ذخیره شد.", L"سندیار", MB_OK | MB_ICONINFORMATION);
                } catch (const std::exception& error) {
                    const auto messageText = std::wstring(L"ذخیرهٔ گزارش انجام نشد:\r\n\r\n") + wstr(error.what());
                    MessageBoxW(window, messageText.c_str(), L"خطا در ذخیرهٔ گزارش", MB_OK | MB_ICONERROR);
                }
            }
            return 0;
        }
        if (LOWORD(wParam) == PAGE && HIWORD(wParam) == CBN_SELCHANGE) {
            selectedFinding = -1;
            drawingRegion = selectingRegion = keyboardRegionMode = panning = false;
            preparePreview();
            if (trainingMode) showTraining(window);
            else { populateFindings(window); show(window); }
            return 0;
        }
        if (LOWORD(wParam) == FINDINGS && HIWORD(wParam) == LBN_SELCHANGE) {
            const auto row = static_cast<int>(SendMessageW(findingsList, LB_GETCURSEL, 0, 0));
            const auto item = row < 0 ? LB_ERR : SendMessageW(findingsList, LB_GETITEMDATA, WPARAM(row), 0);
            selectedFinding = item == LB_ERR ? -1 : static_cast<int>(item);
            show(window);
            return 0;
        }
        if (LOWORD(wParam) == OVERLAY && HIWORD(wParam) == BN_CLICKED) {
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        break;
    case PROGRESS:
        if (busy && !analysisStop.stop_requested() && lParam > 0) {
            const auto completed = static_cast<unsigned long long>(wParam);
            const auto total = static_cast<unsigned long long>(lParam);
            auto text = L"صفحات تکمیل‌شده: " + number(completed) + L" از " + number(total) +
                        L"  (" + number(completed * 100 / total) + L"٪)";
            SetWindowTextW(footerStatus, text.c_str());
        }
        return 0;
    case DONE: {
        std::unique_ptr<Outcome> outcome(reinterpret_cast<Outcome*>(lParam));
        if (analysisStop.stop_requested()) {
            outcome->doc.reset();
            outcome->error = L"تحلیل لغو شد؛ نتیجهٔ ناقص ذخیره نمی‌شود.";
        }
        busy = false;
        SetWindowTextW(openBtn, L"انتخاب تصویر یا سند…");
        EnableWindow(openBtn, TRUE);
        EnableWindow(overlay, TRUE);
        if (!outcome->doc) {
            if (trainingMode) showTraining(window);
            SetWindowTextW(footerStatus, outcome->error.empty() ? L"تحلیل کامل نشد." : outcome->error.c_str());
            SetWindowTextW(fileInfo, L"فایل انتخاب‌شده کامل تحلیل نشد. فایل اصلی دست‌نخورده باقی ماند.");
            return 0;
        }
        currentDocument = std::move(outcome->doc);
        currentPath = std::move(outcome->path);
        documentAssessment = sy::assessScreening(currentDocument->pages);
        SendMessageW(combo, CB_RESETCONTENT, 0, 0);
        for (std::size_t i = 0; i < currentDocument->pages.size(); ++i) {
            const auto label = pageLabel(i);
            SendMessageW(combo, CB_ADDSTRING, 0, LPARAM(label.c_str()));
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
        EnableWindow(combo, TRUE);
        EnableWindow(saveBtn, TRUE);
        trainingRegionsByPage.assign(currentDocument->pages.size(), {});
        trainingLabelsByPage.assign(currentDocument->pages.size(), 2);
        preparePreview();
        if (trainingMode) showTraining(window);
        else { populateFindings(window); show(window); }
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);
        RECT client{};
        GetClientRect(window, &client);
        FillRect(dc, &client, backgroundBrush);

        const int margin = scale(18);
        const RECT header{margin, scale(10), client.right - margin, scale(104)};
        const auto canvas = canvasRect(window);
        const auto inspector = inspectorRect(window);
        const RECT footer{margin, client.bottom - scale(44), client.right - margin, client.bottom - scale(10)};
        drawCard(dc, header);
        drawCard(dc, canvas);
        drawCard(dc, inspector);
        drawCard(dc, footer);

        const auto previewArea = previewViewportRect(window);
        HBRUSH imageAreaBrush = CreateSolidBrush(CANVAS_COLOR);
        FillRect(dc, &previewArea, imageAreaBrush);
        DeleteObject(imageAreaBrush);

        if (currentDocument && pageIndex() < currentDocument->previews.size()) {
            const auto& image = currentDocument->previews[pageIndex()];
            const auto target = previewRect(window, image);
            if (!previewBgra.empty() && displayedPage == pageIndex() && target.right > target.left && target.bottom > target.top) {
                const int savedDc = SaveDC(dc);
                IntersectClipRect(dc, previewArea.left, previewArea.top, previewArea.right, previewArea.bottom);
                BITMAPINFO bitmap{};
                bitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                bitmap.bmiHeader.biWidth = image.w;
                bitmap.bmiHeader.biHeight = -image.h;
                bitmap.bmiHeader.biPlanes = 1;
                bitmap.bmiHeader.biBitCount = 32;
                bitmap.bmiHeader.biCompression = BI_RGB;
                SetStretchBltMode(dc, HALFTONE);
                StretchDIBits(dc, target.left, target.top, target.right - target.left, target.bottom - target.top,
                              0, 0, image.w, image.h, previewBgra.data(), &bitmap, DIB_RGB_COLORS, SRCCOPY);

                const auto& page = currentDocument->pages[pageIndex()];
                HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
                auto drawRegion = [&](const sy::Region& region, COLORREF color, int width, int style) {
                    HPEN pen = CreatePen(style, scale(width), color);
                    HGDIOBJ oldPen = SelectObject(dc, pen);
                    const int sourceWidth = std::max(1, page.width);
                    const int sourceHeight = std::max(1, page.height);
                    const int x1 = std::clamp(region.x, 0, sourceWidth);
                    const int y1 = std::clamp(region.y, 0, sourceHeight);
                    const int x2 = std::clamp(region.x + region.w, 0, sourceWidth);
                    const int y2 = std::clamp(region.y + region.h, 0, sourceHeight);
                    const int left = target.left + int(double(x1) * (target.right - target.left) / sourceWidth);
                    const int top = target.top + int(double(y1) * (target.bottom - target.top) / sourceHeight);
                    const int right = target.left + int(double(x2) * (target.right - target.left) / sourceWidth);
                    const int bottom = target.top + int(double(y2) * (target.bottom - target.top) / sourceHeight);
                    Rectangle(dc, left, top, right, bottom);
                    SelectObject(dc, oldPen);
                    DeleteObject(pen);
                };
                if (SendMessageW(overlay, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                    for (std::size_t i = 0; i < page.regions.size(); ++i) {
                        const auto& region = page.regions[i];
                        const bool selected = static_cast<int>(i) == selectedFinding;
                        const COLORREF color = selected ? SELECTED_COLOR
                            : region.engine == "noise-context-cluster" ? NOISE_CONTEXT_COLOR : MARK_COLOR;
                        drawRegion(region, color, selected ? 3 : 2, PS_SOLID);
                    }
                }
                if (trainingMode && pageIndex() < trainingRegionsByPage.size()) {
                    for (const auto& region : trainingRegionsByPage[pageIndex()])
                        drawRegion(region, TRAINING_COLOR, 3, PS_SOLID);
                    if (selectingRegion || keyboardRegionMode) {
                        RECT selection{std::min(dragStart.x, dragCurrent.x), std::min(dragStart.y, dragCurrent.y),
                                       std::max(dragStart.x, dragCurrent.x), std::max(dragStart.y, dragCurrent.y)};
                        HPEN pen = CreatePen(PS_DASH, scale(2), TRAINING_COLOR);
                        HGDIOBJ oldPen = SelectObject(dc, pen);
                        Rectangle(dc, selection.left, selection.top, selection.right, selection.bottom);
                        SelectObject(dc, oldPen);
                        DeleteObject(pen);
                    }
                }
                SelectObject(dc, oldBrush);
                if (savedDc) RestoreDC(dc, savedDc);
            }
        } else {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, MUTED_TEXT);
            HGDIOBJ oldFont = SelectObject(dc, headingFont);
            RECT empty = previewArea;
            DrawTextW(dc, L"برای آغاز، یک تصویر یا سند را انتخاب کنید", -1, &empty,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_RTLREADING);
            SelectObject(dc, oldFont);
        }
        EndPaint(window, &paint);
        return 0;
    }
    case WM_CLOSE:
        if (busy) {
            cancelAnalysis();
            return 0;
        }
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        DeleteObject(bodyFont);
        DeleteObject(smallFont);
        DeleteObject(headingFont);
        DeleteObject(titleFont);
        DeleteObject(backgroundBrush);
        DeleteObject(cardBrush);
        DeleteObject(infoBrush);
        DeleteObject(warningBrush);
        DeleteObject(multiBrush);
        removePrivateFonts();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    enablePerMonitorDpi();
    WNDCLASSW klass{};
    klass.lpfnWndProc = proc;
    klass.hInstance = instance;
    klass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    klass.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    klass.lpszClassName = L"SanadYarMain";
    if (!RegisterClassW(&klass)) return 1;
    auto window = CreateWindowExW(0, klass.lpszClassName, L"سندیار | میز تحلیل تصویر",
                                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                  CW_USEDEFAULT, CW_USEDEFAULT, 1180, 820,
                                  nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    ShowWindow(window, showCommand);

    ACCEL acceleratorEntries[] = {
        {FVIRTKEY | FCONTROL, 'O', OPEN},
        {FVIRTKEY | FCONTROL, 'S', SAVE},
        {FVIRTKEY | FCONTROL, VK_ADD, ZOOM_IN},
        {FVIRTKEY | FCONTROL, VK_OEM_PLUS, ZOOM_IN},
        {FVIRTKEY | FCONTROL, VK_SUBTRACT, ZOOM_OUT},
        {FVIRTKEY | FCONTROL, VK_OEM_MINUS, ZOOM_OUT},
        {FVIRTKEY | FCONTROL, '0', ZOOM_FIT},
        {FVIRTKEY | FCONTROL, '1', ZOOM_ACTUAL},
        {FVIRTKEY, VK_F1, MENU_HELP},
        {FVIRTKEY, VK_ESCAPE, CANCEL},
    };
    const auto accelerators = CreateAcceleratorTableW(acceleratorEntries, static_cast<int>(std::size(acceleratorEntries)));
    MSG message{};
    int status = 0;
    while ((status = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        if (!accelerators || !TranslateAcceleratorW(window, accelerators, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (accelerators) DestroyAcceleratorTable(accelerators);
    return status < 0 ? 1 : static_cast<int>(message.wParam);
}
