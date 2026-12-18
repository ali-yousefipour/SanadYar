#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <winrt/base.h>
#include "document.hpp"
#include "presentation.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <sstream>
#include <thread>
#include <string>
#include <stdexcept>
#include <iterator>
#include "worker_windows.hpp"

namespace {
constexpr int OPEN = 100, SAVE = 101, PAGE = 102, OVERLAY = 103, FINDINGS = 104, CANCEL = 105, BARCODE_REPORT = 106;
constexpr UINT DONE = WM_APP + 1, PROGRESS = WM_APP + 2;
constexpr COLORREF APP_BACKGROUND = RGB(243, 246, 250);
constexpr COLORREF PANEL_BORDER = RGB(220, 226, 234);
constexpr COLORREF MUTED_TEXT = RGB(78, 91, 108);
constexpr COLORREF MARK_COLOR = RGB(191, 131, 38);
constexpr COLORREF NOISE_CONTEXT_COLOR = RGB(96, 119, 139);
constexpr COLORREF SELECTED_COLOR = RGB(37, 99, 235);

HWND mainWindow{}, openBtn{}, saveBtn{}, combo{}, overlay{}, barcodeReport{}, headerTitle{}, headerSubtitle{};
HWND fileInfo{}, findingHeading{}, findingsList{}, detailHeading{}, detail{};
HWND footerStatus{}, canvasNote{};
HFONT bodyFont{}, smallFont{}, headingFont{}, titleFont{};
HBRUSH backgroundBrush{}, cardBrush{};
UINT currentDpi = 96;
bool busy = false;
std::unique_ptr<sy::Document> currentDocument;
std::filesystem::path currentPath;
std::stop_source analysisStop;
std::vector<std::uint32_t> previewBgra;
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

struct Outcome {
    std::unique_ptr<sy::Document> doc;
    std::filesystem::path path;
    std::wstring error;
};

std::size_t pageIndex() {
    const int p = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
    return p < 0 ? 0u : static_cast<std::size_t>(p);
}

HWND control(HWND parent, const wchar_t* cls, const wchar_t* title, DWORD style, int id,
             DWORD ex = 0, HFONT assignedFont = nullptr) {
    auto h = CreateWindowExW(ex, cls, title, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0,
                             parent, reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr);
    if (h) SendMessageW(h, WM_SETFONT, WPARAM(assignedFont ? assignedFont : bodyFont), TRUE);
    return h;
}

void assignFonts() {
    if (bodyFont) DeleteObject(bodyFont);
    if (smallFont) DeleteObject(smallFont);
    if (headingFont) DeleteObject(headingFont);
    if (titleFont) DeleteObject(titleFont);
    bodyFont = CreateFontW(-scale(17), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    smallFont = CreateFontW(-scale(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    headingFont = CreateFontW(-scale(18), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    titleFont = CreateFontW(-scale(24), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    const HWND controls[] = {openBtn, saveBtn, combo, overlay, barcodeReport, headerSubtitle, fileInfo,
                             findingHeading, findingsList, detailHeading, detail, footerStatus, canvasNote};
    for (auto h : controls) if (h) SendMessageW(h, WM_SETFONT, WPARAM(bodyFont), TRUE);
    if (headerTitle) SendMessageW(headerTitle, WM_SETFONT, WPARAM(titleFont), TRUE);
    if (findingHeading) SendMessageW(findingHeading, WM_SETFONT, WPARAM(headingFont), TRUE);
    if (detailHeading) SendMessageW(detailHeading, WM_SETFONT, WPARAM(headingFont), TRUE);
    if (fileInfo) SendMessageW(fileInfo, WM_SETFONT, WPARAM(smallFont), TRUE);
    if (canvasNote) SendMessageW(canvasNote, WM_SETFONT, WPARAM(smallFont), TRUE);
}

RECT inspectorRect(HWND window) {
    RECT rc{};
    GetClientRect(window, &rc);
    const int margin = scale(18);
    const int right = static_cast<int>(rc.right);
    const int bottom = static_cast<int>(rc.bottom);
    const int side = std::min(scale(385), std::max(scale(310), right / 3));
    return RECT{right - margin - side, scale(108), right - margin, bottom - scale(56)};
}

RECT canvasRect(HWND window) {
    RECT rc{};
    GetClientRect(window, &rc);
    const auto panel = inspectorRect(window);
    const int margin = scale(18);
    const int gap = scale(14);
    return RECT{margin, scale(108), static_cast<int>(panel.left) - gap,
                static_cast<int>(rc.bottom) - scale(56)};
}

void layout(HWND window) {
    RECT rc{};
    GetClientRect(window, &rc);
    const int width = rc.right, height = rc.bottom;
    const int margin = scale(18), openButtonWidth = scale(188), saveButtonWidth = scale(176);
    const int buttonHeight = scale(38);
    MoveWindow(openBtn, margin, scale(16), openButtonWidth, buttonHeight, TRUE);
    MoveWindow(saveBtn, margin + openButtonWidth + scale(10), scale(16), saveButtonWidth, buttonHeight, TRUE);
    MoveWindow(headerTitle, width - scale(402), scale(10), scale(384), scale(36), TRUE);
    MoveWindow(headerSubtitle, width - scale(610), scale(45), scale(592), scale(25), TRUE);
    MoveWindow(combo, width - margin - scale(135), scale(70), scale(135), scale(27), TRUE);
    MoveWindow(overlay, width - margin - scale(135) - scale(252) - scale(14), scale(68), scale(252), scale(34), TRUE);
    MoveWindow(barcodeReport, margin, scale(72), scale(450), scale(32), TRUE);

    const auto panel = inspectorRect(window);
    const auto canvas = canvasRect(window);
    const int panelLeft = static_cast<int>(panel.left);
    const int panelTop = static_cast<int>(panel.top);
    const int panelBottom = static_cast<int>(panel.bottom);
    const int sideWidth = static_cast<int>(panel.right) - panelLeft;
    const int inner = scale(16);
    const int contentWidth = sideWidth - inner * 2;
    MoveWindow(fileInfo, panelLeft + inner, panelTop + scale(46), contentWidth, scale(52), TRUE);
    MoveWindow(findingHeading, panelLeft + inner, panelTop + scale(108), contentWidth, scale(25), TRUE);
    const int listTop = panelTop + scale(138);
    const int panelHeight = panelBottom - panelTop;
    const int listHeight = std::min(scale(230), std::max(scale(130), panelHeight * 38 / 100));
    MoveWindow(findingsList, panelLeft + inner, listTop, contentWidth, listHeight, TRUE);
    MoveWindow(detailHeading, panelLeft + inner, listTop + listHeight + scale(14), contentWidth, scale(25), TRUE);
    const int detailTop = listTop + listHeight + scale(44);
    MoveWindow(detail, panelLeft + inner, detailTop, contentWidth,
               std::max(scale(70), panelBottom - inner - detailTop), TRUE);
    SendMessageW(detail, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELONG(scale(8), scale(8)));
    const int canvasLeft = static_cast<int>(canvas.left);
    const int canvasRight = static_cast<int>(canvas.right);
    const int canvasBottom = static_cast<int>(canvas.bottom);
    MoveWindow(canvasNote, canvasLeft + scale(18), canvasBottom - scale(35),
               std::max(0, canvasRight - canvasLeft - scale(36)), scale(22), TRUE);
    MoveWindow(footerStatus, margin, height - scale(40), width - margin * 2, scale(28), TRUE);
    InvalidateRect(window, nullptr, TRUE);
}

void preparePreview() {
    previewBgra.clear();
    displayedPage = static_cast<std::size_t>(-1);
    if (!currentDocument) return;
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
}

std::wstring pageLabel(std::size_t index) {
    return L"صفحهٔ " + number(index + 1);
}

std::wstring findingLabel(const sy::Region& region) {
    const auto name = wstr(sy::engineDisplayName(region.engine));
    return name + L"  ·  ستون " + number(static_cast<std::uint64_t>(std::max(0, region.x))) +
           L"، ردیف " + number(static_cast<std::uint64_t>(std::max(0, region.y)));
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
            const auto label = findingLabel(page.regions[i]);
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
    if (!currentDocument || pageIndex() >= currentDocument->pages.size()) {
        SetWindowTextW(fileInfo, L"یک تصویر یا سند را انتخاب کنید. تحلیل روی همین دستگاه انجام می‌شود.");
        SetWindowTextW(detail, L"پس از پایان تحلیل، یافته‌های فنی، محدودهٔ آن‌ها و توضیح فارسی در این بخش نمایش داده می‌شود.\r\n\r\nهیچ نشانگری به‌تنهایی حکم اصالت یا جعل نیست.");
        return;
    }
    const auto index = pageIndex();
    const auto& page = currentDocument->pages[index];
    const auto filename = currentPath.filename().wstring();
    const auto info = L"پرونده: " + filename + L"\r\nقالب: " + wstr(currentDocument->format) +
                      L"  ·  صفحه: " + number(index + 1) + L" از " + number(currentDocument->pages.size());
    SetWindowTextW(fileInfo, info.c_str());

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
    } else {
        body = page.evaluable
            ? L"در این صفحه ناحیه‌ای از آستانه‌های فعلی عبور نکرد. این نتیجه، نبود دستکاری را ثابت نمی‌کند."
            : L"برای مقایسهٔ ناحیه‌ای دادهٔ کافی در دسترس نبود. تصویر کم‌وضوح یا محتوای یکنواخت ممکن است قابل ارزیابی نباشد.";
        appendLocalizedNotes(body, page.notes, 5);
    }
    SetWindowTextW(detail, body.c_str());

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
    currentPath.clear();
    previewBgra.clear();
    SendMessageW(findingsList, LB_RESETCONTENT, 0, 0);
    SetWindowTextW(openBtn, L"لغو تحلیل");
    EnableWindow(openBtn, TRUE);
    EnableWindow(saveBtn, FALSE);
    EnableWindow(combo, FALSE);
    EnableWindow(overlay, FALSE);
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

RECT previewRect(HWND window, const sy::Image& image) {
    const auto canvas = canvasRect(window);
    const int inset = scale(22);
    const int bottomNote = scale(46);
    RECT area{canvas.left + inset, canvas.top + inset,
              canvas.right - inset, canvas.bottom - bottomNote};
    if (image.w <= 0 || image.h <= 0 || area.right <= area.left || area.bottom <= area.top) return RECT{};
    const double ratio = std::min(double(area.right - area.left) / image.w,
                                  double(area.bottom - area.top) / image.h);
    const int width = std::max(1, int(std::floor(image.w * ratio)));
    const int height = std::max(1, int(std::floor(image.h * ratio)));
    const int left = area.left + (area.right - area.left - width) / 2;
    const int top = area.top + (area.bottom - area.top - height) / 2;
    return RECT{left, top, left + width, top + height};
}

LRESULT CALLBACK proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        mainWindow = window;
        currentDpi = dpiForWindow(window);
        backgroundBrush = CreateSolidBrush(APP_BACKGROUND);
        cardBrush = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
        assignFonts();

        openBtn = control(window, L"BUTTON", L"انتخاب تصویر یا سند…",
                          BS_PUSHBUTTON | WS_TABSTOP, OPEN);
        saveBtn = control(window, L"BUTTON", L"ذخیرهٔ گزارش…",
                          BS_PUSHBUTTON | WS_TABSTOP, SAVE);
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
        barcodeReport = control(window, L"BUTTON", L"گنجاندن متن/هش QR و بارکد در گزارش (حساس)",
                                BS_AUTOCHECKBOX | WS_TABSTOP, BARCODE_REPORT,
                                WS_EX_RTLREADING | WS_EX_RIGHT);
        EnableWindow(saveBtn, FALSE);
        EnableWindow(combo, FALSE);

        fileInfo = control(window, L"STATIC", L"یک تصویر یا سند را انتخاب کنید. تحلیل روی همین دستگاه انجام می‌شود.",
                           SS_RIGHT | SS_NOPREFIX | SS_EDITCONTROL, 0, WS_EX_RTLREADING);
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
                             L"کادرها فقط محل یک نشانگر فنی را نشان می‌دهند؛ رنگ کادر شدت یا قطعیت را نمایش نمی‌دهد.",
                             SS_RIGHT | SS_NOPREFIX, 0, WS_EX_RTLREADING);
        SendMessageW(findingsList, LB_SETITEMHEIGHT, 0, LPARAM(scale(38)));
        layout(window);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto minimum = reinterpret_cast<MINMAXINFO*>(lParam);
        minimum->ptMinTrackSize = {scale(900), scale(620)};
        return 0;
    }
    case WM_SIZE:
        layout(window);
        return 0;
    case WM_DPICHANGED: {
        currentDpi = LOWORD(wParam);
        const auto suggested = reinterpret_cast<RECT*>(lParam);
        SetWindowPos(window, nullptr, suggested->left, suggested->top,
                     suggested->right - suggested->left, suggested->bottom - suggested->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        assignFonts();
        SendMessageW(findingsList, LB_SETITEMHEIGHT, 0, LPARAM(scale(38)));
        layout(window);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == OPEN && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1)) {
            if (busy) cancelAnalysis(); else start(window);
            return 0;
        }
        if (LOWORD(wParam) == CANCEL) {
            cancelAnalysis();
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
            preparePreview();
            populateFindings(window);
            show(window);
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
            SetWindowTextW(footerStatus, outcome->error.empty() ? L"تحلیل کامل نشد." : outcome->error.c_str());
            SetWindowTextW(fileInfo, L"فایل انتخاب‌شده کامل تحلیل نشد. فایل اصلی دست‌نخورده باقی ماند.");
            return 0;
        }
        currentDocument = std::move(outcome->doc);
        currentPath = std::move(outcome->path);
        SendMessageW(combo, CB_RESETCONTENT, 0, 0);
        for (std::size_t i = 0; i < currentDocument->pages.size(); ++i) {
            const auto label = pageLabel(i);
            SendMessageW(combo, CB_ADDSTRING, 0, LPARAM(label.c_str()));
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
        EnableWindow(combo, TRUE);
        EnableWindow(saveBtn, TRUE);
        preparePreview();
        populateFindings(window);
        show(window);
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
        const RECT header{margin, scale(10), client.right - margin, scale(96)};
        const auto canvas = canvasRect(window);
        const auto inspector = inspectorRect(window);
        const RECT footer{margin, client.bottom - scale(44), client.right - margin, client.bottom - scale(10)};
        drawCard(dc, header);
        drawCard(dc, canvas);
        drawCard(dc, inspector);
        drawCard(dc, footer);

        const int padding = scale(12);
        RECT previewArea{canvas.left + padding, canvas.top + padding,
                         canvas.right - padding, canvas.bottom - scale(44)};
        HBRUSH imageAreaBrush = CreateSolidBrush(RGB(235, 239, 244));
        FillRect(dc, &previewArea, imageAreaBrush);
        DeleteObject(imageAreaBrush);

        if (currentDocument && pageIndex() < currentDocument->previews.size()) {
            const auto& image = currentDocument->previews[pageIndex()];
            const auto target = previewRect(window, image);
            if (!previewBgra.empty() && displayedPage == pageIndex() && target.right > target.left && target.bottom > target.top) {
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

                if (SendMessageW(overlay, BM_GETCHECK, 0, 0) == BST_CHECKED && pageIndex() < currentDocument->pages.size()) {
                    const auto& page = currentDocument->pages[pageIndex()];
                    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
                    for (std::size_t i = 0; i < page.regions.size(); ++i) {
                        const auto& region = page.regions[i];
                        const bool selected = static_cast<int>(i) == selectedFinding;
                        const COLORREF markerColor = selected ? SELECTED_COLOR
                            : region.engine == "noise-context-cluster" ? NOISE_CONTEXT_COLOR : MARK_COLOR;
                        HPEN pen = CreatePen(PS_SOLID, selected ? scale(3) : scale(2), markerColor);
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
                    }
                    SelectObject(dc, oldBrush);
                }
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
