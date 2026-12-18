# معماری و راهنمای مهندسی
هدف: غربالگری آفلاین شواهد دستکاری، نه صدور حکم اصالت.
ساختار شاخه توسعه اولیه:
- src/core.hpp, core.cpp: Image، Page، Region، SHA-256 و تحلیل بلوکی 32x32 با MAD.
- src/document.hpp, document.cpp: خواندن محدود، تشخیص نوع از امضا، OpenCV، QPDF، رندر WinRT، Tesseract و ONNX اختیاری، گزارش HTML.
- src/copy_move.cpp: SIFT با سقف ۱۲۰۰ keypoint روی raster با ضلع بلند حداکثر ۲۰۴۸؛ تطبیق mutual ratio بین خانه‌های جدا و `estimateAffinePartial2D` با RANSAC؛ محل دو ناحیه و شواهد خام در Page ثبت می‌شود.
- src/worker_protocol.hpp, worker_protocol.cpp: قالب نسخه‌دار و محدود برای درخواست‌ها، پیشرفت و انتقال Document بین parent و worker؛ decoder پیام خروجی را دوباره از نظر ابعاد، تعداد، طول متن، اندازه پیش‌نمایش و فیلدهای bounded `EngineResult` اعتبارسنجی می‌کند. نسخهٔ سند در IPC اکنون ۲ است.
- src/worker_windows.cpp, worker_main.cpp: ساخت worker با فهرست handle صریح، Job Object، یک فرایند فعال، سقف ۱ GiB حافظه، نرخ CPU سخت‌محدودشده روی ۵۰٪ در Job Object، ۱۰ دقیقه زمان CPU و watchdog پانزده‌دقیقه‌ای. لغو parent کل Job را خاتمه می‌دهد.
- src/presentation.hpp, presentation.cpp: نگاشت شناسه‌های پایدار موتور به نام، شرح و هشدار فارسی؛ متن خام روش/شواهد/تنظیمات برای بازبینی فنی در HTML می‌ماند.
- src/gui.cpp: Win32 Unicode و راست‌چین، پنل پیش‌نمایش، انتخاب صفحه، یافته‌ها و شرح فارسی، overlay با مختصات raster اصلی، پردازش پس‌زمینه و سازگاری DPI؛ src/cli.cpp: اجرای خط فرمان. هر دو مسیر Windows از worker استفاده می‌کنند.
- tests/core_test.cpp و tests/document_test.cpp: آزمون‌های مصنوعی و یکپارچه.
- training/train.py: آموزش CNN با جداسازی گروه سند در train/validation/test.
- vcpkg.json و CMakeLists.txt: وابستگی و ساخت؛ .github/workflows/build.yml: CI و بسته‌بندی؛ promote-initial.yml: ارتقای اولیه مقید به SHA.
جریان: بایت اصلی → هش → اعتبارسنجی → رندر/رمزگشایی → تحلیل مستقل → OCR/AI اختیاری → نمایش و گزارش. مختصات در فضای raster تحلیل است.
`EngineResult` دارای شناسه و نسخه، وضعیت، شمارهٔ صفحه و ناحیهٔ اختیاری، سیگنال خام اختیاری با توضیح، شواهد، محدودیت‌ها، تنظیمات و زمان است. موتورهای DQT و EXIF از بایت اصلی JPEG پیش از decode کار می‌کنند. EXIF فقط IFD0 و Exif sub-IFD با حداکثر ۸ APP1، ۱۰۲۴ entry در هر IFD، ۲۵۶ بایت برای مقدار ASCII و ۴۸ شاهد را می‌خواند؛ برای فیلدهای منتخب، offset صفرمبنای entry و مقدار را به offset مطلق فایل تبدیل و کنار SHA-256 ثبت می‌کند. GPS فقط به‌صورت وجود pointer گزارش می‌شود.

لایهٔ ارائه وضعیت/نام/شرح را برای فارسی‌زبانان محلی‌سازی می‌کند و مقدار عددی خام را احتمال کالیبره‌شده نمی‌نامد. رنگ کهربایی overlay محل نشانگرها را نشان می‌دهد؛ دورخط آبی فقط یافتهٔ انتخاب‌شده را مشخص می‌کند. رابط فعلی بزرگنمایی/حرکت، مقایسهٔ کنارهم، داشبورد متادیتا/OCR مستقل و آزمون screen reader را ندارد.

موتور آزمایشی `jpeg-dct-histogram-periodicity` با libjpeg-turbo، `jpeg_read_coefficients()` را روی بایت JPEG اصلی اجرا می‌کند. خواننده در یک فایل C جداگانه است تا `longjmp` کتابخانه از frame دارای objectهای C++ عبور نکند. بعد از header، ابعاد را به سقف ۱۲۰۰۰ پیکسل در هر ضلع و ۲۴ MP محدود می‌کند تا پیش از ساخت آرایه‌های ضریب از سقف raster برنامه فراتر نرود؛ منبع نیز حداکثر ۶۴ MiB است. از component صفر، حداکثر ۱۵۰٬۰۰۰ بلوک را به‌طور یکنواخت روی شبکهٔ بلوک‌ها نمونه‌برداری می‌کند و هفت فرکانس AC انتخابی را می‌سنجد. گزارش maximum normalized Fourier amplitude پس از کم‌کردن میانگین محلی را به‌عنوان statistic خام و بی‌واحد می‌آورد. این خروجی detector یا احتمال نیست: classifier، آستانه، grid ناهماهنگ، مکان‌یابی و اعتبارسنجی میدانی ندارد. Regionهای کلاسیک در فهرست قبلی باقی‌اند.
ساخت هسته: cmake -S . -B build -DSANADYAR_CORE_ONLY=ON سپس cmake --build build و ctest --test-dir build --output-on-failure.
ویندوز: VS2022، SDK، vcpkg x64-windows، CMake 3.24+؛ cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows؛ cmake --build build --config Release؛ ctest --test-dir build -C Release --output-on-failure.
حریم خصوصی: برنامه سندی ارسال نمی‌کند؛ کد تحلیل فایل ورودی را فقط می‌خواند و گزارش جدید را با ایجاد انحصاری اتمیک می‌نویسد. Worker محدود منابع است اما با همان توکن کاربر اجرا می‌شود؛ دسترسی فایل و شبکه را محدود نمی‌کند و مرز امنیتی کامل نیست. سقف فعلی 64 MiB، 24 MP و 50 صفحه PDF؛ TIFF صفحه اول. مدل معتبر همراه برنامه نیست. از ذخیره اسناد واقعی در Git جلوگیری شود. SIFT/RANSAC یک روش غربالگری با پیکربندی ثابت است و روی دیتاست مستقل کالیبره نشده.
