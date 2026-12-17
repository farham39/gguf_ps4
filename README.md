# PS4 LLM Studio 🖥️🤖

یک اپ هوش مصنوعی برای **PS4** (به‌صورت فایل `pkg`) که مثل LM Studio روی خود کنسول:

- فایل‌های **GGUF** را با **llama.cpp** لود و اجرا می‌کند (CPU جگوار PS4، بدون GPU)
- یک وب‌سرور روی کنسول بالا می‌آورد: `http://<IP-پی‌اس۴>:1234`
- صفحه **چت‌بات فارسی و موبایل‌پسند** دارد؛ هر گوشی/لپ‌تاپی که به همان Wi‑Fi وصل باشد با مرورگر باز می‌کند و چت می‌کند
- یک **API سازگار با OpenAI** دارد (`/v1/models`، `/v1/chat/completions`، `/v1/completions`) تا LM Studio / Open WebUI / curl / هر برنامه‌ای به آن وصل شود
- امکان **آپلود مدل `.gguf` از خود صفحه وب** (از گوشی یا کامپیوتر) به حافظه PS4 را دارد

```
        گوشی / لپ‌تاپ (همان Wi‑Fi)
                 │  http://192.168.x.x:1234
                 ▼
   ┌──────────────────────────────────────┐
   │   PS4  ──  PS4LLM.pkg                │
   │  ┌────────────────────────────────┐  │
   │  │ httpd.c  (پورت 1234)           │  │
   │  │  ├─ web UI (داخل باینری)        │  │
   │  │  └─ /v1/*  OpenAI API          │  │
   │  ├────────────────────────────────┤  │
   │  │ api.c → backend.c (روتر موتور) │  │
   │  │  ├─ engine.cpp: llama.cpp CPU  │  │
   │  │  └─ gpu_engine.c: GCN (فاز ۱)  │  │
   │  └────────────────────────────────┘  │
   └──────────────────────────────────────┘
```

---

## ۱) همین حالا بدون هیچ نصبی تستش کن (روی همین کامپیوتر)

یک سرور دموی پایتون هست که **دقیقاً همان صفحه و همان API** را سرو می‌کند (فقط جواب‌ها ساختگی است):

```bash
python scripts/mock_server.py
```

- روی همین کامپیوتر: `http://localhost:1234`
- روی گوشی (همان Wi‑Fi): `http://<IP-کامپیوتر>:1234`
- تست API: `python scripts/smoke_test.py http://127.0.0.1:1234`

> همین الان این صفحه با مرورگر تست شده و چت استریمی، ذخیره‌سازی گفتگو، تنظیمات و ظاهر موبایل کار می‌کند.

---

## ۲) ساخت فایل `PS4LLM.pkg`

فایل نهایی: `build-ps4/dist/PS4LLM.pkg`

### گزینه A — GitHub Actions (بدون نصب هیچ ابزاری) ✅ پیشنهادی

1. کل این پوشه را در یک ریپازیتوری گیت‌هاب بگذارید (Push کنید).
2. تب **Actions** → ورک‌فلو **Build PS4 PKG** → **Run workflow**.
3. بعد از تمام شدن (حدود ۲۰–۴۰ دقیقه، بیشترش کامپایل llama.cpp است) از بخش **Artifacts** فایل `PS4LLM-pkg` را دانلود کنید (`PS4LLM.pkg`).

ورک‌فلو در `.github/workflows/build-ps4.yml` هست و خودش OpenOrbis Toolchain و llama.cpp را می‌گیرد و با `scripts/build_ps4.sh` پکیج را می‌سازد. نسخه‌ی llama.cpp روی کامیت تست‌شده‌ی `add4be32f486fccc6fa992d6bb8ea4c70cb37340` قفل (Pin) شده تا بیلدها تکرارپذیر باشند (کش Actions هم با همین کامیت کلید خورده است).

> نکته‌ی لینوکس (Ubuntu 24.04): ابزار `PkgTool.Core` تولچین روی .NET Core 3.0 است و به `libssl1.1` و `libicu66` نیاز دارد که در Ubuntu 24.04 نیستند. ورک‌فلو به‌صورت خودکار این دو کتابخانه را از مخزن Ubuntu 20.04 دانلود و در `LD_LIBRARY_PATH` قرار می‌دهد؛ اگر روی لینوکس محلی بیلد می‌کنید و خطای `Couldn't find a valid ICU package` یا `libssl.so.1.1` گرفتید، همین کار را دستی انجام دهید (جزئیات در بخش عیب‌یابی).

### گزینه B — لینوکس / WSL / مک

