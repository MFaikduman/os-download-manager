# OS Download Manager

Bu proje, pthread kullanarak bir dosyayi birden fazla thread ile kopyalayan basit bir C uygulamasidir. Kaynak dosya thread sayisina gore parcalara ayrilir ve her thread kendi byte araligini hedef dosyaya yazar.

## Ozellikler

- POSIX thread (`pthread`) destegi
- Dosyayi thread sayisina gore bolerek paralel kopyalama
- `pread` ve `pwrite` ile dosya konumundan bagimsiz okuma/yazma
- Yuzdelik ilerleme bilgisi
- Kopyalama sonrasi `cmp` ile veri butunlugu kontrolu onerisi

## Dosya Yapisi

```text
.
├── MT-download-manager.c.c
└── README.md
```

## Derleme

Linux veya WSL ortaminda asagidaki komutla derlenebilir:

```bash
gcc -Wall -Wextra -pthread MT-download-manager.c.c -o mt-download-manager
```

## Kullanim

Program uc parametre alir:

```bash
./mt-download-manager kaynak_dosya hedef_dosya thread_sayisi
```

Ornek:

```bash
./mt-download-manager input.iso output.iso 4
```

Bu komut `input.iso` dosyasini 4 thread kullanarak `output.iso` dosyasina kopyalar.

## Veri Butunlugu Kontrolu

Kopyalama tamamlandiktan sonra iki dosyanin ayni olup olmadigini kontrol etmek icin:

```bash
cmp input.iso output.iso
```

Komut herhangi bir cikti uretmezse dosyalar aynidir.

## Notlar

- Thread sayisi 1 ile 128 arasinda olmalidir.
- Program POSIX sistem cagirilari kullandigi icin Linux/WSL ortaminda calistirilmasi onerilir.
- Hedef dosya varsa uzerine yazilir.
