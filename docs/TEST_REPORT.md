# گزارش آزمون و معیار انتشار — 2026-12-18

## Stage 01 — شواهد تأییدشده

- کد برنامه در `01e80c9c23c553ab49e7767ef8e1dbb02398f437` است؛ `cd88a7a62142dc1f8d732a10e23b04a9d4ad7739` فقط گزارش آزمون را تغییر داد.
- [Run شمارهٔ 28](https://github.com/ali-yousefipour/SanadYar/actions/runs/50152148383) برای head `cd88a7a` کامل و موفق شد: jobهای `core` و `windows`، CTest، بسته‌بندی Portable، استخراج در مسیر فارسی، OCR انگلیسی و فارسی، و چرخهٔ عمر پنجرهٔ بومی. job انتشار روی شاخهٔ feature طبق شرط workflow اجرا نشد.
- [Run شمارهٔ 29](https://github.com/ali-yousefipour/SanadYar/actions/runs/50152164311) از نوع `pull_request`، job `core` را موفق گذراند؛ job `windows` هنگام ثبت این گزارش هنوز در مرحلهٔ CMake است. نتیجهٔ run 29 نهایی نیست.
- Artifact شمارهٔ `17162820109` از run 28 دانلود و استخراج شد. SHA-256 فایل Portable برابر `d02e1e47475e9bb5c8bd5d97fd6ce331efcf395299730b356c603670d61f8d1d` و اندازهٔ آن 21,943,574 بایت است؛ هش با `SHA256SUMS.txt` تطبیق دارد. ZIP بسته شامل GUI، CLI، DLLهای لازم، داده‌های `eng` و `fas` و فایل‌های مجوز است.
- CLI همین بسته در مسیر Unicode محلی، تصویر مصنوعی فارسی را خواند و OCR برابر «سلام ایران» داد. SHA-256 ورودی آزمایشی `79f13d1606238f5078464f58a151750dcf890eb70d37ad88aef0e0b37ed8d8c0` بود؛ گزارش همان هش ورودی را ثبت کرد.
- پنجرهٔ Win32 روی این رایانه باز و از نظر بصری مشاهده شد. انتخاب فایل و ذخیرهٔ گزارش در آزمون دستی رابط تأیید نشده است. CI آزمون خودکار چرخهٔ عمر پنجره را انجام داده است.
- PR #2 هنوز Draft و ادغام‌نشده است. Preview Release هنوز منتشر نشده است.

## محدودیت شواهد

- OCR مصنوعی و fixtureهای مهندسی، سنجش دقت میدانی یا اثبات جعل نیستند.
- آزمون روی نصب تمیز Windows 10 و Windows 11 انجام نشده است.
- مدل کارشناسی معتبر، دادهٔ مستقل دارای مجوز، ارزیابی علمی و ممیزی جامع امنیتی برای انتشار پایدار موجود نیست.
- جداسازی در Worker Process، محدودیت سخت RAM/CPU/زمان، fuzzing کامل decoderها و sanitizers برای کل برنامه هنوز لازم‌اند.

## Gateهای انتشار

1. ادغام PR #2 با head آزموده‌شده و انتظار برای workflow روی `main`.
2. بررسی اینکه tag و Preview Release به SHA دقیق build روی `main` اشاره کنند.
3. دانلود asset انتشار و تطبیق SHA-256 آن با manifest منتشرشده.
4. stable تا تکمیل آزمون‌های امنیتی و ارزیابی مستقل منتشر نشود.

## پیوندها

- [PR #1](https://github.com/ali-yousefipour/SanadYar/pull/1)
- [PR #2](https://github.com/ali-yousefipour/SanadYar/pull/2)
- [Actions](https://github.com/ali-yousefipour/SanadYar/actions)
- [Releases](https://github.com/ali-yousefipour/SanadYar/releases)
