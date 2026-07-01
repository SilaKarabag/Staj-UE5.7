IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FMapTest,
    "Game.Maps.Load",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::EngineFilter
)

void FMapTest::GetTests(
    TArray<FString>& OutBeautifiedNames,
    TArray<FString>& OutTestCommands) const
{
    OutBeautifiedNames.Add(TEXT("MainMenu"));
    OutTestCommands.Add(TEXT("/Game/Maps/MainMenu"));

    OutBeautifiedNames.Add(TEXT("Level01"));
    OutTestCommands.Add(TEXT("/Game/Maps/Level01"));
}

bool FMapTest::RunTest(const FString& Parameters)
{
    UE_LOG(LogTemp, Warning, TEXT("Testing map: %s"), *Parameters);

    return true;
}