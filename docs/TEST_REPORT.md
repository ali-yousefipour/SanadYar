# گزارش آزمون و معیار انتشار — 2026-12-17
## وضعیت مشاهده‌شده
- PR #1، head `6905937228b46c54d6200a139cd6c6098bb5954a`: باز، Draft و ادغام نشده در زمان بررسی.
- Run [50021423854](https://github.com/ali-yousefipour/SanadYar/actions/runs/50021423854) و [50021426444](https://github.com/ali-yousefipour/SanadYar/actions/runs/50021426444): job core موفق؛ job windows هنگام بررسی هنوز در جریان بود. لاگ در جریان قابل دریافت نبود.
- این شواهد فقط مربوط به همان SHA است. نتیجه نسخه جدید از Actions همان SHA باید گرفته شود؛ نتیجه قبلی جایگزین آن نیست.
## آزمون‌های افزوده‌شده در PR #2
- `b1a675737b0104d7934f7d3f6c6080a2418d66cf`: مسیر فارسی ورودی و خروجی، SHA-256 بایت اصلی، رد بازنویسی، رد PNG با ابعاد نامعتبر پیش از decode، PDF دو صفحه با هندسه متفاوت، تطبیق هش و تعداد پیش‌نمایش‌ها.
- `b1fa6b64e8a9dca2a63ba4bb10ad96159601cc7a`: آزمون ZIP استخراج‌شده در مسیر فارسی، تطبیق هش بسته/سند، بررسی خروجی واقعی OCR انگلیسی و وجود متن فارسی در بخش OCR، و ایجاد و خاتمه پنجره Win32.
- `974fc4e43ea65c19fa4b7d7013e05feffa17b299`: انتشار با شناسه commit و قفل هم‌زمانی؛ بررسی release موجود و SHA256، عدم بازنویسی assets. این مسیر پس از ادغام روی main اجرا می‌شود.
- وضعیت آزمون‌های جدید: **در انتظار CI**؛ نتیجه PASS گزارش نمی‌شود.
## Gate
1. CI core و windows روی SHA دقیق تغییرات موفق باشد.
2. CTest، PDF، OCR، استخراج ZIP، checksum، پنجره بومی و عملکرد GUI بررسی شود.
3. پیش‌نمایش فقط از SHA بررسی‌شده منتشر و assets دانلود و اعتبارسنجی شوند.
4. تست پنجره خودکار جای آزمون بصری/تعامل دستی و Windows 10/11 تمیز نیست. آزمون OCR مصنوعی معادل ارزیابی دقت میدانی نیست.
5. مدل آموزش‌دیده معتبر، داده مجاز مستقل، ممیزی امنیت و آزمون میدانی برای انتشار stable هنوز لازم‌اند.
## پیوندها
- [PR #1](https://github.com/ali-yousefipour/SanadYar/pull/1)
- [PR #2](https://github.com/ali-yousefipour/SanadYar/pull/2) — شاخه جدا تا بیلد اولیه با SHA ثابت مختل نشود؛ پس از ادغام اولیه، به main retarget شود و CI مجدداً اجرا گردد.
- [Actions](https://github.com/ali-yousefipour/SanadYar/actions)
- [Releases](https://github.com/ali-yousefipour/SanadYar/releases)
