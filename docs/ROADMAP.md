# نقشه راه اجرایی و معیار پذیرش
P0: ابتدا CI و PR فعلی را بررسی کن؛ خطاهای vcpkg/MSVC/WinRT/OCR را رفع کن. workflow ارتقای اولیه SHA ثابت دارد؛ اگر SHA تغییر کرد مسیر انتشار را امن بازطراحی کن، از انتشار تکراری جلوگیری کن. Gate: build، CTest، OCR بسته، PDF و اجرای GUI روی Windows؛ ZIP و SHA256 قابل دانلود.
P1: امنیت و پایداری: worker محدود حافظه/زمان، لغو، progress، ورودی خراب، مسیر Unicode، گزارش اتمیک بدون overwrite، fuzz و SBOM، pin وابستگی‌ها. Gate: فایل خراب باعث crash یا تغییر اصل نشود.
P2: موتورهای جرم‌شناسی: copy-move مقاوم به جابه‌جایی/چرخش، تحلیل JPEG quantization و double compression، noise residual، resampling، splice، EXIF/XMP ساختاری، PDF incremental updates، فونت و object/stream، امضا و زنجیره اعتماد با وضعیت نامعلوم آفلاین. Gate: fixture مثبت/منفی و محدودیت هر موتور؛ عدم کاربرد صریح.
P3: OCR فارسی: متن و bounding box، confidence، مقایسه فونت/خط پایه، ارقام فارسی و لاتین، تاریخ و فیلدها؛ بانک قالب نسخه‌دار و مجاز مدارک ایرانی. Gate: آزمون داده مجاز مستقل؛ عدم استنتاج جعل از OCR.
P4: AI سبک: داده رضایت‌مند و برچسب‌دار، split گروه سند/دستگاه، baseline، CNN/ONNX، CPU benchmark، precision/recall/FPR/FNR، کالیبراسیون و model card؛ مدل بدون داده معتبر منتشر نشود.
P5: UX و پرونده: RTL، DPI، zoom/pan، overlay قابل انتخاب، مقایسه کنارهم، صف batch، تاریخچه محلی، گزارش PDF/HTML/JSON با هش و نسخه موتور و تنظیمات، export امن.
P6: ارزیابی مستقل، regression، Windows 10/11 clean VM، Portable بدون نصب، امضای انتشار در صورت دسترسی، checksum و release notes. نسخه stable فقط پس از ارزیابی میدانی و امنیتی.
در هر مرحله commit/push، آزمون و ثبت شواهد؛ PR بدون دور زدن کنترل‌ها ادغام شود. موانع واقعی را ثبت کن و کار مستقل را ادامه بده.
