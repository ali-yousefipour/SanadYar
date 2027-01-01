# گزارش آزمون و معیار انتشار — 2026-12-18

## Stage 12 — مقایسهٔ گروهی پایه از CLI (PR #20)

- PR [#20](https://github.com/ali-yousefipour/SanadYar/pull/20) با squash در commit `af7820515c0fd1deac7d7c6ef74f3c2dacb93841` ادغام شد. API گروه ۲ تا ۳۲ ورودی را می‌پذیرد، نام فایل را بدون مسیر کامل نگه می‌دارد، و خطای یک فایل را از سایر ردیف‌ها جدا می‌کند.
- `document_integration` روی JPEGهای مصنوعی EXIF، metadata منتخب، DQT، SHA-256 تکراری، dHash، خروجی HTML، عدم نشت مسیر، حذف OCR/GPS، و سقف/حداقل تعداد فایل را بررسی کرد.
- [Run #112](https://github.com/ali-yousefipour/SanadYar/actions/runs/53198674232): Core CTest چهار از چهار و Windows CTest هفت از هفت گذشت؛ Release build، package CLI smoke روی دو PNG تکراری، گزارش hash برابر و caveatهای dHash، OCR فارسی/انگلیسی و lifecycle پنجره نیز موفق بودند.
- Preview [`v0.1.0-preview.af7820515c0fd1deac7d7c6ef74f3c2dacb93841`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.af7820515c0fd1deac7d7c6ef74f3c2dacb93841) Portable ZIP برابر 25,214,174 بایت منتشر کرد. فایل دریافت‌شده با `SHA256SUMS.txt` و digest GitHub تطبیق کرد: `6240d878865b3f785a1de38ec1aba25d62e844ce4db3e149fffebaef9e352349`.
- این آزمون‌های مصنوعی، صحت مقایسهٔ داده‌های fixture و مسیر اجرا را می‌سنجند؛ خوشه‌بندی، تشخیص outlier، PRNU، تطبیق صحنه، نرخ خطای میدانی یا دقت جعل را ارزیابی نمی‌کنند. این قابلیت در GUI نیست.

## Stage 10 — زوم، annotation محلی و preview 2048 (PR #17)

- [Run #103](https://github.com/ali-yousefipour/SanadYar/actions/runs/53163270510)، head `413f0bc3f663a47fc84c4a00966e39317a0ce027`: Core CTest برابر ۴/۴ و Windows CTest برابر ۷/۷ گذشت؛ MSVC Release build، بسته‌بندی portable، CLI/OCR فارسی/گزارش، provenance EXIF و lifecycle پنجرهٔ بومی موفق شدند.
- artifact بیرونی ID `18411495935`، اندازهٔ ۲۵٬۱۳۹٬۸۱۵ بایت و digest `sha256:8920821fd0244ca80e1f42b5f9d68b566a54469af25e7fa3190bd183b83ca5b0` است. Portable ZIP داخلی ۲۵٬۲۰۳٬۰۲۰ بایت بود؛ SHA-256 محلی `45245550337e4d7ab555df7bf3482b3729e7e1d1cfbf2d7f0d9b91b0f65aaf51` با `SHA256SUMS.txt` تطبیق کرد.
- smoke خودکار GUI فقط بازشدن و بسته‌شدن پنجره را بررسی کرد. تعامل دستی annotation، JSONL و zoom با fixture مصنوعی کامل نشد؛ در اجرای محلی برنامه تصویر ازپیش‌انتخاب‌شده‌ای نمایش داده شد و هیچ اطلاعات یا گزارشی از آن ذخیره نشد.
- این نتایج صحت فنی build و regression را نشان می‌دهند، نه دقت جرم‌شناسی میدانی. آستانه‌ها calibration نشده‌اند و عملکرد روی اسکن‌ها/دوربین‌ها benchmark نشده است.

## Stage 09 — خوانش آفلاین QR و بارکد

- [Run #94](https://github.com/ali-yousefipour/SanadYar/actions/runs/50320238133) روی commit قابلیت `746caba2d5a309ade82a2f5fbd5e9dabd87893b4` موفق شد: Core CTest برابر ۴/۴ و Windows Release/CTest برابر ۷/۷، شامل آزمون QR مصنوعی، escaping گزارش HTML و رفت‌وبرگشت نتیجه از worker ویندوز.
- بستهٔ Portable در همان run CLI/OCR انگلیسی (`TEST`)، OCR فارسی در مسیر Unicode، گزارش فارسی، SHA-256 و provenance EXIF، و موتور ZXing روی تصویر مصنوعیِ بدون کد (`decoded-symbols=0`) را گذراند. GUI بومی فقط بازشدن پنجره و بسته‌شدن تمیز را گذراند؛ انتخاب فایل، ذخیرهٔ گزارش و بازبینی بصری هنوز دستی بررسی نشده‌اند.
- artifact با ID `17238111298`، حجم ۲۵٬۰۹۸٬۳۰۵ بایت و digest آپلود GitHub برابر `sha256:eaaa75362265b6e61ce21142187fe5c8f002b1c8fcc91f32978a366c4cb07bb0` ساخته شد.
- ابتدا آزمون worker ناسازگاری قرارداد را پیدا کرد: `signal_description` بدون `raw_signal` رد می‌شد. موتور QR اکنون فیلد سیگنال را خالی می‌گذارد و round-trip worker در run #94 موفق است.
- QR/بارکد فقط رمزگشایی و مکان هندسی را نشان می‌دهد؛ payload یا اعتبار شناسه با صادرکننده تطبیق داده نمی‌شود. آزمون‌ها مصنوعی‌اند و ارزیابی میدانی اسناد ایرانی انجام نشده است.

## Stage 08 — PR #14، رابط فارسی و CI ویندوز

- [Run #73](https://github.com/ali-yousefipour/SanadYar/actions/runs/50292324888) روی head نهایی PR، commit `41edc4b5f9a25c93ba67d372dec08609a6ee28e3`، Core ۴/۴، Windows ۷/۷، Release، CLI/OCR بسته، گزارش فارسی و lifecycle پنجره را گذراند.
- PR #14 در commit `776586533c22bce597b0b6f44703ec7697316a6b` ادغام شد. [Run #74 روی main](https://github.com/ali-yousefipour/SanadYar/actions/runs/50292814477) Core ۴/۴ و Windows ۷/۷، build Release، CLI/OCR بسته، OCR فارسی، Unicode/provenance، گزارش فارسی، lifecycle پنجره و job انتشار را با موفقیت گذراند.
- [Preview منتشرشده](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.776586533c22bce597b0b6f44703ec7697316a6b) به SHA ادغام دقیق اشاره دارد. فایل Portable پس از دریافت محلی ۲۳٬۸۳۹٬۴۷۴ بایت بود؛ SHA-256 آن `6dc0920d42e952460d45c6777a024db37b5ebdf246255a9d35a70db8d696f77d` با `SHA256SUMS.txt` برابر شد. digest artifact خارجی Run #74 برابر `sha256:f11921fc75ee1ad0ad7bda1c5ec0eddcdc8a21177f806538d32d96f355e515e4` است.
- Run [#69](https://github.com/ali-yousefipour/SanadYar/actions/runs/50264495599) روی head اولیهٔ PR، commit `8ae46c09b2c622c854a37d453942f77b67f8a9f5`، موفق بود. Core CTest برابر ۴/۴ و Windows CTest برابر ۷/۷ (`forensic_core`, `persian_finding_explanations`, `analysis_control`, `worker_protocol`, `document_integration`, `copy_move_sift_synthetic`, `jpeg_dct_histogram_synthetic`)؛ Windows Release نیز build شد.
- Run [#70](https://github.com/ali-yousefipour/SanadYar/actions/runs/50288125621) روی commit `f3c37ec3a817571e24131aaf8eaf5115b2d6378e` نیز Core ۴/۴ و Windows ۷/۷ را گذراند؛ build، packaged CLI/OCR و Persian report check موفق بودند. artifact با ID `17222808656` و digest بیرونی `sha256:548c4fe27996e8ffdf814befacbf5337acee7c6fdf31d684dd7354fccacae198` دریافت و تطبیق داده شد. ZIP داخلی `23,839,102` بایت بود؛ SHA-256 `2210ee4d5c44d1d1d08e3fcd8c9a0495cee7ef24f86299728c6dd3bbf7f9e583` با `SHA256SUMS.txt` برابر شد.
- Run [#71](https://github.com/ali-yousefipour/SanadYar/actions/runs/50290324433) روی commit `de015069c3e3f6190634935a20bf5e769d0b3571` نیز Core ۴/۴ و Windows ۷/۷ را گذراند، از جمله آزمون مسیر Unicode در `worker_protocol` و `document_integration`، CLI/OCR بسته، گزارش فارسی و lifecycle پنجره. artifact ID `17224695906` با digest GitHub `sha256:a58b772575d75ae6bf58bd4719d4fc2af9ce932160274f39dd61f9347e139ef6` ساخته شد؛ download/manifest-check محلی آن هنوز انجام نشده است.
- Run [#72](https://github.com/ali-yousefipour/SanadYar/actions/runs/50291759821) روی commit `3ac25c739b17f525990d43e7e77fce4c004428d6` نیز Core ۴/۴ و Windows ۷/۷ را گذراند. هشدارهای `u8path` و تبدیل `int` به `uint8_t` در fixtureها دیگر در build log دیده نشدند. artifact ID `17223408202` با digest `sha256:48f7ddb52ba3d5f6e57156f213c289eda10bfb5f8254a5cab328420da458eb61` ثبت شد.
- smoke بستهٔ Portable شامل CLI/OCR انگلیسی، OCR فارسی در مسیر Unicode، SHA ورودی، provenance EXIF، lifecycle پنجرهٔ بومی و assert گزارش فارسی (`شرح فارسی`) بود. این‌ها کنترل مهندسی/بسته‌بندی‌اند، نه ارزیابی دقت میدانی.
- artifact با ID `17213155039`، digest بیرونی `sha256:023772c04f11001ca7da230399beac930b087f34cf8e26c1db703e94a340c210` و فایل Portable داخلی با اندازهٔ `23,839,101` بایت دریافت شد. هش داخلی `d26475e8d28229ad16029b95c9c1a4ae61905e4c92207420c3e49164f152ce39` با `SHA256SUMS.txt` برابر بود. محتوای فایل اجرایی، CLI، worker، DLLها، tessdata و مجوزها وجود داشت.
- اجرای برنامه روی تصویر مصنوعی کامل نشد؛ پنجره به یک فایل محلی موجود رسید و رابط بدون ذخیرهٔ گزارش بسته شد. هیچ گزارش یا fixture واقعی به مخزن اضافه نشد. screenshot پنجرهٔ خالی، بریده‌شدن متن چند کنترل را نشان داد و عرض کنترل‌ها اصلاح شده است.
- اجرای انتخاب فایل و ذخیرهٔ گزارش با fixture مصنوعی در GUI کامل نشده و بازبینی تعاملی پس از اصلاح اندازهٔ کنترل‌ها باقی است. Narrator/high-contrast، نصب پاک Windows 10/11، stress سقف منابع، fuzz کامل، sanitizer کل برنامه، SBOM و دقت میدانی نیز معیارهای باز هستند.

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

## Stage 03 — PR #7، commit قابلیت

- [Run #44](https://github.com/ali-yousefipour/SanadYar/actions/runs/50190694823) روی commit قابلیت `b82195a0b13272d2283119a145fa06991d6dbfec` موفق شد: Core CTest برابر ۳/۳؛ Windows Release و CTest برابر ۵/۵ شامل `document_integration` و `worker_protocol`.
- `document_integration` روی JPEG مصنوعی، ۶۴ مقدار گزارش‌شده را با بایت‌های DQT اصلی مقایسه کرد، رد مقدار صفر را بررسی کرد و انتقال نتیجه از worker ویندوز را گذراند. `worker_protocol` round-trip و رد وضعیت/ناحیهٔ نامعتبر را بررسی کرد.
- portable package، CLI/OCR انگلیسی، OCR فارسی در مسیر Unicode، SHA ورودی و lifecycle پنجرهٔ بومی موفق شدند. job انتشار روی PR طبق workflow اجرا نمی‌شود.
- artifact run #44 با SHA بیرونی `7da475ea3d10f649e6df8c90f8cb6df2fc4e87d2255d83bbc6429e0e996332bc` و portable ZIP داخلی 23,791,497 بایت / SHA-256 `e22ba7cfca05b8dedcd91d13f087a1006cd347c7e42e1451cdf26226cb941740` تطبیق داده شد؛ وجود فایل‌های اجرا، README، OCR و مجوزها بررسی شد.
- CMake محلی در PATH موجود نیست. Run #45 روی head نهایی مستندات و PR #7 گذشت.
- آزمون مصنوعی فقط صحت parser/پروتکل مهندسی را می‌سنجد؛ دیتاست واقعی مجاز، نرخ خطا یا اعتبار میدانی را نمی‌سنجد.

## انتشار Stage 03 روی main

- Run [#45](https://github.com/ali-yousefipour/SanadYar/actions/runs/50191991556) روی head نهایی PR #7 یعنی `412f6d6bd079de10509a4baced83e3ee9f8f5e01` موفق بود. Run [#46](https://github.com/ali-yousefipour/SanadYar/actions/runs/50192558266) روی merge commit `b4a411e2de4531470480735fb642958791ca7001` نیز هر دو job و انتشار را گذراند.
- [Preview Stage 03](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001) به SHA ادغام اشاره می‌کند. ZIP برابر 23,791,413 بایت و SHA-256 آن `bde9f1f768cc2e0a4f2be6f6bf44a30b131851aee7140e29121fa5e776bab7b0` است؛ digest با `SHA256SUMS.txt` تطبیق داده شد.
- ZIP منتشرشده در CLI روی fixture JPEG مصنوعیِ ذخیره‌شده زیر مسیر فارسی اجرا شد؛ گزارش شامل `jpeg-quantization-tables v1.0` بود و SHA-256 گزارش با بایت‌های fixture برابر شد.
- شواهد بسته شامل OCR فارسی/انگلیسی و چرخهٔ عمر پنجرهٔ بومی است؛ انتخاب فایل و ذخیره گزارش از طریق UI، نصب پاک Windows 10/11، stress سقف‌های منابع، fuzz/sanitizer کامل و ارزیابی میدانی هنوز انجام نشده‌اند.

## Stage 03 ادامه — EXIF محدود

- fixture جدید در `document_integration` جدول پایهٔ تگ‌ها را در هر دو endian، تاریخ‌ها، ابعاد، Orientation، وجود GPS pointer بدون مختصات و offset خارج از محدوده می‌سنجد. آزمون بایت‌های اصلی و SHA نیز حفظ شده است.
- Run [#47](https://github.com/ali-yousefipour/SanadYar/actions/runs/50196811460) روی commit `b795acea72b860ddf193ee9e8914c8761834a897` موفق شد: Core ۳/۳؛ Windows Release و CTest ۵/۵، از جمله `document_integration`, `copy_move_sift_synthetic` و `worker_protocol`.
- CLI بسته OCR انگلیسی `TEST` را خواند؛ CLI بسته در مسیر Unicode OCR فارسی، SHA ورودی و lifecycle پنجرهٔ بومی را نیز گذراند.
- این آزمون‌ها synthetic/engineering هستند و نرخ خطای میدانی یا دقت کارشناسی را نمی‌سنجند.
- Run [#48](https://github.com/ali-yousefipour/SanadYar/actions/runs/50197390675) روی head نهایی `a65304c9f22a28b848a684ab98a366303bffc552` نیز Core ۳/۳، Windows ۵/۵ و package/OCR/GUI checks را گذراند.
- PR #8 در `8dba27cc312db0dcac9ffa83db0e8296728620f2` ادغام شد؛ main Run [#49](https://github.com/ali-yousefipour/SanadYar/actions/runs/50197917665) موفق شد. Release [`v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2) به همان commit اشاره می‌کند. ZIP: 23,797,969 bytes، SHA-256 `7cce659fe6507f464bc6057cdb065890959c8570fcfc7059a4913291f4877e1d`؛ download با manifest تطبیق داده شد.
- CLI منتشرشده روی JPEG مصنوعی EXIF در مسیر Unicode اجرا شد؛ وجود `jpeg-exif-metadata v1.0` و `Make=Test` و برابر بودن SHA گزارش/ورودی بررسی شد. داده synthetic به ارزیابی میدانی تبدیل نمی‌شود.
- انتخاب فایل/ذخیره گزارش از طریق UI، نصب پاک Windows 10/11، stress سقف‌های منابع، fuzz/sanitizer کامل و ارزیابی مستقل هنوز انجام نشده‌اند؛ نسخه stable نیست.
- PR [#10](https://github.com/ali-yousefipour/SanadYar/pull/10) offset مطلق entry/value را به گزارش اضافه کرد. Runهای [#52](https://github.com/ali-yousefipour/SanadYar/actions/runs/50204880044)، [#53](https://github.com/ali-yousefipour/SanadYar/actions/runs/50205459138) و [#54](https://github.com/ali-yousefipour/SanadYar/actions/runs/50206057959) موفق شدند: Core ۳/۳؛ Windows Release و CTest برابر ۵/۵؛ packaged CLI روی JPEG مصنوعی در مسیر فارسی، header/entry/value offsetها و SHA را بررسی کرد؛ OCR انگلیسی/فارسی و GUI lifecycle نیز موفق بودند.
- PR #10 با squash در `e4ff506023b4d50a45b10f8bc9565154ccaad177` ادغام شد؛ main [Run #55](https://github.com/ali-yousefipour/SanadYar/actions/runs/50206409767) Core/Windows/Release را گذراند. Preview [`v0.1.0-preview.e4ff506023b4d50a45b10f8bc9565154ccaad177`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.e4ff506023b4d50a45b10f8bc9565154ccaad177) ZIP برابر 23,799,030 بایت با SHA-256 `3e8af2668783cb2f21890d860d76d67fb3b6234f44f11e4755c346b40ef641e4` منتشر کرد؛ SHA فایل دانلودی، digest GitHub و `SHA256SUMS.txt` برابر بودند.
- ZIP دانلود و استخراج شد؛ CLI خود release روی fixture مصنوعی در مسیر Unicode، `header-byte-offset=12`، `Make=Test` با offsetهای 22/50، `Orientation=6` با offsetهای 34/42، و SHA `451695b820d298fb34e8ddb93f38e979d49ff2bd46cb8b43c6c75fe6e4c42210` را مطابق fixture گزارش کرد. این شاهد package smoke است، نه ارزیابی میدانی.

## Stage 03 ادامه — PR #12 و statistic خام ضرایب DCT

- Run [#60](https://github.com/ali-yousefipour/SanadYar/actions/runs/50214170580) روی قابلیت `688b14afff50cf82bf2fb3d35f3df275c649c2fc` موفق شد: Core CTest برابر ۳/۳؛ Windows Release و CTest برابر ۶/۶ (`document_integration`, `jpeg_dct_histogram_synthetic` و سایر تست‌ها).
- `jpeg_dct_histogram_synthetic` histogram نرم را در برابر comb تناوبی و ورودی خالی سنجید. `document_integration` JPEG مصنوعی تک‌بار/دوباره‌فشرده را فقط برای دسترسی به coefficient reader بررسی کرد و ورودی JPEG ناقص و raster بزرگ را پوشش داد؛ آزمون worker نیز result را round-trip کرد.
- بسته‌بندی Portable، smoke CLI روی JPEG مصنوعی همراه شناسهٔ موتور و SHA ورودی، OCR انگلیسی `TEST`، OCR فارسی در مسیر Unicode، SHA ورودی و lifecycle پنجرهٔ بومی موفق شدند. artifact Actions با شناسهٔ 17191075044 و digest بیرونی `d959353f286a7fd6cd78bc6491e19ed5606ed71cd4149f31729aeac5026fc62c` ساخته شد؛ ZIP هنوز به‌صورت مستقل دانلود و اجرا نشده است.
- این آزمون‌های synthetic/engineering دقت، نرخ کشف یا اعتبار میدانی را نمی‌سنجند.
- head نهایی PR #12 با commit `b791aac542741354f81a1004e9c1cbc1ea9c5c09` در [Run #63](https://github.com/ali-yousefipour/SanadYar/actions/runs/50216777545) تأیید شد: Core CTest سه‌ازسه و Windows Release/CTest شش‌ازشش. CLI بسته، OCR انگلیسی `TEST`، OCR فارسی در مسیر Unicode، SHA ورودی، fixtureهای synthetic JPEG و lifecycle پنجرهٔ بومی موفق بودند. لاگ نهایی MSVC دیگر C4611 یا C4324 مربوط به reader را ندارد؛ هشدارهای قبلی `u8path` و conversion در فایل‌های دیگر باقی‌اند.
- PR #12 در merge commit `b1e30a9db1350a654c4ca5c8c577be502d721694` ادغام شد. [Run #64](https://github.com/ali-yousefipour/SanadYar/actions/runs/50217166600) روی main Core CTest سه‌ازسه، Windows CTest شش‌ازشش و job انتشار موفق داشت. artifact Actions با شناسهٔ `17190664840` و digest بیرونی `8beef5d5c9e01d843ae441f82bf67018cdc5a6180ac2c421149873f663c005c0` ساخته شد.
- Preview [`v0.1.0-preview.b1e30a9db1350a654c4ca5c8c577be502d721694`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b1e30a9db1350a654c4ca5c8c577be502d721694) ZIP برابر 23,806,731 بایت و SHA-256 برابر `a1a3a2721ef29dc2a459b7a34b997be9962647f4918e97463f3ca933032fb3ab` منتشر کرد؛ ZIP دانلودشده با manifest و digest asset GitHub تطبیق داده شد.
- CLI خود ZIP منتشرشده روی JPEG مصنوعی در مسیر فارسی اجرا شد؛ گزارش، DCT v1.0 و SHA ورودی `f97295ccd63daf35a5631d5d710ebbcc1393e1a4e535bdf45675a3b427c82a1e` را ثبت کرد. آزمون package شامل انتخاب فایل یا ذخیرهٔ گزارش با GUI نبود؛ lifecycle پنجره را فقط در CI smoke سنجید. ارزیابی مستقل/میدانی و stable بودن ادعا نمی‌شود.

## Stage 11 — منو، راهنما و اطلاعات برنامه

- PR [#18](https://github.com/ali-yousefipour/SanadYar/pull/18) commit `9f27b713babd6e73d3c74ddf831bdab3bb852913` را با منوهای پرونده/نمایش/راهنما، F1، اطلاعات برنامه‌نویس، نام‌گذاری روشن کادر دستکاری و راهنمای کامل کاربر اضافه کرد. [Run #106](https://github.com/ali-yousefipour/SanadYar/actions/runs/53165965197) موفق شد: Core چهار از چهار؛ Windows Release و CTest هفت از هفت، بسته‌بندی، OCR فارسی، CLI و lifecycle پنجره نیز موفق بودند.
- PR با squash در `39daffe8906c2fc9d2b5d539df4e4260480ed0cb` ادغام شد. [Run #107](https://github.com/ali-yousefipour/SanadYar/actions/runs/53166260095) روی main، Core ۴/۴، Windows ۷/۷ و job انتشار را گذراند.
- Preview [`v0.1.0-preview.39daffe8906c2fc9d2b5d539df4e4260480ed0cb`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.39daffe8906c2fc9d2b5d539df4e4260480ed0cb) منتشر شد. Portable ZIP با حجم 25,205,083 بایت دانلود شد؛ SHA-256 فایل برابر digest GitHub و `SHA256SUMS.txt` است: `ba8b4e16ce762a982f38beb93099024b12f1c62bf2092fdb1c2cabecf357f601`.
- lifecycle پنجره در CI پاس شد اما تعامل واقعی منو، پنجره‌های راهنما/درباره و رسم کادر در UI runner آزمایش نشد. آزمون‌های مهندسی و مصنوعی دقت یا نرخ خطای میدانی را مشخص نمی‌کنند.
