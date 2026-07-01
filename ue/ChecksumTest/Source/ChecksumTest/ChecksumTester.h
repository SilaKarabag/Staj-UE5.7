#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ChecksumTester.generated.h"

UCLASS()
class CHECKSUMTEST_API AChecksumTester : public ACharacter
{
    GENERATED_BODY()

public:
    AChecksumTester();

protected:
    virtual void BeginPlay() override;
};