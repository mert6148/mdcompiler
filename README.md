# mdcompiler

C ve C++ kaynak kodlarini derleyen, calistiran, hafif komut satiri
derleyici yoneticisidir. Bu surumde desteklenen programlama dili yalnizca C
ve C++'tir.

## Gereksinimler

- CMake 3.16 veya yeni
- C++17 derleyicisi (`g++`, `clang++`, MSVC `cl` veya uyumlu baska bir derleyici)
- Kaynak derlemek icin sisteminizde `gcc`/`clang` veya `g++`/`clang++` bulunmali

## Derleme

CMake hem C11 hem C++17 derleyicisini etkinleştirir; `mdcompiler` CLI ile C ve
C++ örneklerini birlikte derler.

```sh

## R compiler protokolü

CLI makine okunabilir `MDCOMPILER/1` kayıtları üretebilir:

```sh
mdcompiler build main.cpp --protocol
mdcompiler run main.cpp --protocol --compiler clang++
```

R paketi aynı protokolü ayrıştırır ve komut çalıştırır:

```r
devtools::load_all("r/mdutils")

result <- mdcompiler_run(
  source = "examples/hello.cpp",
  action = "run",
  compiler = "clang++",
  mdcompiler = "dist/bin/mdcompiler.exe"
)

stopifnot(result$status == "ok")
print(result$events)

events <- mdcompiler_protocol_parse(c(
  "MDCOMPILER/1 status=ok phase=compile language=cpp exit_code=0"
))
print(events)
```

Protokol alanları `anahtar=deger` biçimindedir. Durumlar `status=ok` veya
`status=error`, işlem aşamaları `compile`, `compiled` ve `run` olabilir.sh

## C/C++ istemci

`mdcompiler-client` C istemcisi, compiler sürecini başlatır ve protokol
çıktısını/çıkış kodunu çağırana aktarır. Derleme, kullanım ve protokol
ayrıntıları için [C istemci dokümantasyonuna](docs/client.md) bakın.sh
cmake -S . -B build
cmake --build build
```

Windows'ta Visual Studio Developer Command Prompt icinden MSVC:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Testleri çalıştırmak için:

```sh
ctest --test-dir build --output-on-failure
```

Windows'ta compiler'ı derleyip başlatmak için:

```bat
run.bat --help
run.bat build examples\hello.cpp
run.bat run examples\hello.c
```

`run.bat`, CMake ile derlemeyi günceller ve kendisine verilen argümanları
`mdcompiler.exe` programına aktarır. Argüman verilmezse yardım ekranını açar.

## Kullanim

```sh
# Dokumantasyon yardimini goster
mdcompiler docs
mdcompiler docs commands
mdcompiler docs options
mdcompiler docs client
mdcompiler docs protocol

# C++ dosyasi derle
mdcompiler build main.cpp

# C dosyasi derle
mdcompiler build main.c

# Ornek C programini derle ve argumanla calistir
mdcompiler run program.c -- Ada
mdcompiler run program.c -- --help

# Derle ve calistir
mdcompiler run main.cpp -- Merhaba 42

# Cikti yolunu belirle
mdcompiler build main.cpp --output dist/main

# Standart, optimizasyon ve debug secenekleri
mdcompiler build main.cpp --std c++20 --optimize 2 --debug

# Baslik klasoru ve makro
mdcompiler build main.cpp --include include --define APP_VERSION=1
```

Derleyiciyi otomatik olarak algilar. Farkli bir derleyici icin ortam
degiskenlerini kullanabilirsiniz:

```sh
MDCOMPILER_CXX=clang++ mdcompiler build main.cpp
MDCOMPILER_CC=clang mdcompiler build main.c
```

Windows'ta PowerShell icinde ayni islemler:

```powershell
$env:MDCOMPILER_CXX = "cl"
$env:MDCOMPILER_CC = "cl"
mdcompiler build main.cpp
```

## Kurulum komutlari

### Windows

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\install.ps1
```

Belirli bir kurulum klasoru:

```powershell
.\install.ps1 -Prefix C:\Tools\mdcompiler
```

Bagimliliklari yeniden kurmadan derlemek icin:

```powershell
.\install.ps1 -SkipDependencies
```

### Linux/macOS

```sh
chmod +x install.sh update-modules.sh export-to-directory.sh
./install.sh
./install.sh "$HOME/.local"
```

Calistirma ve derleme betigi:

```powershell
.\run.bat
```

## R kütüphanesi

R için bağımlılıksız genel veri işleme paketi `r/mdutils` klasöründe bulunur:

- `md_remove_empty()`: boş satır ve sütunları kaldırır
- `md_normalize_names()`: sütun adlarını lowercase snake_case biçimine çevirir
- `md_fill_missing()`: sayıları medyanla, metinleri kolon modu ile doldurur
- `md_summarize()`: kolon türü, eksik ve benzersiz değer sayılarını üretir

```r
install.packages("devtools")
devtools::load_all("r/mdutils")

data <- data.frame("Full Name" = c("Ada", NA), Age = c(36, NA))
data <- md_normalize_names(data)
md_summarize(data)
md_fill_missing(data)
```
