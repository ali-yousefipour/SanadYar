# گزارش آزمون و معیار انتشار — 2026-12-18

## Stage 01 — main و Preview

- PR #1 و PR #2 ادغام شده‌اند. main روی `2131405691ab607ae2dcf92de74adbb95d3fb4c4` است.
- [Run #32](https://github.com/ali-yousefipour/SanadYar/actions/runs/50154224135) موفق شد: core CTest، Windows Release/CTest، ساخت Portable، اجرای CLI روی بستهٔ استخراج‌شده در مسیر فارسی، OCR فارسی، تطبیق SHA-256 ورودی و اجرای/بستن پنجرهٔ Win32. job انتشار هم موفق شد.
- [Preview Release](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4) به tag و commit دقیق main اشاره می‌کند.
- ZIP منتشرشده دانلود و استخراج شد؛ SHA-256 محلی `e31eca23b0fbfa2323e66d3383068762efb3602823b176ebe46a22c39ce54eb8` با `SHA256SUMS.txt` برابر است. اندازه 21,943,536 بایت.
- artifact مربوط به run #30 برای head نهایی PR #2 نیز پیش‌تر دانلود و بررسی شد؛ ZIP آن 21,943,576 بایت و SHA-256 آن `72f49aecf372224ffdcb79fdc4630cecaf9141a838e23d6e67fad13d9a6a3f14` بود. بستهٔ منتشرشدهٔ main artifact جداگانه است و hash آن بالا ثبت شده.

## Stage 02 — وضعیت آزمون

- [Run #36](https://github.com/ali-yousefipour/SanadYar/actions/runs/50167443715), commit `c4c44408f9624927c1bbe8c3de8066832176daf9`: core موفق؛ Windows Release build و CTest موفق (5/5): `forensic_core`, `analysis_control`, `document_integration`, `copy_move_sift_synthetic`, `worker_protocol`.
- همان run در مرحلهٔ ساخت portable CLI smoke شکست خورد: packaged CLI روی ورودی نسبی `fixture.png` پیغام `Cannot open input` داد. مرحلهٔ OCR فارسی/GUI و artifact به همین دلیل اجرا نشدند.
- علت، باقی‌ماندن مسیرهای نسبی ورودی و tessdata در IPC بود، درحالی‌که worker با current directory متفاوت اجرا می‌شود. fix تبدیل ورودی/tessdata/model به مسیر مطلق و تست مسیر نسبی Unicode فعلاً محلی و منتظر CI است.
- CMake/MSVC محلی در دسترس نیست؛ هیچ نتیجه‌ای برای fix جدید یا بستهٔ نهایی ادعا نمی‌شود.

## آزمون‌های دستی/ارزیابی‌نشده

- در Preview منتشرشده، انتخاب فایل و ذخیره گزارش از طریق UI دستی بررسی نشده است؛ workflow فقط lifecycle پنجره را تأیید کرده.
- بررسی کامل asset بسته، GUI تعاملی با انتخاب/ذخیرهٔ دستی، نصب پاک Windows 10/11، fuzz کامل decoder، sanitizer کل برنامه، محدودیت‌های worker جدید، SBOM و دقت میدانی/آزمون مستقل انجام نشده‌اند.
- fixtureهای مصنوعی و OCR آزمایشی اثبات جعل یا دقت کارشناسی نیستند. Preview stable نیست.
