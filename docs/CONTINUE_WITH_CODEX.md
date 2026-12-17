# وضعیت فعلی — 2026-12-18

- Stage 01 روی main و Preview منتشر شده؛ commit و tag دقیق در `PROJECT_STATUS.md` و hash asset در `TEST_REPORT.md` ثبت شده‌اند.
- PR #5 تجمیعی Stage 02 باز و Draft است. commit پیاده‌سازی `1701b688ae21286f13a5022dabf5fd3de963a34b` در [Run #38](https://github.com/ali-yousefipour/SanadYar/actions/runs/50177272373) با core، Windows build/CTest 5/5، portable CLI/OCR، مسیر Unicode، GUI lifecycle و artifact موفق شد. Portable ZIP و checksum manifest نیز دانلود و تطبیق داده شدند.
- این به‌روزرسانی مستندات را commit/push کن، exact-head CI آن را بررسی کن، سپس PR #5 را ادغام و Preview روی main را verify کن. Stable را منتشر نکن؛ ارزیابی میدانی، GUI دستی/بصری، نصب پاک Windows 10/11 و تست stress محدودیت منابع باقی‌اند.
- worker با توکن یکسان کاربر است، نه sandbox کامل. fuzz، sanitizer کل برنامه، SBOM، Windows 10/11 تمیز و ارزیابی علمی مستقل باز هستند.

# مأموریت Codex
به ali-yousefipour/SanadYar متصل شو. آخرین main، PR #1، شاخه feat/forensics-v0.1، Actions و Releases را بررسی کن؛ docs/PROJECT_STATUS.md، ARCHITECTURE.md، ROADMAP.md و AGENTS.md شاخه توسعه را بخوان. وضعیت زنده بر مستند تاریخی مقدم است.
به عنوان تیم C++20، OpenCV، Win32، PDF/OCR، جرم‌شناسی دیجیتال، ML، QA و DevSecOps عمل کن. از آخرین کد ادامه بده، نه بازنویسی. P0 تا P6 نقشه راه را به ترتیب اجرا کن؛ ابتدا بیلد و انتشار پیش‌نمایش را تکمیل کن و سپس موتورهای پیشرفته، امنیت، OCR، AI و UX را تکمیل کن.
برای هر قابلیت پیاده‌سازی واقعی، fixture مثبت/منفی، regression و معیار پذیرش ایجاد کن. اصل سند را تغییر نده؛ آفلاین، بدون telemetry، بدون داده شخصی در Git؛ خروجی صرفاً نشانگر فنی است. مدل ساختگی یا درصد احتمال جعل بدون کالیبراسیون ممنوع.
تغییرات را commit/push کن، CI را بررسی و اصلاح کن، PR را پس از کنترل ادغام کن و Portable Windows x64 همراه DLL، tessdata، مجوزها، SHA256 و release notes منتشر کن. انتشار stable نیازمند آزمون مستقل و Windows واقعی است. بدون توقف غیرضروری کار مستقل را ادامه بده. در پایان فقط تغییرات واقعی، آزمون‌ها، SHA، PR، لینک release و موانع را گزارش کن. مستندات را با هر مرحله به‌روز کن.
