#include "HashUtil.h" 

#include "Hash/Blake3.h" 

#include "Misc/FileHelper.h" 



FString FHashUtil::HashBytes(const uint8* Data, int64 Size)

{

    if (!Data || Size <= 0)

    {

        return TEXT("");

    }



    // Bellekteki verinin BLAKE3 hash değerini hesapla 

    const FBlake3Hash Hash = FBlake3::HashBuffer(Data, Size);



    // Hash'i hex string olarak döndür 

    return LexToString(Hash);

}



FString FHashUtil::HashBytes(const TArray<uint8>& Data)

{

    return HashBytes(Data.GetData(), Data.Num());

}



FString FHashUtil::HashFile(const FString& FilePath)

{

    TArray<uint8> Data;



    // Dosyayı binary olarak oku 

    if (!FFileHelper::LoadFileToArray(Data, *FilePath))

    {

        return TEXT("");

    }



    // Dosya içeriğinin hash değerini döndür 

    return HashBytes(Data);

}