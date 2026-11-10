// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

//Header file
#include "HLA/HLARTISubsystem.h"

//Project headers
#include "HLA/HLABridge.h"
#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAFederateSubsystem.h"

//Unreal Engine headers
#include "Async/Async.h"

//Third party headers
#include <RTI/RTIambassadorFactory.h>

DEFINE_LOG_CATEGORY(LogRTISubsystem);

using namespace rti1516_2025;

void UHLARTISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	RTIambassadorFactory factory;
	RtiAmbassador = MakeShareable(factory.createRTIambassador().release());

	if (!RtiAmbassador.IsValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created!"));
	}

	FedAmbassador = MakeShared<HLAFederateAmbassador>();
}

void UHLARTISubsystem::NotifyFederateSubsystemReady(UHLAFederateSubsystem* FedSubsystem)
{
	if (FedAmbassador)
	{
		FedAmbassador->Bind(FedSubsystem, FedSubsystem->GetWorkQueue());
	}
}

void UHLARTISubsystem::UnbindFederateSubsystem()
{
	if (FedAmbassador)
	{
		FedAmbassador->Unbind();
	}
}

void UHLARTISubsystem::Deinitialize()
{
	UnbindFederateSubsystem();
	DisconnectRTI();

	RtiAmbassador.Reset();

	Super::Deinitialize();
}

bool UHLARTISubsystem::GetRTIConnected() const
{
	return RtiConnected;
}

bool UHLARTISubsystem::GetFederationJoined() const
{
	return JoinedExecution;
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

	if (ConnectingToRTI || !RtiAmbassador.IsValid() || RtiConnected || !FedAmbassador)
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Connect RTI failed: already connecting/connected or RTI ambassador is invalid."));
		promise->SetValue(false);
		return future;
	}

	ConnectingToRTI = true;
	TWeakObjectPtr<UHLARTISubsystem> weakThis = this;

	//Create copies of variables for thread safety
	Async(EAsyncExecution::Thread, [weakThis, localRtiAmb = RtiAmbassador, localFedAmb = FedAmbassador, localConfig = Configuration, promise]()
		{
			auto connectionResult = HLASafeCallConnect([&]()
				{
					return localRtiAmb->connect(*localFedAmb, HLA_IMMEDIATE, localConfig);
				});

			const bool wasConnectionSuccessful = connectionResult.result.success;
			if (!wasConnectionSuccessful)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to connect to RTI due to: %s"), connectionResult.result.errorMessage);
			}
			else
			{
				UE_LOG(LogRTISubsystem, Log, TEXT("RTI connected!"));
				if (!connectionResult.value.bConfigurationUsed)
				{
					UE_LOG(LogRTISubsystem, Warning, TEXT("Configuration was not used in RTI connection!"));
				}
				if (!connectionResult.value.bAddressUsed)
				{
					UE_LOG(LogRTISubsystem, Warning, TEXT("Address %s was not used in RTI connection!"), *FString(localConfig.rtiAddress().c_str()));
				}
				if (!connectionResult.value.Message.IsEmpty())
				{
					UE_LOG(LogRTISubsystem, Warning, TEXT("RTI connection return with the following message: %s"), *connectionResult.value.Message);
				}
				switch (connectionResult.value.SettingsResult)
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
			}

			AsyncTask(ENamedThreads::GameThread, [weakThis, localRtiAmb, wasConnectionSuccessful, promise]()
				{
					if (weakThis.IsValid())
					{
						weakThis->ConnectingToRTI = false;
						weakThis->RtiConnected = wasConnectionSuccessful;
						weakThis->OnRtiConnectionUpdated.Broadcast(wasConnectionSuccessful);

						promise->SetValue(wasConnectionSuccessful);
					}
					else
					{
						if (wasConnectionSuccessful)
						{
							HLASafeCall([&]() { localRtiAmb->disconnect(); });
						}
						promise->SetValue(false);
					}
				});
		});

	return future;
}

TFuture<bool> UHLARTISubsystem::ConnectRtiAndJoinFederationExecution(FRtiConfiguration Configuration, FFederationExecution FedExecution)
{
	TSharedRef<TPromise<bool>> promise = MakeShared<TPromise<bool>>();
	TFuture<bool> future = promise->GetFuture();

	TWeakObjectPtr<UHLARTISubsystem> weakThis = this;
	ConnectRTI(Configuration.GetConfiguration()).Next([weakThis, localFedEx = FedExecution, promise](const bool ConnectionSuccesful)
		{
			if (!ConnectionSuccesful || !weakThis.IsValid())
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to connect to RTI or RTISubsystem is invalid. Skipping creating/joining federation execution."));
				promise->SetValue(false);
				return;
			}

			promise->SetValue(weakThis->CreateAndJoinFederationExecution(localFedEx));
		});

	return future;
}

void UHLARTISubsystem::HandleRtiConnectionLostCallback()
{
	if (IsRTIValidAndConnected())
	{
		JoinedExecution = false;
		RtiConnected = false;

		ClearAllMaps();

		OnFederationExecutionUpdated.Broadcast(false, FString());
		OnRtiConnectionUpdated.Broadcast(false);
	}
}

void UHLARTISubsystem::HandleFederateResignedCallback()
{
	if (IsFederationExecutionValid())
	{
		JoinedExecution = false;

		ClearAllMaps();

		OnFederationExecutionUpdated.Broadcast(false, FString());
	}
}

void UHLARTISubsystem::ClearAllMaps()
{
	//Empty all lookup maps
	ObjectClassHandlesMap.Empty();
	ObjectClassNamesMap.Empty();
	ObjectInstanceHandlesMap.Empty();
	ObjectInstanceNamesMap.Empty();
	ObjectClassHandleByInstanceMap.Empty();
	AttributeHandlesMap.Empty();
	AttributeNamesMap.Empty();
	InteractionClassHandlesMap.Empty();
	InteractionClassNamesMap.Empty();
	ParameterHandlesMap.Empty();
	ParameterNamesMap.Empty();
	OrderTypeHandlesMap.Empty();
	OrderTypeNamesMap.Empty();
	TransportationTypeHandlesMap.Empty();
	TransportationTypeNamesMap.Empty();
	ObjectDimensionHandlesMap.Empty();
	InteractionDimensionHandlesMap.Empty();
	DimensionUpperBoundMap.Empty();
	DimensionHandlesMap.Empty();
	DimensionNamesMap.Empty();
	PublishedObjectClassAttributesMap.Empty();
	PublishedInteractionsSet.Empty();
	PublishedDirectedInteractionsSet.Empty();
}

bool UHLARTISubsystem::DisconnectRTI()
{
	if (IsRTIValidAndConnected())
	{
		ResignFederationExecution();

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->disconnect();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Failed to disconnect from RTI due to %s!"), result.errorMessage);
			return false;
		}

		RtiConnected = false;
		OnRtiConnectionUpdated.Broadcast(RtiConnected);

		return true;
	}

	return false;
}

bool UHLARTISubsystem::CreateFederationExecution(FString FederationName, TArray<FString> FomModules, FString LogicalTimeImplementationName)
{
	if (RtiAmbassador.IsValid())
	{
		std::vector<std::wstring> fomModulesOut;
		fomModulesOut.reserve(FomModules.Num());
		for (FString fomModule : FomModules)
		{
			fomModulesOut.emplace_back(*(FString::Printf(TEXT("file:/%s"), *fomModule)));
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->createFederationExecution(*FederationName, fomModulesOut, *LogicalTimeImplementationName);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Create federation execution failed due to %s!"), result.errorMessage);
		}

		return result.success;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Create or join federation execution failed!"));
		return false;
	}
}

bool UHLARTISubsystem::CreateAndJoinFederationExecution(FFederationExecution FedExecution, FString LogicalTimeImplementationName)
{
	if (RtiAmbassador.IsValid() && !JoinedExecution)
	{
		std::vector<std::wstring> fomModulesOut;
		fomModulesOut.reserve(FedExecution.AdditionalFomModules.Num());
		for (FString fomModule : FedExecution.AdditionalFomModules)
		{
			fomModulesOut.emplace_back(*(FString::Printf(TEXT("file:/%s"), *fomModule)));
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->createFederationExecution(*FedExecution.FederationName, fomModulesOut, *LogicalTimeImplementationName);
			});

		if (result.success)
		{
			return JoinFederationExecution(FedExecution);
		}
		else
		{
			switch (result.exceptionType)
			{
			case HLAExceptionType::FederationExecutionAlreadyExists:
			{
				return JoinFederationExecution(FedExecution);
			}
			default:
				UE_LOG(LogRTISubsystem, Error, TEXT("Create federation execution failed due to %s!"), result.errorMessage);
				return false;
			}
		}
	}
	else
	{
		FString errorMessage = (JoinedExecution) ? TEXT("A federation execution is already joined.") : TEXT("HLA RtiAmbassador did not get properly created.");
		UE_LOG(LogRTISubsystem, Error, TEXT("%s Create or join federation execution failed!"), *errorMessage);
		return false;
	}
}

bool UHLARTISubsystem::CreateFederationExecutionWithMIM(FString FederationName, TArray<FString> FomModules, FString MimModule, FString LogicalTimeImplementationName)
{
	if (RtiAmbassador.IsValid())
	{
		std::vector<std::wstring> fomModulesOut;
		fomModulesOut.reserve(FomModules.Num());
		for (FString fomModule : FomModules)
		{
			fomModulesOut.emplace_back(*(FString::Printf(TEXT("file:/%s"), *fomModule)));
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->createFederationExecutionWithMIM(*FederationName, fomModulesOut, *MimModule, *LogicalTimeImplementationName);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Create federation execution with MIM failed due to %s!"), result.errorMessage);
		}

		return result.success;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Create federation execution with MIM failed!"));
		return false;
	}
}

