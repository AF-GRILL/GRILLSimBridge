// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLARTISubsystem.h"
#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAFederateSubsystem.h"
#include "HLA/HLABridge.h"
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
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created!"));
	}

	FedAmbassador = MakeShared<HLAFederateAmbassador>();
}

void UHLARTISubsystem::NotifyFederateSubsystemReady(UHLAFederateSubsystem* FedSubsystem)
{
	if (FedAmbassador)
	{
		FedAmbassador->UpdateFederateSubsystem(FedSubsystem);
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

bool UHLARTISubsystem::IsFederationExecutionValid()
{
	return IsRTIValidAndConnected() && JoinedExecution;
}

TFuture<bool> UHLARTISubsystem::ConnectRTI(RtiConfiguration Configuration)
{
	TSharedRef<TPromise<bool>> promise = MakeShared<TPromise<bool>>();
	TFuture<bool> future = promise->GetFuture();

	if (RtiAmbassador.IsValid() && !RtiConnected && FedAmbassador)
	{
		TWeakObjectPtr<UHLARTISubsystem> weakThis = this;

		//Create copies of variables for thread safety
		Async(EAsyncExecution::Thread, [weakThis, localRtiAmb = RtiAmbassador, localFedAmb = FedAmbassador, localConfig = Configuration, promise]()
			{
				auto connectionResult = HLASafeCall<ConfigurationResult>([&]()
					{
						return localRtiAmb->connect(*localFedAmb, HLA_IMMEDIATE, localConfig);
					});

				if (!connectionResult.result.success)
				{
					UE_LOG(LogRTISubsystem, Error, TEXT("Failed to connect to RTI due to: %s"), connectionResult.result.errorMessage);
					promise->SetValue(false);
					return;
				}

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
				if (!connectionResult.value.configurationUsed)
				{
					UE_LOG(LogRTISubsystem, Warning, TEXT("Configuration was not used in RTI connection!"));
				}
				if (!connectionResult.value.addressUsed)
				{
					UE_LOG(LogRTISubsystem, Warning, TEXT("Address %s was not used in RTI connection!"), *FString(localConfig.rtiAddress().c_str()));
				}
				if (!connectionResult.value.message.empty())
				{
					UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection return with the following message: %s"), *FString(connectionResult.value.message.c_str()));
				}
				switch (connectionResult.value.additionalSettingsResult)
				{
				case AdditionalSettingsResultCode::SETTINGS_APPLIED:
					UE_LOG(LogRTISubsystem, Log, TEXT("RTI connection additional settings were applied successfully!"));
					break;
				case AdditionalSettingsResultCode::SETTINGS_FAILED_TO_PARSE:
					UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection failed to parse additional settings! Additional settings were: %s"), *FString(localConfig.additionalSettings().c_str()));
					break;
				case AdditionalSettingsResultCode::SETTINGS_IGNORED:
					UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection ignored the additional settings! Additional settings were: %s"), *FString(localConfig.additionalSettings().c_str()));
					break;
				}

				promise->SetValue(true);
			});
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Connect RTI failed!"));
		promise->SetValue(false);
	}

	return future;
}

void UHLARTISubsystem::ConnectRtiAndJoinFederationExecution(FRtiConfiguration RtiConfig, FFederationExecution FedEx)
{
	TWeakObjectPtr<UHLARTISubsystem> weakThis = this;
	ConnectRTI(RtiConfig.GetConfiguration())
		.Next([weakThis, localFedEx = FedEx](const bool ConnectionSuccesful)
			{
				AsyncTask(ENamedThreads::GameThread, [weakThis, localFedEx, ConnectionSuccesful]()
					{
						if (ConnectionSuccesful)
						{
							weakThis->CreateAndJoinFederationExecution(localFedEx);
						}
					});
			});
}

void UHLARTISubsystem::DisconnectRTI()
{
	if (IsRTIValidAndConnected())
	{
		ObjectClassHandlesMap.Empty();
		ObjectClassNamesMap.Empty();
		ResignFederationExecution();

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->disconnect();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Failed to disconnect from RTI due to %s!"), result.errorMessage);
			return;
		}

		RtiAmbassador.Reset();

		RtiConnected = false;
		OnRtiConnectionUpdated.Broadcast(RtiConnected);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Disconnect RTI failed!"));
	}
}

FString UHLARTISubsystem::CreateAndJoinFederationExecution(FFederationExecution FedEx, FString LogicalTimeImplementationName)
{
	if (RtiAmbassador.IsValid() && !JoinedExecution)
	{
		std::vector<std::wstring> fomModulesOut;
		for (FString fomModule : FedEx.AdditionalFomModules)
		{
			fomModulesOut.push_back(std::wstring(*(FString::Printf(TEXT("file:/%s"), *fomModule))));
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->createFederationExecution(std::wstring(*FedEx.FederationName), fomModulesOut, std::wstring(*LogicalTimeImplementationName));
			});

		if (result.success)
		{
			return JoinFederationExecution(FedEx);
		}
		else
		{
			switch (result.exceptionType)
			{
			case HLAExceptionType::FederationExecutionAlreadyExists:
			{
				return JoinFederationExecution(FedEx);
			}
			default:
				UE_LOG(LogRTISubsystem, Error, TEXT("Create federation execution failed due to %s!"), result.errorMessage);
				return FString();
			}
		}
	}
	else
	{
		FString errorMessage = (!JoinedExecution) ? TEXT("A federation execution is already joined.") : TEXT("HLA RtiAmbassador did not get properly created.");
		UE_LOG(LogRTISubsystem, Error, TEXT("%s Create or join federation execution failed!"), *errorMessage);
		return FString();
	}
}

