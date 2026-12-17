# وضعیت سندیار — 2026-12-18

## Stage 01 — Preview منتشرشده

- PR #1 و PR #2 بسته و ادغام شده‌اند؛ ادغام PR #2 در main با commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` انجام شد.
- [Run #32](https://github.com/ali-yousefipour/SanadYar/actions/runs/50154224135) روی همین commit با موفقیت کامل شد: core، Windows build/CTest، بسته‌بندی، آزمون OCR فارسی در مسیر Unicode، بررسی SHA ورودی و چرخهٔ عمر پنجرهٔ بومی.
- Preview `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4` منتشر و target آن با همان commit تطبیق داده شد.
- ZIP منتشرشده دانلود و با manifest تطبیق داده شد: 21,943,536 bytes، SHA-256 برابر `e31eca23b0fbfa2323e66d3383068762efb3602823b176ebe46a22c39ce54eb8`. بسته شامل GUI، CLI، DLLها، مجوزها و `eng`/`fas` tessdata است.
- Preview از Stage 01 است و worker مرحلهٔ دوم را ندارد. انتخاب دستی فایل/ذخیرهٔ گزارش در GUI و نصب پاک Windows 10/11 هنوز تأیید نشده‌اند.

## Stage 02 — شاخهٔ توسعه

- PR #5 پیش‌نویس و باز است. head ثبت‌شدهٔ آن `b0ef84e5b9b226e7fe3a8948341ed52b23938502` است؛ [Run #33](https://github.com/ali-yousefipour/SanadYar/actions/runs/50155970552) مربوط به همین head است، core را گذرانده و هنگام به‌روزرسانی مستندات Windows CMake را اجرا می‌کند.
- شاخهٔ محلی `feat/stage02-hardening-20261218` اکنون worker ویندوز، پروتکل IPC محدود، سقف‌های Job Object، آزمون protocol و worker/cancel، و موتور نسخهٔ اولیهٔ SIFT/RANSAC برای copy-move با fixture مثبت/منفی را هم دارد؛ این تغییرات هنوز commit/push و توسط CI تأیید نشده‌اند.
- CMake/MSVC روی این workstation موجود نیست؛ تا اجرای CI جدید، نتیجهٔ build برای worker نامعلوم است.
- Worker با همان توکن کاربر اجرا می‌شود و sandbox دسترسی فایل یا شبکه نیست. Fuzz کامل decoderها، sanitizer کل برنامه، SBOM، Windows 10/11 تمیز و ارزیابی مستقل باقی مانده‌اند.

## گام بعدی

Push تغییرات Stage 02 به PR #5، بررسی run جدید، رفع خطاهای واقعی و ادغام فقط پس از موفقیت core و Windows. PRهای #3 و #4 پس از تثبیت PR تجمیعی به‌عنوان کار superseded بسته شوند. Stable مجاز نیست.