bool UHLARTISubsystem::CreateAndJoinFederationExecutionWithMIM(FFederationExecution FedExecution, FString MimModule, FString LogicalTimeImplementationName)
{
	if (RtiAmbassador.IsValid() && !JoinedExecution)
	{
		std::vector<std::wstring> fomModulesOut;
		fomModulesOut.reserve(FedExecution.AdditionalFomModules.Num());
		for (FString fomModule : FedExecution.AdditionalFomModules)
		{
			fomModulesOut.emplace_back(*(FString::Printf(TEXT("file:/%s"), *fomModule)));
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->createFederationExecutionWithMIM(*FedExecution.FederationName, fomModulesOut, *MimModule, *LogicalTimeImplementationName);
			});

		if (result.success)
		{
			return JoinFederationExecution(FedExecution);
		}
		else
		{
			switch (result.exceptionType)
			{
			case HLAExceptionType::FederationExecutionAlreadyExists:
			{
				return JoinFederationExecution(FedExecution);
				break;
			}
			default:
				UE_LOG(LogRTISubsystem, Error, TEXT("Create or join federation execution with MIM failed due to %s!"), result.errorMessage);
				return false;
			}
		}
	}
	else
	{
		FString errorMessage = (JoinedExecution) ? TEXT("A federation execution is already joined.") : TEXT("HLA RtiAmbassador did not get properly created.");
		UE_LOG(LogRTISubsystem, Error, TEXT("%s Create or join federation execution with MIM failed!"), *errorMessage);
		return false;
	}
}

bool UHLARTISubsystem::DestroyFederationExecution(FString FederationName)
{
	if (IsRTIValidAndConnected())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->destroyFederationExecution(*FederationName);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Destroy federation execution failed due to %s!"), result.errorMessage);
		}

		return result.success;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Destroy federation execution failed!"));
		return false;
	}
}

void UHLARTISubsystem::ListFederationExecutions()
{
	if (IsRTIValidAndConnected())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->listFederationExecutions();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("List federation executions failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. List federation executions failed!"));
	}
}

void UHLARTISubsystem::ListFederationExecutionMembers(FString FederationName)
{
	if (IsRTIValidAndConnected())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->listFederationExecutionMembers(*FederationName);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("List federation execution members failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. List federation execution members failed!"));
	}
}

bool UHLARTISubsystem::JoinFederationExecution(FFederationExecution FedExecution)
{
	if (RtiAmbassador.IsValid() && !JoinedExecution)
	{
		FString federateNameUsed = FedExecution.FederateName;

		std::vector<std::wstring> additionalFomModulesOut;
		additionalFomModulesOut.reserve(FedExecution.AdditionalFomModules.Num());
		for (FString fomModule : FedExecution.AdditionalFomModules)
		{
			additionalFomModulesOut.emplace_back(*(FString::Printf(TEXT("file:/%s"), *fomModule)));
		}

		auto TryJoin = [&](const FString& Name)
			{
				return HLASafeCall([&]()
					{
						RtiAmbassador->joinFederationExecution(*Name, *FedExecution.FederateType, *FedExecution.FederationName, additionalFomModulesOut);
					});
			};

		auto result = TryJoin(FedExecution.FederateName);

		if (!result.success && result.exceptionType == HLAExceptionType::FederateNameAlreadyInUse)
		{
			//If the first join failed due to a name conflict, try one more time with a unique ID appended
			federateNameUsed = FString::Printf(TEXT("%s_%s"), *FedExecution.FederateName, *FGuid::NewGuid().ToString());
			result = TryJoin(federateNameUsed);
		}

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Join federation execution failed due to %s!"), result.errorMessage);
			return false;
		}

		JoinedExecution = true;
		OnFederationExecutionUpdated.Broadcast(JoinedExecution, federateNameUsed);
		return true;
	}
	else
	{
		FString errorMessage = (JoinedExecution) ? TEXT("A federation execution is already joined.") : TEXT("HLA RtiAmbassador did not get properly created.");
		UE_LOG(LogRTISubsystem, Error, TEXT("%s Join federation execution failed!"), *errorMessage);
		return false;
	}
}

bool UHLARTISubsystem::ResignFederationExecution()
{
	return ResignFederationExecution(ResignAction::CANCEL_THEN_DELETE_THEN_DIVEST);
}

bool UHLARTISubsystem::ResignFederationExecution(ResignAction resignAction)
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
			return false;
		}

		ClearAllMaps();

		JoinedExecution = false;
		OnFederationExecutionUpdated.Broadcast(JoinedExecution, FString());
		return true;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Resign federation execution failed!"));
		return false;
	}
}

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->registerFederationSynchronizationPoint(*SynchronizationPointLabel, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register federation synchronization point failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register federation synchronization point failed!"));
	}
}

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const VariableLengthData& userSuppliedTag, const FederateHandleSet& SynchronizationSet)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->registerFederationSynchronizationPoint(*SynchronizationPointLabel, userSuppliedTag, SynchronizationSet);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register federation synchronization point failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register federation synchronization point failed!"));
	}
}

void UHLARTISubsystem::SynchronizationPointAchieved(FString SynchronizationPointLabel, bool Successfully)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->synchronizationPointAchieved(*SynchronizationPointLabel, Successfully);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Synchronization point achieved failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Synchronization point achieved failed!"));
	}
}

void UHLARTISubsystem::RequestFederationSave(FString Label)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestFederationSave(*Label);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request federation save failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request federation save failed!"));
	}
}

void UHLARTISubsystem::RequestFederationSave(FString Label, const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestFederationSave(*Label, Time);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request federation save failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request federation save failed!"));
	}
}

void UHLARTISubsystem::FederateSaveBegun()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->federateSaveBegun();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Federate save begun failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Federate save begun failed!"));
	}
}

void UHLARTISubsystem::FederateSaveComplete()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->federateSaveComplete();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Federate save complete failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Federate save complete failed!"));
	}
}

void UHLARTISubsystem::FederateSaveNotComplete()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->federateSaveNotComplete();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Federate save not complete failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Federate save not complete failed!"));
	}
}

void UHLARTISubsystem::AbortFederationSave()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->abortFederationSave();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Abort federation save failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Abort federation save failed!"));
	}
}

void UHLARTISubsystem::QueryFederationSaveStatus()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->queryFederationSaveStatus();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query federation save status failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query federation save status failed!"));
	}
}

void UHLARTISubsystem::RequestFederationRestore(FString Label)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestFederationRestore(*Label);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request federation restore failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request federation restore failed!"));
	}
}

void UHLARTISubsystem::FederateRestoreComplete()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->federateRestoreComplete();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Federate restore complete failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Federate restore complete failed!"));
	}
}

void UHLARTISubsystem::FederateRestoreNotComplete()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->federateRestoreNotComplete();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Federate restore not complete failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Federate restore not complete failed!"));
	}
}

void UHLARTISubsystem::AbortFederationRestore()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->abortFederationRestore();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Abort federation restore failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Abort federation restore failed!"));
	}
}

void UHLARTISubsystem::QueryFederationRestoreStatus()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->queryFederationRestoreStatus();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query federation restore status failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query federation restore status failed!"));
	}
}

void UHLARTISubsystem::PublishObjectClassAttributes(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes)
{
	if (IsFederationExecutionValid())
	{
		AttributeHandleSet attributesToPublish = Attributes;
		if (const auto* alreadyPublishedAttributes = PublishedObjectClassAttributesMap.Find(ObjectClass))
		{
			attributesToPublish.insert(alreadyPublishedAttributes->begin(), alreadyPublishedAttributes->end());

			//Early exit if nothing new to publish
			if (attributesToPublish.size() == alreadyPublishedAttributes->size())
			{
				return;
			}
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->publishObjectClassAttributes(ObjectClass, attributesToPublish);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Publish object class attributes failed due to %s!"), result.errorMessage);
			return;
		}

		PublishedObjectClassAttributesMap.Add(ObjectClass, attributesToPublish);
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

		PublishedObjectClassAttributesMap.Remove(ObjectClass);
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

		if (AttributeHandleSet* publishedAttributes = PublishedObjectClassAttributesMap.Find(ObjectClass))
		{
			for (const auto attribute : Attributes)
			{
				publishedAttributes->erase(attribute);
			}

			if (publishedAttributes->empty())
			{
				PublishedObjectClassAttributesMap.Remove(ObjectClass);
			}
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
		if (PublishedInteractionsSet.Contains(InteractionClass))
		{
			return;
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->publishInteractionClass(InteractionClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Publish interaction class failed due to %s!"), result.errorMessage);
			return;
		}

		PublishedInteractionsSet.Add(InteractionClass);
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

		PublishedInteractionsSet.Remove(InteractionClass);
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
		InteractionClassHandleSet interactionsToPublish = InteractionClasses;
		if (const auto* alreadyPublishedInteractions = PublishedDirectedInteractionsSet.Find(ObjectClass))
		{
			interactionsToPublish.insert(alreadyPublishedInteractions->begin(), alreadyPublishedInteractions->end());

			//Early exit if nothing new to publish
			if (interactionsToPublish.size() == alreadyPublishedInteractions->size())
			{
				return;
			}
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->publishObjectClassDirectedInteractions(ObjectClass, interactionsToPublish);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Publish object class directed interactions failed due to %s!"), result.errorMessage);
			return;
		}

		PublishedDirectedInteractionsSet.Add(ObjectClass, interactionsToPublish);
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

		PublishedDirectedInteractionsSet.Remove(ObjectClass);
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

		if (InteractionClassHandleSet* directedInteractions = PublishedDirectedInteractionsSet.Find(ObjectClass))
		{
			for (const auto interaction : InteractionClasses)
			{
				directedInteractions->erase(interaction);
			}

			if (directedInteractions->empty())
			{
				PublishedDirectedInteractionsSet.Remove(ObjectClass);
			}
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
				RtiAmbassador->subscribeObjectClassAttributes(ObjectClass, Attributes, Active, *UpdateRateDesignator);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Subscribe object class attributes failed due to %s!"), result.errorMessage);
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
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe directed interactions failed!"));
	}
}

void UHLARTISubsystem::ReserveObjectInstanceName(FString ObjectInstanceName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->reserveObjectInstanceName(*ObjectInstanceName);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Reserve object instance name failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Reserve object instance name failed!"));
	}
}

void UHLARTISubsystem::ReleaseObjectInstanceName(FString ObjectInstanceName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->releaseObjectInstanceName(*ObjectInstanceName);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Release object instance name failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Release object instance name failed!"));
	}
}

void UHLARTISubsystem::ReserveMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{
	if (IsFederationExecutionValid())
	{
		std::set<std::wstring> objectNames;
		for (const FString& name : ObjectInstanceNames)
		{
			objectNames.emplace(*name);
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->reserveMultipleObjectInstanceNames(objectNames);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Reserve multiple object instance names failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Reserve multiple object instance names failed!"));
	}
}

void UHLARTISubsystem::ReleaseMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{
	if (IsFederationExecutionValid())
	{
		std::set<std::wstring> objectNames;
		for (const FString& name : ObjectInstanceNames)
		{
			objectNames.emplace(*name);
		}

		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->releaseMultipleObjectInstanceNames(objectNames);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Release multiple object instance names failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Release multiple object instance names failed!"));
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(FString ObjectClassName)
{
	if (IsFederationExecutionValid())
	{
		ObjectClassHandle handle = FindObjectClassHandleByName(ObjectClassName);

		if (!handle.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Could not find object class handle for object class name! Register object instance failed!"));
			return ObjectInstanceHandle();
		}

		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->registerObjectInstance(handle);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance failed due to %s!"), result.result.errorMessage);
			return ObjectInstanceHandle();
		}

		AddToAllObjectInstanceMaps(result.value, handle);

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register object instance failed!"));
		return ObjectInstanceHandle();
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstance(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->registerObjectInstance(ObjectClass);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance failed due to %s!"), result.result.errorMessage);
			return ObjectInstanceHandle();
		}

		AddToAllObjectInstanceMaps(result.value, ObjectClass);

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
				return RtiAmbassador->registerObjectInstance(ObjectClass, *ObjectInstanceName);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance failed due to %s!"), result.result.errorMessage);
			return ObjectInstanceHandle();
		}

		AddToAllObjectInstanceMaps(result.value, ObjectClass, ObjectInstanceName);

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
			return MessageRetractionHandle();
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
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->sendInteraction(InteractionClass, ParameterValues, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Send interaction failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Send interaction failed!"));
	}
}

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
			return MessageRetractionHandle();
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
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->sendDirectedInteraction(InteractionClass, ObjectInstance, ParameterValues, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Send directed interaction failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Send directed interaction failed!"));
	}
}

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
			return MessageRetractionHandle();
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

		RemoveFromAllObjectInstanceMaps(ObjectInstance);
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
			return MessageRetractionHandle();
		}

		RemoveFromAllObjectInstanceMaps(ObjectInstance);

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Delete object instance failed!"));
		return MessageRetractionHandle();
	}
}

