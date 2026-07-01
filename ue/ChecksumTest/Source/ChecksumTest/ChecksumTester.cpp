#include "ChecksumTester.h"
#include "CalculateChecksum.h"


AChecksumTester::AChecksumTester()
{
}

void AChecksumTester::BeginPlay()
{
    Super::BeginPlay();

    std::string Report = RunIntegrityCheck(
        "C:\\TestFolder",
        "manifest.txt");

    UE_LOG(LogTemp, Warning, TEXT("%s"), *FString(Report.c_str()));
}
