// NAGARA - small editor helpers for the editor Python scripts (see NagaraEditorLibrary.h).

#include "NagaraEditorLibrary.h"
#include "Animation/BlendSpace.h"

int32 UNagaraEditorLibrary::RebuildBlendSpace(UBlendSpace* BlendSpace)
{
#if WITH_EDITOR
	if (!BlendSpace)
	{
		return -1;
	}
	BlendSpace->ValidateSampleData();
	BlendSpace->ResampleData();
	BlendSpace->MarkPackageDirty();
	int32 Valid = 0;
	BlendSpace->ForEachImmutableSample([&Valid](const FBlendSample& Sample) { Valid += Sample.bIsValid ? 1 : 0; });
	return Valid;
#else
	return -1;
#endif
}
