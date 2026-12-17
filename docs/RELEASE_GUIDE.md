# راهنمای انتشار

## Preview

1. تغییرات را در PR نگه دارید تا core و Windows workflow روی head دقیق همان تغییر موفق شوند.
2. پس از ادغام، workflow `build.yml` باید روی commit واقعی `main` با هر دو job موفق اجرا شود.
3. job انتشار tag به شکل `v0.1.0-preview.<full-sha>` می‌سازد؛ tag باید به همان SHA اشاره کند و release باید prerelease باشد.
4. دانلود `SanadYar-Windows-x64-Portable.zip` و `SHA256SUMS.txt`، تطبیق manifest، سپس استخراج و بررسی وجود GUI، CLI، worker، DLLها، `tessdata` و مجوزها را انجام دهید.
5. ثبت کنید کدام آزمون‌ها خودکار بوده‌اند و کدام بررسی دستی یا Windows 10/11 تمیز انجام نشده‌اند.

## وضعیت فعلی

Preview منتشرشده: `v0.1.0-preview.2131405691ab607ae2dcf92de74adbb95d3fb4c4`، target commit `2131405691ab607ae2dcf92de74adbb95d3fb4c4`. بستهٔ منتشرشده متعلق به Stage 01 است و worker مرحلهٔ دوم را شامل نمی‌شود.

## Stable

Stable منتشر نکنید تا آزمون‌های مهندسی/امنیتی لازم، نصب تمیز Windows 10 و 11 و ارزیابی مستقل روی دادهٔ مجاز انجام و مستند شوند. دادهٔ مصنوعی به‌تنهایی دقت میدانی را اثبات نمی‌کند.
