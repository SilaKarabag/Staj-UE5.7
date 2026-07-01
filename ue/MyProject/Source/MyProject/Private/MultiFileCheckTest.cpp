#include "MultiFileCheckTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "HashUtil.h" 

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FTest_CokluDosyaDogrulama,
    "OyunTestleri.Dinamik.CokluDosyaDogrulamaTesti",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

    bool FTest_CokluDosyaDogrulama::RunTest(const FString& Parameters)
{
    // // Test klasörü ve manifest dosyası yolları
    FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("MultiFileCheck"));
    FString ManifestPath = FPaths::Combine(Dir, TEXT("multifile_manifest.txt"));

    IFileManager::Get().MakeDirectory(*Dir, true);

    // KLASÖRDEKİ TÜM DOSYALARI BUL (*.*)
    TArray<FString> FoundFiles;
    IFileManager::Get().FindFiles(FoundFiles, *(Dir / TEXT("*.*")), true, false);

    // Manifest dosyasının kendisini listeden çıkar
    FoundFiles.Remove(TEXT("multifile_manifest.txt"));

    if (FoundFiles.Num() == 0)
    {
        AddError(FString::Printf(TEXT("Klasörde doğrulanacak dosya (.json, .csv vb.) bulunamadı: %s"), *Dir));
        return false;
    }

    // Sıralama (Determinizm için şart)
    FoundFiles.Sort();

    TArray<FString> CurrentHashes;
    FString NewManifestContent = TEXT("");

    //Klasördeki tüm dosyaların BLAKE3 hash değerlerini hesapla
    for (const FString& FileName : FoundFiles)
    {
        FString FullPath = FPaths::Combine(Dir, FileName);

        //Dosyayı binary olarak okuyup BLAKE3 hash değerini hesapla
        FString CurrentHash = FHashUtil::HashFile(FullPath);

        if (CurrentHash.IsEmpty())
        {
            AddError(FString::Printf(TEXT("Dosya okunurken hata oluştu: %s"), *FileName));
            return false;
        }

        CurrentHashes.Add(CurrentHash);
        NewManifestContent += FString::Printf(TEXT("%s:%s\n"), *FileName, *CurrentHash);
    }

    // İLK ÇALIŞTIRMA (MANIFEST YOKSA OLUŞTUR)
    if (!FPaths::FileExists(ManifestPath))
    {
        if (!FFileHelper::SaveStringToFile(NewManifestContent, *ManifestPath))
        {
            AddError(TEXT("Manifest dosyası oluşturulamadı."));
            return false;
        }

        AddInfo(TEXT("Referans çoklu dosya manifesti başarıyla oluşturuldu."));
        return true;
    }

    // MANIFEST YÜKLE VE KARŞILAŞTIR
    FString OldManifest;
    if (!FFileHelper::LoadFileToString(OldManifest, *ManifestPath))
    {
        AddError(TEXT("Manifest dosyası okunamadı."));
        return false;
    }

    OldManifest.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
    TArray<FString> Lines;
    OldManifest.ParseIntoArray(Lines, TEXT("\n"), true);

    if (Lines.Num() != CurrentHashes.Num())
    {
        AddError(FString::Printf(TEXT("Dosya sayısı değişmiş! Manifest=%d Klasör=%d"), Lines.Num(), CurrentHashes.Num()));
        return false;
    }

    for (int32 i = 0; i < Lines.Num(); i++)
    {
        FString ManifestFileName;
        FString ManifestHash;

        if (!Lines[i].Split(TEXT(":"), &ManifestFileName, &ManifestHash))
        {
            AddError(FString::Printf(TEXT("Manifest formatı bozuk. Satır %d"), i + 1));
            return false;
        }

        if (FoundFiles[i] != ManifestFileName)
        {
            AddError(FString::Printf(TEXT("Dosya ismi/sırası uyumsuz. Beklenen=%s Bulunan=%s"), *ManifestFileName, *FoundFiles[i]));
            return false;
        }

        TestEqual(
            FString::Printf(TEXT("Çoklu Dosya Kontrolü - %s"), *ManifestFileName),
            CurrentHashes[i],
            ManifestHash
        );
    }

    return true;
}
