# وضعیت فعلی — 2026-12-18

- PRهای #7، #8، #10 و #12 در main ادغام شده‌اند و Previewهایشان منتشر شده است؛ جزئیات زنده و checksumها در `PROJECT_STATUS.md` و `TEST_REPORT.md` است.
- PR #14 (`codex/persian-gui-professional-20261218`) میز مرور Win32 فارسی و گزارش HTML فارسی را اضافه کرده؛ الگوریتم‌های detector تغییر نکرده‌اند. Run #69 و run #70 به‌ترتیب روی headهای اولیه و `f3c37ec3a817571e24131aaf8eaf5115b2d6378e` موفق شدند: Core 4/4، Windows 7/7، build Release و packaged CLI/OCR.
- بررسی artifact و پنجرهٔ native نشان داد برخی متن‌های toolbar کوتاه می‌شدند. عرض دکمه و overlay زیاد شده و GitHub Actions به نسخه‌های Node 24 با SHA کامل pin شده است. Run #70 هشدارهای `u8path` در کد و تست را نشان داد؛ follow-up فعلی آن‌ها را با تبدیل صریح UTF-8 برطرف می‌کند و CI تازه لازم است. اجرای تعاملی انتخاب تصویر synthetic و ذخیرهٔ گزارش هنوز کامل نیست.
- پژوهش benchmark و روش‌های مشابه در `RESEARCH_NOTES.md` ثبت شده؛ fixture synthetic و CI افزایش دقت میدانی را اثبات نمی‌کنند.
- موارد باز پیش از stable: آزمون تعاملی موفق روی fixture synthetic، ارزیابی میدانی مستقل و مجاز، نصب پاک Windows 10/11، stress سقف‌های worker، fuzz کامل decoderها، sanitizer کل برنامه و SBOM. Worker sandbox دسترسی فایل/شبکه نیست.

## کار در حال ادامه

ابعاد GUI و pinهای CI را بررسی و commit/push کن، سپس CI دقیق head را تا موفقیت پیگیری کن. PR #14 را پس از بازبینی کنترل‌ها ادغام و Preview Portable Windows x64 را منتشر کن؛ SHA asset را با GitHub و `SHA256SUMS.txt` تطبیق بده. برای stable هیچ ادعایی نکن تا آزمون‌های مستقل، ارزیابی میدانی و پاک Windows 10/11 تکمیل شوند.

# مأموریت Codex
به ali-yousefipour/SanadYar متصل شو. آخرین main، PR #1، شاخه feat/forensics-v0.1، Actions و Releases را بررسی کن؛ docs/PROJECT_STATUS.md، ARCHITECTURE.md، ROADMAP.md و AGENTS.md شاخه توسعه را بخوان. وضعیت زنده بر مستند تاریخی مقدم است.
به عنوان تیم C++20، OpenCV، Win32، PDF/OCR، جرم‌شناسی دیجیتال، ML، QA و DevSecOps عمل کن. از آخرین کد ادامه بده، نه بازنویسی. P0 تا P6 نقشه راه را به ترتیب اجرا کن؛ ابتدا بیلد و انتشار پیش‌نمایش را تکمیل کن و سپس موتورهای پیشرفته، امنیت، OCR، AI و UX را تکمیل کن.
برای هر قابلیت پیاده‌سازی واقعی، fixture مثبت/منفی، regression و معیار پذیرش ایجاد کن. اصل سند را تغییر نده؛ آفلاین، بدون telemetry، بدون داده شخصی در Git؛ خروجی صرفاً نشانگر فنی است. مدل ساختگی یا درصد احتمال جعل بدون کالیبراسیون ممنوع.
تغییرات را commit/push کن، CI را بررسی و اصلاح کن، PR را پس از کنترل ادغام کن و Portable Windows x64 همراه DLL، tessdata، مجوزها، SHA256 و release notes منتشر کن. انتشار stable نیازمند آزمون مستقل و Windows واقعی است. بدون توقف غیرضروری کار مستقل را ادامه بده. در پایان فقط تغییرات واقعی، آزمون‌ها، SHA، PR، لینک release و موانع را گزارش کن. مستندات را با هر مرحله به‌روز کن.
