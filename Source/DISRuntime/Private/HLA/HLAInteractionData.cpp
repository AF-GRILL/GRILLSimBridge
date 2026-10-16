// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAInteractionData.h"
#include "DISRuntime.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAObjectClassData.h"
#include "HLA/HLATypeEncoder.h"

DEFINE_LOG_CATEGORY(LogHLAInteractionData);

using namespace rti1516_2025;

void UHLAInteractionData::SetSingleParameter(const FHLAPropertyData& ParameterToSet)
{
	if (!FomManager && !(FomManager = &FDISRuntimeModule::Get().GetFomManager()))
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("FOM Manager was not properly initialized. Could not set parameter for Interaction %s."), *FomClassName);
		return;
	}

	if (const auto* parameterData = GetParameterData(FomManager->GetRegistry(), ParameterToSet.Name))
	{
		Parameters.Add(ParameterToSet.Name, ParameterToSet.Data);
		OnParameterUpdated.Broadcast(ParameterToSet.Name, parameterData->DataType, ParameterToSet.Data);

		PostDecode();
		OnInteractionUpdated.Broadcast();
	}
	else
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("Could not find parameter %s in the registry. Skipping setting it..."), *ParameterToSet.Name);
	}
}

void UHLAInteractionData::SetParameters(const TArray<FHLAPropertyData>& ParametersToSet)
{
	if (!FomManager && !(FomManager = &FDISRuntimeModule::Get().GetFomManager()))
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("FOM Manager was not properly initialized. Could not set parameters for Interaction %s."), *FomClassName);
		return;
	}

	for (const FHLAPropertyData& parameter : ParametersToSet)
	{
		if (const auto* parameterData = GetParameterData(FomManager->GetRegistry(), parameter.Name))
		{
			Parameters.Add(parameter.Name, parameter.Data);
			OnParameterUpdated.Broadcast(parameter.Name, parameterData->DataType, parameter.Data);
		}
		else
		{
			UE_LOG(LogHLAInteractionData, Error, TEXT("Could not find parameter %s in the registry. Skipping setting it..."), *parameter.Name);
		}
	}

	PostDecode();
	OnInteractionUpdated.Broadcast();
}

void UHLAInteractionData::Send()
{
	if (!Sendable)
	{
		UE_LOG(LogHLAObjectClassData, Error, TEXT("HLA Interaction Data for FOM class %s was not created for sending."), *FomClassName);
		return;
	}

	if (!HlaInteractionClassHandle.IsValid() || !HlaInteractionClassHandle->isValid())
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("HLA Interaction Class Handle is not valid on HLA Interaction Data for FOM class %s."), *FomClassName);
		return;
	}


	if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
	{
		rtiSubsystem->PublishInteractionClass(*HlaInteractionClassHandle);

		ParameterHandleValueMap parametersToSend = EncodeParameters();

		VariableLengthData userTag;
		rtiSubsystem->SendInteraction(*HlaInteractionClassHandle, parametersToSend, userTag);
	}
}

void UHLAInteractionData::SendDirected(const UHLAObjectClassData* Target)
{
	if (!Sendable)
	{
		UE_LOG(LogHLAObjectClassData, Error, TEXT("HLA Interaction Data for FOM class %s was not created for sending."), *FomClassName);
		return;
	}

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
		InteractionClassHandleSet interactionSet;
		interactionSet.insert(*HlaInteractionClassHandle);
		rtiSubsystem->PublishObjectClassDirectedInteractions(*Target->HlaObjectClassHandle, interactionSet);

		ParameterHandleValueMap parametersToSend = EncodeParameters();

		VariableLengthData userTag;
		rtiSubsystem->SendDirectedInteraction(*HlaInteractionClassHandle, *Target->HlaObjectInstanceHandle, parametersToSend, userTag);
	}
}

ParameterHandleValueMap UHLAInteractionData::EncodeParameters()
{
	ParameterHandleValueMap parametersToSend;

	if (!FomManager && !(FomManager = &FDISRuntimeModule::Get().GetFomManager()))
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("FOM Manager was not properly initialized. Could not encode parameters for Interaction %s."), *FomClassName);
		return parametersToSend;
	}

	if (!HlaInteractionClassHandle.IsValid() || !HlaInteractionClassHandle->isValid())
	{
		UE_LOG(LogHLAInteractionData, Error, TEXT("HLA Interaction Class Handle is not valid on HLA Interaction Data for FOM class %s."), *FomClassName);
		return parametersToSend;
	}

	if (UHLARTISubsystem* rtiSubsystem = GetRtiSubsystem())
	{
		for (const auto& parameter : Parameters)
		{
			if (const auto& handle = rtiSubsystem->FindParameterHandleByName(*HlaInteractionClassHandle, parameter.Key); handle.isValid())
			{
				if (!parameter.Value)
				{
					UE_LOG(LogHLAInteractionData, Error, TEXT("Parameter %s was assigned a null UHLAValue object. Please assign one. Parameter skipped and not updated."), *parameter.Key);
					continue;
				}

				if (const auto* parameterData = GetParameterData(FomManager->GetRegistry(), parameter.Key))
				{
					//Convert to VariableLengthData and add to emissions
					VariableLengthData newData = HLATypeEncoder::FindAndEncodeDataType(FomManager->GetRegistry(), parameterData->DataType, *parameter.Value);
					if (newData.size() != 0)
					{
						parametersToSend[handle] = newData;
					}
					else
					{
						UE_LOG(LogHLAInteractionData, Error, TEXT("Parameter encoding for %s resulted in an empty VariableLengthData. Skipping..."), *parameter.Key);
					}
				}
				else
				{
					UE_LOG(LogHLAInteractionData, Error, TEXT("Could not find parameter %s in the registry. Skipping..."), *parameter.Key);
				}
			}
			else
			{
				UE_LOG(LogHLAInteractionData, Error, TEXT("Parameter handle for %s was not found. Skipping..."), *parameter.Key);
			}
		}
	}

	return parametersToSend;
}

UHLARTISubsystem* UHLAInteractionData::GetRtiSubsystem()
{
	if (!RtiSubsystem.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			if (UGameInstance* GameInstance = World->GetGameInstance())
			{
				RtiSubsystem = GameInstance->GetSubsystem<UHLARTISubsystem>();
			}
		}
	}
	return RtiSubsystem.Get();
}

const HLAInteractionParameter* UHLAInteractionData::GetParameterData(const HLATypeRegistry& Registry, const FString& ParameterName)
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