void UHLARTISubsystem::LocalDeleteObjectInstance(const ObjectInstanceHandle& ObjectInstance)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->localDeleteObjectInstance(ObjectInstance);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Local delete object instance failed due to %s!"), result.errorMessage);
			return;
		}

		RemoveFromAllObjectInstanceMaps(ObjectInstance);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Local delete object instance failed!"));
	}
}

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
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request attribute value update failed!"));
	}
}

void UHLARTISubsystem::RequestAttributeTransportationTypeChange(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const TransportationTypeHandle& TransportationType)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestAttributeTransportationTypeChange(ObjectInstance, Attributes, TransportationType);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request attribute transportation type change failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request attribute transportation type change failed!"));
	}
}

void UHLARTISubsystem::ChangeDefaultAttributeTransportationType(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, const TransportationTypeHandle& TransportationType)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->changeDefaultAttributeTransportationType(ObjectClass, Attributes, TransportationType);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Change default attribute transportation type failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Change default attribute transportation type failed!"));
	}
}

void UHLARTISubsystem::QueryAttributeTransportationType(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->queryAttributeTransportationType(ObjectInstance, Attribute);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query attribute transportation type failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query attribute transportation type failed!"));
	}
}

void UHLARTISubsystem::RequestInteractionTransportationTypeChange(const InteractionClassHandle& InteractionClass, const TransportationTypeHandle& TransportationType)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestInteractionTransportationTypeChange(InteractionClass, TransportationType);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request interaction transportation type change failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request interaction transportation type change failed!"));
	}
}

void UHLARTISubsystem::QueryInteractionTransportationType(const FederateHandle& Federate, const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->queryInteractionTransportationType(Federate, InteractionClass);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query interaction transportation type failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query interaction transportation type failed!"));
	}
}

void UHLARTISubsystem::UnconditionalAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unconditionalAttributeOwnershipDivestiture(ObjectInstance, Attributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unconditional attribute ownership divestiture failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unconditional attribute ownership divestiture failed!"));
	}
}

void UHLARTISubsystem::NegotiatedAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->negotiatedAttributeOwnershipDivestiture(ObjectInstance, Attributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Negotiated attribute ownership divestiture failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Negotiated attribute ownership divestiture failed!"));
	}
}

void UHLARTISubsystem::ConfirmDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& ConfirmedAttributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->confirmDivestiture(ObjectInstance, ConfirmedAttributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Confirm divestiture failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Confirm divestiture failed!"));
	}
}

void UHLARTISubsystem::AttributeOwnershipAcquisition(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& DesiredAttributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->attributeOwnershipAcquisition(ObjectInstance, DesiredAttributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Attribute ownership acquisition failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Attribute ownership acquisition failed!"));
	}
}

void UHLARTISubsystem::AttributeOwnershipAcquisitionIfAvailable(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& DesiredAttributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->attributeOwnershipAcquisitionIfAvailable(ObjectInstance, DesiredAttributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Attribute ownership acquisition if available failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Attribute ownership acquisition if available failed!"));
	}
}

void UHLARTISubsystem::AttributeOwnershipReleaseDenied(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->attributeOwnershipReleaseDenied(ObjectInstance, Attributes, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Attribute ownership release denied failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Attribute ownership release denied failed!"));
	}
}

void UHLARTISubsystem::AttributeOwnershipDivestitureIfWanted(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, const VariableLengthData& UserSuppliedTag, AttributeHandleSet& DivestedAttributes)
{
	if (IsFederationExecutionValid())
	{
		FShimAttributeHandleSet Divested;
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->attributeOwnershipDivestitureIfWanted(ObjectInstance, Attributes, UserSuppliedTag, *Divested.Ptr);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Attribute ownership divestiture if wanted failed due to %s!"), result.errorMessage);
		}
		else
		{
			DivestedAttributes = *Divested.Ptr;
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Attribute ownership divestiture if wanted failed!"));
	}
}

void UHLARTISubsystem::CancelNegotiatedAttributeOwnershipDivestiture(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->cancelNegotiatedAttributeOwnershipDivestiture(ObjectInstance, Attributes);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Cancel negotiated attribute ownership divestiture failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Cancel negotiated attribute ownership divestiture failed!"));
	}
}

void UHLARTISubsystem::CancelAttributeOwnershipAcquisition(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->cancelAttributeOwnershipAcquisition(ObjectInstance, Attributes);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Cancel attribute ownership acquisition failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Cancel attribute ownership acquisition failed!"));
	}
}

void UHLARTISubsystem::QueryAttributeOwnership(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->queryAttributeOwnership(ObjectInstance, Attributes);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query attribute ownership failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query attribute ownership failed!"));
	}
}

bool UHLARTISubsystem::IsAttributeOwnedByFederate(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->isAttributeOwnedByFederate(ObjectInstance, Attribute);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Is attribute owned by federate failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Is attribute owned by federate failed!"));
		return false;
	}
}

void UHLARTISubsystem::EnableTimeRegulation(const LogicalTimeInterval& Lookahead)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->enableTimeRegulation(Lookahead);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Enable time regulation failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Enable time regulation failed!"));
	}
}

void UHLARTISubsystem::DisableTimeRegulation()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->disableTimeRegulation();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Disable time regulation failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Disable time regulation failed!"));
	}
}

void UHLARTISubsystem::EnableTimeConstrained()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->enableTimeConstrained();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Enable time constrained failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Enable time constrained failed!"));
	}
}

void UHLARTISubsystem::DisableTimeConstrained()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->disableTimeConstrained();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Disable time constrained failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Disable time constrained failed!"));
	}
}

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
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Time advance request failed!"));
	}
}

void UHLARTISubsystem::TimeAdvanceRequestAvailable(const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->timeAdvanceRequestAvailable(Time);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Time advance request available failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Time advance request available failed!"));
	}
}

void UHLARTISubsystem::NextMessageRequest(const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->nextMessageRequest(Time);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Next message request failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Next message request failed!"));
	}
}

void UHLARTISubsystem::NextMessageRequestAvailable(const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->nextMessageRequestAvailable(Time);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Next message request available failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Next message request available failed!"));
	}
}

void UHLARTISubsystem::FlushQueueRequest(const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->flushQueueRequest(Time);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Flush queue request failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Flush queue request failed!"));
	}
}

void UHLARTISubsystem::EnableAsynchronousDelivery()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->enableAsynchronousDelivery();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Enable asynchronous delivery failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Enable asynchronous delivery failed!"));
	}
}

void UHLARTISubsystem::DisableAsynchronousDelivery()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->disableAsynchronousDelivery();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Disable asynchronous delivery failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Disable asynchronous delivery failed!"));
	}
}

bool UHLARTISubsystem::QueryGALT(LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->queryGALT(Time);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query GALT failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query GALT failed!"));
		return false;
	}
}

void UHLARTISubsystem::QueryLogicalTime(LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->queryLogicalTime(Time);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query logical time failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query logical time failed!"));
	}
}

bool UHLARTISubsystem::QueryLITS(LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->queryLITS(Time);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query LITS failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query LITS failed!"));
		return false;
	}
}

void UHLARTISubsystem::ModifyLookahead(const LogicalTimeInterval& Lookahead)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->modifyLookahead(Lookahead);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Modify lookahead failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Modify lookahead failed!"));
	}
}

void UHLARTISubsystem::QueryLookahead(LogicalTimeInterval& Interval)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->queryLookahead(Interval);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Query lookahead failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Query lookahead failed!"));
	}
}

void UHLARTISubsystem::Retract(const MessageRetractionHandle& Retraction)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->retract(Retraction);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Retract failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Retract failed!"));
	}
}

void UHLARTISubsystem::ChangeAttributeOrderType(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSet& Attributes, OrderType Order)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->changeAttributeOrderType(ObjectInstance, Attributes, Order);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Change attribute order type failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Change attribute order type failed!"));
	}
}

