#include "TextSplitTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Hash/CityHash.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FTest_MetinParcalama,
    "OyunTestleri.Dinamik.MetinParcalamaDinamikTesti",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

    static uint32 GetTextHash(const FString& Text)
{
    FTCHARToUTF8 Converter(*Text);
    return CityHash32(Converter.Get(), Converter.Length());
}

bool FTest_MetinParcalama::RunTest(const FString& Parameters)
{
    // PATH
    FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("TextSplitTest"));
    FString InputPath = FPaths::Combine(Dir, TEXT("input.txt"));
    FString ManifestPath = FPaths::Combine(Dir, TEXT("checksums_manifest.txt"));

    IFileManager::Get().MakeDirectory(*Dir, true);

    // INPUT
    if (!FPaths::FileExists(InputPath))
    {
        AddError(TEXT("input.txt bulunamadi."));
        return false;
    }

    FString LoadedText;
    if (!FFileHelper::LoadFileToString(LoadedText, *InputPath))
    {
        AddError(TEXT("input.txt okunamadi."));
        return false;
    }

    LoadedText.ReplaceInline(TEXT("\r\n"), TEXT("\n"));

    // PARSE
    TArray<FString> Paragraphs;
    LoadedText.ParseIntoArray(Paragraphs, TEXT("\n\n"), true);

    if (Paragraphs.Num() == 0)
    {
        AddError(TEXT("Paragraf bulunamadi."));
        return false;
    }

    // ESKI DOSYALARI SIL
    TArray<FString> OldFiles;
    IFileManager::Get().FindFiles(OldFiles, *(Dir / TEXT("paragraf_*.txt")), true, false);

    for (const FString& File : OldFiles)
    {
        IFileManager::Get().Delete(*(Dir / File));
    }

    // YENI DOSYALARI YAZ + HASH HESAPLA
    TArray<uint32> CurrentHashes;
    FString ManifestContent = TEXT("");

    for (int32 i = 0; i < Paragraphs.Num(); i++)
    {
        FString Clean = Paragraphs[i].TrimStartAndEnd();
        FString FileName = FString::Printf(TEXT("paragraf_%d.txt"), i + 1);
        FString OutPath = FPaths::Combine(Dir, FileName);

        if (!FFileHelper::SaveStringToFile(Clean, *OutPath))
        {
            AddError(FString::Printf(TEXT("Dosya yazilamadi: %s"), *FileName));
            return false;
        }

        uint32 Hash = GetTextHash(Clean);
        CurrentHashes.Add(Hash);

        ManifestContent += FString::Printf(TEXT("%s:%u\n"), *FileName, Hash);
    }

    // Manifest var mı?
    if (!FPaths::FileExists(ManifestPath))
    {
        if (!FFileHelper::SaveStringToFile(ManifestContent, *ManifestPath))
        {
            AddError(TEXT("Manifest olusturulamadi."));
            return false;
        }

        AddInfo(TEXT("Referans checksum manifesti olusturuldu."));
        return true;
    }

    // MANIFEST YUKLE
    FString OldManifest;
    if (!FFileHelper::LoadFileToString(OldManifest, *ManifestPath))
    {
        AddError(TEXT("Manifest okunamadi."));
        return false;
    }

    OldManifest.ReplaceInline(TEXT("\r\n"), TEXT("\n"));

    TArray<FString> Lines;
    OldManifest.ParseIntoArray(Lines, TEXT("\n"), true);

    if (Lines.Num() != CurrentHashes.Num())
    {
        AddError(FString::Printf(TEXT("Paragraf sayisi degismis. Manifest=%d Yeni=%d"), Lines.Num(), CurrentHashes.Num()));
        return false;
    }

    // KARSILASTIR
    for (int32 i = 0; i < Lines.Num(); i++)
    {
        FString FileName;
        FString HashString;

        if (!Lines[i].Split(TEXT(":"), &FileName, &HashString))
        {
            AddError(FString::Printf(TEXT("Manifest bozuk. Satir %d"), i + 1));
            return false;
        }

        FString ExpectedFile = FString::Printf(TEXT("paragraf_%d.txt"), i + 1);

        if (FileName != ExpectedFile)
        {
            AddError(FString::Printf(TEXT("Manifest dosya ismi uyusmuyor. Beklenen=%s Bulunan=%s"), *ExpectedFile, *FileName));
            return false;
        }

        uint32 StoredHash = static_cast<uint32>(FCString::Strtoui64(*HashString, nullptr, 10));

        TestEqual(
            FString::Printf(TEXT("Checksum kontrolu - %s"), *FileName),
            CurrentHashes[i],
            StoredHash
        );
    }

    return true;
}