پیش‌نیازها: `clang`، `lld`، `cmake`، `make`، `python3`، `git` و ابزار [OpenOrbis-PS4-Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases) (نسخه‌ی `toolchain-llvm-18.tar.gz` را دانلود و اکسترکت کنید).

```bash
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis-PS4-Toolchain
bash scripts/build_ps4.sh
```

اسکریپت این کارها را می‌کند:

1. `scripts/gen_assets.py` → صفحه وب را داخل باینری جاسازی می‌کند (`src/web_assets.c`)
2. `scripts/make_icon.py` → آیکون `pkg/sce_sys/icon0.png` را می‌سازد
3. `scripts/build_llama_ps4.sh` → llama.cpp را با CMake و تولچین PS4 (مثلث `cmake/ps4-toolchain.cmake`، معماری `btver2` = CPU جگوار PS4) به‌صورت کتابخانه‌های استاتیک می‌سازد
4. `make -f Makefile.ps4 pkg` → `eboot.bin` + `param.sfo` + `pkg.gp4` → **`PS4LLM.pkg`**

بیلد سریع و سبک (بدون llama.cpp، جواب‌ها آزمایشی — برای تست نصب و شبکه):

```bash
USE_LLAMA=0 bash scripts/build_ps4.sh
```

### گزینه C — ویندوز با MSYS2 / Git Bash

همان `toolchain-llvm-18.tar.gz` را اکسترکت کنید، LLVM (clang و lld) را نصب کنید، سپس در Git Bash / MSYS2:

```bash
export OO_PS4_TOOLCHAIN=/c/path/to/OpenOrbis-PS4-Toolchain
bash scripts/build_ps4.sh
```

> ✅ **وضعیت تست:** کل مسیر بیلد (تولید assets، کامپایل llama.cpp با CMake برای `btver2`، کامپایل و لینک پروژه، ساخت `eboot.bin`، `create-gp4`، `pkg_build` و اعتبارسنجی با `PkgTool.Core pkg_validate`) روی ویندوز با Git Bash + LLVM-MinGW Clang 18.1.8 + تولچین OpenOrbis v0.5.4 (`toolchain-llvm-18`) به‌صورت یک بیلد تمیز اجرا شد و `PS4LLM.pkg` با ۲۸/۲۸ بررسی موفق ساخته شد. لینک با اسکریپت لینک رسمی تولچین و [Makefile سمپل OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/hello_world/Makefile) انجام می‌شود.

---

## ۳) نصب و اجرا روی PS4

1. PS4 باید **GoldHEN** (نسخه‌ی جدید) فعال داشته باشد.
2. `PS4LLM.pkg` را با FTP به `/data/` کنسول بریزید یا روی فلش USB بگذارید.
3. با **Package Installer** گلد‌هن (یا Debug Settings → Package Installer) نصبش کنید.
4. از منوی PS4 اپ **PS4 LLM Studio** را باز کنید (آیکون PS4 LLM).
5. صفحه تلویزیون یک متن ساده نشان می‌دهد (یا سیاه است) — مهم نیست. آدرس نمایش‌داده‌شده را ببینید:
   ```
   http://192.168.1.50:1234
   ```
6. گوشی/لپ‌تاپ را به **همان Wi‑Fi** وصل کنید و همان آدرس را در مرورگر باز کنید. 🎉

> اپ تا وقتی از آن خارج نشوید روشن می‌ماند. برای برگشتن به منو دکمه PS را بزنید (پروسه بسته می‌شود).

---

## ۴) مدل‌های GGUF

### روش ۱: از خود صفحه وب
در صفحه چت، بخش **«افزودن مدل»** → فایل `.gguf` را بکشید/انتخاب کنید. فایل مستقیم روی PS4 ذخیره می‌شود (پوشه `/data/models`) و در لیست مدل‌ها ظاهر می‌شود.

### روش ۲: FTP
فایل `.gguf` را در `/data/models/` کنسول کپی کنید (مثلاً با FileZilla روی پورت 2121 گلد‌هن). اپ این پوشه‌ها را می‌گردد:

```
/data/models   /data/ps4llm/models   /user/data/models   /mnt/usb0/models   /mnt/usb1/models   /app0/models
```

### چه مدلی مناسب PS4 است؟
PS4 فقط CPU دارد (۸ هسته‌ی ضعیف جگوار، حدود ۵ گیگ RAM قابل استفاده). پس:

