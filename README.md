# سندیار | SanadYar
ابزار آفلاین ویندوز برای غربالگری کارشناسی دستکاری دیجیتال اسناد. نسخه پیش‌نمایش، نه ابزار صدور حکم قطعی.

## امکانات پیاده‌سازی‌شده
- رابط بومی Win32 فارسی، پیش‌نمایش اصل raster و مرز نواحی مشکوک، انتخاب صفحه، جزئیات و ذخیره گزارش HTML راست‌چین (قابل چاپ به PDF در مرورگر).
- ورودی JPG/PNG/TIFF (فقط صفحه اول TIFF)، PDF چندصفحه‌ای در ویندوز (Windows PDF renderer، QPDF structure/metadata).
- SHA-256 روی همان بایت‌های ورودی که تحلیل می‌شوند، حفظ فایل اصلی، عدم ارسال اطلاعات به سرور و عدم بازنویسی گزارش موجود.
- تحلیل کاشی‌های ۳۲×۳۲: اختلاف نویز محلی، اختلاف رنگ، ELA برای JPEG، کپی پیکسلی دقیق بلوک‌های دارای بافت. مقایسه فقط میان گروه‌های مشابه شدت روشنایی/لبه با MAD؛ خروجی مختصات پیکسلی و سیگنال خام است.
- OCR فارسی و انگلیسی با Tesseract در صورت وجود tessdata؛ نتیجه OCR نیازمند بازبینی است.
- اجرای اختیاری مدل ONNX محلی، با OpenCV DNN؛ اسکریپت آموزش کوچک CNN در training/train.py. **مدل آموزش‌دیده معتبر عرضه نشده است**؛ بدون فایل مدل هیچ ادعایی درباره اجرای AI نمی‌شود.

## Build
Windows 10/11 x64, Visual Studio 2022 Desktop C++, CMake 3.24+, Windows SDK, vcpkg:
```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Run `build/Release/SanadYar.exe`. Put `fas.traineddata` and `eng.traineddata` in a `tessdata` directory beside the executable. CI builds the portable zip with runtime DLLs and OCR data; release gate requires both core and Windows jobs.
CLI: `SanadYar-cli.exe input.pdf report.html [tessdata-dir] [model.onnx]`.
Report path must be new. No upload, telemetry, database or external API.

Core-only Linux:
```sh
cmake -S . -B build -DSANADYAR_CORE_ONLY=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## محدودیت‌ها
- نتیجه نشانگر فنی است و احتمال آماری جعل یا اثبات اصالت نیست. فشار JPEG، زمینه رنگی، اسکنر متفاوت، فرم‌های تکراری یا مهر معتبر ممکن است هشدار تولید کنند؛ جعل کامل، کپی تغییرمقیاس‌یافته، تغییر تک‌حرف و چاپ/اسکن مجدد ممکن است کشف نشوند.
- آستانه‌های اولیه کالیبره نشده‌اند؛ آزمون مصنوعی کوچک دقت میدانی را اثبات نمی‌کند. داده دارای منشأ و رضایت و ارزیابی به تفکیک دستگاه/نوع سند لازم است. AI پیش‌فرض خاموش است.
- JPEG فقط وجود نشانگرهای EXIF/XMP و رشته نام ویراستار را بررسی می‌کند؛ EXIF و امضای دیجیتال PDF را اعتبارسنجی نمی‌کند. تحلیل ساختاری PDF شامل متادیتا، فرم و هشدار QPDF است، نه بازسازی همه تغییرات افزایشی.
- سقف فایل ۶۴ MiB، ۲۴ مگاپیکسل/raster، ۵۰ صفحه PDF؛ رندر PDF حداکثر ۳۵۰۸ پیکسل در ضلع بلند و تقریباً ۳۰۰ DPI. TIFF فقط صفحه اول. عمق رنگ و alpha به RGB هشت‌بیتی تبدیل می‌شوند. محدودیت حافظه/زمان سخت سطح فرایند وجود ندارد؛ فایل ناشناس و آسیب‌رسان را در محیط ایزوله بررسی کنید.
- کپی دقیق فقط بلوک‌های هم‌تراز شبکه را می‌یابد. بزرگنمایی پیکسلی، بانک قالب ایرانی، استعلام رسمی، گروه‌بندی پرونده‌ها، تحلیل فونت و اعتبارسنجی امضا هنوز پیاده‌سازی نشده‌اند.
- خروجی HTML ممکن است حاوی اطلاعات شخصی OCR باشد؛ با سیاست محرمانگی نگهداری شود. SHA-256 اثبات زمان یا منشأ سند نیست.
- حجم و سرعت واقعی به بیلد وابسته است؛ بسته CI پس از ساخت اندازه و SHA-256 ارائه می‌کند.

## Model training
Install PyTorch, ONNX, NumPy, Pillow in a separate training environment (not required in app). Manifest CSV: path,label,group,split; group is original physical document; split is train/validation/test. Each input must be a labeled 128x128 RGB patch. No same group across splits. Run `python training/train.py manifest.csv model.onnx`. Evaluate on representative independent scans, calibrate threshold and review false positive/negative rates before using any model professionally. Model input NCHW RGB float [0,1], output one sigmoid score. Inference is CLI opt-in only.

## Development gates
Core unit tests use deterministic synthetic images. Windows integration verifies PNG/JPEG, invalid inputs, SHA-256, preservation and PDF page render; packaged CLI smoke includes OCR. These are engineering checks, not forensic validation. Do not publish a stable release before field validation and security review.
