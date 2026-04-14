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

	if (!RtiAmbassador && RtiConnected)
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
	return RtiAmbassador && RtiConnected;
}

bool UHLARTISubsystem::ConnectRTI(TSharedPtr<FederateAmbassador> FedAmbassador, RtiConfiguration Configuration)
{
	if (RtiAmbassador && !RtiConnected)
	{
		TWeakObjectPtr<UHLARTISubsystem> weakThis = this;

		//Create copies of variables for thread safety
		Async(EAsyncExecution::Thread, [weakThis, localRtiAmb = RtiAmbassador, localFedAmb = FedAmbassador, localConfig = Configuration]()
			{
				try
				{
					ConfigurationResult connectionResult = localRtiAmb->connect(*localFedAmb, HLA_IMMEDIATE, localConfig);

					//Verify we're still valid
					if (!weakThis.IsValid())
					{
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
				}
				catch ([[maybe_unused]] const Exception& ex)
				{
					//TODO: Fix the crash surrounding the use of Exception members. Seems to be an issue with the heap memory getting created by the DLL and then deleted here which throws errors...
					//A fundamentally unsafe exception ABI design (STL return-by-value across module boundary)
					//Doesn't always crash. The use of ex.what() or ex.name() cause it and it doesn't seem to matter how they're stored/used. Any use of them causes the crash upon the exit of the catch statement
					//UE_LOG(LogRTISubsystem, Error, TEXT("Failed to connect to RTI due to: %s"), *FString(ex.what().c_str()));

					UE_LOG(LogRTISubsystem, Error, TEXT("Failed to connect to RTI!"));
				}
			});
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRTISubsystem, Error, TEXT("HLA RtiAmbassador did not get properly created. Connect RTI failed!"));
	}

	return RtiConnected;
}

void UHLARTISubsystem::DisconnectRTI()
{
	if (IsRTIValidAndConnected())
	{
		ObjectClassHandlesMap.Empty();
		ObjectClassNamesMap.Empty();
		ResignFederationExecution();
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
	if (RtiAmbassador && !JoinedExecution)
	{
		std::vector<std::wstring> fomModulesOut;
		for (FString fomModule : FomModules)
		{
			fomModulesOut.push_back(std::wstring(*fomModule));
		}

		try
		{
			RtiAmbassador->createFederationExecution(std::wstring(*FederationName), fomModulesOut, std::wstring(*LogicalTimeImplementationName));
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
	if (RtiAmbassador && !JoinedExecution)
	{
		std::vector<std::wstring> additionalFomModulesOut;
		for (FString fomModule : AdditionalFomModules)
		{
			additionalFomModulesOut.push_back(std::wstring(*fomModule));
		}

		try
		{
			RtiAmbassador->joinFederationExecution(std::wstring(*FederateName), std::wstring(*FederateType), std::wstring(*FederationName), additionalFomModulesOut);

			JoinedExecution = true;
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

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, VariableLengthData const& UserSuppliedTag)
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

void UHLARTISubsystem::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, VariableLengthData const& userSuppliedTag, FederateHandleSet const& SynchronizationSet)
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

void UHLARTISubsystem::RequestFederationSave(FString Label, LogicalTime const& Time)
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

void UHLARTISubsystem::PublishObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes)
{
}

void UHLARTISubsystem::UnpublishObjectClass(ObjectClassHandle const& ObjectClass)
{
}

void UHLARTISubsystem::UnpublishObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes)
{
}

void UHLARTISubsystem::PublishInteractionClass(InteractionClassHandle const& InteractionClass)
{
}

void UHLARTISubsystem::UnpublishInteractionClass(InteractionClassHandle const& InteractionClass)
{
}

void UHLARTISubsystem::PublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses)
{
}

void UHLARTISubsystem::UnpublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass)
{
}

void UHLARTISubsystem::UnpublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses)
{
}

void UHLARTISubsystem::SubscribeObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, bool Active, FString UpdateRateDesignator)
{
}

void UHLARTISubsystem::UnsubscribeObjectClass(ObjectClassHandle const& ObjectClass)
{
}

void UHLARTISubsystem::UnsubscribeObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes)
{
}

void UHLARTISubsystem::SubscribeInteractionClass(InteractionClassHandle const& InteractionClass, bool Active)
{
}

