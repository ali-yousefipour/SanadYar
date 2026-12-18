# وضعیت فعلی — 2026-12-18

- Stage 01 روی main و Preview منتشر شده؛ commit و tag دقیق در `PROJECT_STATUS.md` و hash asset در `TEST_REPORT.md` ثبت شده‌اند.
- PR #5 تجمیعی Stage 02 با commit `16e5f95bd03b0f34a12e1962baba05ec961de4cd` در main ادغام شده است. Run #40 روی head نهایی PR `db8af0467e2d8d2fa1f97268d7f715b5785339e4` و artifact آن موفق و checksum-verified شد.
- Run #41 روی main موفق شد و Preview مرحلهٔ دوم `v0.1.0-preview.16e5f95bd03b0f34a12e1962baba05ec961de4cd` منتشر شد. Asset دانلود و SHA-256 آن با manifest تطبیق داده شد؛ جزئیات در `PROJECT_STATUS.md` و `TEST_REPORT.md` است.
- موارد باقی‌مانده پیش از stable: ارزیابی میدانی مستقل، بازبینی تعاملی/بصری GUI، نصب پاک Windows 10/11، stress enforcement سقف‌های worker، fuzz کامل decoderها، sanitizer کل برنامه و SBOM.
- worker با توکن یکسان کاربر است، نه sandbox کامل. fuzz، sanitizer کل برنامه، SBOM، Windows 10/11 تمیز و ارزیابی علمی مستقل باز هستند.

## کار در حال ادامه

PR #7 با commit `b4a411e2de4531470480735fb642958791ca7001` ادغام شد؛ Run #46، Core ۳/۳ و Windows ۵/۵، OCR بسته، مسیر فارسی و GUI lifecycle را گذراند و Preview همان commit منتشر شد. ZIP برابر 23,791,413 bytes با SHA-256 `bde9f1f768cc2e0a4f2be6f6bf44a30b131851aee7140e29121fa5e776bab7b0` دانلود و با manifest تطبیق داده شد. `cmake` محلی موجود نیست. PR #8 روی commit `b795acea72b860ddf193ee9e8914c8761834a897` در Run #47، Core ۳/۳ و Windows ۵/۵، package/OCR و native GUI lifecycle را گذراند؛ شواهد به مستندات افزوده شدند و head نهایی مستندات باید CI بگیرد. EXIF پایه از IFD0 و Exif sub-IFD با سقف مشخص خوانده می‌شود و GPS فقط در حد presence pointer گزارش می‌شود. Double-JPEG، XMP/IPTC، thumbnail و انتساب منشأ هنوز پیاده‌سازی نشده‌اند.

# مأموریت Codex
به ali-yousefipour/SanadYar متصل شو. آخرین main، PR #1، شاخه feat/forensics-v0.1، Actions و Releases را بررسی کن؛ docs/PROJECT_STATUS.md، ARCHITECTURE.md، ROADMAP.md و AGENTS.md شاخه توسعه را بخوان. وضعیت زنده بر مستند تاریخی مقدم است.
به عنوان تیم C++20، OpenCV، Win32، PDF/OCR، جرم‌شناسی دیجیتال، ML، QA و DevSecOps عمل کن. از آخرین کد ادامه بده، نه بازنویسی. P0 تا P6 نقشه راه را به ترتیب اجرا کن؛ ابتدا بیلد و انتشار پیش‌نمایش را تکمیل کن و سپس موتورهای پیشرفته، امنیت، OCR، AI و UX را تکمیل کن.
برای هر قابلیت پیاده‌سازی واقعی، fixture مثبت/منفی، regression و معیار پذیرش ایجاد کن. اصل سند را تغییر نده؛ آفلاین، بدون telemetry، بدون داده شخصی در Git؛ خروجی صرفاً نشانگر فنی است. مدل ساختگی یا درصد احتمال جعل بدون کالیبراسیون ممنوع.
تغییرات را commit/push کن، CI را بررسی و اصلاح کن، PR را پس از کنترل ادغام کن و Portable Windows x64 همراه DLL، tessdata، مجوزها، SHA256 و release notes منتشر کن. انتشار stable نیازمند آزمون مستقل و Windows واقعی است. بدون توقف غیرضروری کار مستقل را ادامه بده. در پایان فقط تغییرات واقعی، آزمون‌ها، SHA، PR، لینک release و موانع را گزارش کن. مستندات را با هر مرحله به‌روز کن.
