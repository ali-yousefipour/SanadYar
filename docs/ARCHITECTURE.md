# معماری و راهنمای مهندسی
هدف: غربالگری آفلاین شواهد دستکاری، نه صدور حکم اصالت.
ساختار شاخه توسعه اولیه:
- src/core.hpp, core.cpp: Image، Page، Region، SHA-256 و تحلیل بلوکی 32x32 با MAD.
- src/document.hpp, document.cpp: خواندن محدود، تشخیص نوع از امضا، OpenCV، QPDF، رندر WinRT، Tesseract و ONNX اختیاری، گزارش HTML.
- src/gui.cpp: Win32 Unicode، پردازش پس‌زمینه، نمایش صفحه و نواحی؛ src/cli.cpp: اجرای خط فرمان.
- tests/core_test.cpp و tests/document_test.cpp: آزمون‌های مصنوعی و یکپارچه.
- training/train.py: آموزش CNN با جداسازی گروه سند در train/validation/test.
- vcpkg.json و CMakeLists.txt: وابستگی و ساخت؛ .github/workflows/build.yml: CI و بسته‌بندی؛ promote-initial.yml: ارتقای اولیه مقید به SHA.
جریان: بایت اصلی → هش → اعتبارسنجی → رندر/رمزگشایی → تحلیل مستقل → OCR/AI اختیاری → نمایش و گزارش. مختصات در فضای raster تحلیل است.
ساخت هسته: cmake -S . -B build -DSANADYAR_CORE_ONLY=ON سپس cmake --build build و ctest --test-dir build --output-on-failure.
ویندوز: VS2022، SDK، vcpkg x64-windows، CMake 3.24+؛ cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows؛ cmake --build build --config Release؛ ctest --test-dir build -C Release --output-on-failure.
حریم خصوصی: بدون ارسال اسناد؛ اصل فقط خواندنی؛ گزارش جدید با ایجاد انحصاری اتمیک (نیازمند سخت‌سازی)؛ فایل‌های نامطمئن در worker محدود و ایزوله (کار آینده). سقف فعلی 64 MiB، 24 MP و 50 صفحه PDF؛ TIFF صفحه اول. مدل معتبر همراه برنامه نیست. از ذخیره اسناد واقعی در Git جلوگیری شود.
