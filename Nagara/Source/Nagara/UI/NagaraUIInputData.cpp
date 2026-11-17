// NAGARA - CommonUI input data. See the header.

#include "NagaraUIInputData.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

UNagaraUIInputData::UNagaraUIInputData()
{
	static ConstructorHelpers::FObjectFinderOptional<UDataTable> Actions(TEXT("/Game/UI/Input/DT_NagaraUIActions.DT_NagaraUIActions"));
	if (UDataTable* Table = Actions.Get())
	{
		DefaultClickAction.DataTable = Table;
		DefaultClickAction.RowName = TEXT("Confirm");
		DefaultBackAction.DataTable = Table;
		DefaultBackAction.RowName = TEXT("Back");
	}
}
