# وضعیت سندیار — 2026-12-18

## Stage 01 — Preview منتشرشده

- PR #1 و PR #2 بسته و ادغام شده‌اند؛ ادغام PR #2 در main با commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` انجام شد.
- [Run #32](https://github.com/ali-yousefipour/SanadYar/actions/runs/50154224135) روی همین commit با موفقیت کامل شد: core، Windows build/CTest، بسته‌بندی، آزمون OCR فارسی در مسیر Unicode، بررسی SHA ورودی و چرخهٔ عمر پنجرهٔ بومی.
- Preview `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4` منتشر و target آن با همان commit تطبیق داده شد.
- ZIP منتشرشده دانلود و با manifest تطبیق داده شد: 21,943,536 bytes، SHA-256 برابر `e31eca23b0fbfa2323e66d3383068762efb3602823b176ebe46a22c39ce54eb8`. بسته شامل GUI، CLI، DLLها، مجوزها و `eng`/`fas` tessdata است.
- Preview از Stage 01 است و worker مرحلهٔ دوم را ندارد. انتخاب دستی فایل/ذخیرهٔ گزارش در GUI و نصب پاک Windows 10/11 هنوز تأیید نشده‌اند.

## Stage 02 — شاخهٔ توسعه

- PR #5 پیش‌نویس و باز است؛ head منتشرشده `c4c44408f9624927c1bbe8c3de8066832176daf9` است. در [Run #36](https://github.com/ali-yousefipour/SanadYar/actions/runs/50167443715)، core، Windows build و هر ۵ CTest موفق شدند؛ آزمون synthetic SIFT و worker protocol هم پاس شدند.
- همان run در smoke test CLI بسته‌بندی‌شده با `Cannot open input` شکست خورد. علت مشخص شد: مسیرهای نسبی ورودی/tessdata پس از اجرای worker با پوشهٔ برنامه به‌عنوان current directory معنا عوض می‌کردند.
- fix مسیر مطلق و آزمون worker با ورودی نسبی Unicode اکنون در working tree محلی است و هنوز commit/push یا CI نشده؛ smoke test بسته هنوز نیاز به اجرای دوباره دارد.
- CMake/MSVC روی این workstation موجود نیست؛ build فعلی فقط از Windows CI شواهد دارد.
- Worker با همان توکن کاربر اجرا می‌شود و sandbox دسترسی فایل یا شبکه نیست. Fuzz کامل decoderها، sanitizer کل برنامه، SBOM، Windows 10/11 تمیز و ارزیابی مستقل باقی مانده‌اند.

## گام بعدی

Push fix مسیر نسبی به PR #5، بررسی exact-head Windows/Portable CI، رفع خطاهای واقعی و ادغام فقط پس از موفقیت همهٔ مراحل. PRهای #3 و #4 پس از تثبیت PR تجمیعی به‌عنوان کار superseded بسته شوند. Stable مجاز نیست.