| مدل | حجم تقریبی | وضعیت |
|---|---|---|
| **Qwen2.5-0.5B-Instruct** (Q4_K_M) | ~۴۰۰ مگابایت | ✅ پیشنهادی (فارسی را هم می‌فهمد) |
| **Llama-3.2-1B-Instruct** (Q4_K_M) | ~۸۰۰ مگابایت | ✅ قابل اجرا، کمی کندتر |
| **Qwen2.5-1.5B-Instruct** (Q4_K_M) | ~۱ گیگ | ⚠️ کند (چند توکن در ثانیه) |
| **TinyLlama-1.1B** (Q4_K_M) | ~۷۰۰ مگابایت | ✅ روان |
| مدل‌های ۷B به بالا | ۴+ گیگ | ❌ از RAM خارج است |

سرعت تقریبی روی PS4 برای مدل ۰.۵B حدود چند توکن در ثانیه است؛ صبور باشید. «حداکثر توکن» را در تنظیمات کم بگذارید (مثلاً ۲۵۶) و `ctx` را ۲۰۴۸ نگه دارید. برای سؤال‌های فارسی، مدل‌های Qwen2.5 بهترند. از GGUF نسخه‌ی «Instruct/Chat» (نه base) استفاده کنید تا قالب چت داشته باشد.

---

## ۵) API (سازگار با OpenAI)

آدرس پایه: `http://<IP-پی‌اس۴>:1234/v1`

| متد | مسیر | توضیح |
|---|---|---|
| GET | `/v1/models` | لیست مدل‌ها |
| POST | `/v1/chat/completions` | چت (پشتیبانی از `stream: true`) |
| POST | `/v1/completions` | تکمیل متن ساده |
| POST | `/api/chat` | سازگار با Ollama (NDJSON) |
| GET | `/health` | وضعیت و مدل لود‌شده |
| GET | `/api/models` | لیست مدل‌ها + حجم + کوانت + پوشه |
| GET | `/api/info` | IP، پورت، تعداد ترد، ctx، uptime |
| POST | `/api/load` | لود اجباری مدل: `{"model":"نام فایل.gguf"}` |
| POST | `/api/unload` | آزادکردن RAM |
| POST | `/api/upload?name=file.gguf` | آپلود خام فایل GGUF (بدنه‌ی درخواست = خود فایل) |

پارامترهای پشتیبانی‌شده در چت: `model`، `messages`، `stream`، `temperature`، `top_p`، `top_k`، `min_p`، `max_tokens` (و `max_completion_tokens`)، `seed`.

```bash
# چت ساده
curl http://192.168.1.50:1234/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"qwen2.5-0.5b.gguf","messages":[{"role":"user","content":"سلام، خودت را معرفی کن"}],"max_tokens":128}'

# استریمی
curl -N http://192.168.1.50:1234/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"messages":[{"role":"user","content":"یک شعر بگو"}],"stream":true}'

# لیست مدل‌ها
curl http://192.168.1.50:1234/v1/models

# آپلود مدل از کامپیوتر
curl -X POST --data-binary @my-model.gguf \
  "http://192.168.1.50:1234/api/upload?name=my-model.gguf"
```

در LM Studio (تب Developer / سرور محلی) یا Open WebUI یا هر کلاینتی که آدرس OpenAI می‌گیرد، Base URL را `http://<IP>:1234/v1` و API Key را هر چیزی (مثلاً `ps4`) بگذارید. مدل در هر درخواست با نامش انتخاب و در صورت نیاز به‌صورت خودکار لود/جایگزین می‌شود (فقط یک مدل هم‌زمان در RAM).

---

## ۶) تنظیمات

فایل `/data/ps4llm.conf` را بسازید (نمونه: `ps4llm.conf.sample`):

```ini
port=1234
threads=6
ctx=2048
engine=auto
# model=qwen2.5-0.5b-instruct-q4_k_m.gguf
# models_dir=/data/models
```

معنی `engine`:

| مقدار | رفتار |
|---|---|
| `auto` (پیش‌فرض) | اگر موتور GPU در دسترس باشد و مدل پشتیبانی شود روی GPU، وگرنه روی CPU با llama.cpp |
| `cpu` | همیشه llama.cpp روی CPU (رفتار فعلی؛ هر GGUF دلخواه) |
| `gpu` | فقط GPU؛ اگر GPU در دسترس نباشد یا مدل پشتیبانی نشود، خطای واضح می‌دهد (بدون fallback پنهانی) |

روی کامپیوتر همین متغیرها با محیط هم کار می‌کنند: `PS4LLM_PORT`، `PS4LLM_THREADS`، `PS4LLM_CTX`، `PS4LLM_ENGINE`، `PS4LLM_MODEL`، `PS4LLM_MODELS`. در بیلد دسکتاپ فایل `ps4llm.conf` کنار برنامه خوانده می‌شود و مدل‌ها از پوشه‌ی `models/` کنار برنامه.

