// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLARTISubsystem.h"
#include "Async/Async.h"

#include <RTI/RTIambassadorFactory.h>

DEFINE_LOG_CATEGORY(LogRTISubsystem);

using namespace rti1516_2025;

void UHLARTISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	RTIambassadorFactory factory;
	RtiAmbassador = MakeShareable(factory.createRTIambassador().release());

	if (!RtiAmbassador.IsValid() && RtiConnected)
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created!"));
	}
}

void UHLARTISubsystem::Deinitialize()
{
	DisconnectRTI();

	Super::Deinitialize();
}

bool UHLARTISubsystem::IsRTIValidAndConnected()
{
	return RtiAmbassador.IsValid() && RtiConnected;
}

TFuture<bool> UHLARTISubsystem::ConnectRTI(TSharedPtr<FederateAmbassador> FedAmbassador, RtiConfiguration Configuration)
{
	TSharedRef<TPromise<bool>> promise = MakeShared<TPromise<bool>>();
	TFuture<bool> future = promise->GetFuture();
	
	if (RtiAmbassador.IsValid() && !RtiConnected)
	{
		TWeakObjectPtr<UHLARTISubsystem> weakThis = this;

		//Create copies of variables for thread safety
		Async(EAsyncExecution::Thread, [weakThis, localRtiAmb = RtiAmbassador, localFedAmb = FedAmbassador, localConfig = Configuration, promise]()
			{
				try
				{
					ConfigurationResult connectionResult = localRtiAmb->connect(*localFedAmb, HLA_IMMEDIATE, localConfig);

					//Verify we're still valid
					if (!weakThis.IsValid())
					{
						promise->SetValue(false);
						return;
					}

					AsyncTask(ENamedThreads::GameThread, [weakThis]()
						{
							if (weakThis.IsValid())
							{
								FRtiConnectionStateUpdated localOnRtiConnectionUpdated = weakThis->OnRtiConnectionUpdated;
								
								weakThis->RtiConnected = true;

								if (localOnRtiConnectionUpdated.IsBound())
								{
									localOnRtiConnectionUpdated.Broadcast(weakThis->RtiConnected);
								}
							}
						});

					UE_LOG(LogRTISubsystem, Log, TEXT("RTI connected!"));
					if (!connectionResult.configurationUsed)
					{
						UE_LOG(LogRTISubsystem, Warning, TEXT("Configuration was not used in RTI connection!"));
					}
					if (!connectionResult.addressUsed)
					{
						UE_LOG(LogRTISubsystem, Warning, TEXT("Address %s was not used in RTI connection!"), *FString(localConfig.rtiAddress().c_str()));
					}
					if (!connectionResult.message.empty())
					{
						UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection return with the following message: %s"), *FString(connectionResult.message.c_str()));
					}
					switch (connectionResult.additionalSettingsResult)
					{
					case AdditionalSettingsResultCode::SETTINGS_APPLIED:
						UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection additional settings were applied successfully!"));
						break;
					case AdditionalSettingsResultCode::SETTINGS_FAILED_TO_PARSE:
						UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection failed to parse additional settings! Additional settings were: %s"), *FString(localConfig.additionalSettings().c_str()));
						break;
					case AdditionalSettingsResultCode::SETTINGS_IGNORED:
						UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection ignored the additional settings! Additional settings were: %s"), *FString(localConfig.additionalSettings().c_str()));
						break;
					}

					promise->SetValue(true);
				}
				catch ([[maybe_unused]] const Exception& ex)
				{
					//TODO: Fix the crash surrounding the use of Exception members. Seems to be an issue with the heap memory getting created by the DLL and then deleted here which throws errors...
					//A fundamentally unsafe exception ABI design (STL return-by-value across module boundary)
					//Doesn't always crash. The use of ex.what() or ex.name() cause it and it doesn't seem to matter how they're stored/used. Any use of them causes the crash upon the exit of the catch statement
					//UE_LOG(LogRTISubsystem, Error, TEXT("Failed to connect to RTI due to: %s"), *FString(ex.what().c_str()));

					UE_LOG(LogRTISubsystem, Error, TEXT("Failed to connect to RTI!"));
					promise->SetValue(false);
				}
			});
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Connect RTI failed!"));
		promise->SetValue(false);
	}

	return future;
}

