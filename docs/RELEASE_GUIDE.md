# راهنمای انتشار

## Preview

1. تغییرات را در PR نگه دارید تا core و Windows workflow روی head دقیق همان تغییر موفق شوند.
2. پس از ادغام، workflow `build.yml` باید روی commit واقعی `main` با هر دو job موفق اجرا شود.
3. job انتشار tag به شکل `v0.1.0-preview.<full-sha>` می‌سازد؛ tag باید به همان SHA اشاره کند و release باید prerelease باشد.
4. دانلود `SanadYar-Windows-x64-Portable.zip` و `SHA256SUMS.txt`، تطبیق manifest، سپس استخراج و بررسی وجود GUI، CLI، worker، DLLها، `tessdata` و مجوزها را انجام دهید.
5. ثبت کنید کدام آزمون‌ها خودکار بوده‌اند و کدام بررسی دستی یا Windows 10/11 تمیز انجام نشده‌اند.

## وضعیت انتشار

نسخه‌های قابل دریافت در [فهرست Releases](https://github.com/ali-yousefipour/SanadYar/releases) هستند. Preview ویژگی EXIF در [`v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.8dba27cc312db0dcac9ffa83db0e8296728620f2) از commit `8dba27cc312db0dcac9ffa83db0e8296728620f2` است؛ ZIP برابر 23,797,969 بایت و SHA-256 آن `7cce659fe6507f464bc6057cdb065890959c8570fcfc7059a4913291f4877e1d` است. ZIP و manifest بررسی شدند و CLI روی fixture EXIF مصنوعی اجرا شد. انتشارها Preview می‌مانند تا ارزیابی مستقل و آزمون نصب پاک Windows 10/11 کامل شوند.

## Stable

Stable منتشر نکنید تا آزمون‌های مهندسی/امنیتی لازم، نصب تمیز Windows 10 و 11 و ارزیابی مستقل روی دادهٔ مجاز انجام و مستند شوند. دادهٔ مصنوعی به‌تنهایی دقت میدانی را اثبات نمی‌کند.