void UHLARTISubsystem::CreateFederationExecutionWithMIM(FString FederationName, TArray<FString> FomModules, FString MimModule, FString LogicalTimeImplementationName)
{}

void UHLARTISubsystem::DestroyFederationExecution(FString FederationName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->destroyFederationExecution(std::wstring(*FederationName));
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Destroy federation execution failed due to %s!"), result.errorMessage);
			return;
		}
		else
		{
			JoinedExecution = true;
			OnFederationExecutionUpdated.Broadcast(JoinedExecution);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Destroy federation execution failed!"));
	}
}

void UHLARTISubsystem::ListFederationExecutions()
{}

void UHLARTISubsystem::ListFederationExecutionMembers(FString FederationName)
{}

FString UHLARTISubsystem::JoinFederationExecution(FFederationExecution FedEx)
{
	if (RtiAmbassador.IsValid() && !JoinedExecution)
	{
		FString federateNameUsed = FedEx.FederateName;

		std::vector<std::wstring> additionalFomModulesOut;
		for (FString fomModule : FedEx.AdditionalFomModules)
		{
			additionalFomModulesOut.push_back(std::wstring(*(FString::Printf(TEXT("file:/%s"), *fomModule))));
		}

		auto TryJoin = [&](const FString& Name)
			{
				return HLASafeCall([&]()
					{
						return RtiAmbassador->joinFederationExecution(std::wstring(*Name), std::wstring(*FedEx.FederateType), std::wstring(*FedEx.FederationName), additionalFomModulesOut);
					});
			};

		auto result = TryJoin(FedEx.FederateName);

		if (!result.success && result.exceptionType == HLAExceptionType::FederateNameAlreadyInUse)
		{
			//If the first join failed due to a name conflict, try one more time with a unique ID appended
			federateNameUsed = FString::Printf(TEXT("%s_%s"), *FedEx.FederateName, *FGuid::NewGuid().ToString());
			result = TryJoin(federateNameUsed);
		}

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Join federation execution failed due to %s!"), result.errorMessage);
			return FString();
		}

		JoinedExecution = true;
		OnFederationExecutionUpdated.Broadcast(JoinedExecution);
		return federateNameUsed;
	}
	else
	{
		FString errorMessage = (!JoinedExecution) ? TEXT("A federation execution is already joined.") : TEXT("HLA RtiAmbassador did not get properly created.");
		UE_LOG(LogRTISubsystem, Error, TEXT("%s Join federation execution failed!"), *errorMessage);
		return FString();
	}
}

