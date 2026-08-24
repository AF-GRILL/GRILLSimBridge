// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLASendComponent.h"
#include "DISRuntime.h"
#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLABridge.h"
#include "HLA/HLAStructFactory.h"

#include "Kismet/GameplayStatics.h"
#include "StructUtils/InstancedStruct.h"

#include <RTI/Typedefs.h>

DEFINE_LOG_CATEGORY(LogHLASendComponent);

using namespace rti1516_2025;

// Sets default values for this component's properties
UHLASendComponent::UHLASendComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHLASendComponent::UpdateAttributeValues(TMap<FString, UHLAValue*> AttributesToUpdate)
{
	AttributeHandleValueMap attributeValuesToSend;

	for (auto& attribute : AttributesToUpdate)
	{
		//Make sure this is an attribute that the component was configured to emit
		if (const auto& handle = AttributeNameToHandleMap.Find(attribute.Key); handle != nullptr)
		{
			//Convert to VariableLengthData and add to emissions
			rti1516_2025::VariableLengthData newData;
			//TODO: Attributes To Update don't have to be structs... They can be simple floats, strings, etc...
			//Also the name of the attribute is not guaranteed to match the name found in the struct registry....
			//If I pass in generic UHLAValues I need a way to tie them to an RTI encoding type...
			if (const auto& structInst = FDISRuntimeModule::Get().GetStructFactory().GetStructNameRegistry().Find(attribute.Key); structInst)
			{
				FInstancedStruct Result;
				Result.InitializeAs(structInst->GetScriptStruct());

				newData = structInst->Encode(Result.GetMemory());
				attributeValuesToSend[*handle] = newData;
				MostRecentAttributeValues.Add(*handle, newData);
			}
		}
	}

	VariableLengthData userTag;
	auto result = HLASafeCall([&]()
		{
			RtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
		});

	if (!result.success)
	{
		UE_LOG(LogHLASendComponent, Error, TEXT("Failed to provide attribute value updates for object %s due to %s!"), *ObjectClassName, result.errorMessage);
		return;
	}
}

void UHLASendComponent::ProvideAttributeValueUpdates(const AttributeHandleSet& Attributes)
{
	AttributeHandleValueMap attributeValuesToSend;
	for (AttributeHandle attribute : Attributes)
	{
		VariableLengthData handleData = MostRecentAttributeValues.FindRef(attribute);
		attributeValuesToSend[attribute] = handleData;
	}

	VariableLengthData userTag;
	auto result = HLASafeCall([&]()
		{
			RtiSubsystem->UpdateAttributeValues(*HlaObjectInstanceHandle, attributeValuesToSend, userTag);
		});

	if (!result.success)
	{
		UE_LOG(LogHLASendComponent, Error, TEXT("Failed to provide attribute value updates for object %s due to %s!"), *ObjectClassName, result.errorMessage);
		return;
	}
}

// Called when the game starts
void UHLASendComponent::BeginPlay()
{
	Super::BeginPlay();

	RtiSubsystem = UGameplayStatics::GetGameInstance(GetWorld())->GetSubsystem<UHLARTISubsystem>();
	RtiSubsystem->OnFederationExecutionUpdated.AddDynamic(this, &UHLASendComponent::HandleFederationExecutionUpdated);

	if (RtiSubsystem->JoinedExecution)
	{
		HandleFederationExecutionUpdated(true);
	}
}

// Called every frame
void UHLASendComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHLASendComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HlaObjectInstanceHandle)
	{
		VariableLengthData tag;
		auto result = HLASafeCall([&]()
			{
				RtiSubsystem->DeleteObjectInstance(*HlaObjectInstanceHandle, tag);
			});

		if (!result.success)
		{
			UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component delete object instance failed due to %s!"), result.errorMessage);
		}
		else
		{
			Initialized = false;
		}
	}

	Super::EndPlay(EndPlayReason);
}

void UHLASendComponent::HandleFederationExecutionUpdated(bool InFederationExecution)
{
	if (InFederationExecution && !Initialized)
	{
		auto getObjectClassResult = HLASafeCall<ObjectClassHandle>([&]()
			{
				return RtiSubsystem->GetObjectClassHandle(ObjectClassName);
			});

		if (!getObjectClassResult.result.success)
		{
			UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component initialization failed due to %s!"), getObjectClassResult.result.errorMessage);
			return;
		}

		ObjectClassHandle objectHandle = getObjectClassResult.value;
		if (objectHandle == ObjectClassHandle())
		{
			UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Class Handle was not found. HLA Send Component not initialized."));
			return;
		}

		AttributeHandleSet attributeHandlesSet = AttributeHandleSet();
		for (const FString& attributeName : AttributesToPublish)
		{
			auto attributeHandleResult = HLASafeCall<AttributeHandle>([&]()
				{
					return RtiSubsystem->GetAttributeHandle(objectHandle, attributeName);
				});

			if (!attributeHandleResult.result.success)
			{
				UE_LOG(LogHLASendComponent, Error, TEXT("HLA Object Attribute %s for object %s was not initialized for publishing due to %s!"), *attributeName, *ObjectClassName, attributeHandleResult.result.errorMessage);
				continue;
			}

			AttributeHandle newAttributeHandle = attributeHandleResult.value;
			AttributeNameToHandleMap.Add(attributeName, newAttributeHandle);
			attributeHandlesSet.insert(newAttributeHandle);
		}

		auto publishObjectClassResult = HLASafeCall([&]()
			{
				RtiSubsystem->PublishObjectClassAttributes(objectHandle, attributeHandlesSet);
			});

		if (!publishObjectClassResult.success)
		{
			UE_LOG(LogHLASendComponent, Error, TEXT("HLA Send Component initialization failed due to %s!"), publishObjectClassResult.errorMessage);
			return;
		}

		HlaObjectInstanceHandle = new ObjectInstanceHandle(RtiSubsystem->RegisterObjectInstance(objectHandle));
		Initialized = true;

		//Register the sender as a Federate object
		GetWorld()->GetSubsystem<UHLAFederateSubsystem>()->ObjectInstanceActorMap.Add(*HlaObjectInstanceHandle, GetOwner());
	}
}
