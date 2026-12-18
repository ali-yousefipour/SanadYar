# راهنمای ساخت

## Windows x64

نیازمندی‌ها: Windows 10/11، Visual Studio 2022 Desktop C++، Windows SDK، CMake 3.24+ و vcpkg. وابستگی‌های manifest از `vcpkg.json` نصب می‌شوند؛ OpenCV `features2d` و `calib3d` برای Copy-Move SIFT/RANSAC، ماژول `objdetect` برای ساخت QR مصنوعی آزمون، ZXing-C++ برای خوانش QR/بارکد و libjpeg-turbo برای دسترسی مستقیم به ضرایب JPEG لازم‌اند.

```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

خروجی‌های GUI، CLI و worker در `build/Release` هستند. برای اجرای Windows، `SanadYar-worker.exe` و DLLهای وابستگی باید کنار GUI/CLI باشند؛ پوشهٔ `tessdata` نیز در صورت نیاز OCR باید شامل `fas.traineddata` و `eng.traineddata` باشد. `document_integration` آزمون worker را اجرا می‌کند.

## هستهٔ مستقل

```sh
cmake -S . -B build -DSANADYAR_CORE_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

این مسیر آزمون هسته و پروتکل worker سند نسخهٔ ۳ و رکوردهای `EngineResult` را اجرا می‌کند، اما parser JPEG در `document_integration`، پردازش PDF ویندوز، MSVC، رابط بومی یا worker واقعی Windows را نمی‌سازد.

برای CLI، محتوای QR/بارکد پیش‌فرض حذف است. در صورت نیاز و با توجه به احتمال دادهٔ حساس، از `SanadYar-cli.exe input.pdf report.html [tessdata-dir] [model.onnx] --include-sensitive-barcode-data` استفاده کنید.

## Portable و انتشار

`.github/workflows/build.yml` ساخت کامل Windows، CTest، بسته‌بندی DLL/tessdata/licenses، آزمون CLI و OCR در مسیر Unicode، اجرای smoke پنجره و manifest SHA-256 را انجام می‌دهد. فقط اجرای موفق workflow روی `main` اجازهٔ ساخت Preview را دارد. دستورالعمل تأیید asset در `RELEASE_GUIDE.md` است.
