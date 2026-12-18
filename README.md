# سندیار | SanadYar
ابزار آفلاین ویندوز برای غربالگری کارشناسی دستکاری دیجیتال اسناد. نسخه پیش‌نمایش، نه ابزار صدور حکم قطعی.

بسته‌های قابل دریافت در [فهرست GitHub Releases](https://github.com/ali-yousefipour/SanadYar/releases) هستند. نسخهٔ نرم‌افزار Preview برای غربالگری کارشناسی است؛ تا ارزیابی مستقل و میدانی، آن را stable تلقی نکنید.

## امکانات پیاده‌سازی‌شده
- میز تحلیل بومی Win32 فارسی و راست‌چین با پیش‌نمایش، فهرست یافته‌های فنی، شرح و محدودیت فارسی هر ناحیه، انتخاب صفحه، overlay و گزارش HTML فارسی؛ گزارش، شواهد خام موتور را هم برای بازبینی نگه می‌دارد.
- ورودی JPG/PNG/TIFF (فقط صفحه اول TIFF)، PDF چندصفحه‌ای در ویندوز (Windows PDF renderer، QPDF structure/metadata).
- SHA-256 روی همان بایت‌های ورودی که تحلیل می‌شوند، حفظ فایل اصلی، عدم ارسال اطلاعات به سرور و عدم بازنویسی گزارش موجود.
- تحلیل کاشی‌های ۳۲×۳۲: اختلاف نویز محلی، ELA برای JPEG و کپی پیکسلی دقیق بلوک‌های دارای بافت. مقایسه فقط میان گروه‌های مشابه شدت روشنایی/لبه با MAD؛ بلوک‌های مجاورِ نویز در ناحیه‌های کمکی گروه‌بندی می‌شوند و مقدار خام هر ناحیه بیشترین انحراف آن است. اختلاف رنگ به‌تنهایی ناحیهٔ یافته تولید نمی‌کند.
- موتور مستقل Copy-Move مبتنی بر SIFT: تطبیق توصیفگرهای محلی بین خانه‌های فضایی جدا، آزمون mutual-ratio و تخمین تبدیل similarity با RANSAC؛ جعبه‌های جفت A/B، تعداد inlier، مقیاس/چرخش و زمان روش در گزارش ثبت می‌شود. ترتیب جفت مشخص نمی‌کند کدام ناحیه اصل است.
- موتور توصیفی `jpeg-quantization-tables` نسخهٔ 1.0، جدول‌های DQT و نگاشت componentهای JPEG را مستقیماً از بایت‌های اصلی و به ترتیب zigzag ثبت می‌کند؛ نتیجه شامل شناسه/نسخه، وضعیت، شواهد، تنظیمات، زمان و محدودیت‌هاست. این موتور double-JPEG را تشخیص نمی‌دهد و جدول‌ها را به سازنده یا اصالت سند نسبت نمی‌دهد.
- موتور توصیفی `jpeg-exif-metadata` نسخهٔ 1.0، از TIFF ساختاری APP1 فقط Make، Model، Software، timestampهای پایه، ابعاد و Orientation را استخراج می‌کند؛ گزارش برای هر فیلد offset صفرمبنای entry و مقدار در بایت اصلی JPEG را ثبت می‌کند. مقادیر تأیید اصالت نیستند و مختصات GPS، MakerNotes، XMP/IPTC و thumbnail استخراج نمی‌شوند.
- موتور آزمایشی `jpeg-dct-histogram-periodicity` نسخهٔ 1.0، ضرایب DCT کوانتیزه‌شده را مستقیماً از JPEG اصلی می‌خواند و دامنهٔ خام تناوب histogram را برای هفت فرکانس AC منتخب ثبت می‌کند. این statistic بی‌واحد احتمال، classifier یا تشخیص double-JPEG نیست و آستانهٔ کالیبره‌شده ندارد؛ نمونه‌گیری بلوک روی شبکه یکنواخت و حداکثر ۱۵۰٬۰۰۰ بلوک است. ورودی تا ۶۴ MiB و raster تا ۲۴ MP محدود است؛ fixtureهای مصنوعی به‌تنهایی دقت میدانی را نشان نمی‌دهند.
- OCR فارسی و انگلیسی با Tesseract در صورت وجود tessdata؛ نتیجه OCR نیازمند بازبینی است.
- خوانش آفلاین QR و قالب‌های بارکد پشتیبانی‌شده با ZXing-C++؛ مختصات نماد، اندازه و SHA-256 محدودشدهٔ payload با سقف ۸ نماد برای هر صفحه و ۶۴ نماد برای هر سند ثبت می‌شود. پیش‌نمایش متن و هش payload به‌طور پیش‌فرض از گزارش حذف می‌شوند؛ برای درج آن‌ها گزینهٔ فارسی GUI یا پرچم CLI لازم است. پیش‌نمایش حداکثر ۲۰۴۸ بایت برای هر نماد است. هیچ URL، سامانهٔ صادرکننده یا API شبکه‌ای فراخوانی نمی‌شود و برای رمزگشایی امتیاز جعل محاسبه نمی‌شود.
- اجرای تحلیل GUI و CLI در `SanadYar-worker.exe` جداگانه؛ ارتباط pipe نسخه‌دار با سقف ۱۶۰ MiB، لغو با خاتمه Job Object، سقف ۱ GiB حافظه، نرخ CPU سخت‌محدودشده روی ۵۰٪ در Job Object، ۱۰ دقیقه زمان CPU و ۱۵ دقیقه زمان دیواری.
- اجرای اختیاری مدل ONNX محلی، با OpenCV DNN؛ اسکریپت آموزش کوچک CNN در training/train.py. **مدل آموزش‌دیده معتبر عرضه نشده است**؛ بدون فایل مدل هیچ ادعایی درباره اجرای AI نمی‌شود.

## Build
Windows 10/11 x64, Visual Studio 2022 Desktop C++, CMake 3.24+, Windows SDK, vcpkg:
```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Run `build/Release/SanadYar.exe`. Keep `SanadYar-worker.exe` and the runtime DLLs beside the GUI and CLI. Put `fas.traineddata` and `eng.traineddata` in a `tessdata` directory beside them. CI builds the portable zip with the worker, runtime DLLs and OCR data; the release gate requires both core and Windows jobs.
CLI: `SanadYar-cli.exe input.pdf report.html [tessdata-dir] [model.onnx] [--include-sensitive-barcode-data]`. پرچم آخر، پیش‌نمایش متن و هش QR/بارکد را که ممکن است حساس باشند در گزارش درج می‌کند؛ پیش‌فرض هر دو حذف هستند.
Report path must be new. No upload, telemetry, database or external API.

Core-only Linux:
```sh
cmake -S . -B build -DSANADYAR_CORE_ONLY=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## محدودیت‌ها
- نتیجه نشانگر فنی است و احتمال آماری جعل یا اثبات اصالت نیست. فشار JPEG، زمینه رنگی، اسکنر متفاوت، فرم‌های تکراری یا مهر معتبر ممکن است هشدار تولید کنند؛ جعل کامل، کپی تغییرمقیاس‌یافته، تغییر تک‌حرف و چاپ/اسکن مجدد ممکن است کشف نشوند.
- اختلاف رنگ به‌تنهایی دیگر به‌صورت ناحیهٔ مسئله‌دار نمایش داده نمی‌شود؛ مهر، جوهر و چاپ رنگی علت‌های عادی تفاوت رنگ‌اند. این تغییر هشدارهای ناشی از رنگ تنها را کم می‌کند، اما تشخیص دستکاری متن یا تأیید اصالت را فراهم نمی‌کند.
- ناهنجاری‌های نویزِ مجاور در ناحیه‌های کمکی و با کادر کم‌رنگ‌تر نمایش داده می‌شوند؛ شمار بلوک‌های خام در گزارش ثبت می‌شود. نویز به‌تنهایی یافتهٔ موضعیِ دستکاری نیست. گروه‌بندی فقط نمایش را خلاصه می‌کند و آستانه را کالیبره یا دقت میدانی را اثبات نمی‌کند.
- خواندن QR/بارکد فقط محتوای رمزگذاری‌شده و مکان هندسی نماد را در raster گزارش می‌کند؛ امضای دیجیتال یا اعتبار شناسه بررسی نمی‌شود و payload با متن سند یا مرجع صادرکننده تطبیق داده نمی‌شود. QR معتبر را می‌توان از سند دیگری کپی کرد و نبود کد قابل‌خواندن اصالت را نشان نمی‌دهد. آزمون فعلی synthetic است و دقت آن روی اسناد ایرانی یا اسکن‌های میدانی سنجیده نشده است. پیش‌نمایش متن و هش payload به‌طور پیش‌فرض در گزارش نیستند؛ انتخاب صریح در GUI یا پرچم CLI آن‌ها را اضافه می‌کند و ممکن است اطلاعات حساس را آشکار کند. پیش‌نمایش هر نماد حداکثر ۲۰۴۸ بایت است؛ SHA-256 payload فقط برای اندازه‌های تا ۱۶ KiB محاسبه می‌شود.
- شرح فارسی یافته‌ها توضیح قابل‌فهمی از همان cueهای فعلی است و الگوریتم، آستانه یا دقت آن‌ها را تغییر نمی‌دهد. فهرست فعلی برای مرور پیکسل‌ها بزرگنمایی/حرکت، مقایسهٔ هم‌زمان، لایهٔ heatmap، pane متادیتا/OCR مستقل و تنظیم جداگانهٔ هر موتور ارائه نمی‌کند. رابط به تغییر DPI واکنش نشان می‌دهد، اما آزمون Narrator، high-contrast و جابه‌جایی بین نمایشگرهای DPI متفاوت هنوز لازم است.
- آستانه‌های اولیه کالیبره نشده‌اند؛ آزمون مصنوعی کوچک دقت میدانی را اثبات نمی‌کند. در ممیزی محلی، ۳۰ JPG و ۳۰ تصویر PNG از محیط فتوشاپ بررسی شد؛ PSD/PSB، تطبیق یکتای تصویر با اسکرین‌شات و برچسب مکانیِ ویرایش موجود نبود، پس این داده برای تنظیم آستانه یا ادعای دقت کافی نیست. دادهٔ دارای منشأ و رضایت و ارزیابی به تفکیک دستگاه/نوع سند لازم است. AI پیش‌فرض خاموش است.
- JPEG جدول‌های DQT و برخی فیلدهای EXIF را پیش از اولین scan از بایت اصلی گزارش می‌کند؛ EXIF offsetهای صفرمبنای entry و مقدار را با SHA-256 ورودی می‌دهد، اما مقادیر ممکن است حذف، تغییر یا کپی شده باشند و دستگاه/زمان ثبت را اثبات نمی‌کنند. فقط ASCII تا ۲۵۶ بایت و scalarهای SHORT/LONG خوانده می‌شوند؛ استخراج GPS، MakerNotes، XMP/IPTC، thumbnail و انتساب دوربین انجام نمی‌شود. موتور DCT فقط یک statistic خام جهانی از هفت فرکانس AC در شبکهٔ فعلی ۸×۸ ثبت می‌کند؛ طبقه‌بندی تعداد دفعات فشرده‌سازی، جست‌وجوی grid ناهماهنگ، مکان‌یابی ناحیه، آستانه‌گذاری و ارزیابی میدانی ندارد. دامنهٔ آماری به محتوا، quantization، crop و resampling وابسته است. جدول DQT یا تناوب histogram به‌تنهایی تاریخچهٔ فشرده‌سازی یا دستکاری را اثبات نمی‌کند. امضای دیجیتال PDF نیز اعتبارسنجی نمی‌شود؛ تحلیل ساختاری PDF شامل متادیتا، فرم و هشدار QPDF است، نه بازسازی همه تغییرات افزایشی.
- سقف فایل ۶۴ MiB، ۲۴ مگاپیکسل/raster، ۵۰ صفحه PDF؛ رندر PDF حداکثر ۳۵۰۸ پیکسل در ضلع بلند و تقریباً ۳۰۰ DPI. TIFF فقط صفحه اول. عمق رنگ و alpha به RGB هشت‌بیتی تبدیل می‌شوند. Worker زیر Job Object سقف حافظه و CPU و زمان دارد و با لغو خاتمه می‌یابد؛ با این حال با همان توکن کاربر اجرا می‌شود و sandbox دسترسی، AppContainer یا منع شبکه نیست. برنامه فایل اصلی را برای تحلیل فقط می‌خواند و داده را به سرور نمی‌فرستد. fuzz کامل decoderها و sanitizer کل برنامه هنوز اجرا نشده‌اند.
- کپی دقیق فقط بلوک‌های هم‌تراز شبکه را می‌یابد؛ موتور SIFT/RANSAC در Preview نسخهٔ اولیه است و هم‌ترازی آینه‌ای/پرسپکتیو و ارزیابی روی دیتاست مستقل ندارد. آزمون فعلی مصنوعی است، نه ارزیابی میدانی. بافت یا قالب تکراری ممکن است مثبت کاذب و ناحیهٔ کم‌بافت/کوچک ممکن است منفی کاذب ایجاد کند. بزرگنمایی پیکسلی، بانک قالب ایرانی، استعلام رسمی، گروه‌بندی پرونده‌ها، تحلیل فونت و اعتبارسنجی امضا هنوز پیاده‌سازی نشده‌اند.
- خروجی HTML ممکن است حاوی اطلاعات OCR، payload رمزگشایی‌شدهٔ QR و متادیتای منتخب مانند مدل دستگاه یا زمان‌های ثبت‌شده باشد؛ آن را محرمانه نگه دارید. مختصات GPS عمداً استخراج نمی‌شود. SHA-256 اثبات زمان یا منشأ سند نیست.
- حجم و سرعت واقعی به بیلد وابسته است؛ بسته CI پس از ساخت اندازه و SHA-256 ارائه می‌کند.

## Model training
Install PyTorch, ONNX, NumPy, Pillow in a separate training environment (not required in app). Manifest CSV: path,label,group,split; group is original physical document; split is train/validation/test. Each input must be a labeled 128x128 RGB patch. No same group across splits. Run `python training/train.py manifest.csv model.onnx`. Evaluate on representative independent scans, calibrate threshold and review false positive/negative rates before using any model professionally. Model input NCHW RGB float [0,1], output one sigmoid score. Inference is CLI opt-in only.

## Development gates
Core unit tests use deterministic synthetic images. Windows integration verifies PNG/JPEG, invalid inputs, SHA-256, preservation and PDF page render; packaged CLI smoke includes OCR. These are engineering checks, not forensic validation. Do not publish a stable release before field validation and security review.
