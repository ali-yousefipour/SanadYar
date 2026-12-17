# راهنمای انتشار

## Preview

1. تغییرات را در PR نگه دارید تا core و Windows workflow روی head دقیق همان تغییر موفق شوند.
2. پس از ادغام، workflow `build.yml` باید روی commit واقعی `main` با هر دو job موفق اجرا شود.
3. job انتشار tag به شکل `v0.1.0-preview.<full-sha>` می‌سازد؛ tag باید به همان SHA اشاره کند و release باید prerelease باشد.
4. دانلود `SanadYar-Windows-x64-Portable.zip` و `SHA256SUMS.txt`، تطبیق manifest، سپس استخراج و بررسی وجود GUI، CLI، worker، DLLها، `tessdata` و مجوزها را انجام دهید.
5. ثبت کنید کدام آزمون‌ها خودکار بوده‌اند و کدام بررسی دستی یا Windows 10/11 تمیز انجام نشده‌اند.

## وضعیت فعلی

Preview مرحلهٔ دوم: [`v0.1.0-preview.16e5f95bd03b0f34a12e1962baba05ec961de4cd`](https://github.com/ali-yousefipour/SanadYar/releases/tag/v0.1.0-preview.16e5f95bd03b0f34a12e1962baba05ec961de4cd)، target commit `16e5f95bd03b0f34a12e1962baba05ec961de4cd`. Portable ZIP برابر 23,773,454 بایت و SHA-256 آن `bc574a18b859917ba86d7d52498f1227bae96af8bb61db878981f0346ed211f1` است؛ این فایل با checksum manifest تطبیق داده شد.

## Stable

Stable منتشر نکنید تا آزمون‌های مهندسی/امنیتی لازم، نصب تمیز Windows 10 و 11 و ارزیابی مستقل روی دادهٔ مجاز انجام و مستند شوند. دادهٔ مصنوعی به‌تنهایی دقت میدانی را اثبات نمی‌کند.