void UHLARTISubsystem::ResignFederationExecution()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->resignFederationExecution(CANCEL_THEN_DELETE_THEN_DIVEST);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Resign federation execution failed due to %s!"), result.errorMessage);
			return;
		}

		JoinedExecution = false;
		OnFederationExecutionUpdated.Broadcast(JoinedExecution);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Resign federation execution failed!"));
	}
}

void UHLARTISubsystem::ResignFederationExecution(ResignAction resignAction)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->resignFederationExecution((ResignAction)resignAction);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Resign federation execution failed due to %s!"), result.errorMessage);
			return;
		}

		JoinedExecution = false;
		OnFederationExecutionUpdated.Broadcast(JoinedExecution);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Resign federation execution failed!"));
	}
}

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->registerFederationSynchronizationPoint(std::wstring(*SynchronizationPointLabel), UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register federation synchronization point failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register federation synchronization point failed!"));
	}
}

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const VariableLengthData& userSuppliedTag, const FederateHandleSet& SynchronizationSet)
{}

void UHLARTISubsystem::SynchronizationPointAchieved(FString SynchronizationPointLabel, bool Successfully)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->synchronizationPointAchieved(std::wstring(*SynchronizationPointLabel), Successfully);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Synchronization point achieved failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Synchronization point achieved failed!"));
	}
}

void UHLARTISubsystem::RequestFederationSave(FString Label)
{}

void UHLARTISubsystem::RequestFederationSave(FString Label, const LogicalTime& Time)
{}

void UHLARTISubsystem::FederateSaveBegun()
{}

void UHLARTISubsystem::FederateSaveComplete()
{}

void UHLARTISubsystem::FederateSaveNotComplete()
{}

void UHLARTISubsystem::AbortFederationSave()
{}

void UHLARTISubsystem::QueryFederationSaveStatus()
{}

void UHLARTISubsystem::RequestFederationRestore(FString Label)
{}

void UHLARTISubsystem::FederateRestoreComplete()
{}

void UHLARTISubsystem::FederateRestoreNotComplete()
{}

void UHLARTISubsystem::AbortFederationRestore()
{}

void UHLARTISubsystem::QueryFederationRestoreStatus()
{}

void UHLARTISubsystem::PublishObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->publishObjectClassAttributes(ObjectClass, Attributes);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Publish object class attributes failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Publish object class attributes failed!"));
	}
}

void UHLARTISubsystem::UnpublishObjectClass(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unpublishObjectClass(ObjectClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unpublish object class failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unpublish object class failed!"));
	}
}

void UHLARTISubsystem::UnpublishObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unpublishObjectClassAttributes(ObjectClass, Attributes);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unpublish object class attributes failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unpublish object class attributes failed!"));
	}
}

void UHLARTISubsystem::PublishInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->publishInteractionClass(InteractionClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Publish interaction class failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Publish interaction class failed!"));
	}
}

void UHLARTISubsystem::UnpublishInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unpublishInteractionClass(InteractionClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unpublish interaction class failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unpublish interaction class failed!"));
	}
}

void UHLARTISubsystem::PublishObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->publishObjectClassDirectedInteractions(ObjectClass, InteractionClasses);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Publish object class directed interactions failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Publish object class directed interactions failed!"));
	}
}

void UHLARTISubsystem::UnpublishObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unpublishObjectClassDirectedInteractions(ObjectClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unpublish object class directed interactions failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unpublish object class directed interactions failed!"));
	}
}

void UHLARTISubsystem::UnpublishObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unpublishObjectClassDirectedInteractions(ObjectClass, InteractionClasses);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unpublish object class directed interactions failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unpublish object class directed interactions failed!"));
	}
}

void UHLARTISubsystem::SubscribeObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, bool Active, FString UpdateRateDesignator)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->subscribeObjectClassAttributes(ObjectClass, Attributes, Active, std::wstring(*UpdateRateDesignator));
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Subscribe object class attributes failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Subscribe object class attributes failed!"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClass(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unsubscribeObjectClass(ObjectClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe object class failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe object class failed!"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unsubscribeObjectClassAttributes(ObjectClass, Attributes);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe object class attributes failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe object class attributes failed!"));
	}
}

