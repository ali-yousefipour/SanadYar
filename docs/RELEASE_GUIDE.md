# راهنمای انتشار

## Preview

1. تغییرات را در PR نگه دارید تا core و Windows workflow روی head دقیق همان تغییر موفق شوند.
2. پس از ادغام، workflow `build.yml` باید روی commit واقعی `main` با هر دو job موفق اجرا شود.
3. job انتشار tag به شکل `v0.1.0-preview.<full-sha>` می‌سازد؛ tag باید به همان SHA اشاره کند و release باید prerelease باشد.
4. دانلود `SanadYar-Windows-x64-Portable.zip` و `SHA256SUMS.txt`، تطبیق manifest، سپس استخراج و بررسی وجود GUI، CLI، worker، DLLها، `tessdata` و مجوزها را انجام دهید.
5. ثبت کنید کدام آزمون‌ها خودکار بوده‌اند و کدام بررسی دستی یا Windows 10/11 تمیز انجام نشده‌اند.

## وضعیت انتشار

نسخه‌های قابل دریافت در [فهرست Releases](https://github.com/ali-yousefipour/SanadYar/releases) هستند. آخرین انتشار بررسی‌شده [`v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.b4a411e2de4531470480735fb642958791ca7001) از commit `b4a411e2de4531470480735fb642958791ca7001` است؛ ZIP برابر 23,791,413 بایت و SHA-256 آن `bde9f1f768cc2e0a4f2be6f6bf44a30b131851aee7140e29121fa5e776bab7b0` است. انتشارها Preview می‌مانند تا ارزیابی مستقل و آزمون نصب پاک Windows 10/11 کامل شوند.

## Stable

Stable منتشر نکنید تا آزمون‌های مهندسی/امنیتی لازم، نصب تمیز Windows 10 و 11 و ارزیابی مستقل روی دادهٔ مجاز انجام و مستند شوند. دادهٔ مصنوعی به‌تنهایی دقت میدانی را اثبات نمی‌کند.