void UHLARTISubsystem::DisconnectRTI()
{
	if (IsRTIValidAndConnected())
	{
		ObjectClassHandlesMap.Empty();
		ObjectClassNamesMap.Empty();
		ResignFederationExecution();
		//TODO: Should we try to destroy the federation execution here?
		RtiAmbassador->disconnect();
		RtiAmbassador.Reset();

		RtiConnected = false;
		OnRtiConnectionUpdated.Broadcast(RtiConnected);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Disconnect RTI failed!"));
	}
}

void UHLARTISubsystem::CreateOrJoinFederationExecution(FString FederationName, FString FederateType, FString FederateName, TArray<FString> FomModules, FString LogicalTimeImplementationName)
{
	if (RtiAmbassador.IsValid() && !JoinedExecution)
	{
		std::vector<std::wstring> fomModulesOut;
		for (FString fomModule : FomModules)
		{
			fomModulesOut.push_back(std::wstring(*(FString::Printf(TEXT("file:/%s"), *fomModule))));
		}

		try
		{
			RtiAmbassador->createFederationExecution(std::wstring(*FederationName), fomModulesOut, std::wstring(*LogicalTimeImplementationName));
			JoinFederationExecution(FederateName, FederateType, FederationName, FomModules);
		}
		catch (FederationExecutionAlreadyExists execExists)
		{
			JoinFederationExecution(FederateName, FederateType, FederationName, FomModules);
		}
		//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
		catch ([[maybe_unused]] const Exception& ex)
		{
			//UE_LOG(LogRTISubsystem, Error, TEXT("Create federation execution failed due to %s!"), *FString(ex.what().c_str()));
			UE_LOG(LogRTISubsystem, Error, TEXT("Create federation execution failed!"));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Create or join federation execution failed!"));
	}
}

void UHLARTISubsystem::CreateFederationExecutionWithMIM(FString FederationName, TArray<FString> FomModules, FString MimModule, FString LogicalTimeImplementationName)
{
}

void UHLARTISubsystem::DestroyFederationExecution(FString FederationName)
{
	if (IsRTIValidAndConnected())
	{
		try
		{
			RtiAmbassador->destroyFederationExecution(std::wstring(*FederationName));
		}
		//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
		catch ([[maybe_unused]] const Exception& ex)
		{
			//UE_LOG(LogRTISubsystem, Error, TEXT("Destroy federation execution failed due to %s!"), *FString(ex.what().c_str()));
			UE_LOG(LogRTISubsystem, Error, TEXT("Destroy federation execution failed!"));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Destroy federation execution failed!"));
	}
}

void UHLARTISubsystem::ListFederationExecutions()
{
}

void UHLARTISubsystem::ListFederationExecutionMembers(FString FederationName)
{
}

void UHLARTISubsystem::JoinFederationExecution(FString FederateName, FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules)
{
	if (RtiAmbassador.IsValid() && !JoinedExecution)
	{
		std::vector<std::wstring> additionalFomModulesOut;
		for (FString fomModule : AdditionalFomModules)
		{
			additionalFomModulesOut.push_back(std::wstring(*(FString::Printf(TEXT("file:/%s"), *fomModule))));
		}

		try
		{
			RtiAmbassador->joinFederationExecution(std::wstring(*FederateName), std::wstring(*FederateType), std::wstring(*FederationName), additionalFomModulesOut);

			JoinedExecution = true;
			OnFederationExecutionUpdated.Broadcast(JoinedExecution);
		}
		//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
		catch ([[maybe_unused]] const Exception& ex)
		{
			//UE_LOG(LogRTISubsystem, Error, TEXT("Join federation execution failed due to %s!"), *FString(ex.what().c_str()));
			UE_LOG(LogRTISubsystem, Error, TEXT("Join federation execution failed!"));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Join federation execution failed!"));
	}
}

void UHLARTISubsystem::ResignFederationExecution()
{
	if (IsRTIValidAndConnected())
	{
		try
		{
			RtiAmbassador->resignFederationExecution(CANCEL_THEN_DELETE_THEN_DIVEST);
			JoinedExecution = false;
			OnFederationExecutionUpdated.Broadcast(JoinedExecution);
		}
		//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
		catch ([[maybe_unused]] const Exception& ex)
		{
			//UE_LOG(LogRTISubsystem, Error, TEXT("Resign federation execution failed due to %s!"), *FString(ex.what().c_str()));
			UE_LOG(LogRTISubsystem, Error, TEXT("Resign federation execution failed!"));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Resign federation execution failed!"));
	}
}

void UHLARTISubsystem::ResignFederationExecution(ResignAction resignAction)
{
	if (IsRTIValidAndConnected())
	{
		RtiAmbassador->resignFederationExecution((ResignAction)resignAction);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Resign federation execution failed!"));
	}
}

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const VariableLengthData& UserSuppliedTag)
{
	if (IsRTIValidAndConnected())
	{
		RtiAmbassador->registerFederationSynchronizationPoint(std::wstring(*SynchronizationPointLabel), UserSuppliedTag);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Register federation synchronization point failed!"));
	}
}

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const VariableLengthData& userSuppliedTag, const FederateHandleSet& SynchronizationSet)
{
}

void UHLARTISubsystem::SynchronizationPointAchieved(FString SynchronizationPointLabel, bool Successfully)
{
	if (IsRTIValidAndConnected())
	{
		RtiAmbassador->synchronizationPointAchieved(std::wstring(*SynchronizationPointLabel), Successfully);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Synchronization point achieved failed!"));
	}
}

void UHLARTISubsystem::RequestFederationSave(FString Label)
{
}

void UHLARTISubsystem::RequestFederationSave(FString Label, const LogicalTime& Time)
{
}

void UHLARTISubsystem::FederateSaveBegun()
{
}

void UHLARTISubsystem::FederateSaveComplete()
{
}

void UHLARTISubsystem::FederateSaveNotComplete()
{
}

void UHLARTISubsystem::AbortFederationSave()
{
}

void UHLARTISubsystem::QueryFederationSaveStatus()
{
}

void UHLARTISubsystem::RequestFederationRestore(FString Label)
{
}

void UHLARTISubsystem::FederateRestoreComplete()
{
}

void UHLARTISubsystem::FederateRestoreNotComplete()
{
}

void UHLARTISubsystem::AbortFederationRestore()
{
}

void UHLARTISubsystem::QueryFederationRestoreStatus()
{
}

void UHLARTISubsystem::PublishObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes)
{
	if (IsRTIValidAndConnected())
	{
		RtiAmbassador->publishObjectClassAttributes(ObjectClass, Attributes);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Publish object class attributes failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnpublishObjectClass(const ObjectClassHandle& ObjectClass)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unpublishObjectClass(ObjectClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unpublish object class failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnpublishObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unpublishObjectClassAttributes(ObjectClass, Attributes);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unpublish object class attributes failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::PublishInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->publishInteractionClass(InteractionClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Publish interaction class failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnpublishInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unpublishInteractionClass(InteractionClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unpublish interaction class failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::PublishObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->publishObjectClassDirectedInteractions(ObjectClass, InteractionClasses);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Publish object class directed interactions failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnpublishObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unpublishObjectClassDirectedInteractions(ObjectClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unpublish object class directed interactions failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnpublishObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unpublishObjectClassDirectedInteractions(ObjectClass, InteractionClasses);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unpublish object class directed interactions failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::SubscribeObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, bool Active, FString UpdateRateDesignator)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->subscribeObjectClassAttributes(ObjectClass, Attributes, Active, std::wstring(*UpdateRateDesignator));
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Subscribe object class attributes failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClass(const ObjectClassHandle& ObjectClass)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unsubscribeObjectClass(ObjectClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unsubscribe object class failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unsubscribeObjectClassAttributes(ObjectClass, Attributes);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unsubscribe object class attributes failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::SubscribeInteractionClass(const InteractionClassHandle& InteractionClass, bool Active)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->subscribeInteractionClass(InteractionClass, Active);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Subscribe interaction class failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnsubscribeInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unsubscribeInteractionClass(InteractionClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unsubscribe interaction class failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::SubscribeObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses, bool Universally)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->subscribeObjectClassDirectedInteractions(ObjectClass, InteractionClasses, Universally);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Subscribe directed interactions failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unsubscribeObjectClassDirectedInteractions(ObjectClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unsubscribe directed interactions failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->unsubscribeObjectClassDirectedInteractions(ObjectClass, InteractionClasses);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Unsubscribe directed interactions failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::ReserveObjectInstanceName(FString ObjectInstanceName)
{
}

void UHLARTISubsystem::ReleaseObjectInstanceName(FString ObjectInstanceName)
{
}

void UHLARTISubsystem::ReserveMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{
}

void UHLARTISubsystem::ReleaseMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(FString ObjectClassName)
{
	if (IsRTIValidAndConnected())
	{
		ObjectClassHandle handle = FindOrAddObjectClassHandle(ObjectClassName);

		return RtiAmbassador->registerObjectInstance(handle);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(const ObjectClassHandle& ObjectClassHandle)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->registerObjectInstance(ObjectClassHandle);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(const ObjectClassHandle& ObjectClass, FString ObjectInstanceName)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->registerObjectInstance(ObjectClass, std::wstring(*ObjectInstanceName));
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::UpdateAttributeValues(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleValueMap& AttributeValues, const VariableLengthData& UserSuppliedTag)
{
	if (IsRTIValidAndConnected())
	{
		RtiAmbassador->updateAttributeValues(ObjectInstance, AttributeValues, UserSuppliedTag);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

MessageRetractionHandle UHLARTISubsystem::UpdateAttributeValues(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleValueMap& AttributeValues, const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->updateAttributeValues(ObjectInstance, AttributeValues, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Update attribute values failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::SendInteraction(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const VariableLengthData& UserSuppliedTag)
{
}

MessageRetractionHandle UHLARTISubsystem::SendInteraction(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->sendInteraction(InteractionClass, ParameterValues, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Send interaction failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::SendDirectedInteraction(const InteractionClassHandle& InteractionClass, const ObjectInstanceHandle& ObjectInstance, const ParameterHandleValueMap& ParameterValues, const VariableLengthData& UserSuppliedTag)
{
}

MessageRetractionHandle UHLARTISubsystem::SendDirectedInteraction(const InteractionClassHandle& InteractionClass, const ObjectInstanceHandle& ObjectInstance, const ParameterHandleValueMap& ParameterValues,
	const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->sendDirectedInteraction(InteractionClass, ObjectInstance, ParameterValues, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Send directed interaction failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::DeleteObjectInstance(const ObjectInstanceHandle& ObjectInstance, const VariableLengthData& UserSuppliedTag)
{
	if (IsRTIValidAndConnected())
	{
		RtiAmbassador->deleteObjectInstance(ObjectInstance, UserSuppliedTag);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Delete object instance failed!"));
	}
}

MessageRetractionHandle UHLARTISubsystem::DeleteObjectInstance(const ObjectInstanceHandle& ObjectInstance, const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->deleteObjectInstance(ObjectInstance, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Delete object instance failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::LocalDeleteObjectInstance(const ObjectInstanceHandle& ObjectInstance)
{
}

void UHLARTISubsystem::RequestAttributeValueUpdate(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::RequestAttributeValueUpdate(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::RequestAttributeTransportationTypeChange(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const TransportationTypeHandle& TransportationType)
{
}

void UHLARTISubsystem::ChangeDefaultAttributeTransportationType(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, const TransportationTypeHandle& TransportationType)
{
}

void UHLARTISubsystem::QueryAttributeTransportationType(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{
}

void UHLARTISubsystem::RequestInteractionTransportationTypeChange(const InteractionClassHandle& InteractionClass, const TransportationTypeHandle& TransportationType)
{
}

void UHLARTISubsystem::QueryInteractionTransportationType(const FederateHandle& Federate, const InteractionClassHandle& InteractionClass)
{
}

void UHLARTISubsystem::UnconditionalAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::NegotiatedAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::ConfirmDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& confirmedAttributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipAcquisition(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& desiredAttributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipAcquisitionIfAvailable(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& desiredAttributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipReleaseDenied(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipDivestitureIfWanted(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag, const AttributeHandleSet& divestedAttributes)
{
}

void UHLARTISubsystem::CancelNegotiatedAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
}

void UHLARTISubsystem::CancelAttributeOwnershipAcquisition(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
}

void UHLARTISubsystem::QueryAttributeOwnership(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
}

bool UHLARTISubsystem::IsAttributeOwnedByFederate(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{
	return false;
}

void UHLARTISubsystem::EnableTimeRegulation(const LogicalTimeInterval& Lookahead)
{
}

void UHLARTISubsystem::DisableTimeRegulation()
{
}

void UHLARTISubsystem::EnableTimeConstrained()
{
}

void UHLARTISubsystem::DisableTimeConstrained()
{
}

void UHLARTISubsystem::TimeAdvanceRequest(const LogicalTime& Time)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->timeAdvanceRequest(Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Time advance request failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

void UHLARTISubsystem::TimeAdvanceRequestAvailable(const LogicalTime& Time)
{
}

void UHLARTISubsystem::NextMessageRequest(const LogicalTime& Time)
{
}

void UHLARTISubsystem::NextMessageRequestAvailable(const LogicalTime& Time)
{
}

void UHLARTISubsystem::FlushQueueRequest(const LogicalTime& Time)
{
}

void UHLARTISubsystem::EnableAsynchronousDelivery()
{
}

void UHLARTISubsystem::DisableAsynchronousDelivery()
{
}

bool UHLARTISubsystem::QueryGALT(LogicalTime& Time)
{
	return false;
}

void UHLARTISubsystem::QueryLogicalTime(LogicalTime& Time)
{
}

bool UHLARTISubsystem::QueryLITS(LogicalTime& Time)
{
	return false;
}

void UHLARTISubsystem::ModifyLookahead(const LogicalTimeInterval& Lookahead)
{
}

void UHLARTISubsystem::QueryLookahead(LogicalTimeInterval& interval)
{
}

void UHLARTISubsystem::Retract(const MessageRetractionHandle& retraction)
{
}

void UHLARTISubsystem::ChangeAttributeOrderType(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, OrderType OrderType)
{
}

void UHLARTISubsystem::ChangeDefaultAttributeOrderType(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, OrderType OrderType)
{
}

void UHLARTISubsystem::ChangeInteractionOrderType(const InteractionClassHandle& InteractionClass, OrderType OrderType)
{
}

RegionHandle UHLARTISubsystem::CreateRegion(const DimensionHandleSet& Dimensions)
{
	return RegionHandle();
}

void UHLARTISubsystem::CommitRegionModifications(const RegionHandleSet& Regions)
{
}

void UHLARTISubsystem::DeleteRegion(const RegionHandle& Region)
{
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
	return ObjectInstanceHandle();
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, FString ObjectInstanceName)
{
	return ObjectInstanceHandle();
}

void UHLARTISubsystem::AssociateRegionsForUpdates(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
}

void UHLARTISubsystem::UnassociateRegionsForUpdates(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
}

void UHLARTISubsystem::SubscribeObjectClassAttributesWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, bool Active, FString UpdateRateDesignator)
{
}

void UHLARTISubsystem::UnsubscribeObjectClassAttributesWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
}

void UHLARTISubsystem::SubscribeInteractionClassWithRegions(const InteractionClassHandle& InteractionClass, const RegionHandleSet& Regions, bool Active)
{
}

void UHLARTISubsystem::UnsubscribeInteractionClassWithRegions(const InteractionClassHandle& InteractionClass, const RegionHandleSet& Regions)
{
}

void UHLARTISubsystem::SendInteractionWithRegions(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const RegionHandleSet& Regions, const VariableLengthData& UserSuppliedTag)
{
}

MessageRetractionHandle UHLARTISubsystem::SendInteractionWithRegions(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const RegionHandleSet& Regions,
	const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	return MessageRetractionHandle();
}

void UHLARTISubsystem::RequestAttributeValueUpdateWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, const VariableLengthData& UserSuppliedTag)
{
}

FederateHandle UHLARTISubsystem::GetFederateHandle(FString FederateName)
{
	return FederateHandle();
}

FString UHLARTISubsystem::GetFederateName(const FederateHandle& Federate)
{
	return FString();
}

ObjectClassHandle UHLARTISubsystem::GetObjectClassHandle(FString ObjectClassName)
{
	if (IsRTIValidAndConnected())
	{
		return FindOrAddObjectClassHandle(ObjectClassName);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Get known object class handle failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

FString UHLARTISubsystem::GetObjectClassName(const ObjectClassHandle& ObjectClass)
{
	if (IsRTIValidAndConnected())
	{
		return FindOrAddObjectClassName(ObjectClass);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Get known object class name failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

ObjectClassHandle UHLARTISubsystem::GetKnownObjectClassHandle(const ObjectInstanceHandle& ObjectInstance)
{
	return ObjectClassHandle();
}

ObjectInstanceHandle UHLARTISubsystem::GetObjectInstanceHandle(FString ObjectInstanceName)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->getObjectInstanceHandle(std::wstring(*ObjectInstanceName));
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Get object instance handle failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

FString UHLARTISubsystem::GetObjectInstanceName(const ObjectInstanceHandle& ObjectInstance)
{
	return FString();
}

AttributeHandle UHLARTISubsystem::GetAttributeHandle(const ObjectClassHandle& ObjectClass, FString AttributeName)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->getAttributeHandle(ObjectClass, std::wstring(*AttributeName));
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Get attribute handle failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

FString UHLARTISubsystem::GetAttributeName(const ObjectClassHandle& ObjectClass, const AttributeHandle& Attribute)
{
	return FString();
}

double UHLARTISubsystem::GetUpdateRateValue(FString UpdateRateDesignator)
{
	return 0.0;
}

double UHLARTISubsystem::GetUpdateRateValueForAttribute(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{
	return 0.0;
}

InteractionClassHandle UHLARTISubsystem::GetInteractionClassHandle(FString InteractionClassName)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->getInteractionClassHandle(std::wstring(*InteractionClassName));
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Get interaction class handle failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

FString UHLARTISubsystem::GetInteractionClassName(const InteractionClassHandle& InteractionClass)
{
	return FString();
}

ParameterHandle UHLARTISubsystem::GetParameterHandle(const InteractionClassHandle& InteractionClass, FString ParameterName)
{
	if (IsRTIValidAndConnected())
	{
		return RtiAmbassador->getParameterHandle(InteractionClass, std::wstring(*ParameterName));
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Get parameter handle failed!"));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

FString UHLARTISubsystem::GetParameterName(const InteractionClassHandle& InteractionClass, const ParameterHandle& Parameter)
{
	return FString();
}

OrderType UHLARTISubsystem::GetOrderType(FString OrderTypeName)
{
	return OrderType();
}

FString UHLARTISubsystem::GetOrderName(OrderType OrderType)
{
	return FString();
}

TransportationTypeHandle UHLARTISubsystem::GetTransportationTypeHandle(FString TransportationTypeName)
{
	return TransportationTypeHandle();
}

FString UHLARTISubsystem::GetTransportationTypeName(const TransportationTypeHandle& TransportationType)
{
	return FString();
}

DimensionHandleSet UHLARTISubsystem::GetAvailableDimensionsForObjectClass(const ObjectClassHandle& ObjectClass)
{
	return DimensionHandleSet();
}

DimensionHandleSet UHLARTISubsystem::GetAvailableDimensionsForInteractionClass(const InteractionClassHandle& InteractionClass)
{
	return DimensionHandleSet();
}

DimensionHandle UHLARTISubsystem::GetDimensionHandle(FString DimensionName)
{
	return DimensionHandle();
}

FString UHLARTISubsystem::GetDimensionName(const DimensionHandle& Dimension)
{
	return FString();
}

unsigned long UHLARTISubsystem::GetDimensionUpperBound(const DimensionHandle& Dimension)
{
	return 0;
}

DimensionHandleSet UHLARTISubsystem::GetDimensionHandleSet(const RegionHandle& Region)
{
	return DimensionHandleSet();
}

RangeBounds UHLARTISubsystem::GetRangeBounds(const RegionHandle& Region, const DimensionHandle& Dimension)
{
	return RangeBounds();
}

void UHLARTISubsystem::SetRangeBounds(const RegionHandle& Region, const DimensionHandle& Dimension, const RangeBounds& RangeBounds)
{
}

unsigned long UHLARTISubsystem::NormalizeServiceGroup(ServiceGroup ServiceGroup)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeFederateHandle(const FederateHandle& Federate)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeObjectClassHandle(const ObjectClassHandle& ObjectClass)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeInteractionClassHandle(const InteractionClassHandle& InteractionClass)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeObjectInstanceHandle(const ObjectInstanceHandle& ObjectInstance)
{
	return 0;
}

bool UHLARTISubsystem::GetObjectClassRelevanceAdvisorySwitch()
{
	return false;
}

void UHLARTISubsystem::SetObjectClassRelevanceAdvisorySwitch(bool SwitchValue)
{
}

bool UHLARTISubsystem::GetAttributeRelevanceAdvisorySwitch()
{
	return false;
}

void UHLARTISubsystem::SetAttributeRelevanceAdvisorySwitch(bool SwitchValue)
{
}

bool UHLARTISubsystem::GetAttributeScopeAdvisorySwitch()
{
	return false;
}

void UHLARTISubsystem::SetAttributeScopeAdvisorySwitch(bool SwitchValue)
{
}

bool UHLARTISubsystem::GetInteractionRelevanceAdvisorySwitch()
{
	return false;
}

void UHLARTISubsystem::SetInteractionRelevanceAdvisorySwitch(bool SwitchValue)
{
}

bool UHLARTISubsystem::GetConveyRegionDesignatorSetsSwitch()
{
	return false;
}

void UHLARTISubsystem::SetConveyRegionDesignatorSetsSwitch(bool SwitchValue)
{
}

ResignAction UHLARTISubsystem::GetAutomaticResignDirective()
{
	return ResignAction();
}

void UHLARTISubsystem::SetAutomaticResignDirective(ResignAction ResignAction)
{
}

bool UHLARTISubsystem::GetServiceReportingSwitch()
{
	return false;
}

void UHLARTISubsystem::SetServiceReportingSwitch(bool SwitchValue)
{
}

bool UHLARTISubsystem::GetExceptionReportingSwitch()
{
	return false;
}

void UHLARTISubsystem::SetExceptionReportingSwitch(bool SwitchValue)
{
}

bool UHLARTISubsystem::GetSendServiceReportsToFileSwitch()
{
	return false;
}

void UHLARTISubsystem::SetSendServiceReportsToFileSwitch(bool SwitchValue)
{
}

bool UHLARTISubsystem::GetAutoProvideSwitch()
{
	return false;
}

bool UHLARTISubsystem::GetDelaySubscriptionEvaluationSwitch()
{
	return false;
}

bool UHLARTISubsystem::GetAdvisoriesUseKnownClassSwitch()
{
	return false;
}

bool UHLARTISubsystem::GetAllowRelaxedDDMSwitch()
{
	return false;
}

bool UHLARTISubsystem::GetNonRegulatedGrantSwitch()
{
	return false;
}

bool UHLARTISubsystem::EvokeCallback(double ApproximateMinimumTimeInSeconds)
{
	return false;
}

bool UHLARTISubsystem::EvokeMultipleCallbacks(double ApproximateMinimumTimeInSeconds, double ApproximateMaximumTimeInSeconds)
{
	return false;
}

void UHLARTISubsystem::EnableCallbacks()
{
}

void UHLARTISubsystem::DisableCallbacks()
{
}

std::unique_ptr<LogicalTimeFactory> UHLARTISubsystem::GetTimeFactory()
{
	return std::unique_ptr<LogicalTimeFactory>();
}

FederateHandle UHLARTISubsystem::DecodeFederateHandle(const VariableLengthData& EncodedValue)
{
	return FederateHandle();
}

ObjectClassHandle UHLARTISubsystem::DecodeObjectClassHandle(const VariableLengthData& EncodedValue)
{
	return ObjectClassHandle();
}

InteractionClassHandle UHLARTISubsystem::DecodeInteractionClassHandle(const VariableLengthData& EncodedValue)
{
	return InteractionClassHandle();
}

ObjectInstanceHandle UHLARTISubsystem::DecodeObjectInstanceHandle(const VariableLengthData& EncodedValue)
{
	return ObjectInstanceHandle();
}

AttributeHandle UHLARTISubsystem::DecodeAttributeHandle(const VariableLengthData& EncodedValue)
{
	return AttributeHandle();
}

ParameterHandle UHLARTISubsystem::DecodeParameterHandle(const VariableLengthData& EncodedValue)
{
	return ParameterHandle();
}

DimensionHandle UHLARTISubsystem::DecodeDimensionHandle(const VariableLengthData& EncodedValue)
{
	return DimensionHandle();
}

MessageRetractionHandle UHLARTISubsystem::DecodeMessageRetractionHandle(const VariableLengthData& EncodedValue)
{
	return MessageRetractionHandle();
}

RegionHandle UHLARTISubsystem::DecodeRegionHandle(const VariableLengthData& EncodedValue)
{
	return RegionHandle();
}

ObjectClassHandle UHLARTISubsystem::FindOrAddObjectClassHandle(FString ObjectClassName)
{
	if (IsRTIValidAndConnected())
	{
		ObjectClassHandle* classHandle = ObjectClassHandlesMap.Find(ObjectClassName);

		if (classHandle == nullptr)
		{
			try
			{
				ObjectClassHandle newClassHandle = RtiAmbassador->getObjectClassHandle(std::wstring(*ObjectClassName));
				ObjectClassHandlesMap.Add(ObjectClassName, newClassHandle);

				if (!ObjectClassNamesMap.Contains(newClassHandle))
				{
					ObjectClassNamesMap.Add(newClassHandle, ObjectClassName);
				}

				return newClassHandle;
			}
			//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
			catch ([[maybe_unused]] const Exception& ex)
			{
				//UE_LOG(LogRTISubsystem, Warning, TEXT("Failed to add new object class and name to lookup map due to %s."), *FString(ex.what().c_str()));
				UE_LOG(LogRTISubsystem, Warning, TEXT("Failed to add new object class and name to lookup map."));
				return ObjectClassHandle();
			}
		}

		return *classHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Failed to add new object class and name to lookup map."));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

FString UHLARTISubsystem::FindOrAddObjectClassName(ObjectClassHandle ObjectClassHandle)
{
	if (IsRTIValidAndConnected())
	{
		FString* className = ObjectClassNamesMap.Find(ObjectClassHandle);

		if (className == nullptr)
		{
			try
			{
				FString newClassName = FString(RtiAmbassador->getObjectClassName(ObjectClassHandle).c_str());
				ObjectClassNamesMap.Add(ObjectClassHandle, newClassName);

				if (!ObjectClassHandlesMap.Contains(newClassName))
				{
					ObjectClassHandlesMap.Add(newClassName, ObjectClassHandle);
				}

				return newClassName;
			}
			//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
			catch ([[maybe_unused]] const Exception& ex)
			{
				//UE_LOG(LogRTISubsystem, Warning, TEXT("Failed to add new object name and class to lookup map due to %s."), *FString(ex.what().c_str()));
				UE_LOG(LogRTISubsystem, Warning, TEXT("Failed to add new object name and class to lookup map."));
				return FString();
			}
		}

		return *className;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Failed to add new object name and class to lookup map."));
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}