void UHLARTISubsystem::SubscribeInteractionClass(const InteractionClassHandle& InteractionClass, bool Active)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->subscribeInteractionClass(InteractionClass, Active);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Subscribe interaction class failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Subscribe interaction class failed!"));
	}
}

void UHLARTISubsystem::UnsubscribeInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unsubscribeInteractionClass(InteractionClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe interaction class failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe interaction class failed!"));
	}
}

void UHLARTISubsystem::SubscribeObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses, bool Universally)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->subscribeObjectClassDirectedInteractions(ObjectClass, InteractionClasses, Universally);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Subscribe directed interactions failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Subscribe directed interactions failed!"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unsubscribeObjectClassDirectedInteractions(ObjectClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe directed interactions failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe directed interactions failed!"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClassDirectedInteractions(const ObjectClassHandle& ObjectClass, const InteractionClassHandleSet& InteractionClasses)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unsubscribeObjectClassDirectedInteractions(ObjectClass, InteractionClasses);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe directed interactions failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe directed interactions failed!"));
	}
}

void UHLARTISubsystem::ReserveObjectInstanceName(FString ObjectInstanceName)
{}

void UHLARTISubsystem::ReleaseObjectInstanceName(FString ObjectInstanceName)
{}

void UHLARTISubsystem::ReserveMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{}

