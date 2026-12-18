# گزارش آزمون و معیار انتشار — 2026-12-18

## Stage 01 — main و Preview پیشین

- PR #1 و PR #2 ادغام شده‌اند. main روی `2131405691ab607ae2dcf92de74adbb95d3fb4c4` است.
- [Run #32](https://github.com/ali-yousefipour/SanadYar/actions/runs/50154224135) موفق شد: core CTest، Windows Release/CTest، ساخت Portable، اجرای CLI روی بستهٔ استخراج‌شده در مسیر فارسی، OCR فارسی، تطبیق SHA-256 ورودی و اجرای/بستن پنجرهٔ Win32. job انتشار هم موفق شد.
- [Preview Release](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4) به tag و commit دقیق main اشاره می‌کند.
- ZIP منتشرشده دانلود و استخراج شد؛ SHA-256 محلی `e31eca23b0fbfa2323e66d3383068762efb3602823b176ebe46a22c39ce54eb8` با `SHA256SUMS.txt` برابر است. اندازه 21,943,536 بایت.
- artifact مربوط به run #30 برای head نهایی PR #2 نیز پیش‌تر دانلود و بررسی شد؛ ZIP آن 21,943,576 بایت و SHA-256 آن `72f49aecf372224ffdcb79fdc4630cecaf9141a838e23d6e67fad13d9a6a3f14` بود. بستهٔ منتشرشدهٔ main artifact جداگانه است و hash آن بالا ثبت شده.

## Stage 02 — PR و main

- [Run #38](https://github.com/ali-yousefipour/SanadYar/actions/runs/50177272373), commit `1701b688ae21286f13a5022dabf5fd3de963a34b`: core موفق؛ Windows Release build موفق؛ CTest برابر 5/5: `forensic_core`, `analysis_control`, `document_integration`, `copy_move_sift_synthetic`, `worker_protocol`.
- Portable CLI smoke موفق شد و OCR انگلیسی `TEST` را خواند. بستهٔ استخراج‌شده در مسیر Unicode، OCR فارسی را خواند و SHA-256 ورودی را در گزارش ثبت کرد. GUI بومی پنجره ساخت و clean close شد.
- Portable ZIP از artifact دانلود شد: 23,773,472 بایت، SHA-256 `b5efeda0cc5ed69dbb0ad5a57e29f7abe7698f1d4b1f01af9f97ed4074a6d3db` با `SHA256SUMS.txt` برابر شد. ZIP شامل GUI/CLI/worker، DLLها، مجوزها و `eng`/`fas` tessdata است.
- Run #36 روی commit قبلی `c4c4440` همین CTestها را پاس کرد اما packaged CLI با ورودی نسبی شکست خورد. commit `1701b68` آن را با مطلق‌سازی مسیرهای ورودی/tessdata/model رفع کرد؛ مسیر نسبی Unicode در CTest و smoke CLI بسته در run #38 موفق‌اند.
- CMake/MSVC محلی در دسترس نیست؛ build با Windows CI انجام شد.
- پس از squash merge به main در `16e5f95bd03b0f34a12e1962baba05ec961de4cd`، [Run #41](https://github.com/ali-yousefipour/SanadYar/actions/runs/50179743085) موفق شد: core، Windows Release، هر ۵ CTest، بسته‌بندی portable، Persian OCR در مسیر Unicode، GUI lifecycle و release job.
- [Preview مرحلهٔ دوم](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.16e5f95bd03b0f34a12e1962baba05ec961de4cd) به commit ادغام دقیق اشاره دارد. فایل portable دانلود شد: 23,773,454 بایت و SHA-256 برابر `bc574a18b859917ba86d7d52498f1227bae96af8bb61db878981f0346ed211f1`؛ مقدار با `SHA256SUMS.txt` و digest ثبت‌شدهٔ GitHub برابر است. ZIP شامل GUI/CLI/worker، DLLها، داده OCR انگلیسی/فارسی و مجوزها است.

## آزمون‌های دستی/ارزیابی‌نشده

- در Preview منتشرشده، انتخاب فایل و ذخیره گزارش از طریق UI دستی بررسی نشده است؛ workflow فقط lifecycle پنجره را تأیید کرده.
- انتخاب/ذخیرهٔ دستی و بازبینی بصری GUI، نصب پاک Windows 10/11، stress enforcement سقف منابع worker، fuzz کامل decoder، sanitizer کل برنامه، SBOM و دقت میدانی/آزمون مستقل انجام نشده‌اند.
- fixtureهای مصنوعی و OCR آزمایشی اثبات جعل یا دقت کارشناسی نیستند. Preview stable نیست.

## Stage 03 — اجرای جاری

- تغییر آزمایشی DQT در شاخهٔ `codex/jpeg-quantization-metadata-20261218` دارای آزمون مصنوعی است: مقایسهٔ ۶۴ مقدار با marker بایت اصلی JPEG و رد مقدار صفر؛ پروتکل worker نیز شامل round-trip و رد وضعیت/ناحیهٔ نامعتبر است.
- آزمون‌ها هنوز روی این شاخه اجرا نشده‌اند؛ `cmake` در PATH ماشین توسعه در دسترس نیست. نتیجهٔ Windows CI برای head دقیق باید پیش از ادغام ثبت شود.
- آزمون مصنوعی فقط صحت parser/پروتکل مهندسی را می‌سنجد؛ دیتاست واقعی مجاز، نرخ خطا یا اعتبار میدانی را نمی‌سنجد.
