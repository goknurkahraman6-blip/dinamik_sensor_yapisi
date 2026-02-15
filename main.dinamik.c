#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> // uint16_t, int8_t gibi tipler için
#include <math.h>   // roundf fonksiyonu için

// --- 1. Veri Yapýlarý Tasarýmý ---
typedef enum {
    DTYPE_FLOAT32, // Standart 32-bit float
    DTYPE_FLOAT16, // 16-bit Half Precision (Simülasyon için uint16 kullanacaðým)
    DTYPE_INT8     // 8-bit Quantized Integer (Bellek dostu)
} DataType;

/*UNION: Bellek Tasarrufu Saðlayan Kritik Kýsým .
Bu yapý sayesinde 3 farklý pointer için ayrý ayrý yer ayýrmýyoruz.
Hangi tipi kullanýyorsak o alan aktif oluyor.*/
typedef union {
    float* f32;  // 4 byte pointer
    uint16_t* f16;  // 2 byte pointer (Saklama amaçlý)
    int8_t* i8;   // 1 byte pointer
} DataPtr;

// TENSOR Struct: Ana yapý
typedef struct {
    int rows;          // Satýr sayýsý
    int cols;          // Sütun sayýsý
    int size;          // Toplam eleman (rows * cols)
    DataType dtype;    // Þu anki veri tipi
    DataPtr data;      // Veri bloðuna iþaret eden union
    
    // Int8'i geri dönüþtürmek için gerekli
    float scale;       
    int8_t zero_point; 
} Tensor;

// --- 2. Fonksiyonlar ---
Tensor* create_tensor_f32(int rows, int cols) {
    Tensor* t = (Tensor*)malloc(sizeof(Tensor));
    if (t == NULL) {
        printf("HATA: Tensor icin bellek ayrilamadi!\n");
        return NULL;
    }

    t->rows = rows;
    t->cols = cols;
    t->size = rows * cols;
    t->dtype = DTYPE_FLOAT32;
    t->scale = 1.0f;     
    t->zero_point = 0;   

    // Sadece float pointer için yer ayýrýyorum,union kullanýmý
    t->data.f32 = (float*)malloc(t->size * sizeof(float));
    
    if (t->data.f32 == NULL) {
        printf("HATA: Veri blogu icin bellek ayrilamadi!\n");
        free(t);
        return NULL;
    }

    // Demo amaçlý rastgele veri doldururuz (-10.0 ile 10.0 arasý)
    int i;
    for ( i = 0; i < t->size; i++) {
        t->data.f32[i] = ((float)rand() / RAND_MAX) * 20.0f - 10.0f;
    }

    printf("[INFO] Tensor olusturuldu (Float32). Boyut: %dx%d, RAM: %lu bytes\n", 
            rows, cols, t->size * sizeof(float));
    return t;
}

/**
 Mevcut Float32 tensörünü Int8'e  dönüþtürülür.
 Bu iþlem bellekteki float alanýný serbest býrakýp (free ile),
 yerine daha küçük olan int8 alaný açar.
 */
