# یادداشت پژوهش روش‌ها و ابزارهای مشابه

بازبینی وب و GitHub در 2026-12-18 برای راهنمایی انتخاب روش انجام شد. سورس کد ابزارهای دیگر در سندیار کپی نشده است.

## روش‌ها و ابزارها

- [PhotoHolmes](https://github.com/photoholmes/photoholmes) چارچوب open-source برای اجرای چند روش و مقایسهٔ قابل‌تکرار با dataset و معیارهای ثابت است. مقالهٔ [PhotoHolmes](https://arxiv.org/abs/2412.14969) نیز همین هدف benchmark/modularity را توصیف می‌کند. این الگو برای roadmap مناسب است؛ وزن‌ها و روش‌های بعضی الگوریتم‌ها مجوزهای جداگانه دارند، پس وابستگی یا کد آن‌ها را بدون ممیزی وارد نمی‌کنیم.
- مقالهٔ [Detecting Image Region Duplication Using SIFT Features](https://cse.buffalo.edu/~siweilyu/papers/icassp10b.pdf) روش keypoint را برای copy-move بررسی می‌کند و هشدار می‌دهد بافت‌های طبیعی تکراری می‌توانند false positive شوند. از این رو تشخیص تازه از mutual descriptor matching و affine RANSAC استفاده می‌کند و همچنان نتیجه را candidate می‌نامد.
- [Copy-Move Detection (Keypoint-based)](https://github.com/researchintegrity/copy-move-detection-keypoint) و [Forensic-Image-Analysis-Toolkit CMFD](https://github.com/CodeRafay/Forensic-Image-Analysis-Toolkit/blob/main/Descriptions/CMFD.md) نمونه‌هایی از pipelineهای descriptor matching و geometric verification هستند. مجوز و وابستگی روش‌هایشان جداست؛ الگوریتم سندیار مستقل نوشته شده.
- [Forensically](https://29a.ch/photo-forensics/) و [Ghiro](https://github.com/ghirensics/ghiro) چند ابزار مستقل مثل clone/noise/ELA/metadata را کنار هم قرار می‌دهند. مستند راهنمای Bellingcat دربارهٔ [Forensically](https://github.com/bellingcat/toolkit/blob/main/gitbook/tools/forensically/README.md) صریحاً هشدار می‌دهد که نباید تنها مبنای نتیجه باشد. این با رویکرد نشانگر، شواهد و بازبینی انسانی سندیار سازگار است.
- [JPEGsnoop](https://github.com/ImpulseAdventure/JPEGsnoop) decoding و بررسی DQT/metadata و compression signature را فراهم می‌کند. این بررسی از افزودن DQT به برنامه پشتیبانی مفهومی می‌کند، اما الگوریتم انتساب دوربین یا «ویرایش‌شده» از آن وارد نشده است.
- مقالهٔ DFRWS دربارهٔ [استفاده از جدول‌های quantization برای شناسایی پردازش نرم‌افزاری](https://dfrws.org/sites/default/files/session-files/2008_USA_paper-using_jpeg_quantization_tables_to_identify_imagery_processed_by_software.pdf) جدول را یک تفکیک‌گر محدود توصیف می‌کند؛ انتخاب جدول به‌تنهایی اثبات منشأ یا ویرایش نیست. روش‌های [تشخیص double-JPEG با جدول یکسان](https://ieeexplore.ieee.org/document/5560817/) نیز به تحلیل DCT/دادهٔ تصویری فراتر از خواندن header نیاز دارند؛ این قابلیت در این تغییر ادعا نمی‌شود.
- پژوهش ۲۰۲۵ دربارهٔ [تغییر جدول quantization برای کاهش کشف double-JPEG](https://www.sciencedirect.com/science/article/pii/S1047320325000768) نمونه‌ای از این است که خود جدول قابل دستکاری است؛ ازاین‌رو سندیار جدول را گزارش می‌کند و آن را شاهد مستقل اصالت نمی‌داند.
- [OpenCV 4-to-5 migration notes](https://github.com/opencv/opencv/wiki/OpenCV-4-to-5-migration) می‌گویند SIFT در OpenCV اصلی باقی می‌ماند؛ [vcpkg OpenCV port](https://github.com/microsoft/vcpkg/blob/master/ports/opencv4/vcpkg.json) `calib3d` را feature قابل انتخاب دارد. این دو مرجع برای افزودن SIFT/RANSAC و اعلام وابستگی manifest استفاده شدند.
- صفحهٔ NIST OSAC دربارهٔ [OSAC 2021-S-0036 Image Authentication](https://www.nist.gov/osac/registry/registry-approval-process/strp-members-reports) وضعیت آن را Withdrawn نشان می‌دهد؛ در نتیجه این یادداشت آن را استاندارد جاری یا تأییدیهٔ روش معرفی نمی‌کند.

## تغییرات برگرفته از پژوهش

- `copy-move-sift-v1` بین خانه‌های فضایی جدا تطبیق mutual انجام می‌دهد، تبدیل similarity را با affine RANSAC می‌سنجد و فقط candidateهای دارای حداقل inlier و نسبت خام بالا را گزارش می‌کند. signal احتمال جعل نیست.
- گزارش شامل روش/نسخه، تنظیمات، تعداد match/inlier، scale، rotation، جعبه‌های جفت A/B و زمان تحلیل همان روش است؛ ترتیب جفت، منشأ یا اصل‌بودن ناحیه را تعیین نمی‌کند.
- fixture مصنوعی یک نسخهٔ scale+rotate شدهٔ texture را به محل دیگر paste می‌کند؛ fixtureهای unrelated noise و motif تکراری برای بررسی منفی کاذب‌ها افزوده شده‌اند.
- این fixtureها فقط کنترل مهندسی‌اند. Precision/Recall/F1 میدانی، dataset مجاز و مستقل، PDF/email dataset، و مقایسه با benchmark پژوهشی هنوز اجرا نشده‌اند.
- `jpeg-quantization-tables` نسخهٔ 1.0 از بایت اصلی JPEG جدول‌های DQT پیش از اولین SOS، دقت ۸/۱۶ بیت، مقادیر zigzag و نگاشت componentها را گزارش می‌کند. این پیاده‌سازی از جدول مرجع دوربین، الگوریتم double-compression یا score استفاده نمی‌کند؛ آزمون آن روی JPEG مصنوعی تولیدشده در test fixture است و ارزیابی میدانی محسوب نمی‌شود.
