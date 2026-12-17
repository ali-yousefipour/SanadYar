# وضعیت سندیار — 2026-12-18

## Stage 01 — Preview منتشرشده

- PR #1 و PR #2 بسته و ادغام شده‌اند؛ ادغام PR #2 در main با commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` انجام شد.
- [Run #32](https://github.com/ali-yousefipour/SanadYar/actions/runs/50154224135) روی همین commit با موفقیت کامل شد: core، Windows build/CTest، بسته‌بندی، آزمون OCR فارسی در مسیر Unicode، بررسی SHA ورودی و چرخهٔ عمر پنجرهٔ بومی.
- Preview `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4` منتشر و target آن با همان commit تطبیق داده شد.
- ZIP منتشرشده دانلود و با manifest تطبیق داده شد: 21,943,536 bytes، SHA-256 برابر `e31eca23b0fbfa2323e66d3383068762efb3602823b176ebe46a22c39ce54eb8`. بسته شامل GUI، CLI، DLLها، مجوزها و `eng`/`fas` tessdata است.
- Preview از Stage 01 است و worker مرحلهٔ دوم را ندارد. انتخاب دستی فایل/ذخیرهٔ گزارش در GUI و نصب پاک Windows 10/11 هنوز تأیید نشده‌اند.

## Stage 02 — شاخهٔ توسعه

- PR #5 باز و Draft است. commit پیاده‌سازی `1701b688ae21286f13a5022dabf5fd3de963a34b` در [Run #38](https://github.com/ali-yousefipour/SanadYar/actions/runs/50177272373) تأیید شد: core، Windows Release build، هر ۵ CTest، بسته‌بندی portable، OCR انگلیسی و فارسی، مسیر Unicode و lifecycle پنجرهٔ بومی.
- artifact همان run دانلود و بررسی شد. Portable ZIP برابر 23,773,472 bytes است؛ SHA-256 فایل با manifest داخل artifact برابر `b5efeda0cc5ed69dbb0ad5a57e29f7abe7698f1d4b1f01af9f97ed4074a6d3db` است. محتوا GUI، CLI، worker، DLLها، `eng`/`fas` tessdata و مجوزها را دارد.
- مسیرهای نسبی ورودی، tessdata و model پیش از IPC مطلق می‌شوند؛ آزمون یکپارچهٔ مسیر نسبی Unicode در Windows CTest پاس شد. یک مسیر نسبی در smoke test نخستین run #36 خطا را آشکار کرد؛ اصلاح در commit `1701b68` تأیید شد.
- این تغییر هنوز روی main/Preview نیست. CMake/MSVC روی این workstation موجود نیست؛ شواهد build از Windows CI است. بازبینی بصری و تعاملی GUI، نصب پاک Windows 10/11 و بررسی stress سقف‌های منابع باقی مانده‌اند.
- Worker با همان توکن کاربر اجرا می‌شود و sandbox دسترسی فایل یا شبکه نیست. Fuzz کامل decoderها، sanitizer کل برنامه، SBOM، Windows 10/11 تمیز و ارزیابی مستقل باقی مانده‌اند.

## گام بعدی

پس از اجرای exact-head CI برای این به‌روزرسانی مستندات، PR #5 را ادغام و run انتشار Preview روی main را بررسی کن. PRهای #3 و #4 پس از ادغام PR تجمیعی به‌عنوان کار superseded بسته شوند. Stable مجاز نیست.