void UHLARTISubsystem::ChangeDefaultAttributeOrderType(const ObjectClassHandle& ObjectClass, const AttributeHandleSet& Attributes, OrderType Order)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->changeDefaultAttributeOrderType(ObjectClass, Attributes, Order);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Change default attribute order type failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Change default attribute order type failed!"));
	}
}

void UHLARTISubsystem::ChangeInteractionOrderType(const InteractionClassHandle& InteractionClass, OrderType Order)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->changeInteractionOrderType(InteractionClass, Order);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Change interaction order type failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Change interaction order type failed!"));
	}
}

RegionHandle UHLARTISubsystem::CreateRegion(const DimensionHandleSet& Dimensions)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<RegionHandle>([&]()
			{
				return RtiAmbassador->createRegion(Dimensions);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Create region failed due to %s!"), result.result.errorMessage);
			return RegionHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Create region failed!"));
		return RegionHandle();
	}
}

void UHLARTISubsystem::CommitRegionModifications(const RegionHandleSet& Regions)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->commitRegionModifications(Regions);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Commit region modifications failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Commit region modifications failed!"));
	}
}

void UHLARTISubsystem::DeleteRegion(const RegionHandle& Region)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->deleteRegion(Region);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Delete region failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Delete region failed!"));
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->registerObjectInstanceWithRegions(ObjectClass, AttributesAndRegions);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance with regions failed due to %s!"), result.result.errorMessage);
			return ObjectInstanceHandle();
		}

		AddToAllObjectInstanceMaps(result.value, ObjectClass);

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register object instance with regions failed!"));
		return ObjectInstanceHandle();
	}
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, FString ObjectInstanceName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->registerObjectInstanceWithRegions(ObjectClass, AttributesAndRegions, *ObjectInstanceName);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Register object instance with regions failed due to %s!"), result.result.errorMessage);
			return ObjectInstanceHandle();
		}

		AddToAllObjectInstanceMaps(result.value, ObjectClass, ObjectInstanceName);

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Register object instance with regions failed!"));
		return ObjectInstanceHandle();
	}
}

void UHLARTISubsystem::AssociateRegionsForUpdates(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->associateRegionsForUpdates(ObjectInstance, AttributesAndRegions);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Associate regions for updates failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Associate regions for updates failed!"));
	}
}

void UHLARTISubsystem::UnassociateRegionsForUpdates(const ObjectInstanceHandle& ObjectInstance, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unassociateRegionsForUpdates(ObjectInstance, AttributesAndRegions);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unassociate regions for updates failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unassociate regions for updates failed!"));
	}
}

void UHLARTISubsystem::SubscribeObjectClassAttributesWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, bool Active, FString UpdateRateDesignator)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->subscribeObjectClassAttributesWithRegions(ObjectClass, AttributesAndRegions, Active, *UpdateRateDesignator);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Subscribe object class attributes with regions failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Subscribe object class attributes with regions failed!"));
	}
}

void UHLARTISubsystem::UnsubscribeObjectClassAttributesWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unsubscribeObjectClassAttributesWithRegions(ObjectClass, AttributesAndRegions);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe object class attributes with regions failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe object class attributes with regions failed!"));
	}
}

void UHLARTISubsystem::SubscribeInteractionClassWithRegions(const InteractionClassHandle& InteractionClass, const RegionHandleSet& Regions, bool Active)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->subscribeInteractionClassWithRegions(InteractionClass, Regions, Active);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Subscribe interaction class with regions failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Subscribe interaction class with regions failed!"));
	}
}

void UHLARTISubsystem::UnsubscribeInteractionClassWithRegions(const InteractionClassHandle& InteractionClass, const RegionHandleSet& Regions)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->unsubscribeInteractionClassWithRegions(InteractionClass, Regions);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Unsubscribe interaction class with regions failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Unsubscribe interaction class with regions failed!"));
	}
}

void UHLARTISubsystem::SendInteractionWithRegions(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const RegionHandleSet& Regions, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->sendInteractionWithRegions(InteractionClass, ParameterValues, Regions, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Send interaction with regions failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Send interaction with regions failed!"));
	}
}

MessageRetractionHandle UHLARTISubsystem::SendInteractionWithRegions(const InteractionClassHandle& InteractionClass, const ParameterHandleValueMap& ParameterValues, const RegionHandleSet& Regions,
	const VariableLengthData& UserSuppliedTag, const LogicalTime& Time)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<MessageRetractionHandle>([&]()
			{
				return RtiAmbassador->sendInteractionWithRegions(InteractionClass, ParameterValues, Regions, UserSuppliedTag, Time);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Send interaction with regions failed due to %s!"), result.result.errorMessage);
			return MessageRetractionHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Send interaction with regions failed!"));
		return MessageRetractionHandle();
	}
}

void UHLARTISubsystem::RequestAttributeValueUpdateWithRegions(const ObjectClassHandle& ObjectClass, const AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, const VariableLengthData& UserSuppliedTag)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				RtiAmbassador->requestAttributeValueUpdateWithRegions(ObjectClass, AttributesAndRegions, UserSuppliedTag);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Request attribute value update with regions failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Request attribute value update with regions failed!"));
	}
}

FederateHandle UHLARTISubsystem::GetFederateHandle(FString FederateName)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<FederateHandle>([&]()
			{
				return RtiAmbassador->getFederateHandle(*FederateName);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get federate handle failed due to %s!"), result.result.errorMessage);
			return FederateHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get federate handle failed!"));
		return FederateHandle();
	}
}

FString UHLARTISubsystem::GetFederateName(const FederateHandle& Federate)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCallString([&]()
			{
				return RtiAmbassador->getFederateName(Federate);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get federate name failed due to %s!"), result.result.errorMessage);
			return FString();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get federate name failed!"));
		return FString();
	}
}

ObjectClassHandle UHLARTISubsystem::GetObjectClassHandle(FString ObjectClassName)
{
	if (IsFederationExecutionValid())
	{
		return FindObjectClassHandleByName(ObjectClassName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get object class handle failed!"));
		return ObjectClassHandle();
	}
}

FString UHLARTISubsystem::GetObjectClassName(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		return FindObjectClassNameByHandle(ObjectClass);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get object class name failed!"));
		return FString();
	}
}

ObjectClassHandle UHLARTISubsystem::GetKnownObjectClassHandle(const ObjectInstanceHandle& ObjectInstance)
{

	if (IsFederationExecutionValid())
	{
		return FindObjectClassHandleByObjectInstance(ObjectInstance);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get known object class handle failed!"));
		return ObjectClassHandle();
	}
}

ObjectInstanceHandle UHLARTISubsystem::GetObjectInstanceHandle(FString ObjectInstanceName)
{
	if (IsFederationExecutionValid())
	{
		return FindObjectInstanceHandleByName(ObjectInstanceName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get object instance handle failed!"));
		return ObjectInstanceHandle();
	}
}

FString UHLARTISubsystem::GetObjectInstanceName(const ObjectInstanceHandle& ObjectInstance)
{
	if (IsFederationExecutionValid())
	{
		return FindObjectInstanceNameByHandle(ObjectInstance);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get object instance name failed!"));
		return FString();
	}
}

AttributeHandle UHLARTISubsystem::GetAttributeHandle(const ObjectClassHandle& ObjectClass, FString AttributeName)
{
	if (IsFederationExecutionValid())
	{
		return FindAttributeHandleByName(ObjectClass, AttributeName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get attribute handle failed!"));
		return AttributeHandle();
	}
}

FString UHLARTISubsystem::GetAttributeName(const ObjectClassHandle& ObjectClass, const AttributeHandle& Attribute)
{
	if (IsFederationExecutionValid())
	{
		return FindAttributeNameByHandle(ObjectClass, Attribute);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get attribute name failed!"));
		return FString();
	}
}

double UHLARTISubsystem::GetUpdateRateValue(FString UpdateRateDesignator)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<double>([&]()
			{
				return RtiAmbassador->getUpdateRateValue(*UpdateRateDesignator);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get update rate value failed due to %s!"), result.result.errorMessage);
			return 0.0;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get update rate value failed!"));
		return 0.0;
	}
}

double UHLARTISubsystem::GetUpdateRateValueForAttribute(const ObjectInstanceHandle& ObjectInstance, const AttributeHandle& Attribute)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<double>([&]()
			{
				return RtiAmbassador->getUpdateRateValueForAttribute(ObjectInstance, Attribute);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get update rate value for attribute failed due to %s!"), result.result.errorMessage);
			return 0.0;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get update rate value for attribute failed!"));
		return 0.0;
	}
}

InteractionClassHandle UHLARTISubsystem::GetInteractionClassHandle(FString InteractionClassName)
{
	if (IsFederationExecutionValid())
	{
		return FindInteractionClassHandleByName(InteractionClassName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get interaction class handle failed!"));
		return InteractionClassHandle();
	}
}

FString UHLARTISubsystem::GetInteractionClassName(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		return FindInteractionClassNameByHandle(InteractionClass);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get interaction class name failed!"));
		return FString();
	}
}

ParameterHandle UHLARTISubsystem::GetParameterHandle(const InteractionClassHandle& InteractionClass, FString ParameterName)
{
	if (IsFederationExecutionValid())
	{
		return FindParameterHandleByName(InteractionClass, ParameterName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get parameter handle failed!"));
		return ParameterHandle();
	}
}

FString UHLARTISubsystem::GetParameterName(const InteractionClassHandle& InteractionClass, const ParameterHandle& Parameter)
{
	if (IsFederationExecutionValid())
	{
		return FindParameterNameByHandle(InteractionClass, Parameter);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get parameter name failed!"));
		return FString();
	}
}

OrderType UHLARTISubsystem::GetOrderType(FString OrderTypeName)
{
	if (IsFederationExecutionValid())
	{
		return FindOrderTypeByName(OrderTypeName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get order type failed!"));
		return OrderType();
	}
}

FString UHLARTISubsystem::GetOrderName(OrderType Order)
{
	if (IsFederationExecutionValid())
	{
		return FindOrderTypeNameByHandle(Order);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get order type name failed!"));
		return FString();
	}
}

TransportationTypeHandle UHLARTISubsystem::GetTransportationTypeHandle(FString TransportationTypeName)
{
	if (IsFederationExecutionValid())
	{
		return FindTransportationTypeHandleByName(TransportationTypeName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get transportation type handle failed!"));
		return TransportationTypeHandle();
	}
}

FString UHLARTISubsystem::GetTransportationTypeName(const TransportationTypeHandle& TransportationType)
{
	if (IsFederationExecutionValid())
	{
		return FindTransportationTypeNameByHandle(TransportationType);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get transportation type name failed!"));
		return FString();
	}
}

DimensionHandleSet UHLARTISubsystem::GetAvailableDimensionsForObjectClass(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		return FindDimensionHandlesByObjectClass(ObjectClass);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get dimensions for object class failed!"));
		return DimensionHandleSet();
	}
}

DimensionHandleSet UHLARTISubsystem::GetAvailableDimensionsForInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		return FindDimensionHandlesByInteractionClass(InteractionClass);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get dimensions for interaction class failed!"));
		return DimensionHandleSet();
	}
}

DimensionHandle UHLARTISubsystem::GetDimensionHandle(FString DimensionName)
{
	if (IsFederationExecutionValid())
	{
		return FindDimensionHandleByName(DimensionName);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get dimension handle failed!"));
		return DimensionHandle();
	}
}

FString UHLARTISubsystem::GetDimensionName(const DimensionHandle& Dimension)
{
	if (IsFederationExecutionValid())
	{
		return FindDimensionNameByHandle(Dimension);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get dimension name failed!"));
		return FString();
	}
}

unsigned long UHLARTISubsystem::GetDimensionUpperBound(const DimensionHandle& Dimension)
{
	if (IsFederationExecutionValid())
	{
		return FindDimensionUpperBoundByHandle(Dimension);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get dimension upper bound failed!"));
		return 0;
	}
}

DimensionHandleSet UHLARTISubsystem::GetDimensionHandleSet(const RegionHandle& Region)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCallDimensionSet([&]()
			{
				return RtiAmbassador->getDimensionHandleSet(Region);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get dimension handle set failed due to %s!"), result.result.errorMessage);
			return DimensionHandleSet();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get dimension handle set failed!"));
		return DimensionHandleSet();
	}
}

RangeBounds UHLARTISubsystem::GetRangeBounds(const RegionHandle& Region, const DimensionHandle& Dimension)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<RangeBounds>([&]()
			{
				return RtiAmbassador->getRangeBounds(Region, Dimension);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get range bounds failed due to %s!"), result.result.errorMessage);
			return RangeBounds();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get range bounds failed!"));
		return RangeBounds();
	}
}

void UHLARTISubsystem::SetRangeBounds(const RegionHandle& Region, const DimensionHandle& Dimension, const RangeBounds& Range)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setRangeBounds(Region, Dimension, Range);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set range bounds failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set range bounds failed!"));
	}
}

