#pragma once

#include "CoreMinimal.h"

/**
 * Dosya ve bellek verileri için BLAKE3 tabanlı hash yardımcı sınıfı.
 */
class FHashUtil
{
public:

    /** Ham byte dizisinin BLAKE3 hash değerini üretir. */
    static FString HashBytes(const uint8* Data, int64 Size);

    /** TArray içeriğinin BLAKE3 hash değerini üretir. */
    static FString HashBytes(const TArray<uint8>& Data);

    /** Dosyayı binary olarak okuyup BLAKE3 hash değerini döndürür. */
    static FString HashFile(const FString& FilePath);
};