void UHLARTISubsystem::ReleaseMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(FString ObjectClassName)
{
	if (IsFederationExecutionValid())
	{
		ObjectClassHandle handle = FindOrAddObjectClassHandle(ObjectClassName);

		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->registerObjectInstance(handle);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register object instance failed!"));
		return ObjectInstanceHandle();
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(const ObjectClassHandle& ObjectClassHandle)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->registerObjectInstance(ObjectClassHandle);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register object instance failed!"));
		return ObjectInstanceHandle();
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(const ObjectClassHandle& ObjectClass, FString ObjectInstanceName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->registerObjectInstance(ObjectClass, std::wstring(*ObjectInstanceName));
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register object instance failed!"));
		return ObjectInstanceHandle();
	}
}

void UHLARTISubsystem::UpdateAttributeValues(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleValueMap& AttributeValues, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->updateAttributeValues(ObjectInstance, AttributeValues, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Update attribute values failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Update attribute values failed!"));
	}
}

MessageRetractionHandle UHLARTISubsystem::UpdateAttributeValues(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleValueMap& AttributeValues, const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<MessageRetractionHandle>([&]()
			{
				return RtiAmbassador->updateAttributeValues(ObjectInstance, AttributeValues, UserSuppliedTag, Time);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Update attribute values failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Update attribute values failed!"));
		return MessageRetractionHandle();
	}
}

void UHLARTISubsystem::SendInteraction(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const VariableLengthData& UserSuppliedTag)
{}

MessageRetractionHandle UHLARTISubsystem::SendInteraction(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<MessageRetractionHandle>([&]()
			{
				return RtiAmbassador->sendInteraction(InteractionClass, ParameterValues, UserSuppliedTag, Time);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Send interaction failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Send interaction failed!"));
		return MessageRetractionHandle();
	}
}

void UHLARTISubsystem::SendDirectedInteraction(const InteractionClassHandle& InteractionClass, const ObjectInstanceHandle& ObjectInstance, const ParameterHandleValueMap& ParameterValues, const VariableLengthData& UserSuppliedTag)
{}

MessageRetractionHandle UHLARTISubsystem::SendDirectedInteraction(const InteractionClassHandle& InteractionClass, const ObjectInstanceHandle& ObjectInstance, const ParameterHandleValueMap& ParameterValues,
	const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<MessageRetractionHandle>([&]()
			{
				return RtiAmbassador->sendDirectedInteraction(InteractionClass, ObjectInstance, ParameterValues, UserSuppliedTag, Time);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Send directed interaction failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Send directed interaction failed!"));
		return MessageRetractionHandle();
	}
}

void UHLARTISubsystem::DeleteObjectInstance(const ObjectInstanceHandle& ObjectInstance, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->deleteObjectInstance(ObjectInstance, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Delete object instance failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Delete object instance failed!"));
	}
}

MessageRetractionHandle UHLARTISubsystem::DeleteObjectInstance(const ObjectInstanceHandle& ObjectInstance, const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<MessageRetractionHandle>([&]()
			{
				return RtiAmbassador->deleteObjectInstance(ObjectInstance, UserSuppliedTag, Time);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Delete object instance failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Delete object instance failed!"));
		return MessageRetractionHandle();
	}
}

void UHLARTISubsystem::LocalDeleteObjectInstance(const ObjectInstanceHandle& ObjectInstance)
{}

void UHLARTISubsystem::RequestAttributeValueUpdate(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestAttributeValueUpdate(ObjectInstance, Attributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request attribute value update failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request attribute value update failed!"));
	}
}

void UHLARTISubsystem::RequestAttributeValueUpdate(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestAttributeValueUpdate(ObjectClass, Attributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request attribute value update failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request attribute value update failed!"));
	}
}

void UHLARTISubsystem::RequestAttributeTransportationTypeChange(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const TransportationTypeHandle& TransportationType)
{}

void UHLARTISubsystem::ChangeDefaultAttributeTransportationType(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, const TransportationTypeHandle& TransportationType)
{}

void UHLARTISubsystem::QueryAttributeTransportationType(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{}

void UHLARTISubsystem::RequestInteractionTransportationTypeChange(const InteractionClassHandle& InteractionClass, const TransportationTypeHandle& TransportationType)
{}

void UHLARTISubsystem::QueryInteractionTransportationType(const FederateHandle& Federate, const InteractionClassHandle& InteractionClass)
{}

void UHLARTISubsystem::UnconditionalAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{}

void UHLARTISubsystem::NegotiatedAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{}

void UHLARTISubsystem::ConfirmDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& confirmedAttributes, const VariableLengthData& UserSuppliedTag)
{}

void UHLARTISubsystem::AttributeOwnershipAcquisition(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& desiredAttributes, const VariableLengthData& UserSuppliedTag)
{}

void UHLARTISubsystem::AttributeOwnershipAcquisitionIfAvailable(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& desiredAttributes, const VariableLengthData& UserSuppliedTag)
{}

void UHLARTISubsystem::AttributeOwnershipReleaseDenied(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{}

void UHLARTISubsystem::AttributeOwnershipDivestitureIfWanted(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag, const AttributeHandleSet& divestedAttributes)
{}

void UHLARTISubsystem::CancelNegotiatedAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{}

void UHLARTISubsystem::CancelAttributeOwnershipAcquisition(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{}

void UHLARTISubsystem::QueryAttributeOwnership(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{}

bool UHLARTISubsystem::IsAttributeOwnedByFederate(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{
	return false;
}

void UHLARTISubsystem::EnableTimeRegulation(const LogicalTimeInterval& Lookahead)
{}

void UHLARTISubsystem::DisableTimeRegulation()
{}

void UHLARTISubsystem::EnableTimeConstrained()
{}

void UHLARTISubsystem::DisableTimeConstrained()
{}

void UHLARTISubsystem::TimeAdvanceRequest(const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->timeAdvanceRequest(Time);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Time advance request failed due to %s!"), result.errorMessage);
			return;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Time advance request failed!"));
	}
}

void UHLARTISubsystem::TimeAdvanceRequestAvailable(const LogicalTime& Time)
{}

void UHLARTISubsystem::NextMessageRequest(const LogicalTime& Time)
{}

void UHLARTISubsystem::NextMessageRequestAvailable(const LogicalTime& Time)
{}

void UHLARTISubsystem::FlushQueueRequest(const LogicalTime& Time)
{}

void UHLARTISubsystem::EnableAsynchronousDelivery()
{}

void UHLARTISubsystem::DisableAsynchronousDelivery()
{}

bool UHLARTISubsystem::QueryGALT(LogicalTime& Time)
{
	return false;
}

void UHLARTISubsystem::QueryLogicalTime(LogicalTime& Time)
{}

bool UHLARTISubsystem::QueryLITS(LogicalTime& Time)
{
	return false;
}

void UHLARTISubsystem::ModifyLookahead(const LogicalTimeInterval& Lookahead)
{}

void UHLARTISubsystem::QueryLookahead(LogicalTimeInterval& interval)
{}

void UHLARTISubsystem::Retract(const MessageRetractionHandle& retraction)
{}

void UHLARTISubsystem::ChangeAttributeOrderType(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, OrderType OrderType)
{}

void UHLARTISubsystem::ChangeDefaultAttributeOrderType(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, OrderType OrderType)
{}

void UHLARTISubsystem::ChangeInteractionOrderType(const InteractionClassHandle& InteractionClass, OrderType OrderType)
{}

RegionHandle UHLARTISubsystem::CreateRegion(const DimensionHandleSet& Dimensions)
{
	return RegionHandle();
}

void UHLARTISubsystem::CommitRegionModifications(const RegionHandleSet& Regions)
{}

void UHLARTISubsystem::DeleteRegion(const RegionHandle& Region)
{}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
	return ObjectInstanceHandle();
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, FString ObjectInstanceName)
{
	return ObjectInstanceHandle();
}

void UHLARTISubsystem::AssociateRegionsForUpdates(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{}

void UHLARTISubsystem::UnassociateRegionsForUpdates(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{}

void UHLARTISubsystem::SubscribeObjectClassAttributesWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, bool Active, FString UpdateRateDesignator)
{}

void UHLARTISubsystem::UnsubscribeObjectClassAttributesWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{}

void UHLARTISubsystem::SubscribeInteractionClassWithRegions(const InteractionClassHandle& InteractionClass, const RegionHandleSet& Regions, bool Active)
{}

void UHLARTISubsystem::UnsubscribeInteractionClassWithRegions(const InteractionClassHandle& InteractionClass, const RegionHandleSet& Regions)
{}

void UHLARTISubsystem::SendInteractionWithRegions(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const RegionHandleSet& Regions, const VariableLengthData& UserSuppliedTag)
{}

MessageRetractionHandle UHLARTISubsystem::SendInteractionWithRegions(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const RegionHandleSet& Regions,
	const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	return MessageRetractionHandle();
}

void UHLARTISubsystem::RequestAttributeValueUpdateWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, const VariableLengthData& UserSuppliedTag)
{}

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
	if (IsFederationExecutionValid())
	{
		return FindOrAddObjectClassHandle(ObjectClassName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get known object class handle failed!"));
		return ObjectClassHandle();
	}
}

FString UHLARTISubsystem::GetObjectClassName(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		return FindOrAddObjectClassName(ObjectClass);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get known object class name failed!"));
		return FString();
	}
}

ObjectClassHandle UHLARTISubsystem::GetKnownObjectClassHandle(const ObjectInstanceHandle& ObjectInstance)
{
	return ObjectClassHandle();
}

ObjectInstanceHandle UHLARTISubsystem::GetObjectInstanceHandle(FString ObjectInstanceName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->getObjectInstanceHandle(std::wstring(*ObjectInstanceName));
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get object instance handle failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get object instance handle failed!"));
		return ObjectInstanceHandle();
	}
}

FString UHLARTISubsystem::GetObjectInstanceName(const ObjectInstanceHandle& ObjectInstance)
{
	return FString();
}

AttributeHandle UHLARTISubsystem::GetAttributeHandle(const ObjectClassHandle& ObjectClass, FString AttributeName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<AttributeHandle>([&]()
			{
				return RtiAmbassador->getAttributeHandle(ObjectClass, std::wstring(*AttributeName));
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get attribute handle failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get attribute handle failed!"));
		return AttributeHandle();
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
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<InteractionClassHandle>([&]()
			{
				return RtiAmbassador->getInteractionClassHandle(std::wstring(*InteractionClassName));
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get interaction class handle failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get interaction class handle failed!"));
		return InteractionClassHandle();
	}
}

FString UHLARTISubsystem::GetInteractionClassName(const InteractionClassHandle& InteractionClass)
{
	return FString();
}

ParameterHandle UHLARTISubsystem::GetParameterHandle(const InteractionClassHandle& InteractionClass, FString ParameterName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ParameterHandle>([&]()
			{
				return RtiAmbassador->getParameterHandle(InteractionClass, std::wstring(*ParameterName));
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe interaction class failed due to %s!"), result.result.errorMessage);
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get parameter handle failed!"));
		return ParameterHandle();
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
{}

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
{}

bool UHLARTISubsystem::GetAttributeRelevanceAdvisorySwitch()
{
	return false;
}

void UHLARTISubsystem::SetAttributeRelevanceAdvisorySwitch(bool SwitchValue)
{}

bool UHLARTISubsystem::GetAttributeScopeAdvisorySwitch()
{
	return false;
}

void UHLARTISubsystem::SetAttributeScopeAdvisorySwitch(bool SwitchValue)
{}

bool UHLARTISubsystem::GetInteractionRelevanceAdvisorySwitch()
{
	return false;
}

void UHLARTISubsystem::SetInteractionRelevanceAdvisorySwitch(bool SwitchValue)
{}

bool UHLARTISubsystem::GetConveyRegionDesignatorSetsSwitch()
{
	return false;
}

void UHLARTISubsystem::SetConveyRegionDesignatorSetsSwitch(bool SwitchValue)
{}

ResignAction UHLARTISubsystem::GetAutomaticResignDirective()
{
	return ResignAction();
}

void UHLARTISubsystem::SetAutomaticResignDirective(ResignAction ResignAction)
{}

bool UHLARTISubsystem::GetServiceReportingSwitch()
{
	return false;
}

void UHLARTISubsystem::SetServiceReportingSwitch(bool SwitchValue)
{}

bool UHLARTISubsystem::GetExceptionReportingSwitch()
{
	return false;
}

void UHLARTISubsystem::SetExceptionReportingSwitch(bool SwitchValue)
{}

bool UHLARTISubsystem::GetSendServiceReportsToFileSwitch()
{
	return false;
}

void UHLARTISubsystem::SetSendServiceReportsToFileSwitch(bool SwitchValue)
{}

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
{}

void UHLARTISubsystem::DisableCallbacks()
{}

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
	if (IsFederationExecutionValid())
	{
		ObjectClassHandle* classHandle = ObjectClassHandlesMap.Find(ObjectClassName);

		if (classHandle == nullptr)
		{
			auto result = HLASafeCall<ObjectClassHandle>([&]()
				{
					return RtiAmbassador->getObjectClassHandle(std::wstring(*ObjectClassName));
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object class and name to lookup map due to %s!"), result.result.errorMessage);
				return ObjectClassHandle();
			}

			ObjectClassHandlesMap.Add(ObjectClassName, result.value);

			if (!ObjectClassNamesMap.Contains(result.value))
			{
				ObjectClassNamesMap.Add(result.value, ObjectClassName);
			}

			return result.value;
		}

		return *classHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new object class and name to lookup map."));
		return ObjectClassHandle();
	}
}

FString UHLARTISubsystem::FindOrAddObjectClassName(ObjectClassHandle ObjectClassHandle)
{
	if (IsFederationExecutionValid())
	{
		FString* className = ObjectClassNamesMap.Find(ObjectClassHandle);

		if (className == nullptr)
		{
			auto result = HLASafeCall<std::wstring>([&]()
				{
					return RtiAmbassador->getObjectClassName(ObjectClassHandle);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object name and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			FString newClassName = FString(result.value.c_str());
			ObjectClassNamesMap.Add(ObjectClassHandle, newClassName);

			if (!ObjectClassHandlesMap.Contains(newClassName))
			{
				ObjectClassHandlesMap.Add(newClassName, ObjectClassHandle);
			}

			return newClassName;
		}

		return *className;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new object name and class to lookup map."));
		return FString();
	}
}