> **وضعیت فاز ۱ (اسکلت دو موتوره):** زیرساخت انتخاب موتور آماده است؛ `backend.c` بین موتور CPU (`engine.cpp` با llama.cpp) و موتور GPU (`gpu_engine.c`) تصمیم می‌گیرد. در این فاز `gpu_engine.c` فقط استاب/اسکلت است و هیچ کد GPU یا `libSceGnmDriver` را لینک نمی‌کند، بنابراین `auto` و `cpu` دقیقاً مثل قبل همه‌ی GGUFها را روی CPU اجرا می‌کنند. فیلدهای `engine_mode`، `gpu_available` و `gpu_status` در `/health` و `/api/info` وضعیت را نشان می‌دهند. فازهای بعدی runtime GCN/GnmDriver، کرنل‌ها و تبدیل GGUF به چیدمان GPU را داخل همین `gpu_engine.c` اضافه می‌کنند.

---

## ۷) بیلد و تست روی کامپیوتر (اختیاری، برای برنامه‌نویس‌ها)

با WSL / لینوکس / مک / MSYS2:

```bash
make                          # نسخه‌ی سبک با بک‌اند آزمایشی → ./build/ps4llm
make USE_LLAMA=1              # بیلد واقعی با llama.cpp (اول: bash scripts/build_llama_host.sh)
./build/ps4llm                # http://localhost:1234
python scripts/smoke_test.py
```

همان کد `src/*.c` روی PS4 هم کامپایل می‌شود؛ فقط `Makefile.ps4` تولچین و فلگ‌های متفاوت دارد.

---

## ۸) ساختار پروژه

```
src/
  main.c          نقطه ورود: کانفیگ، انتخاب پوشه مدل، شروع سرور، چاپ آدرس
  httpd.c/.h      وب‌سرور کوچک HTTP/1.1 (هر اتصال یک ترد، استریم SSE)
  api.c/.h        مسیرها: /v1/* ، /api/* ، سرو کردن صفحه وب، آپلود GGUF
  engine.h        API عمومی موتور استنتاج (engine_load/chat/free و وضعیت GPU)
  backend.c       روتر موتور: انتخاب خودکار CPU/GPU بر اساس engine_mode
  engine.cpp      موتور CPU: llama.cpp (یا استاب دمو بدون llama.cpp)
  gpu_engine.c/.h موتور GPU: اسکلت فاز ۱ برای GCN/GnmDriver (فعلاً غیرفعال)
  gguf.c/.h       خواندن هدر GGUF (نام/معماری/کوانت) + اسکن پوشه مدل‌ها
  json.c/.h       پارسر JSON بدون وابستگی
  util.c/.h       بافر رشته، فایل، IP محلی، ابزار شبکه
  web_assets.c    (تولیدشده) صفحه وب جاسازی‌شده در باینری
web/              index.html ، style.css ، app.js  (RTL فارسی، بدون CDN)
pkg/sce_sys/      icon0.png
cmake/            toolchain فایل PS4 برای CMake
scripts/          gen_assets.py ، make_icon.py ، build_llama_ps4.sh ، build_ps4.sh ،
                  build_llama_host.sh ، mock_server.py ، smoke_test.py
Makefile          بیلد میزبان (تست)
Makefile.ps4      بیلد PS4 و ساخت pkg (OpenOrbis)
.github/workflows/build-ps4.yml   ساخت خودکار PKG در گیت‌هاب
```

نکته‌ی نسخه‌ی llama.cpp: `engine.cpp` با API جدید llama.cpp نوشته شده (`llama_model_load_from_file`، `llama_init_from_model`، `llama_model_get_vocab`، `llama_sampler_*`). نسخه‌ی llama.cpp در `scripts/build_llama_ps4.sh` و `.github/workflows/build-ps4.yml` روی کامیت `add4be32f486fccc6fa992d6bb8ea4c70cb37340` قفل شده است (`LLAMA_COMMIT`). `Makefile.ps4` خودش تشخیص می‌دهد کدام تابع پاک‌سازی KV کش را دارد (`PS4LLM_KV_STYLE`).

---

## ۹) عیب‌یابی