unsigned long UHLARTISubsystem::NormalizeServiceGroup(ServiceGroup ServiceGroup)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<unsigned long>([&]()
			{
				return RtiAmbassador->normalizeServiceGroup(ServiceGroup);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Normalize service group failed due to %s!"), result.result.errorMessage);
			return 0;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Normalize service group failed!"));
		return 0;
	}
}

unsigned long UHLARTISubsystem::NormalizeFederateHandle(const FederateHandle& Federate)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<unsigned long>([&]()
			{
				return RtiAmbassador->normalizeFederateHandle(Federate);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Normalize federate handle failed due to %s!"), result.result.errorMessage);
			return 0;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Normalize federate handle failed!"));
		return 0;
	}
}

unsigned long UHLARTISubsystem::NormalizeObjectClassHandle(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<unsigned long>([&]()
			{
				return RtiAmbassador->normalizeObjectClassHandle(ObjectClass);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Normalize object class handle failed due to %s!"), result.result.errorMessage);
			return 0;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Normalize object class handle failed!"));
		return 0;
	}
}

unsigned long UHLARTISubsystem::NormalizeInteractionClassHandle(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<unsigned long>([&]()
			{
				return RtiAmbassador->normalizeInteractionClassHandle(InteractionClass);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Normalize interaction class handle failed due to %s!"), result.result.errorMessage);
			return 0;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Normalize interaction class handle failed!"));
		return 0;
	}
}

unsigned long UHLARTISubsystem::NormalizeObjectInstanceHandle(const ObjectInstanceHandle& ObjectInstance)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<unsigned long>([&]()
			{
				return RtiAmbassador->normalizeObjectInstanceHandle(ObjectInstance);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Normalize object instance handle failed due to %s!"), result.result.errorMessage);
			return 0;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Normalize object instance handle failed!"));
		return 0;
	}
}

bool UHLARTISubsystem::GetObjectClassRelevanceAdvisorySwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getObjectClassRelevanceAdvisorySwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get object class relevance advisory switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get object class relevance advisory switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetObjectClassRelevanceAdvisorySwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setObjectClassRelevanceAdvisorySwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set object class relevance advisory switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set object class relevance advisory switch failed!"));
	}
}

bool UHLARTISubsystem::GetAttributeRelevanceAdvisorySwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getAttributeRelevanceAdvisorySwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get attribute relevance advisory switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get attribute relevance advisory switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetAttributeRelevanceAdvisorySwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setAttributeRelevanceAdvisorySwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set attribute relevance advisory switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set attribute relevance advisory switch failed!"));
	}
}

bool UHLARTISubsystem::GetAttributeScopeAdvisorySwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getAttributeScopeAdvisorySwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get attribute scope advisory switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get attribute scope advisory switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetAttributeScopeAdvisorySwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setAttributeScopeAdvisorySwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set attribute scope advisory switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set attribute scope advisory switch failed!"));
	}
}

bool UHLARTISubsystem::GetInteractionRelevanceAdvisorySwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getInteractionRelevanceAdvisorySwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get interaction relevance advisory switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get interaction relevance advisory switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetInteractionRelevanceAdvisorySwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setInteractionRelevanceAdvisorySwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set interaction relevance advisory switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set interaction relevance advisory switch failed!"));
	}
}

bool UHLARTISubsystem::GetConveyRegionDesignatorSetsSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getConveyRegionDesignatorSetsSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get convey region designator sets switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get convey region designator sets switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetConveyRegionDesignatorSetsSwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setConveyRegionDesignatorSetsSwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set convey region designator sets switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set convey region designator sets switch failed!"));
	}
}

ResignAction UHLARTISubsystem::GetAutomaticResignDirective()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ResignAction>([&]()
			{
				return RtiAmbassador->getAutomaticResignDirective();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get automatic resign directive failed due to %s!"), result.result.errorMessage);
			return ResignAction();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get automatic resign directive failed!"));
		return ResignAction();
	}
}

void UHLARTISubsystem::SetAutomaticResignDirective(ResignAction ResignAction)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setAutomaticResignDirective(ResignAction);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set automatic resign directive failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set automatic resign directive failed!"));
	}
}

bool UHLARTISubsystem::GetServiceReportingSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getServiceReportingSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get service reporting switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get service reporting switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetServiceReportingSwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setServiceReportingSwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set service reporting switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set service reporting switch failed!"));
	}
}

bool UHLARTISubsystem::GetExceptionReportingSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getExceptionReportingSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get exception reporting switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get exception reporting switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetExceptionReportingSwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setExceptionReportingSwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set exception reporting switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set exception reporting switch failed!"));
	}
}

bool UHLARTISubsystem::GetSendServiceReportsToFileSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getSendServiceReportsToFileSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get send service reports to file switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get send service reports to file switch failed!"));
		return false;
	}
}

void UHLARTISubsystem::SetSendServiceReportsToFileSwitch(bool SwitchValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->setSendServiceReportsToFileSwitch(SwitchValue);
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Set send service reports to file switch failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Set send service reports to file switch failed!"));
	}
}

bool UHLARTISubsystem::GetAutoProvideSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getAutoProvideSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get auto provide switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get auto provide switch failed!"));
		return false;
	}
}

bool UHLARTISubsystem::GetDelaySubscriptionEvaluationSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getDelaySubscriptionEvaluationSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get delay subscription evaluation switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get delay subscription evaluation switch failed!"));
		return false;
	}
}

bool UHLARTISubsystem::GetAdvisoriesUseKnownClassSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getAdvisoriesUseKnownClassSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get advisories use known class switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get advisories use known class switch failed!"));
		return false;
	}
}

bool UHLARTISubsystem::GetAllowRelaxedDDMSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getAllowRelaxedDDMSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get allow relaxed DDM switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get allow relaxed DDM switch failed!"));
		return false;
	}
}

bool UHLARTISubsystem::GetNonRegulatedGrantSwitch()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->getNonRegulatedGrantSwitch();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get non regulated grant switch failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get non regulated grant switch failed!"));
		return false;
	}
}

bool UHLARTISubsystem::EvokeCallback(double ApproximateMinimumTimeInSeconds)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->evokeCallback(ApproximateMinimumTimeInSeconds);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Evoke callback failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Evoke callback failed!"));
		return false;
	}
}

bool UHLARTISubsystem::EvokeMultipleCallbacks(double ApproximateMinimumTimeInSeconds, double ApproximateMaximumTimeInSeconds)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<bool>([&]()
			{
				return RtiAmbassador->evokeMultipleCallbacks(ApproximateMinimumTimeInSeconds, ApproximateMaximumTimeInSeconds);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Evoke multiple callbacks failed due to %s!"), result.result.errorMessage);
			return false;
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Evoke multiple callbacks failed!"));
		return false;
	}
}

void UHLARTISubsystem::EnableCallbacks()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->enableCallbacks();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Enable callbacks failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Enable callbacks failed!"));
	}
}

void UHLARTISubsystem::DisableCallbacks()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall([&]()
			{
				return RtiAmbassador->disableCallbacks();
			});

		if (!result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Disable callbacks failed due to %s!"), result.errorMessage);
		}
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Disable callbacks failed!"));
	}
}

std::unique_ptr<LogicalTimeFactory> UHLARTISubsystem::GetTimeFactory()
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<std::unique_ptr<LogicalTimeFactory>>([&]()
			{
				return RtiAmbassador->getTimeFactory();
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Get time factory failed due to %s!"), result.result.errorMessage);
			return nullptr;
		}

		return std::move(result.value);
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Get time factory failed!"));
		return nullptr;
	}
}

