# 🧠 TinyTensor-C: Embedded AI Memory Optimization Library

![Language](https://img.shields.io/badge/language-C-blue)
![Platform](https://img.shields.io/badge/platform-Arduino%20%7C%20ESP32%20%7C%20Embedded-orange)
![License](https://img.shields.io/badge/license-MIT-green)

## 📖 Proje Hakkında (About)
Bu proje, **Gömülü Sistemler (Embedded Systems)** ve **TinyML** uygulamaları için geliştirilmiş, bellek verimliliğini (RAM usage) odağa alan dinamik bir Tensör kütüphanesidir.

Arduino, ESP32 gibi düşük belleğe sahip mikrodenetleyicilerde yapay zeka modellerini çalıştırmak zordur çünkü standart `Float32` veri tipleri belleği hızlıca doldurur. Bu kütüphane, **C dilinin Union ve Struct** yapılarını kullanarak veriyi dinamik olarak yönetir ve **Quantization (Nicemleme)** tekniği ile bellek kullanımını **%75 oranında azaltır.**

---

## 🚀 Özellikler (Features)
* **Dinamik Bellek Yönetimi:** `malloc` ve `free` fonksiyonları ile sadece ihtiyaç duyulan kadar bellek ayrılır.
* **Union Mimarisi:** Aynı bellek adresi üzerinde `Float32` veya `Int8` verisi saklanarak RAM tasarrufu sağlanır.
* **Post-Training Quantization:** 32-bit kayan noktalı sayıları (Float), hassasiyet kaybını minimize ederek 8-bit tamsayılara (Int8) dönüştürür.
* **Visual Debugging:** Matris içeriğini ve o anki RAM kullanımını konsol üzerinde detaylıca raporlar.

---

## 🛠️ Mimari ve Agentic Kodlama (Architecture & Methodology)

Bu proje, **Agentic Coding (Ajan Tabanlı Kodlama)** metodolojisi ile geliştirilmiştir.

* **Architect (Mimar):** **Göknur Kahraman**
    * Veri yapılarının tasarımı (`struct Tensor`, `union DataPtr`).
    * Bellek yönetimi stratejisi ve Quantization mantığının kurgulanması.
* **Builder (Yüklenici):** **Google Gemini (LLM)**
    * Matematiksel dönüşüm formüllerinin (Scale & Zero-Point) kodlanması.
    * Syntax hatalarının giderilmesi ve kod optimizasyonu.

### Teknik Detay: Union Yapısı
Bellek tasarrufu sağlayan temel yapı aşağıdadır. `f32` ve `i8` işaretçileri aynı bellek alanını paylaşır.

```c
typedef union {
    float* f32;    // 4 Byte (Aktif olduğunda)
    int8_t* i8;    // 1 Byte (Quantization sonrası aktif)
} DataPtr;