void quantize_tensor(Tensor* t) {
    if (t->dtype != DTYPE_FLOAT32) {
        printf("[UYARI] Sadece Float32 tensorler quantize edilebilir!\n");
        return;
    }

    printf("\n[ISLEM] Quantization baslatiliyor (Float32 -> Int8)...\n");

    // 1.adým: Min ve Max deðerleri bul
    float min_val = 1e9f;
    float max_val = -1e9f;
    int i;
    for (i = 0; i < t->size; i++) {
        if (t->data.f32[i] < min_val) min_val = t->data.f32[i];
        if (t->data.f32[i] > max_val) max_val = t->data.f32[i];
    }

    // 2.adým: Scale ve Zero Point Hesapla (Int8 aralýðý: -128 ile 127)
    // Formül: Real = (Quantized - ZeroPoint) * Scale
    float range = max_val - min_val;
    t->scale = range / 255.0f;
    t->zero_point = (int8_t)roundf(-min_val / t->scale - 128.0f);

    // 3.adým: Geçici bir tamponda int8 verilerini hazýrla
    int8_t* temp_int8 = (int8_t*)malloc(t->size * sizeof(int8_t));
    if (temp_int8 == NULL) {
        printf("HATA: Int8 donusumu icin bellek yetersiz!\n");
        return;
    }
    for (i = 0; i < t->size; i++) {
        // Quantization Formülü: Q = (Real / Scale) + ZeroPoint
        float raw_q = (t->data.f32[i] / t->scale) + t->zero_point;
        
        // Clipping (Deðerleri -128 ve 127 arasýna sýkýþtýr)
        if (raw_q > 127.0f) raw_q = 127.0f;
        if (raw_q < -128.0f) raw_q = -128.0f;
        
        temp_int8[i] = (int8_t)roundf(raw_q);
    }

    // 4.adým: Kritik Bellek Yönetimi (UNION Geçiþi)
    // Eski büyük float veriyi silinir .(RAM tasarrufu aný)
    free(t->data.f32);
    
    // Pointer'ý yeni int8 verisine baðlýyoruz
    t->data.i8 = temp_int8;
    t->dtype = DTYPE_INT8;

    printf("[INFO] Quantization tamamlandi. Yeni RAM kullanimi: %lu bytes (Eskisi: %lu)\n", 
           t->size * sizeof(int8_t), t->size * sizeof(float));
}

// Tensör içeriðini ekrana basar (Debugger gibi çalýþýr)
 
void print_tensor(Tensor* t) {
    printf("\n--- Tensor Icerigi (%s) ---\n", 
           (t->dtype == DTYPE_FLOAT32) ? "Float32" : (t->dtype == DTYPE_INT8) ? "Int8 (Quantized)" : "Float16");
    int i;
    int j;
    for (i = 0; i < t->rows; i++) {
        printf("[ ");
        for ( j = 0; j < t->cols; j++) {
            int index = i * t->cols + j;
            
            if (t->dtype == DTYPE_FLOAT32) {
                printf("%6.3f ", t->data.f32[index]);
            } 
            else if (t->dtype == DTYPE_INT8) {
                // Hem sýkýþtýrýlmýþ halini hem (parantez içinde) yaklaþýk gerçek deðerini gösterelim
                int8_t q_val = t->data.i8[index];
                float approx_val = (q_val - t->zero_point) * t->scale;
                printf("%4d (~%.2f) ", q_val, approx_val);
            }
        }
        printf("]\n");
    }
    printf("---------------------------\n");
}


 //Bellek temizliði

void free_tensor(Tensor* t) {
    if (t != NULL) {
        // Union kullandýðýmýz için hangi pointer aktifse onu serbest býrakmak yeterli
        // (Çünkü hepsi ayný baþlangýç adresini tutar ama güvenli olmak için tipe bakabiliriz)
        if (t->dtype == DTYPE_FLOAT32) free(t->data.f32);
        else if (t->dtype == DTYPE_INT8) free(t->data.i8);
        else if (t->dtype == DTYPE_FLOAT16) free(t->data.f16);
        
        free(t);
        printf("[INFO] Bellek temizlendi.\n");
    }
}

// --- 3. Uygulama (Main) ---

int main() {
    // 1. Adým: Float32 bir tensör oluþtur 
    printf("=== Adim 1: Float32 Model Yukleniyor ===\n");
    Tensor* myModelWeights = create_tensor_f32(3, 3);
    
    // Ýçeriði göster
    print_tensor(myModelWeights);

    // 2. Adým: Cihazýn belleði doluyor, sýkýþtýrma yapýlýr
    // Float32 -> Int8 dönüþümü
    quantize_tensor(myModelWeights);

    // 3. Adým: Sýkýþtýrýlmýþ veriyi göster
    printf("\n=== Adim 2: Int8 Moduna Gecildi (Hafiza Tasarrufu) ===\n");
    print_tensor(myModelWeights);

    // 4. Adým: Temizlik
    free_tensor(myModelWeights);

    return 0;
}
