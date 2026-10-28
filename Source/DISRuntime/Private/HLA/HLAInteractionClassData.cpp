// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAInteractionClassData.h"
#include "DISRuntime.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAObjectClassData.h"
#include "HLA/HLATypeEncoder.h"

DEFINE_LOG_CATEGORY(LogHLAInteractionData);

using namespace rti1516_2025;

void UHLAInteractionClassData::Send()
{
	if (!HlaInteractionClassHandle.IsValid() || !HlaInteractionClassHandle->isValid())
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("HLA Interaction Class Handle is not valid on HLA Interaction Data for FOM class %s."), *FomClassName);
		return;
	}

	if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
	{
		//Make sure the RTI knows this Federate is publishing these types of interactions
		rtiSubsystem->PublishInteractionClass(*HlaInteractionClassHandle);

		//Encode parameters
		ParameterHandleValueMap parametersToSend = EncodeParameters();

		//Send
		VariableLengthData userTag;
		rtiSubsystem->SendInteraction(*HlaInteractionClassHandle, parametersToSend, userTag);
	}
}

void UHLAInteractionClassData::SendDirected(const UHLAObjectClassData* Target)
{
	if (!HlaInteractionClassHandle.IsValid() || !HlaInteractionClassHandle->isValid())
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("HLA Interaction Class Handle is not valid on HLA Interaction Data for FOM class %s."), *FomClassName);
		return;
	}

	if (!Target)
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("Given Target for directed interaction %s was null. Interaction not sent."), *FomClassName);
		return;
	}

	if (!Target->HlaObjectInstanceHandle.IsValid() || !Target->HlaObjectInstanceHandle->isValid() || !Target->HlaObjectClassHandle.IsValid() || !Target->HlaObjectClassHandle->isValid())
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("The HLA Handles for %s are not valid on the given target for the directed interaction %s."), *Target->FomClassName, *FomClassName);
		return;
	}

	if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
	{
		//Make sure the RTI knows this Federate is publishing these types of interactions
		InteractionClassHandleSet interactionSet;
		interactionSet.insert(*HlaInteractionClassHandle);
		rtiSubsystem->PublishObjectClassDirectedInteractions(*Target->HlaObjectClassHandle, interactionSet);

		//Encode parameters
		ParameterHandleValueMap parametersToSend = EncodeParameters();

		//Send
		VariableLengthData userTag;
		rtiSubsystem->SendDirectedInteraction(*HlaInteractionClassHandle, *Target->HlaObjectInstanceHandle, parametersToSend, userTag);
	}
}

void UHLAInteractionClassData::EncodeParameterIntoValueMap(const FString& ParameterName, const UHLAValue* ParameterData, ParameterHandleValueMap& ParameterMap)
{
	if (!FomManager && !(FomManager = &FDISRuntimeModule::Get().GetFomManager()))
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("FOM Manager was not properly initialized. Could not encode parameters for Interaction %s."), *FomClassName);
		return;
	}

	if (!HlaInteractionClassHandle.IsValid() || !HlaInteractionClassHandle->isValid())
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("HLA Interaction Class Handle is not valid on HLA Interaction Data for FOM class %s."), *FomClassName);
		return;
	}

	if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
	{
		if (const auto& handle = rtiSubsystem->FindParameterHandleByName(*HlaInteractionClassHandle, ParameterName); handle.isValid())
		{
			if (!ParameterData)
			{
				UE_LOG(LogHLAInteractionData, Error, TEXT("Parameter %s was assigned a null UHLAValue object. Please assign one. Parameter skipped and not updated."), *ParameterName);
				return;
			}

			if (const auto* parameterData = GetParameterData(FomManager->GetRegistry(), ParameterName))
			{
				//Convert to VariableLengthData and add to ParameterMap
				VariableLengthData newData = HLATypeEncoder::FindAndEncodeDataType(FomManager->GetRegistry(), parameterData->DataType, *ParameterData);
				if (newData.size() != 0)
				{
					ParameterMap[handle] = newData;
				}
				else
				{
					UE_LOG(LogHLAInteractionData, Error, TEXT("Parameter encoding for %s resulted in an empty VariableLengthData. Skipping..."), *ParameterName);
				}
			}
			else
			{
				UE_LOG(LogHLAInteractionData, Error, TEXT("Could not find parameter %s in the registry. Skipping..."), *ParameterName);
			}
		}
		else
		{
			UE_LOG(LogHLAInteractionData, Error, TEXT("Parameter handle for %s was not found. Skipping..."), *ParameterName);
		}
	}
}

const HLAInteractionParameter* UHLAInteractionClassData::GetParameterData(const HLATypeRegistry& Registry, const FString& ParameterName)
{
	const HLAInteractionParameter* parameterData = KnownParameterData.Find(ParameterName);
	if (!parameterData)
	{
		parameterData = Registry.FindInteractionParameter(FomClassName, ParameterName);

		if (parameterData)
		{
			KnownParameterData.Add(ParameterName, *parameterData);
		}
	}

	return parameterData;
}
