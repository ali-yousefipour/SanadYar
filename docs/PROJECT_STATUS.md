# وضعیت سندیار — 2026-12-17
## شواهد مرحله 01
- PR #1 / SHA 6905937228b46c54d6200a139cd6c6098bb5954a: MSVC Release موفق؛ CTest 2/2 (forensic_core و document_integration) موفق. بسته‌بندی شکست خورد؛ انتخاب پوشه alias با نام v143 به جای پوشه عددی redistributable. Run 50021423854.
- PR #2 / SHA cd111e4683897c241e2eeebe2052aa966563777a: MSVC Release و CTest 2/2 موفق؛ همان شکست CRT در Run 50027381442.
- اصلاح CRT و cache: 755a24eda2c9e4ef021d2e438e9c8dc72adece57؛ این کامیت به علت اشکال جایگزینی رشته در YAML شکست خورد. نسخه اصلاح‌شده 43b48b3d3b8827cb7fd3ef4520274bf32ab89aa5 اجراهای 50034812266 (push) و 50034827237 (PR) را آغاز کرد. در آخرین بررسی core موفق، windows در جریان بود.
- PR #2 اکنون مقصد main دارد و جایگزین مسیر اولیه ناموفق است؛ PR #1 هنوز باز است.
- 390ad560aacc275b0e22fba5d3e0f427f65e5030 روی main: workflow ارتقای مقید به SHA و run اصلاح‌شده؛ کنترل core، windows، artifact و SHA256 پیش از ادغام؛ انتشار فقط پس از build مستقل main. این مسیر هنوز اجرا و اعتبارسنجی نشده است.
## توسعه مستقل مرحله 02
- PR #3: a25bca1a4fbb624d40fddf02ebedb707e9ec680a ذخیره اتمیک گزارش بدون جایگزینی فایل موجود؛ 6a1e491e6bc014b319fe74e425c5515a37373f3c آزمون نویسندگان همزمان، پوشه موجود و پاکسازی.
- آزمون محلی تابع POSIX به صورت جداشده با g++ C++20/OpenSSL: 50 مسابقه دو نویسنده با payload یک MiB، تطابق کامل نتیجه، رد پوشه و symlink شکسته و پاکسازی موفق. این آزمون جایگزین کامپایل کامل برنامه یا آزمون Windows نیست.
- CI شاخه امنیت: Run 50035205244؛ نتیجه نهایی هنوز تایید نشده است.
## محدودیت‌ها
Preview منتشرشده تایید نشده؛ آزمون GUI بصری و Windows 10/11 تمیز، Worker ایزوله، محدودیت سخت RAM/CPU/زمان، مدل معتبر و ارزیابی علمی مستقل هنوز تکمیل نشده‌اند.
## پیوندها
- https://github.com/ali-yousefipour/SanadYar/pull/2
- https://github.com/ali-yousefipour/SanadYar/pull/3
- https://github.com/ali-yousefipour/SanadYar/actions/runs/50034812266
- https://github.com/ali-yousefipour/SanadYar/actions/runs/50035205244
- https://github.com/ali-yousefipour/SanadYar/releases