FederateHandle UHLARTISubsystem::DecodeFederateHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<FederateHandle>([&]()
			{
				return RtiAmbassador->decodeFederateHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode federate handle failed due to %s!"), result.result.errorMessage);
			return FederateHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode federate handle failed!"));
		return FederateHandle();
	}
}

ObjectClassHandle UHLARTISubsystem::DecodeObjectClassHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectClassHandle>([&]()
			{
				return RtiAmbassador->decodeObjectClassHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode object class handle failed due to %s!"), result.result.errorMessage);
			return ObjectClassHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode object class handle failed!"));
		return ObjectClassHandle();
	}
}

InteractionClassHandle UHLARTISubsystem::DecodeInteractionClassHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<InteractionClassHandle>([&]()
			{
				return RtiAmbassador->decodeInteractionClassHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode interaction class handle failed due to %s!"), result.result.errorMessage);
			return InteractionClassHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode interaction class handle failed!"));
		return InteractionClassHandle();
	}
}

ObjectInstanceHandle UHLARTISubsystem::DecodeObjectInstanceHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ObjectInstanceHandle>([&]()
			{
				return RtiAmbassador->decodeObjectInstanceHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode object instance handle failed due to %s!"), result.result.errorMessage);
			return ObjectInstanceHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode object instance handle failed!"));
		return ObjectInstanceHandle();
	}
}

AttributeHandle UHLARTISubsystem::DecodeAttributeHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<AttributeHandle>([&]()
			{
				return RtiAmbassador->decodeAttributeHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode attribute handle failed due to %s!"), result.result.errorMessage);
			return AttributeHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode attribute handle failed!"));
		return AttributeHandle();
	}
}

ParameterHandle UHLARTISubsystem::DecodeParameterHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<ParameterHandle>([&]()
			{
				return RtiAmbassador->decodeParameterHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode parameter handle failed due to %s!"), result.result.errorMessage);
			return ParameterHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode parameter handle failed!"));
		return ParameterHandle();
	}
}

DimensionHandle UHLARTISubsystem::DecodeDimensionHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<DimensionHandle>([&]()
			{
				return RtiAmbassador->decodeDimensionHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode dimension handle failed due to %s!"), result.result.errorMessage);
			return DimensionHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode dimension handle failed!"));
		return DimensionHandle();
	}
}

MessageRetractionHandle UHLARTISubsystem::DecodeMessageRetractionHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<MessageRetractionHandle>([&]()
			{
				return RtiAmbassador->decodeMessageRetractionHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode message retraction handle failed due to %s!"), result.result.errorMessage);
			return MessageRetractionHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode message retraction handle failed!"));
		return MessageRetractionHandle();
	}
}

RegionHandle UHLARTISubsystem::DecodeRegionHandle(const VariableLengthData& EncodedValue)
{
	if (IsFederationExecutionValid())
	{
		auto result = HLASafeCall<RegionHandle>([&]()
			{
				return RtiAmbassador->decodeRegionHandle(EncodedValue);
			});

		if (!result.result.success)
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Decode region handle failed due to %s!"), result.result.errorMessage);
			return RegionHandle();
		}

		return result.value;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Decode region handle failed!"));
		return RegionHandle();
	}
}