| مشکل | راه‌حل |
|---|---|
| صفحه سیاه روی PS4 | طبیعی است؛ اپ رابط گرافیکی ندارد و فقط وب‌سرور اجرا می‌کند. اپ را باز نگه دارید و از گوشی/کامپیوتر `http://<IP-پی‌اس۴>:1234` را باز کنید |
| صفحه باز نمی‌شود | PS4 و گوشی روی یک Wi‑Fi باشند؛ IP و پورت چاپ‌شده را چک کنید؛ یک بار اپ را ببندید و باز کنید |
| `curl: (56) Recv failure: Connection was reset` یا قطع‌شدن فوری اتصال | نسخه‌ی قدیمی برنامه هنگام اولین درخواست به‌خاطر TLS خراب در تولچین OpenOrbis کرش می‌کرد. در کد جدید `__thread` از `http_header` حذف شده؛ پکیج را با آخرین سورس دوباره بسازید و نصب کنید |
| «هیچ فایل gguf پیدا نشد» | فایل را از صفحه وب آپلود کنید یا در `/data/models` بگذارید و دکمه ↻ را بزنید |
| خطای لود مدل | RAM کافی نیست (مدل بزرگ‌تر از ~۳ گیگ نریزید) یا فایل GGUF خراب/نسخه‌ی خیلی جدید است؛ `ctx` را کم کنید |
| جواب‌ها آزمایشی‌اند (`backend: demo-stub`) | بیلد با `USE_LLAMA=0` بوده؛ با llama.cpp بسازید |
| خیلی کند است | مدل کوچک‌تر (۰.۵B)، `threads=6`، `max_tokens` کمتر، `ctx` کمتر |
| خطای 404 مدل | نام دقیق مدل را از `/v1/models` بردارید |
| پورت اشغال است | در `ps4llm.conf` مقدار `port` را عوض کنید |
| در بیلد لینوکس: `Couldn't find a valid ICU package` یا `libssl.so.1.1: cannot open shared object file` | مربوط به `PkgTool.Core` است، نه کامپایلر. کتابخانه‌های `libssl1.1` و `libicu66` (از مخزن Ubuntu 20.04) را اکسترکت کنید و `LD_LIBRARY_PATH` را به پوشه‌ی `usr/lib/x86_64-linux-gnu` آن‌ها بدهید؛ ورک‌فلو همین کار را خودکار انجام می‌دهد |
| در بیلد: `no member named 'use_mmap'` یا `duplicate symbol: ggml_type_name` | نسخه‌ی llama.cpp با کد هماهنگ نبوده؛ کش قدیمی llama.cpp را پاک کنید (یا `LLAMA_COMMIT` را عوض نکنید) و دوباره بیلد بگیرید |
| با `engine=gpu` خطای «GPU backend is not available» می‌گیرم | در فاز ۱ موتور GPU فقط اسکلت است و هنوز فعال نشده؛ `engine=auto` یا `engine=cpu` بگذارید تا llama.cpp روی CPU اجرا شود |
| روی PS4 هنگام نصب: `unable to install package (-2137456555)` (کد `0x80990055` = `SCE_BGFT_ERROR_INVALID_CONTENTID`) | `TITLE_ID`/`CONTENT_ID` در `Makefile.ps4` فرمت معتبر PS4 را ندارد. `TITLE_ID` باید دقیقاً ۴ حرف بزرگ + ۵ رقم باشد (مثل `BREW74201`) و `CONTENT_ID` به شکل `IV0000-<TITLE_ID>_00-<۱۶ کاراکتر A-Z/0-9>` باشد؛ رقم در بخش حرفی (مثل `PS4L00001`) باعث رد شدن پکیج می‌شود |

---

## محدودیت‌ها (صادقانه)

- در نسخه‌ی فعلی (فاز ۱) استنتاج روی **CPU PS4** با llama.cpp انجام می‌شود؛ اسکلت موتور GPU آماده است ولی کرنل‌ها و runtime آن در فازهای بعدی اضافه می‌شوند.
- GGUF دلخواه همیشه از مسیر CPU (llama.cpp) کار می‌کند؛ موتور GPU در آینده فقط زیرمجموعه‌ای از مدل‌ها/معماری‌ها را روی GPU اجرا خواهد کرد و بقیه به CPU برمی‌گردند.
- کدهایی که در فازهای بعد از پروژه‌ی Garlic LLM (GPLv3) وارد شوند، پروژه را ملزم به رعایت GPLv3 می‌کنند.
- ساخت PKG فقط با تولچین OpenOrbis ممکن است (سونی SDK لازم نیست).
- بیلد کامل llama.cpp برای PS4 سنگین است و در GitHub Actions رایگان ممکن است نیاز به کش/زمان بیشتری داشته باشد.
- خودتون باید حق قانونی استفاده از هر مدل GGUF را رعایت کنید.
