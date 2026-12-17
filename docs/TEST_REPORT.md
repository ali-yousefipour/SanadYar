# گزارش آزمون و معیار انتشار — 2026-12-18

## Stage 01 — main و Preview

- PR #1 و PR #2 ادغام شده‌اند. main روی `2131405691ab607ae2dcf92de74adbb95d3fb4c4` است.
- [Run #32](https://github.com/ali-yousefipour/SanadYar/actions/runs/50154224135) موفق شد: core CTest، Windows Release/CTest، ساخت Portable، اجرای CLI روی بستهٔ استخراج‌شده در مسیر فارسی، OCR فارسی، تطبیق SHA-256 ورودی و اجرای/بستن پنجرهٔ Win32. job انتشار هم موفق شد.
- [Preview Release](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4) به tag و commit دقیق main اشاره می‌کند.
- ZIP منتشرشده دانلود و استخراج شد؛ SHA-256 محلی `e31eca23b0fbfa2323e66d3383068762efb3602823b176ebe46a22c39ce54eb8` با `SHA256SUMS.txt` برابر است. اندازه 21,943,536 بایت.
- artifact مربوط به run #30 برای head نهایی PR #2 نیز پیش‌تر دانلود و بررسی شد؛ ZIP آن 21,943,576 بایت و SHA-256 آن `72f49aecf372224ffdcb79fdc4630cecaf9141a838e23d6e67fad13d9a6a3f14` بود. بستهٔ منتشرشدهٔ main artifact جداگانه است و hash آن بالا ثبت شده.

## Stage 02 — وضعیت آزمون

- [Run #33](https://github.com/ali-yousefipour/SanadYar/actions/runs/50155970552) روی head قدیمی `b0ef84e5b9b226e7fe3a8948341ed52b23938502`: core موفق؛ Windows در مرحلهٔ CMake هنگام آخرین بررسی هنوز در جریان بود. این run کد worker تازه را شامل نمی‌شود.
- تغییر worker، موتور SIFT/RANSAC و تست‌های synthetic مثبت/منفی/الگوی تکراری در working tree محلی هستند و هنوز به GitHub نرفته‌اند. هیچ نتیجهٔ build یا تست برای این تغییرات ادعا نمی‌شود.
- CMake/MSVC محلی در دسترس نیست؛ اعتبارسنجی کامل worker باید با Windows CI روی head جدید انجام شود.

## آزمون‌های دستی/ارزیابی‌نشده

- در Preview منتشرشده، انتخاب فایل و ذخیره گزارش از طریق UI دستی بررسی نشده است؛ workflow فقط lifecycle پنجره را تأیید کرده.
- نصب پاک Windows 10/11، fuzz کامل decoder، sanitizer کل برنامه، محدودیت‌های worker جدید، SBOM و دقت میدانی/آزمون مستقل انجام نشده‌اند.
- fixtureهای مصنوعی و OCR آزمایشی اثبات جعل یا دقت کارشناسی نیستند. Preview stable نیست.