ObjectClassHandle UHLARTISubsystem::FindObjectClassHandleByName(FString ObjectClassName)
{
	if (IsFederationExecutionValid())
	{
		ObjectClassHandle* classHandle = ObjectClassHandlesMap.Find(ObjectClassName);

		if (classHandle == nullptr)
		{
			auto result = HLASafeCall<ObjectClassHandle>([&]()
				{
					return RtiAmbassador->getObjectClassHandle(*ObjectClassName);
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

FString UHLARTISubsystem::FindObjectClassNameByHandle(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		if (!ObjectClass.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectClassHandle passed. Failed to add new object name and class to lookup map."));
			return FString();
		}

		FString* className = ObjectClassNamesMap.Find(ObjectClass);

		if (className == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getObjectClassName(ObjectClass);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object name and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			ObjectClassNamesMap.Add(ObjectClass, result.value);

			if (!ObjectClassHandlesMap.Contains(result.value))
			{
				ObjectClassHandlesMap.Add(result.value, ObjectClass);
			}

			return result.value;
		}

		return *className;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new object name and class to lookup map."));
		return FString();
	}
}

bool UHLARTISubsystem::RemoveFromObjectClassMaps(FString ObjectClassNameToRemove)
{
	bool removed = false;
	ObjectClassHandle removedHandle;
	ObjectClassHandlesMap.RemoveAndCopyValue(ObjectClassNameToRemove, removedHandle);
	if (removedHandle.isValid())
	{
		ObjectClassNamesMap.Remove(removedHandle);
		removed = true;
	}

	return removed;
}

bool UHLARTISubsystem::RemoveFromObjectClassMaps(const ObjectClassHandle& ObjectClassHandleToRemove)
{
	bool removed = false;

	if (!ObjectClassHandleToRemove.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectClassHandle passed. Failed to remove object class handle from lookup maps."));
		return removed;
	}

	FString removedName;
	ObjectClassNamesMap.RemoveAndCopyValue(ObjectClassHandleToRemove, removedName);
	if (!removedName.IsEmpty())
	{
		ObjectClassHandlesMap.Remove(removedName);
		removed = true;
	}

	return removed;
}

ObjectClassHandle UHLARTISubsystem::FindObjectClassHandleByObjectInstance(const ObjectInstanceHandle& ObjectInstance)
{
	if (IsFederationExecutionValid())
	{
		if (!ObjectInstance.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectInstanceHandle passed. Failed to add new object instance and handle to lookup map."));
			return ObjectClassHandle();
		}

		ObjectClassHandle* classHandle = ObjectClassHandleByInstanceMap.Find(ObjectInstance);

		if (classHandle == nullptr)
		{
			auto result = HLASafeCall<ObjectClassHandle>([&]()
				{
					return RtiAmbassador->getKnownObjectClassHandle(ObjectInstance);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object instance and handle to lookup map due to %s!"), result.result.errorMessage);
				return ObjectClassHandle();
			}

			ObjectClassHandleByInstanceMap.Add(ObjectInstance, result.value);

			return result.value;
		}

		return *classHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new object instance and handle to lookup map."));
		return ObjectClassHandle();
	}
}

ObjectInstanceHandle UHLARTISubsystem::FindObjectInstanceHandleByName(FString ObjectInstanceName)
{
	if (IsFederationExecutionValid())
	{
		ObjectInstanceHandle* instanceHandle = ObjectInstanceHandlesMap.Find(ObjectInstanceName);

		if (instanceHandle == nullptr)
		{
			auto result = HLASafeCall<ObjectInstanceHandle>([&]()
				{
					return RtiAmbassador->getObjectInstanceHandle(*ObjectInstanceName);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object instance and name to lookup map due to %s!"), result.result.errorMessage);
				return ObjectInstanceHandle();
			}

			AddToAllObjectInstanceMaps(result.value, ObjectInstanceName);

			return result.value;
		}

		return *instanceHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new object instance and name to lookup map."));
		return ObjectInstanceHandle();
	}
}

FString UHLARTISubsystem::FindObjectInstanceNameByHandle(const ObjectInstanceHandle& ObjectInstance)
{
	if (IsFederationExecutionValid())
	{
		if (!ObjectInstance.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectInstanceHandle passed. Failed to add new object instance name and class to lookup map."));
			return FString();
		}

		FString* instanceName = ObjectInstanceNamesMap.Find(ObjectInstance);

		if (instanceName == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getObjectInstanceName(ObjectInstance);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object instance name and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			AddToAllObjectInstanceMaps(ObjectInstance, result.value);

			return result.value;
		}

		return *instanceName;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new object instance name and class to lookup map."));
		return FString();
	}
}

bool UHLARTISubsystem::RemoveFromAllObjectInstanceMaps(const ObjectInstanceHandle& ObjectInstance)
{
	bool removed = RemoveFromObjectClassHandleByInstanceMap(ObjectInstance);
	removed |= RemoveFromObjectInstanceMaps(ObjectInstance);

	return removed;
}

bool UHLARTISubsystem::RemoveFromAllObjectInstanceMaps(FString ObjectInstanceName)
{
	bool removed = false;
	ObjectInstanceHandle removedHandle;
	ObjectInstanceHandlesMap.RemoveAndCopyValue(ObjectInstanceName, removedHandle);
	if (removedHandle.isValid())
	{
		ObjectInstanceNamesMap.Remove(removedHandle);
		RemoveFromObjectClassHandleByInstanceMap(removedHandle);
		removed = true;
	}

	return removed;
}

void UHLARTISubsystem::AddToAllObjectInstanceMaps(const ObjectInstanceHandle& ObjectInstance, FString ObjectInstanceName)
{
	if (!ObjectInstance.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectInstance passed. Failed to add new object instance and object class lookup map."));
		return;
	}

	auto result = HLASafeCall<ObjectClassHandle>([&]()
		{
			return RtiAmbassador->getKnownObjectClassHandle(ObjectInstance);
		});

	if (!result.result.success)
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object instance and object class lookup map due to %s! Still adding to object instance and name maps."), result.result.errorMessage);
	}
	else
	{
		ObjectClassHandleByInstanceMap.Add(ObjectInstance, result.value);
	}

	ObjectInstanceHandlesMap.Add(ObjectInstanceName, ObjectInstance);
	ObjectInstanceNamesMap.Add(ObjectInstance, ObjectInstanceName);
}

void UHLARTISubsystem::AddToAllObjectInstanceMaps(const ObjectInstanceHandle& ObjectInstance, const ObjectClassHandle& ObjectClass)
{
	if (!ObjectInstance.isValid() || !ObjectClass.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid handle passed. Failed to add new object instance and name to lookup maps."));
		return;
	}

	auto result = HLASafeCallString([&]()
		{
			return RtiAmbassador->getObjectInstanceName(ObjectInstance);
		});

	if (!result.result.success)
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new object instance and name to lookup maps due to %s! Still adding to object instance and name maps."), result.result.errorMessage);
	}
	else
	{
		ObjectInstanceHandlesMap.Add(result.value, ObjectInstance);
		ObjectInstanceNamesMap.Add(ObjectInstance, result.value);
	}

	ObjectClassHandleByInstanceMap.Add(ObjectInstance, ObjectClass);
}

void UHLARTISubsystem::AddToAllObjectInstanceMaps(const ObjectInstanceHandle& ObjectInstance, const ObjectClassHandle& ObjectClass, FString ObjectInstanceName)
{
	if (!ObjectInstance.isValid() || !ObjectClass.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid handle passed. Failed to add new object instance and name to lookup maps."));
		return;
	}

	ObjectInstanceHandlesMap.Add(ObjectInstanceName, ObjectInstance);
	ObjectInstanceNamesMap.Add(ObjectInstance, ObjectInstanceName);
	ObjectClassHandleByInstanceMap.Add(ObjectInstance, ObjectClass);
}

bool UHLARTISubsystem::RemoveFromObjectInstanceMaps(const rti1516_2025::ObjectInstanceHandle& ObjectInstance)
{
	bool removed = false;

	if (!ObjectInstance.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectInstanceHandle passed. Failed to remove object instance and name from lookup map."));
		return removed;
	}

	FString removedName;
	ObjectInstanceNamesMap.RemoveAndCopyValue(ObjectInstance, removedName);
	if (!removedName.IsEmpty())
	{
		ObjectInstanceHandlesMap.Remove(removedName);
		removed = true;
	}

	return removed;
}

bool UHLARTISubsystem::RemoveFromObjectClassHandleByInstanceMap(const ObjectInstanceHandle& ObjectInstance)
{
	if (ObjectInstance.isValid())
	{
		int amountRemoved = ObjectClassHandleByInstanceMap.Remove(ObjectInstance);
		return (amountRemoved > 0);
	}

	return false;
}

AttributeHandle UHLARTISubsystem::FindAttributeHandleByName(const ObjectClassHandle& ObjectClass, FString AttributeName)
{
	if (IsFederationExecutionValid())
	{
		if (!ObjectClass.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectClassHandle passed. Failed to add new attribute and name to lookup map."));
			return AttributeHandle();
		}

		TPair<ObjectClassHandle, FString> attributeNamePair(ObjectClass, AttributeName);
		AttributeHandle* attributeHandle = AttributeHandlesMap.Find(attributeNamePair);

		if (attributeHandle == nullptr)
		{
			auto result = HLASafeCall<AttributeHandle>([&]()
				{
					return RtiAmbassador->getAttributeHandle(ObjectClass, *AttributeName);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new attribute and name to lookup map due to %s!"), result.result.errorMessage);
				return AttributeHandle();
			}

			AttributeHandlesMap.Add(attributeNamePair, result.value);

			TPair<ObjectClassHandle, AttributeHandle> attributeHandlePair(ObjectClass, result.value);
			if (!AttributeNamesMap.Contains(attributeHandlePair))
			{
				AttributeNamesMap.Add(attributeHandlePair, AttributeName);
			}

			return result.value;
		}

		return *attributeHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new attribute and name to lookup map."));
		return AttributeHandle();
	}
}

FString UHLARTISubsystem::FindAttributeNameByHandle(const ObjectClassHandle& ObjectClass, const AttributeHandle& Attribute)
{
	if (IsFederationExecutionValid())
	{
		if (!ObjectClass.isValid() || !Attribute.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid handle passed. Failed to add new attribute and class to lookup map."));
			return FString();
		}

		TPair<ObjectClassHandle, AttributeHandle> attributeHandlePair(ObjectClass, Attribute);
		FString* attributeName = AttributeNamesMap.Find(attributeHandlePair);

		if (attributeName == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getAttributeName(ObjectClass, Attribute);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new attribute and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			AttributeNamesMap.Add(attributeHandlePair, result.value);

			TPair<ObjectClassHandle, FString> attributeNamePair(ObjectClass, result.value);
			if (!AttributeHandlesMap.Contains(attributeNamePair))
			{
				AttributeHandlesMap.Add(attributeNamePair, Attribute);
			}

			return result.value;
		}

		return *attributeName;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new attribute and class to lookup map."));
		return FString();
	}
}

bool UHLARTISubsystem::RemoveFromAttributeMaps(const ObjectClassHandle& ObjectClass, FString AttributeName)
{
	bool removed = false;

	if (!ObjectClass.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectClassHandle passed. Failed to remove attribute from lookup maps."));
		return removed;
	}

	AttributeHandle removedAttributeHandle;
	TPair<ObjectClassHandle, FString> attributeNamePair(ObjectClass, AttributeName);
	AttributeHandlesMap.RemoveAndCopyValue(attributeNamePair, removedAttributeHandle);
	if (removedAttributeHandle.isValid())
	{
		TPair<ObjectClassHandle, AttributeHandle> attributeHandlePair(ObjectClass, removedAttributeHandle);
		AttributeNamesMap.Remove(attributeHandlePair);
		removed = true;
	}

	return removed;
}

bool UHLARTISubsystem::RemoveFromAttributeMaps(const ObjectClassHandle& ObjectClass, const AttributeHandle& Attribute)
{
	bool removed = false;

	if (!ObjectClass.isValid() || !Attribute.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid handle passed. Failed to remove attribute from lookup maps."));
		return removed;
	}

	FString removedAttributeName;
	TPair<ObjectClassHandle, AttributeHandle> attributeHandlePair(ObjectClass, Attribute);
	AttributeNamesMap.RemoveAndCopyValue(attributeHandlePair, removedAttributeName);
	if (!removedAttributeName.IsEmpty())
	{
		TPair<ObjectClassHandle, FString> attributeNamePair(ObjectClass, removedAttributeName);
		AttributeHandlesMap.Remove(attributeNamePair);
		removed = true;
	}

	return removed;
}

InteractionClassHandle UHLARTISubsystem::FindInteractionClassHandleByName(FString InteractionClassName)
{
	if (IsFederationExecutionValid())
	{
		InteractionClassHandle* classHandle = InteractionClassHandlesMap.Find(InteractionClassName);

		if (classHandle == nullptr)
		{
			auto result = HLASafeCall<InteractionClassHandle>([&]()
				{
					return RtiAmbassador->getInteractionClassHandle(*InteractionClassName);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new interaction class and name to lookup map due to %s!"), result.result.errorMessage);
				return InteractionClassHandle();
			}

			InteractionClassHandlesMap.Add(InteractionClassName, result.value);

			if (!InteractionClassNamesMap.Contains(result.value))
			{
				InteractionClassNamesMap.Add(result.value, InteractionClassName);
			}

			return result.value;
		}

		return *classHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new interaction class and name to lookup map."));
		return InteractionClassHandle();
	}
}

FString UHLARTISubsystem::FindInteractionClassNameByHandle(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		if (!InteractionClass.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid InteractionClassHandle passed. Failed to add new interaction name and class to lookup map."));
			return FString();
		}

		FString* className = InteractionClassNamesMap.Find(InteractionClass);

		if (className == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getInteractionClassName(InteractionClass);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new interaction name and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			InteractionClassNamesMap.Add(InteractionClass, result.value);

			if (!InteractionClassHandlesMap.Contains(result.value))
			{
				InteractionClassHandlesMap.Add(result.value, InteractionClass);
			}

			return result.value;
		}

		return *className;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new interaction name and class to lookup map."));
		return FString();
	}
}

bool UHLARTISubsystem::RemoveFromInteractionClassMaps(FString InteractionClassName)
{
	bool removed = false;
	InteractionClassHandle removedHandle;
	InteractionClassHandlesMap.RemoveAndCopyValue(InteractionClassName, removedHandle);
	if (removedHandle.isValid())
	{
		InteractionClassNamesMap.Remove(removedHandle);
		removed = true;
	}

	return removed;
}

bool UHLARTISubsystem::RemoveFromInteractionClassMaps(const InteractionClassHandle& InteractionClass)
{
	bool removed = false;

	if (!InteractionClass.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid InteractionClassHandle passed. Failed to remove interaction class and name from lookup map."));
		return removed;
	}

	FString removedName;
	InteractionClassNamesMap.RemoveAndCopyValue(InteractionClass, removedName);
	if (!removedName.IsEmpty())
	{
		InteractionClassHandlesMap.Remove(removedName);
		removed = true;
	}

	return removed;
}

ParameterHandle UHLARTISubsystem::FindParameterHandleByName(const InteractionClassHandle& InteractionClass, FString ParameterName)
{
	if (IsFederationExecutionValid())
	{
		if (!InteractionClass.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid InteractionClassHandle passed. Failed to add new parameter and name to lookup map."));
			return ParameterHandle();
		}

		TPair<InteractionClassHandle, FString> parameterNamePair(InteractionClass, ParameterName);
		ParameterHandle* parameterHandle = ParameterHandlesMap.Find(parameterNamePair);

		if (parameterHandle == nullptr)
		{
			auto result = HLASafeCall<ParameterHandle>([&]()
				{
					return RtiAmbassador->getParameterHandle(InteractionClass, *ParameterName);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new parameter and name to lookup map due to %s!"), result.result.errorMessage);
				return ParameterHandle();
			}

			ParameterHandlesMap.Add(parameterNamePair, result.value);

			TPair<InteractionClassHandle, ParameterHandle> parameterHandlePair(InteractionClass, result.value);
			if (!ParameterNamesMap.Contains(parameterHandlePair))
			{
				ParameterNamesMap.Add(parameterHandlePair, ParameterName);
			}

			return result.value;
		}

		return *parameterHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new parameter and name to lookup map."));
		return ParameterHandle();
	}
}

FString UHLARTISubsystem::FindParameterNameByHandle(const InteractionClassHandle& InteractionClass, const ParameterHandle& Parameter)
{
	if (IsFederationExecutionValid())
	{
		if (!InteractionClass.isValid() || !Parameter.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid handle passed. Failed to add new parameter and class to lookup map."));
			return FString();
		}

		TPair<InteractionClassHandle, ParameterHandle> parameterHandlePair(InteractionClass, Parameter);
		FString* parameterName = ParameterNamesMap.Find(parameterHandlePair);

		if (parameterName == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getParameterName(InteractionClass, Parameter);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new parameter and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			ParameterNamesMap.Add(parameterHandlePair, result.value);

			TPair<InteractionClassHandle, FString> parameterNamePair(InteractionClass, result.value);
			if (!ParameterHandlesMap.Contains(parameterNamePair))
			{
				ParameterHandlesMap.Add(parameterNamePair, Parameter);
			}

			return result.value;
		}

		return *parameterName;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new parameter and class to lookup map."));
		return FString();
	}
}

bool UHLARTISubsystem::RemoveFromParameterMaps(const InteractionClassHandle& InteractionClass, FString ParameterName)
{
	bool removed = false;

	if (!InteractionClass.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid InteractionClassHandle passed. Failed to remove parameter from lookup maps."));
		return removed;
	}

	ParameterHandle removedHandle;
	TPair<InteractionClassHandle, FString> parameterNamePair(InteractionClass, ParameterName);
	ParameterHandlesMap.RemoveAndCopyValue(parameterNamePair, removedHandle);
	if (removedHandle.isValid())
	{
		TPair<InteractionClassHandle, ParameterHandle> parameterHandlePair(InteractionClass, removedHandle);
		ParameterNamesMap.Remove(parameterHandlePair);
		removed = true;
	}

	return removed;
}

bool UHLARTISubsystem::RemoveFromParameterMaps(const InteractionClassHandle& InteractionClass, const ParameterHandle& Parameter)
{
	bool removed = false;

	if (!InteractionClass.isValid() || !Parameter.isValid())
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Invalid handle passed. Failed to remove parameter from lookup maps."));
		return removed;
	}

	FString removedName;
	TPair<InteractionClassHandle, ParameterHandle> parameterHandlePair(InteractionClass, Parameter);
	ParameterNamesMap.RemoveAndCopyValue(parameterHandlePair, removedName);
	if (!removedName.IsEmpty())
	{
		TPair<InteractionClassHandle, FString> parameterNamePair(InteractionClass, removedName);
		ParameterHandlesMap.Remove(parameterNamePair);
		removed = true;
	}

	return removed;
}

OrderType UHLARTISubsystem::FindOrderTypeByName(FString OrderTypeName)
{
	if (IsFederationExecutionValid())
	{
		OrderType* orderType = OrderTypeHandlesMap.Find(OrderTypeName);

		if (orderType == nullptr)
		{
			auto result = HLASafeCall<OrderType>([&]()
				{
					return RtiAmbassador->getOrderType(*OrderTypeName);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new order type and name to lookup map due to %s!"), result.result.errorMessage);
				return OrderType();
			}

			OrderTypeHandlesMap.Add(OrderTypeName, result.value);

			if (!OrderTypeNamesMap.Contains(result.value))
			{
				OrderTypeNamesMap.Add(result.value, OrderTypeName);
			}

			return result.value;
		}

		return *orderType;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new order type and name to lookup map."));
		return OrderType();
	}
}

FString UHLARTISubsystem::FindOrderTypeNameByHandle(OrderType OrderTypeHandle)
{
	if (IsFederationExecutionValid())
	{
		FString* orderTypeName = OrderTypeNamesMap.Find(OrderTypeHandle);

		if (orderTypeName == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getOrderName(OrderTypeHandle);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new order name and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			OrderTypeNamesMap.Add(OrderTypeHandle, result.value);

			if (!OrderTypeHandlesMap.Contains(result.value))
			{
				OrderTypeHandlesMap.Add(result.value, OrderTypeHandle);
			}

			return result.value;
		}

		return *orderTypeName;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new order name and class to lookup map."));
		return FString();
	}
}

TransportationTypeHandle UHLARTISubsystem::FindTransportationTypeHandleByName(FString TransportationTypeName)
{
	if (IsFederationExecutionValid())
	{
		TransportationTypeHandle* transportationHandle = TransportationTypeHandlesMap.Find(TransportationTypeName);

		if (transportationHandle == nullptr)
		{
			auto result = HLASafeCall<TransportationTypeHandle>([&]()
				{
					return RtiAmbassador->getTransportationTypeHandle(*TransportationTypeName);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new transportation type and name to lookup map due to %s!"), result.result.errorMessage);
				return TransportationTypeHandle();
			}

			TransportationTypeHandlesMap.Add(TransportationTypeName, result.value);

			if (!TransportationTypeNamesMap.Contains(result.value))
			{
				TransportationTypeNamesMap.Add(result.value, TransportationTypeName);
			}

			return result.value;
		}

		return *transportationHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new transportation type and name to lookup map."));
		return TransportationTypeHandle();
	}
}

FString UHLARTISubsystem::FindTransportationTypeNameByHandle(const TransportationTypeHandle& TransportationType)
{
	if (IsFederationExecutionValid())
	{
		if (!TransportationType.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid TransportationTypeHandle passed. Failed to add new transportation name and class to lookup map."));
			return FString();
		}

		FString* transportationName = TransportationTypeNamesMap.Find(TransportationType);

		if (transportationName == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getTransportationTypeName(TransportationType);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new transportation name and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			TransportationTypeNamesMap.Add(TransportationType, result.value);

			if (!TransportationTypeHandlesMap.Contains(result.value))
			{
				TransportationTypeHandlesMap.Add(result.value, TransportationType);
			}

			return result.value;
		}

		return *transportationName;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new transportation name and class to lookup map."));
		return FString();
	}
}

DimensionHandleSet UHLARTISubsystem::FindDimensionHandlesByObjectClass(const ObjectClassHandle& ObjectClass)
{
	if (IsFederationExecutionValid())
	{
		if (!ObjectClass.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid ObjectClassHandle passed. Failed to add new dimension set for object class to lookup map."));
			return DimensionHandleSet();
		}

		DimensionHandleSet* dimensionHandle = ObjectDimensionHandlesMap.Find(ObjectClass);

		if (dimensionHandle == nullptr)
		{
			auto result = HLASafeCallDimensionSet([&]()
				{
					return RtiAmbassador->getAvailableDimensionsForObjectClass(ObjectClass);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new dimension set for object class to lookup map due to %s!"), result.result.errorMessage);
				return DimensionHandleSet();
			}

			ObjectDimensionHandlesMap.Add(ObjectClass, result.value);

			return result.value;
		}

		return *dimensionHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new dimension set for object class to lookup map."));
		return DimensionHandleSet();
	}
}

DimensionHandleSet UHLARTISubsystem::FindDimensionHandlesByInteractionClass(const InteractionClassHandle& InteractionClass)
{
	if (IsFederationExecutionValid())
	{
		if (!InteractionClass.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid InteractionClassHandle passed. Failed to add new dimension set for interaction class to lookup map."));
			return DimensionHandleSet();
		}

		DimensionHandleSet* dimensionHandle = InteractionDimensionHandlesMap.Find(InteractionClass);

		if (dimensionHandle == nullptr)
		{
			auto result = HLASafeCallDimensionSet([&]()
				{
					return RtiAmbassador->getAvailableDimensionsForInteractionClass(InteractionClass);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new dimension set for interaction class to lookup map due to %s!"), result.result.errorMessage);
				return DimensionHandleSet();
			}

			InteractionDimensionHandlesMap.Add(InteractionClass, result.value);

			return result.value;
		}

		return *dimensionHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new dimension set for interaction class to lookup map."));
		return DimensionHandleSet();
	}
}

unsigned long UHLARTISubsystem::FindDimensionUpperBoundByHandle(const DimensionHandle& Dimension)
{
	if (IsFederationExecutionValid())
	{
		if (!Dimension.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid DimensionHandle passed. Failed to add new dimension handle and upper bound to lookup map."));
			return 0;
		}

		unsigned long* upperBound = DimensionUpperBoundMap.Find(Dimension);

		if (upperBound == nullptr)
		{
			auto result = HLASafeCall<unsigned long>([&]()
				{
					return RtiAmbassador->getDimensionUpperBound(Dimension);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new dimension handle and upper bound to lookup map due to %s!"), result.result.errorMessage);
				return 0;
			}

			DimensionUpperBoundMap.Add(Dimension, result.value);

			return result.value;
		}

		return *upperBound;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new dimension handle and upper bound to lookup map."));
		return 0;
	}
}

DimensionHandle UHLARTISubsystem::FindDimensionHandleByName(FString DimensionName)
{
	if (IsFederationExecutionValid())
	{
		DimensionHandle* dimensionHandle = DimensionHandlesMap.Find(DimensionName);

		if (dimensionHandle == nullptr)
		{
			auto result = HLASafeCall<DimensionHandle>([&]()
				{
					return RtiAmbassador->getDimensionHandle(*DimensionName);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new dimension and name to lookup map due to %s!"), result.result.errorMessage);
				return DimensionHandle();
			}

			DimensionHandlesMap.Add(DimensionName, result.value);

			if (!DimensionNamesMap.Contains(result.value))
			{
				DimensionNamesMap.Add(result.value, DimensionName);
			}

			return result.value;
		}

		return *dimensionHandle;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new dimension and name to lookup map."));
		return DimensionHandle();
	}
}

FString UHLARTISubsystem::FindDimensionNameByHandle(const DimensionHandle& Dimension)
{
	if (IsFederationExecutionValid())
	{
		if (!Dimension.isValid())
		{
			UE_LOG(LogRTISubsystem, Error, TEXT("Invalid DimensionHandle passed. Failed to add new dimension name and class to lookup map due."));
			return FString();
		}

		FString* dimensionName = DimensionNamesMap.Find(Dimension);

		if (dimensionName == nullptr)
		{
			auto result = HLASafeCallString([&]()
				{
					return RtiAmbassador->getDimensionName(Dimension);
				});

			if (!result.result.success)
			{
				UE_LOG(LogRTISubsystem, Error, TEXT("Failed to add new dimension name and class to lookup map due to %s!"), result.result.errorMessage);
				return FString();
			}

			DimensionNamesMap.Add(Dimension, result.value);

			if (!DimensionHandlesMap.Contains(result.value))
			{
				DimensionHandlesMap.Add(result.value, Dimension);
			}

			return result.value;
		}

		return *dimensionName;
	}
	else
	{
		UE_LOG(LogRTISubsystem, Error, TEXT("Federation execution is invalid. Failed to add new dimension name and class to lookup map."));
		return FString();
	}
}