void UHLARTISubsystem::UnsubscribeInteractionClass(InteractionClassHandle const& InteractionClass)
{
}

void UHLARTISubsystem::SubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses, bool Universally)
{
}

void UHLARTISubsystem::UnsubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass)
{
}

void UHLARTISubsystem::UnsubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses)
{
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

//ObjectInstanceHandle UHlaRtiSubsystem::RegisterObjectInstance(ObjectClassHandle const& ObjectClass)
//{
//	if (IsRTIValidAndConnected())
//	{
//		return RtiAmbassador->registerObjectInstance(ObjectClass);
//	}
//	else
//	{
//		//RtiAmbassador did not get created
//		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
//		throw NotConnected(std::wstring(L"RTI not connected"));
//	}
//}
//
//ObjectInstanceHandle UHlaRtiSubsystem::RegisterObjectInstance(ObjectClassHandle const& ObjectClass, FString ObjectInstanceName)
//{
//	if (IsRTIValidAndConnected())
//	{
//		return RtiAmbassador->registerObjectInstance(ObjectClass, std::wstring(*ObjectInstanceName));
//	}
//	else
//	{
//		//RtiAmbassador did not get created
//		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
//		throw NotConnected(std::wstring(L"RTI not connected"));
//	}
//}

void UHLARTISubsystem::UpdateAttributeValues(ObjectInstanceHandle const& ObjectInstance, AttributeHandleValueMap const& AttributeValues, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UHLARTISubsystem::UpdateAttributeValues(ObjectInstanceHandle const& ObjectInstance, AttributeHandleValueMap const& AttributeValues, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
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

void UHLARTISubsystem::SendInteraction(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UHLARTISubsystem::SendInteraction(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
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

void UHLARTISubsystem::SendDirectedInteraction(InteractionClassHandle const& InteractionClass, ObjectInstanceHandle const& ObjectInstance, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UHLARTISubsystem::SendDirectedInteraction(InteractionClassHandle const& InteractionClass, ObjectInstanceHandle const& ObjectInstance, ParameterHandleValueMap const& ParameterValues,
	VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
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

void UHLARTISubsystem::DeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance, VariableLengthData const& UserSuppliedTag)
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

MessageRetractionHandle UHLARTISubsystem::DeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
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

void UHLARTISubsystem::LocalDeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance)
{
}

void UHLARTISubsystem::RequestAttributeValueUpdate(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::RequestAttributeValueUpdate(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::RequestAttributeTransportationTypeChange(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, TransportationTypeHandle const& TransportationType)
{
}

void UHLARTISubsystem::ChangeDefaultAttributeTransportationType(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, TransportationTypeHandle const& TransportationType)
{
}

void UHLARTISubsystem::QueryAttributeTransportationType(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute)
{
}

void UHLARTISubsystem::RequestInteractionTransportationTypeChange(InteractionClassHandle const& InteractionClass, TransportationTypeHandle const& TransportationType)
{
}

void UHLARTISubsystem::QueryInteractionTransportationType(FederateHandle const& Federate, InteractionClassHandle const& InteractionClass)
{
}

void UHLARTISubsystem::UnconditionalAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::NegotiatedAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::ConfirmDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& confirmedAttributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipAcquisition(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& desiredAttributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipAcquisitionIfAvailable(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& desiredAttributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipReleaseDenied(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UHLARTISubsystem::AttributeOwnershipDivestitureIfWanted(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag, AttributeHandleSet& divestedAttributes)
{
}

void UHLARTISubsystem::CancelNegotiatedAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes)
{
}

void UHLARTISubsystem::CancelAttributeOwnershipAcquisition(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes)
{
}

void UHLARTISubsystem::QueryAttributeOwnership(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes)
{
}

bool UHLARTISubsystem::IsAttributeOwnedByFederate(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute)
{
	return false;
}

void UHLARTISubsystem::EnableTimeRegulation(LogicalTimeInterval const& Lookahead)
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

void UHLARTISubsystem::TimeAdvanceRequest(LogicalTime const& Time)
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

void UHLARTISubsystem::TimeAdvanceRequestAvailable(LogicalTime const& Time)
{
}

void UHLARTISubsystem::NextMessageRequest(LogicalTime const& Time)
{
}

void UHLARTISubsystem::NextMessageRequestAvailable(LogicalTime const& Time)
{
}

void UHLARTISubsystem::FlushQueueRequest(LogicalTime const& Time)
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

void UHLARTISubsystem::ModifyLookahead(LogicalTimeInterval const& Lookahead)
{
}

void UHLARTISubsystem::QueryLookahead(LogicalTimeInterval& interval)
{
}

void UHLARTISubsystem::Retract(MessageRetractionHandle const& retraction)
{
}

void UHLARTISubsystem::ChangeAttributeOrderType(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, OrderType OrderType)
{
}

void UHLARTISubsystem::ChangeDefaultAttributeOrderType(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, OrderType OrderType)
{
}

void UHLARTISubsystem::ChangeInteractionOrderType(InteractionClassHandle const& InteractionClass, OrderType OrderType)
{
}

RegionHandle UHLARTISubsystem::CreateRegion(DimensionHandleSet const& Dimensions)
{
	return RegionHandle();
}

void UHLARTISubsystem::CommitRegionModifications(RegionHandleSet const& Regions)
{
}

void UHLARTISubsystem::DeleteRegion(RegionHandle const& Region)
{
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
	return ObjectInstanceHandle();
}

ObjectInstanceHandle UHLARTISubsystem::RegisterObjectInstanceWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, FString ObjectInstanceName)
{
	return ObjectInstanceHandle();
}

void UHLARTISubsystem::AssociateRegionsForUpdates(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
}

void UHLARTISubsystem::UnassociateRegionsForUpdates(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
}

void UHLARTISubsystem::SubscribeObjectClassAttributesWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, bool Active, FString UpdateRateDesignator)
{
}

void UHLARTISubsystem::UnsubscribeObjectClassAttributesWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
}

void UHLARTISubsystem::SubscribeInteractionClassWithRegions(InteractionClassHandle const& InteractionClass, RegionHandleSet const& Regions, bool Active)
{
}

void UHLARTISubsystem::UnsubscribeInteractionClassWithRegions(InteractionClassHandle const& InteractionClass, RegionHandleSet const& Regions)
{
}

void UHLARTISubsystem::SendInteractionWithRegions(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, RegionHandleSet const& Regions, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UHLARTISubsystem::SendInteractionWithRegions(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, RegionHandleSet const& Regions,
	VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
{
	return MessageRetractionHandle();
}

void UHLARTISubsystem::RequestAttributeValueUpdateWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, VariableLengthData const& UserSuppliedTag)
{
}

FederateHandle UHLARTISubsystem::GetFederateHandle(FString FederateName)
{
	return FederateHandle();
}

FString UHLARTISubsystem::GetFederateName(FederateHandle const& Federate)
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

FString UHLARTISubsystem::GetObjectClassName(ObjectClassHandle const& ObjectClass)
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

ObjectClassHandle UHLARTISubsystem::GetKnownObjectClassHandle(ObjectInstanceHandle const& ObjectInstance)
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

FString UHLARTISubsystem::GetObjectInstanceName(ObjectInstanceHandle const& ObjectInstance)
{
	return FString();
}

AttributeHandle UHLARTISubsystem::GetAttributeHandle(ObjectClassHandle const& ObjectClass, FString AttributeName)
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

FString UHLARTISubsystem::GetAttributeName(ObjectClassHandle const& ObjectClass, AttributeHandle const& Attribute)
{
	return FString();
}

double UHLARTISubsystem::GetUpdateRateValue(FString UpdateRateDesignator)
{
	return 0.0;
}

double UHLARTISubsystem::GetUpdateRateValueForAttribute(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute)
{
	return 0.0;
}

InteractionClassHandle UHLARTISubsystem::GetInteractionClassHandle(FString InteractionClassName)
{
	return InteractionClassHandle();
}

FString UHLARTISubsystem::GetInteractionClassName(InteractionClassHandle const& InteractionClass)
{
	return FString();
}

ParameterHandle UHLARTISubsystem::GetParameterHandle(InteractionClassHandle const& InteractionClass, FString ParameterName)
{
	return ParameterHandle();
}

FString UHLARTISubsystem::GetParameterName(InteractionClassHandle const& InteractionClass, ParameterHandle const& Parameter)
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

FString UHLARTISubsystem::GetTransportationTypeName(TransportationTypeHandle const& TransportationType)
{
	return FString();
}

DimensionHandleSet UHLARTISubsystem::GetAvailableDimensionsForObjectClass(ObjectClassHandle const& ObjectClass)
{
	return DimensionHandleSet();
}

DimensionHandleSet UHLARTISubsystem::GetAvailableDimensionsForInteractionClass(InteractionClassHandle const& InteractionClass)
{
	return DimensionHandleSet();
}

DimensionHandle UHLARTISubsystem::GetDimensionHandle(FString DimensionName)
{
	return DimensionHandle();
}

FString UHLARTISubsystem::GetDimensionName(DimensionHandle const& Dimension)
{
	return FString();
}

unsigned long UHLARTISubsystem::GetDimensionUpperBound(DimensionHandle const& Dimension)
{
	return 0;
}

DimensionHandleSet UHLARTISubsystem::GetDimensionHandleSet(RegionHandle const& Region)
{
	return DimensionHandleSet();
}

RangeBounds UHLARTISubsystem::GetRangeBounds(RegionHandle const& Region, DimensionHandle const& Dimension)
{
	return RangeBounds();
}

void UHLARTISubsystem::SetRangeBounds(RegionHandle const& Region, DimensionHandle const& Dimension, RangeBounds const& RangeBounds)
{
}

unsigned long UHLARTISubsystem::NormalizeServiceGroup(ServiceGroup ServiceGroup)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeFederateHandle(FederateHandle const& Federate)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeObjectClassHandle(ObjectClassHandle const& ObjectClass)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeInteractionClassHandle(InteractionClassHandle const& InteractionClass)
{
	return 0;
}

unsigned long UHLARTISubsystem::NormalizeObjectInstanceHandle(ObjectInstanceHandle const& ObjectInstance)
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

FederateHandle UHLARTISubsystem::DecodeFederateHandle(VariableLengthData const& EncodedValue)
{
	return FederateHandle();
}

ObjectClassHandle UHLARTISubsystem::DecodeObjectClassHandle(VariableLengthData const& EncodedValue)
{
	return ObjectClassHandle();
}

InteractionClassHandle UHLARTISubsystem::DecodeInteractionClassHandle(VariableLengthData const& EncodedValue)
{
	return InteractionClassHandle();
}

ObjectInstanceHandle UHLARTISubsystem::DecodeObjectInstanceHandle(VariableLengthData const& EncodedValue)
{
	return ObjectInstanceHandle();
}

AttributeHandle UHLARTISubsystem::DecodeAttributeHandle(VariableLengthData const& EncodedValue)
{
	return AttributeHandle();
}

ParameterHandle UHLARTISubsystem::DecodeParameterHandle(VariableLengthData const& EncodedValue)
{
	return ParameterHandle();
}

DimensionHandle UHLARTISubsystem::DecodeDimensionHandle(VariableLengthData const& EncodedValue)
{
	return DimensionHandle();
}

MessageRetractionHandle UHLARTISubsystem::DecodeMessageRetractionHandle(VariableLengthData const& EncodedValue)
{
	return MessageRetractionHandle();
}

RegionHandle UHLARTISubsystem::DecodeRegionHandle(VariableLengthData const& EncodedValue)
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

				if (!ObjectClassNamesMap.Contains(&newClassHandle))
				{
					ObjectClassNamesMap.Add(&newClassHandle, ObjectClassName);
				}

				return newClassHandle;
			}
			//TODO: Fix the use of Exception class members causing a crash and make log statement print additional details
			catch ([[maybe_unused]] const Exception& ex)
			{
				//UE_LOG(LogRTISubsystem, Warning, TEXT("Failed to add new object name and class to lookup map due to %s."), *FString(ex.what().c_str()));
				UE_LOG(LogRTISubsystem, Warning, TEXT("Failed to add new object name and class to lookup map."));
				return ObjectClassHandle();
			}
		}

		return *classHandle;
	}
	else
	{
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}

FString UHLARTISubsystem::FindOrAddObjectClassName(rti1516_2025::ObjectClassHandle ObjectClassHandle)
{
	if (IsRTIValidAndConnected())
	{
		FString* className = ObjectClassNamesMap.Find(&ObjectClassHandle);

		if (className == nullptr)
		{
			try
			{
				FString newClassName = FString(RtiAmbassador->getObjectClassName(ObjectClassHandle).c_str());
				ObjectClassNamesMap.Add(&ObjectClassHandle, newClassName);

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
		throw NotConnected(std::wstring(L"RTI not connected"));
	}
}
