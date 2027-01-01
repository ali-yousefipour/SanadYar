# وضعیت سندیار — 2026-12-18

## آخرین وضعیت — 2027-01-01

- PR [#20](https://github.com/ali-yousefipour/SanadYar/pull/20) در commit `af7820515c0fd1deac7d7c6ef74f3c2dacb93841` ادغام شد. مقایسهٔ گروهی پایه برای ۲ تا ۳۲ تصویر از CLI گزارش خام SHA-256، EXIF منتخب، dHash و DQT می‌سازد؛ خوشه‌بندی/outlier، PRNU یا داوری جعل را انجام نمی‌دهد.
- [Run #112](https://github.com/ali-yousefipour/SanadYar/actions/runs/53198674232) روی main موفق شد: Core CTest چهار از چهار، Windows CTest هفت از هفت، Portable CLI smoke برای مقایسهٔ دو فایل تکراری و OCR/GUI lifecycle؛ job انتشار هم پاس شد.
- Preview [`v0.1.0-preview.af7820515c0fd1deac7d7c6ef74f3c2dacb93841`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.af7820515c0fd1deac7d7c6ef74f3c2dacb93841) منتشر شد. ZIP با حجم 25,214,174 بایت دانلود و بررسی شد؛ SHA-256 فایل، `SHA256SUMS.txt` و digest ثبت‌شدهٔ GitHub برابر `6240d878865b3f785a1de38ec1aba25d62e844ce4db3e149fffebaef9e352349` است.
- قابلیت مجموعه فقط در CLI است؛ منوی GUI، تعیین outlier، PRNU، AI معتبر، C2PA و ارزیابی میدانی مستقل همچنان بازند.

- رابط منوهای فارسی، راهنمای F1، «دربارهٔ سندیار»، نام‌گذاری روشن‌تر کادر دستکاری و چیدمان تمام‌عرض کنترل‌های آموزش در PR [#18](https://github.com/ali-yousefipour/SanadYar/pull/18) ادغام شد؛ تگ Preview [`v0.1.0-preview.39daffe8906c2fc9d2b5d539df4e4260480ed0cb`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.39daffe8906c2fc9d2b5d539df4e4260480ed0cb) به commit `39daffe8906c2fc9d2b5d539df4e4260480ed0cb` اشاره می‌کند.
- [Run #107](https://github.com/ali-yousefipour/SanadYar/actions/runs/53166260095) روی main موفق شد: Core برابر ۴/۴، Windows برابر ۷/۷، ساخت Release، OCR فارسی، CLI بسته و lifecycle پنجره؛ مرحلهٔ انتشار هم موفق بود.
- بستهٔ منتشرشده با حجم 25,205,083 بایت دانلود شد؛ digest GitHub و `SHA256SUMS.txt` و SHA-256 محاسبه‌شده همگی `ba8b4e16ce762a982f38beb93099024b12f1c62bf2092fdb1c2cabecf357f601` هستند.
- CI چرخهٔ عمر پنجره را تأیید می‌کند؛ کلیک تعاملی روی منوها و گشودن پنجره‌های راهنما/درباره جداگانه در UI runner خودکار نشده است. اعتبارسنجی میدانی موتور، کالیبراسیون و پیاده‌سازی C2PA/AI همچنان بازند.

## مشاهدهٔ محلی بعدی — 2027-01-01

- شاخهٔ `codex/offline-qr-barcode-evidence-20261218` اکنون commit `413f0bc3f663a47fc84c4a00966e39317a0ce027` را دارد. تغییرهای پیشین WIP بررسی شدند، دو خطای MSVC با بازخورد CI رفع شدند و شاخه به origin push شد.
- PR #17 روی head فعلی در [Run #103](https://github.com/ali-yousefipour/SanadYar/actions/runs/53163270510) پاس شد: Core برابر ۴/۴ و Windows برابر ۷/۷؛ ساخت Release، بسته‌بندی Portable، OCR فارسی، آزمون‌های CLI و lifecycle پنجره نیز موفق بودند.
- بستهٔ داخلی Run #103 برابر ۲۵٬۲۰۳٬۰۲۰ بایت است؛ SHA-256 برابر `45245550337e4d7ab555df7bf3482b3729e7e1d1cfbf2d7f0d9b91b0f65aaf51` با `SHA256SUMS.txt` برابر بود. artifact بیرونی CI: `sha256:8920821fd0244ca80e1f42b5f9d68b566a54469af25e7fa3190bd183b83ca5b0`.
- بازبینی تعاملی annotation با fixture مصنوعی کامل نشد: برنامه یک تصویر محلیِ ازپیش‌انتخاب‌شده نشان داد؛ از آن تصویر استفاده یا گزارشی ذخیره نشد. شواهد UI فعلی فقط smoke باز و بسته شدن پنجره از CI است.
- ابزارهای build در میزکار نصب نیستند، ولی CI ویندوز و Core همین revision را ساخته و آزموده است. دقت میدانی و کالیبراسیون اندازه‌گیری نشده‌اند. موتور AI، اعتبارسنجی C2PA، تحلیل گروهی/PRNU، benchmark مستقل و انتشار commit ادغام‌شده همچنان بازند.

## Stage 08 — بازبینی فارسی و رابط Win32 (PR #14)

- PR [#14](https://github.com/ali-yousefipour/SanadYar/pull/14) با squash در commit `776586533c22bce597b0b6f44703ec7697316a6b` ادغام شد. تغییرها میز مرور بومی راست‌چین، شرح/محدودیت فارسی هر یافته، مختصات پیکسل مبدأ، گزارش HTML فارسی، اصلاح عرض دکمه‌ها و گزینهٔ overlay، و pin کردن Actions با SHA کامل را پوشش می‌دهند. الگوریتم‌های تشخیص تغییر نکرده‌اند.
- بازبینی منابع عمومی شامل PhotoHolmes و IMDL-BenCo برای benchmark تکرارپذیر، TGIF برای محدودیت تعمیم دستکاری‌های مولد، ابزارهای نمایش محلی و راهنمای DPI/accessibility ویندوز بود؛ کد، مدل و آستانه از مخزن دیگر کپی نشده است. منبع‌ها در `RESEARCH_NOTES.md` آمده‌اند.
- Run [#69](https://github.com/ali-yousefipour/SanadYar/actions/runs/50264495599) روی head اولیهٔ `8ae46c09b2c622c854a37d453942f77b67f8a9f5` موفق شد: Core CTest برابر ۴/۴ و Windows برابر ۷/۷، Release build، CLI/OCR بسته، ورودی Unicode، provenance/SHA و آزمون lifecycle رابط بومی. این run پیش از اصلاح ابعاد نهایی و ارتقای Actionهای CI انجام شده؛ نتیجهٔ head تازه باید در ادامه ثبت شود.
- Run [#70](https://github.com/ali-yousefipour/SanadYar/actions/runs/50288125621) روی `f3c37ec3a817571e24131aaf8eaf5115b2d6378e` هم Core ۴/۴ و Windows ۷/۷، Release build، smoke بسته و lifecycle رابط را گذراند. actionهای Node 24 با pin کامل اجرا شدند و هشدار deprecated مربوط به actionها تکرار نشد.
- Run [#71](https://github.com/ali-yousefipour/SanadYar/actions/runs/50290324433) روی `de015069c3e3f6190634935a20bf5e769d0b3571` Core ۴/۴ و Windows ۷/۷، packaged CLI/OCR، Persian report check و lifecycle پنجره را گذراند. هشدار `u8path` رفع شد.
- Run [#72](https://github.com/ali-yousefipour/SanadYar/actions/runs/50291759821) روی `3ac25c739b17f525990d43e7e77fce4c004428d6` نیز Core ۴/۴ و Windows ۷/۷ و packaged CLI/OCR را گذراند؛ هشدارهای تبدیل fixture هم حذف شدند.
- artifact run #70 با شناسهٔ `17222808656` و digest بیرونی `sha256:548c4fe27996e8ffdf814befacbf5337acee7c6fdf31d684dd7354fccacae198` دانلود شد. ZIP داخلی Portable برابر `23,839,102` بایت است؛ SHA-256 `2210ee4d5c44d1d1d08e3fcd8c9a0495cee7ef24f86299728c6dd3bbf7f9e583` با `SHA256SUMS.txt` برابر بود.
- artifact run #72 با شناسهٔ `17223408202` و digest metadata `sha256:48f7ddb52ba3d5f6e57156f213c289eda10bfb5f8254a5cab328420da458eb61` ساخته شد. این artifact متعلق به بررسی PR است؛ asset انتشار commit ادغام در run #74 جداگانه بررسی شد.
- بستهٔ همان run با artifact digest `sha256:023772c04f11001ca7da230399beac930b087f34cf8e26c1db703e94a340c210` و ZIP داخلیِ `23,839,101` بایتی بررسی شد. ZIP داخلی با `SHA256SUMS.txt` برابر بود: `d26475e8d28229ad16029b95c9c1a4ae61905e4c92207420c3e49164f152ce39`.
- بازبینی پنجرهٔ اولیه، کوتاه‌شدن بخشی از متن دکمه‌ها و کنترل overlay را در اندازهٔ پیش‌فرض نشان داد؛ عرض کنترل‌ها در این follow-up زیاد شده است. آزمون تعاملی انتخاب fixture مصنوعی و ذخیرهٔ گزارش هنوز کامل نشده است؛ هیچ گزارش آزمایشی ذخیره نشد.
- تبدیل UTF-8 در worker protocol و مسیر tessdata اکنون `std::u8string` و سازندهٔ `path` را به‌کار می‌برد؛ آزمون Unicode در Run #71 گذشت. تبدیل‌های fixture هسته نیز صریح شدند و Run #72 آن‌ها را گذراند.
- Run [#73](https://github.com/ali-yousefipour/SanadYar/actions/runs/50292324888) روی head نهایی PR، commit `41edc4b5f9a25c93ba67d372dec08609a6ee28e3`، Core ۴/۴ و Windows ۷/۷، Release، CLI/OCR بسته، گزارش فارسی و lifecycle پنجره را گذراند.
- پس از ادغام، [Run #74](https://github.com/ali-yousefipour/SanadYar/actions/runs/50292814477) روی `main` و commit `776586533c22bce597b0b6f44703ec7697316a6b` با موفقیت تمام شد: Core ۴/۴، Windows ۷/۷، بسته‌بندی و smoke CLI/OCR انگلیسی/فارسی، provenance/مسیر Unicode، بررسی گزارش فارسی، lifecycle رابط بومی و job انتشار.
- [Preview ادغام‌شده](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.776586533c22bce597b0b6f44703ec7697316a6b) به همین commit اشاره می‌کند. ZIP با اندازهٔ ۲۳٬۸۳۹٬۴۷۴ بایت از asset انتشار دریافت شد؛ SHA-256 محلی `6dc0920d42e952460d45c6777a024db37b5ebdf246255a9d35a70db8d696f77d` با `SHA256SUMS.txt` برابر بود. artifact بیرونی CI شناسهٔ `17224851540` و digest `sha256:f11921fc75ee1ad0ad7bda1c5ec0eddcdc8a21177f806538d32d96f355e515e4` دارد.
- این تغییر لایهٔ نمایش است، نه ارتقای دقت تشخیص. Stable همچنان به بازبینی تعاملی موفق، ارزیابی مستقل روی مجموعهٔ مجاز و نماینده، نصب پاک Windows 10/11، stress سقف‌های worker، fuzz decoderها، sanitizer و SBOM نیاز دارد.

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

## Stage 03 — DQT، EngineResult و Preview

- PR [#7](https://github.com/ali-yousefipour/SanadYar/pull/7)، شاخهٔ `codex/jpeg-quantization-metadata-20261218`، موتور توصیفی DQT از بایت JPEG اصلی، خروجی `EngineResult` و worker protocol v2 را اضافه می‌کند.
- [Run #44](https://github.com/ali-yousefipour/SanadYar/actions/runs/50190694823) روی commit قابلیت `b82195a0b13272d2283119a145fa06991d6dbfec` و [Run #45](https://github.com/ali-yousefipour/SanadYar/actions/runs/50191991556) روی head نهایی `412f6d6bd079de10509a4baced83e3ee9f8f5e01` موفق شدند: Core برابر ۳/۳ و Windows Release/CTest برابر ۵/۵؛ CLI/OCR بسته، OCR فارسی در مسیر Unicode و lifecycle پنجره نیز موفق بودند.
- artifact همان run با digest بیرونی `7da475ea3d10f649e6df8c90f8cb6df2fc4e87d2255d83bbc6429e0e996332bc` دریافت شد. ZIP داخلی 23,791,497 بایت و SHA-256 برابر `e22ba7cfca05b8dedcd91d13f087a1006cd347c7e42e1451cdf26226cb941740` است؛ با `SHA256SUMS.txt` تطبیق داده شد. محتوای README، GUI/CLI/worker، OCR فارسی/انگلیسی و مجوزها بررسی شد.
- PR #7 در merge commit `b4a411e2de4531470480735fb642958791ca7001` ادغام شد. [Run #46](https://github.com/ali-yousefipour/SanadYar/actions/runs/50192558266) روی main موفق شد و release job را هم گذراند.
- Preview [`v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001) به همان SHA اشاره می‌کند. ZIP برابر 23,791,413 بایت است؛ digest منتشرشده و مقدار manifest برابر `bde9f1f768cc2e0a4f2be6f6bf44a30b131851aee7140e29121fa5e776bab7b0` است. ZIP و manifest دانلود و تطبیق داده شده‌اند.
- در CLI بستهٔ منتشرشده، یک JPEG مصنوعی در مسیر فارسی پردازش شد؛ گزارش DQT را نشان داد و SHA آن با بایت ورودی fixture برابر بود. این فقط آزمون مهندسی synthetic است.
- `cmake` در PATH این workstation نیست؛ آزمون‌ها از CI اجرا شدند.
- این موتور double-JPEG، منشأ دوربین یا جعل را تعیین نمی‌کند؛ بازتعریف جدول بعد از اولین SOS در streamهای progressive پوشش داده نشده است.

## Stage 03 ادامه — EXIF ساختاری محدود

- PR [#8](https://github.com/ali-yousefipour/SanadYar/pull/8) با squash در merge commit `8dba27cc312db0dcac9ffa83db0e8296728620f2` ادغام شد. parser محدود APP1 EXIF برای Make، Model، Software، تاریخ‌ها، ابعاد و Orientation اضافه شد؛ مختصات GPS، MakerNotes، XMP/IPTC و thumbnail استخراج نمی‌شوند.
- fixture مصنوعی هر دو byte order، تگ‌های پایه، اختلاف timestamp، وجود GPS pointer بدون خروج مختصات و offset خراب را بررسی می‌کند؛ انتقال result از worker هم آزموده شد.
- [Run #47](https://github.com/ali-yousefipour/SanadYar/actions/runs/50196811460) روی commit قابلیت و [Run #48](https://github.com/ali-yousefipour/SanadYar/actions/runs/50197390675) روی head نهایی PR `a65304c9f22a28b848a684ab98a366303bffc552` موفق شدند. هر دو Core ۳/۳ و Windows Release/CTest ۵/۵، packaged CLI/OCR، OCR فارسی در مسیر Unicode، SHA ورودی و lifecycle پنجره را گذراندند.
- [Run #49](https://github.com/ali-yousefipour/SanadYar/actions/runs/50197917665) روی merge commit موفق شد و release job را کامل کرد. Preview [`v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2) به همان SHA اشاره می‌کند. ZIP برابر 23,797,969 بایت با SHA-256 `7cce659fe6507f464bc6057cdb065890959c8570fcfc7059a4913291f4877e1d` است؛ فایل دانلودی با manifest و digest GitHub تطبیق داده شد.
- CLI همان ZIP روی fixture JPEG مصنوعی در مسیر فارسی اجرا شد؛ گزارش موتور EXIF، `Make=Test` و SHA بایت ورودی را ثبت کرد. این آزمون، CTestهای synthetic و OCR مهندسی دقت میدانی یا اثبات اصالت نیستند.
- `cmake` و کامپایلر C++ محلی در PATH موجود نیستند؛ build و CTest از CI ویندوز و Core تأیید شده‌اند.
- PR [#10](https://github.com/ali-yousefipour/SanadYar/pull/10) offset صفرمبنای entry/value را کنار شواهد EXIF اضافه کرد؛ fixture هر دو byte order، Make خارجی و Orientation inline را می‌سنجد. [Run #52](https://github.com/ali-yousefipour/SanadYar/actions/runs/50204880044) روی head قابلیت `2ceae1563336e213022aa9899b139e37e2731b6c`، [Run #53](https://github.com/ali-yousefipour/SanadYar/actions/runs/50205459138) و [Run #54](https://github.com/ali-yousefipour/SanadYar/actions/runs/50206057959) روی headهای بعدی موفق شدند: Core سه‌ازسه، Windows پنج‌ازپنج، آزمون CLI بسته برای offset/SHA، OCR فارسی در مسیر Unicode و lifecycle پنجره.
- PR #10 با squash در merge commit `e4ff506023b4d50a45b10f8bc9565154ccaad177` ادغام شد؛ main [Run #55](https://github.com/ali-yousefipour/SanadYar/actions/runs/50206409767) نیز Core/Windows/Release گذراند. Preview [`v0.1.0-preview.e4ff506023b4d50a45b10f8bc9565154ccaad177`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.e4ff506023b4d50a45b10f8bc9565154ccaad177) به همان SHA اشاره می‌کند. ZIP برابر 23,799,030 بایت و SHA-256 برابر `3e8af2668783cb2f21890d860d76d67fb3b6234f44f11e4755c346b40ef641e4` است؛ digest asset و manifest تطبیق داده شد.
- ZIP منتشرشده دانلود و استخراج شد؛ CLI آن روی JPEG مصنوعی در مسیر فارسی، header offset برابر 12، `Make=Test` با entry/value برابر 22/50، Orientation با entry/value برابر 34/42 و SHA ورودی را گزارش کرد. این آزمون synthetic ارزیابی میدانی نیست.

## Stage 03 ادامه — statistic خام ضرایب DCT (PR #12، CI تأییدشده)

- [PR #12](https://github.com/ali-yousefipour/SanadYar/pull/12)، شاخهٔ `codex/jpeg-dct-periodicity-20261218`، موتور آزمایشی با شناسهٔ `jpeg-dct-histogram-periodicity v1.0` را اضافه کرد. libjpeg-turbo ضرایب quantized JPEG اصلی را از grid فعلی می‌خواند؛ component صفر، هفت AC منتخب و حداکثر ۱۵۰٬۰۰۰ بلوک با نمونه‌گیری یکنواخت بررسی می‌شوند.
- موتور پیش از ساخت آرایهٔ کامل ضرایب، JPEG را به ۶۴ MiB و raster را به حداکثر ۱۲۰۰۰ پیکسل در هر ضلع/۲۴ MP محدود می‌کند. `EngineResult` فقط statistic خام بی‌واحد و شواهد روش را ثبت می‌کند؛ classifier، threshold، localization، جست‌وجوی non-aligned grid یا ادعای احتمال ندارد.
- fixture histogram مثبت/منفی، JPEG مصنوعی تک/دوباره‌فشرده برای دسترسی به ضرایب، ورودی ناقص، رد raster بزرگ پیش از ساخت coefficient arrays و انتقال نتیجه از Windows worker افزوده شده‌اند. Run [#60](https://github.com/ali-yousefipour/SanadYar/actions/runs/50214170580) روی commit قابلیت `688b14afff50cf82bf2fb3d35f3df275c649c2fc` موفق شد: Core CTest سه‌ازسه، Windows Release و CTest شش‌ازشش؛ آزمون package CLI/OCR فارسی، وجود موتور در گزارش JPEG مصنوعی و lifecycle رابط بومی نیز گذشت.
- fixtureها آزمون مهندسی synthetic هستند، نه ارزیابی علمی/میدانی یا classifier. وضعیت head نهایی، انتشار Preview و اجرای مستقل بسته در بندهای بعد آمده‌اند.
- منبع و دامنه: مستند [`jpeg_read_coefficients()`](https://github.com/libjpeg-turbo/libjpeg-turbo/blob/main/doc/libjpeg.txt)، پژوهش periodicity histograms و روش مجزای [Integer Periodicity Maps](https://iris.polito.it/handle/11583/2505891). آزمون synthetic اثربخشی علمی یا میدانی را نمی‌سنجد.
- در head نهایی، مسیر خطای libjpeg به فایل C منتقل و state شامل decoder manager و jump buffer جداگانه تخصیص یافت؛ C4611 و C4324 در لاگ MSVC حذف شدند. [Run #63](https://github.com/ali-yousefipour/SanadYar/actions/runs/50216777545) روی head نهایی Core سه‌ازسه، Windows Release و CTest شش‌ازشش، packaged CLI/OCR انگلیسی/فارسی و lifecycle پنجره را گذراند.
- PR #12 با squash در merge commit `b1e30a9db1350a654c4ca5c8c577be502d721694` ادغام شد. main [Run #64](https://github.com/ali-yousefipour/SanadYar/actions/runs/50217166600) هر دو job Core و Windows و release را گذراند؛ CTest هسته ۳/۳ و Windows برابر ۶/۶ بود.
- Preview [`v0.1.0-preview.b1e30a9db1350a654c4ca5c8c577be502d721694`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b1e30a9db1350a654c4ca5c8c577be502d721694) به merge SHA اشاره می‌کند. ZIP با اندازهٔ ۲۳٬۸۰۶٬۷۳۱ بایت و SHA-256 برابر `a1a3a2721ef29dc2a459b7a34b997be9962647f4918e97463f3ca933032fb3ab` از release دانلود شد؛ SHA با digest GitHub و `SHA256SUMS.txt` برابر بود.
- CLI همان ZIP در مسیر فارسی روی JPEG مصنوعی اجرا شد؛ گزارش `jpeg-dct-histogram-periodicity v1.0` و SHA-256 ورودی `f97295ccd63daf35a5631d5d710ebbcc1393e1a4e535bdf45675a3b427c82a1e` را ثبت کرد. این شاهد بستهٔ مهندسی است؛ ارزیابی میدانی، نرخ خطا و تصمیم‌گیری اصالت را نمی‌سنجد.
