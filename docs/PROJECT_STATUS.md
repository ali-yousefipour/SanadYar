# وضعیت سندیار — 2026-12-18

## Stage 01 — Preview پیشین

- PR #1 و PR #2 بسته و ادغام شده‌اند؛ ادغام PR #2 در main با commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4` انجام شد.
- [Run #32](https://github.com/ali-yousefipour/SanadYar/actions/runs/50154224135) روی همین commit با موفقیت کامل شد: core، Windows build/CTest، بسته‌بندی، آزمون OCR فارسی در مسیر Unicode، بررسی SHA ورودی و چرخهٔ عمر پنجرهٔ بومی.
- Preview `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4` منتشر و target آن با همان commit تطبیق داده شد.
- ZIP منتشرشده دانلود و با manifest تطبیق داده شد: 21,943,536 bytes، SHA-256 برابر `e31eca23b0fbfa2323e66d3383068762efb3602823b176ebe46a22c39ce54eb8`. بسته شامل GUI، CLI، DLLها، مجوزها و `eng`/`fas` tessdata است.
- آن Preview از Stage 01 است و worker مرحلهٔ دوم را ندارد. انتخاب دستی فایل/ذخیرهٔ گزارش در GUI و نصب پاک Windows 10/11 هنوز تأیید نشده‌اند.

## Stage 02 — main و انتشار Preview

- PR #5 با squash در main ادغام شد؛ commit ادغام `16e5f95bd03b0f34a12e1962baba05ec961de4cd` است. PRهای #3 و #4 پس از ادغام کار تجمیعی به‌عنوان superseded بسته شدند.
- [Run #40](https://github.com/ali-yousefipour/SanadYar/actions/runs/50178738333) روی head نهایی PR `db8af0467e2d8d2fa1f97268d7f715b5785339e4` موفق شد: core، Windows Release build، هر ۵ CTest، portable CLI/OCR smoke، OCR فارسی در مسیر Unicode و lifecycle پنجرهٔ بومی.
- artifact همان run دانلود و بررسی شد. Portable ZIP برابر 23,773,471 بایت است؛ SHA-256 فایل با `SHA256SUMS.txt` برابر `cb6f37ff140e8a61bd121f6211f7155b0a9510625b9bc9406d949b68842cc028` شد. محتوا GUI، CLI، worker، DLLها، دادهٔ OCR انگلیسی/فارسی و مجوزها را دارد.
- [Run #41](https://github.com/ali-yousefipour/SanadYar/actions/runs/50179743085) روی commit ادغام main با موفقیت کامل شد: core، Windows Release، ۵ CTest، بسته‌بندی portable، OCR فارسی در مسیر Unicode، GUI lifecycle و انتشار.
- Preview مرحلهٔ دوم [`v0.1.0-preview.16e5f95bd03b0f34a12e1962baba05ec961de4cd`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.16e5f95bd03b0f34a12e1962baba05ec961de4cd) دقیقاً به commit ادغام اشاره می‌کند. ZIP منتشرشده دانلود و با manifest تطبیق داده شد: 23,773,454 بایت، SHA-256 برابر `bc574a18b859917ba86d7d52498f1227bae96af8bb61db878981f0346ed211f1`.
- مسیرهای نسبی ورودی، tessdata و model پیش از IPC مطلق می‌شوند. مسیر نسبی Unicode در Windows CTest و smoke بسته تأیید شد. مسیر ورودی نسبی در run #36 شکست CLI را آشکار کرد و اصلاح در `1701b68` آن را رفع کرد.
- CMake/MSVC روی این workstation موجود نیست؛ شواهد build از Windows CI است. بازبینی بصری و تعاملی GUI، نصب پاک Windows 10/11 و بررسی stress سقف‌های منابع باقی مانده‌اند.
- Worker با همان توکن کاربر اجرا می‌شود و sandbox دسترسی فایل یا شبکه نیست. Fuzz کامل decoderها، sanitizer کل برنامه، SBOM، Windows 10/11 تمیز و ارزیابی مستقل باقی مانده‌اند.

## گام بعدی

Preview مرحلهٔ دوم منتشر و checksum آن تأیید شده است. Stable مجاز نیست تا ارزیابی میدانی مستقل، GUI تعاملی، نصب پاک Windows 10/11 و stress سقف‌های worker انجام شوند.

## Stage 03 — توسعهٔ جاری، هنوز اعتبارسنجی نشده

- شاخهٔ `codex/jpeg-quantization-metadata-20261218` یک موتور توصیفی برای استخراج DQT از بایت JPEG اصلی، ثبت component selector و نمایش شواهد/تنظیمات/محدودیت/زمان به گزارش اضافه می‌کند.
- قالب `EngineResult` و نسخهٔ ۲ پیام نتیجهٔ worker نیز اضافه شده‌اند تا همین metadata با سقف اندازه و اعتبارسنجی parent منتقل شود.
- آزمون fixture JPEG مقدارهای خوانده‌شده را با بایت‌های marker مقایسه می‌کند و مقدار quantization صفر را رد می‌کند؛ آزمون worker فیلدهای جدید را round-trip می‌کند.
- در این workstation فرمان `cmake` موجود نیست. Windows integration و CTest برای این شاخه هنوز در CI اجرا نشده‌اند؛ تا موفقیت run دقیق head ادغام/انتشار انجام نمی‌شود.
- این موتور double-JPEG، منشأ دوربین یا جعل را تعیین نمی‌کند؛ بازتعریف جدول بعد از اولین SOS در streamهای progressive پوشش داده نشده است.
