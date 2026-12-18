# وضعیت فعلی — 2026-12-18

- Stage 01 روی main و Preview منتشر شده؛ commit و tag دقیق در `PROJECT_STATUS.md` و hash asset در `TEST_REPORT.md` ثبت شده‌اند.
- PR #5 تجمیعی Stage 02 با commit `16e5f95bd03b0f34a12e1962baba05ec961de4cd` در main ادغام شده است. Run #40 روی head نهایی PR `db8af0467e2d8d2fa1f97268d7f715b5785339e4` و artifact آن موفق و checksum-verified شد.
- Run #41 روی main موفق شد و Preview مرحلهٔ دوم `v0.1.0-preview.16e5f95bd03b0f34a12e1962baba05ec961de4cd` منتشر شد. Asset دانلود و SHA-256 آن با manifest تطبیق داده شد؛ جزئیات در `PROJECT_STATUS.md` و `TEST_REPORT.md` است.
- موارد باقی‌مانده پیش از stable: ارزیابی میدانی مستقل، بازبینی تعاملی/بصری GUI، نصب پاک Windows 10/11، stress enforcement سقف‌های worker، fuzz کامل decoderها، sanitizer کل برنامه و SBOM.
- worker با توکن یکسان کاربر است، نه sandbox کامل. fuzz، sanitizer کل برنامه، SBOM، Windows 10/11 تمیز و ارزیابی علمی مستقل باز هستند.

## کار در حال ادامه

PR #8 با squash در `8dba27cc312db0dcac9ffa83db0e8296728620f2` ادغام شد؛ Run #49 Core/Windows/Release را گذراند. Preview [`v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2) ZIP برابر 23,797,969 bytes و SHA-256 برابر `7cce659fe6507f464bc6057cdb065890959c8570fcfc7059a4913291f4877e1d` دارد؛ فایل با manifest تطبیق داده شد. CLI همین ZIP روی fixture EXIF مصنوعی در مسیر فارسی، موتور، Make و SHA ورودی را گزارش کرد. Run #48 روی head دقیق PR نیز passed؛ PR #9 هم مستندات را با Run #50 تأیید کرد و merge commit `8d41507a322df955f7b4fcc33bbdc954d7135c17` در Run #51 Preview docs-only ساخت. `cmake` محلی موجود نیست. PR #10 در Run #52 روی feature head `2ceae1563336e213022aa9899b139e37e2731b6c` و Run #53 روی head `b2babd005b18a3aa31f49e7202646b0b3d490ac0` Core/Windows/package CLI/OCR/GUI را گذراند. پس از ادغام و Preview، P2 می‌تواند به double-JPEG با روش DCT-domain، fixture و benchmark بازگردد. GPS، XMP/IPTC، thumbnail و ادعای منشأ خارج از پیاده‌سازی فعلی‌اند. Stable به GUI تعاملی، Windows 10/11 پاک، stress/fuzz و ارزیابی مستقل نیاز دارد.

# مأموریت Codex
به ali-yousefipour/SanadYar متصل شو. آخرین main، PR #1، شاخه feat/forensics-v0.1، Actions و Releases را بررسی کن؛ docs/PROJECT_STATUS.md، ARCHITECTURE.md، ROADMAP.md و AGENTS.md شاخه توسعه را بخوان. وضعیت زنده بر مستند تاریخی مقدم است.
به عنوان تیم C++20، OpenCV، Win32، PDF/OCR، جرم‌شناسی دیجیتال، ML، QA و DevSecOps عمل کن. از آخرین کد ادامه بده، نه بازنویسی. P0 تا P6 نقشه راه را به ترتیب اجرا کن؛ ابتدا بیلد و انتشار پیش‌نمایش را تکمیل کن و سپس موتورهای پیشرفته، امنیت، OCR، AI و UX را تکمیل کن.
برای هر قابلیت پیاده‌سازی واقعی، fixture مثبت/منفی، regression و معیار پذیرش ایجاد کن. اصل سند را تغییر نده؛ آفلاین، بدون telemetry، بدون داده شخصی در Git؛ خروجی صرفاً نشانگر فنی است. مدل ساختگی یا درصد احتمال جعل بدون کالیبراسیون ممنوع.
تغییرات را commit/push کن، CI را بررسی و اصلاح کن، PR را پس از کنترل ادغام کن و Portable Windows x64 همراه DLL، tessdata، مجوزها، SHA256 و release notes منتشر کن. انتشار stable نیازمند آزمون مستقل و Windows واقعی است. بدون توقف غیرضروری کار مستقل را ادامه بده. در پایان فقط تغییرات واقعی، آزمون‌ها، SHA، PR، لینک release و موانع را گزارش کن. مستندات را با هر مرحله به‌روز کن.
