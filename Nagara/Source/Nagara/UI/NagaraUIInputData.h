// NAGARA - CommonUI input data: which input actions mean "select" and "back".
//
// Points at the data table /Game/UI/Input/DT_NagaraUIActions (rows "Confirm" and "Back"), which
// Tools/Python/ui_setup_assets.py creates. DefaultGame.ini [/Script/CommonInput.CommonInputSettings] names this
// class as InputData. If the table is missing the handles stay empty: buttons still click through Slate and
// UNagaraScreen's key fallback still handles Esc / B / Android Back (fail-closed).

#pragma once

#include "CoreMinimal.h"
#include "CommonInputBaseTypes.h"
#include "NagaraUIInputData.generated.h"

UCLASS()
class UNagaraUIInputData : public UCommonUIInputData
{
	GENERATED_BODY()

public:
	UNagaraUIInputData();
};
