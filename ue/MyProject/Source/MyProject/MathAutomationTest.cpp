#include "MathAutomationTest.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMyNewMathTest, "OyunTestleri.Matematik.Toplama", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMyNewMathTest::RunTest(const FString& Parameters)
{
    int32 Sayi1 = 20;
    int32 Sayi2 = 30;
    int32 Sonuc = Sayi1 + Sayi2;
    bool Result = true;

    Result = TestEqual(TEXT("20 + 30 toplamı 50 etmelidir."), Sonuc, 50);
    
    return false;
}