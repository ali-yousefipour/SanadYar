# گزارش آزمون و معیار انتشار — 2026-12-18

## وضعیت Stage 01

- شاخهٔ `feat/preview-acceptance-20261217` در commit `01e80c9c23c553ab49e7767ef8e1dbb02398f437` است؛ PR #2 هنوز Draft و ادغام‌نشده است.
- [Run شمارهٔ 26](https://github.com/ali-yousefipour/SanadYar/actions/runs/50148025028) از نوع `push` برای همین SHA کامل و موفق شد: jobهای `core` و `windows`، ساخت، CTest، بسته‌بندی Portable، استخراج در مسیر فارسی، OCR انگلیسی و فارسی، و چرخهٔ عمر پنجرهٔ بومی.
- در [Run شمارهٔ 27](https://github.com/ali-yousefipour/SanadYar/actions/runs/50148034105) از نوع `pull_request`، job `core` موفق است؛ job `windows` در زمان ثبت این گزارش هنوز در مرحلهٔ CMake است. نتیجهٔ این run هنوز نهایی نیست.
- Artifact شمارهٔ `17159851425` از run 26 دانلود و استخراج شد. فایل بستهٔ Portable با اندازهٔ 21,943,573 بایت و SHA-256 برابر `747b2764a6fd9f70dcdf81203747671d3e578af76362f4049093d59ae1344b81` با `SHA256SUMS.txt` تطبیق دارد. بسته شامل GUI، CLI، DLLهای لازم، داده‌های `eng` و `fas` و فایل‌های مجوز است.
- اجرای CLI همان بسته در مسیر Unicode محلی، تصویر مصنوعی فارسی را خواند و OCR برابر «سلام ایران» داد. SHA-256 ورودی آزمایشی `79f13d1606238f5078464f58a151750dcf890eb70d37ad88aef0e0b37ed8d8c0` بود.
- پنجرهٔ Win32 روی این رایانه باز و از نظر بصری مشاهده شد. انتخاب فایل و ذخیرهٔ گزارش در آزمون دستی رابط تأیید نشده است. CI آزمون خودکار چرخهٔ عمر پنجره را انجام داده است.

## محدودیت شواهد

- OCR مصنوعی و fixtureهای مهندسی، سنجش دقت میدانی یا اثبات جعل نیستند.
- آزمون روی نصب تمیز Windows 10 و Windows 11 انجام نشده است.
- هنوز Preview Release منتشر نشده؛ انتشار پس از ادغام و موفقیت workflow مربوط به `main` باید جداگانه بررسی شود.
- مدل کارشناسی معتبر، دادهٔ مستقل دارای مجوز، ارزیابی علمی و ممیزی جامع امنیتی برای انتشار پایدار موجود نیست.

## Gateهای انتشار

1. بررسی وضعیت نهایی run مربوط به PR روی SHA دقیق؛ در صورت تغییر کد یا مستندات، اجرای CI مجدد.
2. آماده‌کردن PR #2 و ادغام پس از موفقیت کنترل‌ها.
3. بررسی workflow پس از ادغام، tag و Preview Release ساخته‌شده از SHA تأییدشده.
4. دانلود asset انتشار و تطبیق SHA-256 آن با manifest.
5. حفظ وضعیت Preview؛ stable تا تکمیل آزمون‌های امنیتی و ارزیابی مستقل منتشر نشود.

## پیوندها

- [PR #1](https://github.com/ali-yousefipour/SanadYar/pull/1)
- [PR #2](https://github.com/ali-yousefipour/SanadYar/pull/2)
- [Actions](https://github.com/ali-yousefipour/SanadYar/actions)
- [Releases](https://github.com/ali-yousefipour/SanadYar/releases)
