// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/GRILL_RTIambassador.h"

#include <RTI/RTIambassadorFactory.h>

DEFINE_LOG_CATEGORY(LogRtiAmbassador);

void UGRILL_RTIambassador::Initialize(FSubsystemCollectionBase& Collection)
{
	RTIambassadorFactory factory;
	rtiAmbassador = std::move(factory.createRTIambassador());

	if (!rtiAmbassador && rtiConnected)
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created!"));
	}

	Super::Initialize(Collection);
}

void UGRILL_RTIambassador::Deinitialize()
{
	DisconnectRTI();

	Super::Deinitialize();
}

void UGRILL_RTIambassador::ConnectRTI()
{
	if (rtiAmbassador && !rtiConnected)
	{
		rtiAmbassador->connect(UGRILL_FederateAmbassador, HLA_IMMEDIATE);
		rtiConnected = true;
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Connect RTI failed!"));
	}
}

//void UGRILL_RTIambassador::ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel)
//{
//	if (rtiAmbassador && rtiConnected)
//	{
//		//rtiAmbassador->connect(FederateAmbassador, CallbackModel);
//	}
//	else
//	{
//		//RtiAmbassador did not get created
//		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Connect RTI failed!"));
//	}
//}
//
//void UGRILL_RTIambassador::ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel, RtiConfiguration const& Configuration)
//{
//}
//
//void UGRILL_RTIambassador::ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel, Credentials const& Credentials)
//{
//}
//
//void UGRILL_RTIambassador::ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel, RtiConfiguration const& Configuration, Credentials const& Credentials)
//{
//}

void UGRILL_RTIambassador::DisconnectRTI()
{
	if (rtiAmbassador && rtiConnected)
	{
		ResignFederationExecution();
		DestroyFederationExecution(JoinedFederateExecutions);
		rtiAmbassador->disconnect();
		rtiAmbassador.reset();

		rtiConnected = false;
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Disconnect RTI failed!"));
	}
}

//void UGRILL_RTIambassador::CreateFederationExecution(FString FederationName, FString FomModule, FString LogicalTimeImplementationName)
//{
//}

void UGRILL_RTIambassador::CreateOrJoinFederationExecution(FString FederationName, FString FederateType, FString FederateName, TArray<FString> FomModules, FString LogicalTimeImplementationName)
{
	if (rtiAmbassador && rtiConnected)
	{
		std::vector<std::wstring> fomModulesOut;
		for (FString fomModule : FomModules)
		{
			fomModulesOut.push_back(std::wstring(*fomModule));
		}

		try
		{
			rtiAmbassador->createFederationExecution(std::wstring(*FederationName), fomModulesOut, std::wstring(*LogicalTimeImplementationName));
		}
		catch (FederationExecutionAlreadyExists execExists)
		{
			JoinFederationExecution(FederateType, FederationName, FomModules);
		}
		catch (const Exception& ex)
		{
			UE_LOG(LogRtiAmbassador, Error, TEXT("Create federation execution failed due to %s!"), *FString(ex.what().c_str()));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Create or join federation execution failed!"));
	}
}

void UGRILL_RTIambassador::CreateFederationExecutionWithMIM(FString FederationName, TArray<FString> FomModules, FString MimModule, FString LogicalTimeImplementationName)
{
}

void UGRILL_RTIambassador::DestroyFederationExecution(FString FederationName)
{
	if (rtiAmbassador && rtiConnected)
	{
		try
		{
			rtiAmbassador->destroyFederationExecution(std::wstring(*FederationName));
		}
		catch (const Exception& ex)
		{
			UE_LOG(LogRtiAmbassador, Error, TEXT("Destroy federation execution failed due to %s!"), *FString(ex.what().c_str()));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Destroy federation execution failed!"));
	}
}

void UGRILL_RTIambassador::ListFederationExecutions()
{
}

void UGRILL_RTIambassador::ListFederationExecutionMembers(FString FederationName)
{
}

void UGRILL_RTIambassador::JoinFederationExecution(FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules)
{
	if (rtiAmbassador && rtiConnected)
	{
		std::vector<std::wstring> additionalFomModulesOut;
		for (FString fomModule : AdditionalFomModules)
		{
			additionalFomModulesOut.push_back(std::wstring(*fomModule));
		}

		try
		{
			rtiAmbassador->joinFederationExecution(std::wstring(*FederateType), std::wstring(*FederationName), additionalFomModulesOut);
		}
		catch (const Exception& ex)
		{
			UE_LOG(LogRtiAmbassador, Error, TEXT("Join federation execution failed due to %s!"), *FString(ex.what().c_str()));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Join federation execution failed!"));
	}
}

//void UGRILL_RTIambassador::JoinFederationExecution(FString FederateName, FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules)
//{
//}

void UGRILL_RTIambassador::ResignFederationExecution()
{
	if (rtiAmbassador && rtiConnected)
	{
		try
		{
			rtiAmbassador->resignFederationExecution(CANCEL_THEN_DELETE_THEN_DIVEST);
		}
		catch (const Exception& ex)
		{
			UE_LOG(LogRtiAmbassador, Error, TEXT("Resign federation execution failed due to %s!"), *FString(ex.what().c_str()));
		}
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Resign federation execution failed!"));
	}
}

//void UGRILL_RTIambassador::ResignFederationExecution(EResignAction resignAction)
//{
//	if (rtiAmbassador && rtiConnected)
//	{
//		rtiAmbassador->resignFederationExecution((ResignAction) resignAction);
//	}
//	else
//	{
//		//RtiAmbassador did not get created
//		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Resign federation execution failed!"));
//	}
//}

void UGRILL_RTIambassador::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, VariableLengthData const& UserSuppliedTag)
{
	if (rtiAmbassador && rtiConnected)
	{
		rtiAmbassador->registerFederationSynchronizationPoint(std::wstring(*SynchronizationPointLabel), UserSuppliedTag);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Register federation synchronization point failed!"));
	}
}

void UGRILL_RTIambassador::RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, VariableLengthData const& userSuppliedTag, FederateHandleSet const& SynchronizationSet)
{
}

void UGRILL_RTIambassador::SynchronizationPointAchieved(FString SynchronizationPointLabel, bool Successfully)
{
	if (rtiAmbassador && rtiConnected)
	{
		rtiAmbassador->synchronizationPointAchieved(std::wstring(*SynchronizationPointLabel), Successfully);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Synchronization point achieved failed!"));
	}
}

void UGRILL_RTIambassador::RequestFederationSave(FString Label)
{
}

void UGRILL_RTIambassador::RequestFederationSave(FString Label, LogicalTime const& Time)
{
}

void UGRILL_RTIambassador::FederateSaveBegun()
{
}

void UGRILL_RTIambassador::FederateSaveComplete()
{
}

void UGRILL_RTIambassador::FederateSaveNotComplete()
{
}

void UGRILL_RTIambassador::AbortFederationSave()
{
}

void UGRILL_RTIambassador::QueryFederationSaveStatus()
{
}

void UGRILL_RTIambassador::RequestFederationRestore(FString Label)
{
}

void UGRILL_RTIambassador::FederateRestoreComplete()
{
}

void UGRILL_RTIambassador::FederateRestoreNotComplete()
{
}

void UGRILL_RTIambassador::AbortFederationRestore()
{
}

void UGRILL_RTIambassador::QueryFederationRestoreStatus()
{
}

void UGRILL_RTIambassador::PublishObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes)
{
}

void UGRILL_RTIambassador::UnpublishObjectClass(ObjectClassHandle const& ObjectClass)
{
}

void UGRILL_RTIambassador::UnpublishObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes)
{
}

void UGRILL_RTIambassador::PublishInteractionClass(InteractionClassHandle const& InteractionClass)
{
}

void UGRILL_RTIambassador::UnpublishInteractionClass(InteractionClassHandle const& InteractionClass)
{
}

void UGRILL_RTIambassador::PublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses)
{
}

void UGRILL_RTIambassador::UnpublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass)
{
}

void UGRILL_RTIambassador::UnpublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses)
{
}

void UGRILL_RTIambassador::SubscribeObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, bool Active, FString UpdateRateDesignator)
{
}

void UGRILL_RTIambassador::UnsubscribeObjectClass(ObjectClassHandle const& ObjectClass)
{
}

void UGRILL_RTIambassador::UnsubscribeObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes)
{
}

void UGRILL_RTIambassador::SubscribeInteractionClass(InteractionClassHandle const& InteractionClass, bool Active)
{
}

void UGRILL_RTIambassador::UnsubscribeInteractionClass(InteractionClassHandle const& InteractionClass)
{
}

void UGRILL_RTIambassador::SubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses, bool Universally)
{
}

void UGRILL_RTIambassador::UnsubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass)
{
}

void UGRILL_RTIambassador::UnsubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses)
{
}

void UGRILL_RTIambassador::ReserveObjectInstanceName(FString ObjectInstanceName)
{
}

void UGRILL_RTIambassador::ReleaseObjectInstanceName(FString ObjectInstanceName)
{
}

void UGRILL_RTIambassador::ReserveMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{
}

void UGRILL_RTIambassador::ReleaseMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames)
{
}

void UGRILL_RTIambassador::RegisterObjectInstance(FString const& ObjectClassName)
{
	if (rtiAmbassador && rtiConnected)
	{
		rtiAmbassador->registerObjectInstance(rtiAmbassador->getObjectClassHandle(std::wstring(*ObjectClassName)));
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
	}
}

//ObjectInstanceHandle UGRILL_RTIambassador::RegisterObjectInstance(ObjectClassHandle const& ObjectClass)
//{
//	return ObjectInstanceHandle();
//}
//
//ObjectInstanceHandle UGRILL_RTIambassador::RegisterObjectInstance(ObjectClassHandle const& ObjectClass, FString ObjectInstanceName)
//{
//	if (rtiAmbassador && rtiConnected)
//	{
//		return rtiAmbassador->registerObjectInstance(ObjectClass, std::wstring(*ObjectInstanceName));
//	}
//	else
//	{
//		//RtiAmbassador did not get created
//		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Register object instance failed!"));
//	}
//
//	return ObjectInstanceHandle();
//}

void UGRILL_RTIambassador::UpdateAttributeValues(ObjectInstanceHandle const& ObjectInstance, AttributeHandleValueMap const& AttributeValues, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UGRILL_RTIambassador::UpdateAttributeValues(ObjectInstanceHandle const& ObjectInstance, AttributeHandleValueMap const& AttributeValues, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
{
	if (rtiAmbassador && rtiConnected)
	{
		return rtiAmbassador->updateAttributeValues(ObjectInstance, AttributeValues, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Update attribute values failed!"));
	}

	return MessageRetractionHandle();
}

void UGRILL_RTIambassador::SendInteraction(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UGRILL_RTIambassador::SendInteraction(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
{
	if (rtiAmbassador && rtiConnected)
	{
		return rtiAmbassador->sendInteraction(InteractionClass, ParameterValues, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Send interaction failed!"));
	}

	return MessageRetractionHandle();
}

void UGRILL_RTIambassador::SendDirectedInteraction(InteractionClassHandle const& InteractionClass, ObjectInstanceHandle const& ObjectInstance, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UGRILL_RTIambassador::SendDirectedInteraction(InteractionClassHandle const& InteractionClass, ObjectInstanceHandle const& ObjectInstance, ParameterHandleValueMap const& ParameterValues,
	VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
{
	if (rtiAmbassador && rtiConnected)
	{
		return rtiAmbassador->sendDirectedInteraction(InteractionClass, ObjectInstance, ParameterValues, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Send directed interaction failed!"));
	}

	return MessageRetractionHandle();
}

void UGRILL_RTIambassador::DeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UGRILL_RTIambassador::DeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
{
	if (rtiAmbassador && rtiConnected)
	{
		return rtiAmbassador->deleteObjectInstance(ObjectInstance, UserSuppliedTag, Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Delete object instance failed!"));
	}

	return MessageRetractionHandle();
}

void UGRILL_RTIambassador::LocalDeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance)
{
}

void UGRILL_RTIambassador::RequestAttributeValueUpdate(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::RequestAttributeValueUpdate(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::RequestAttributeTransportationTypeChange(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, TransportationTypeHandle const& TransportationType)
{
}

void UGRILL_RTIambassador::ChangeDefaultAttributeTransportationType(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, TransportationTypeHandle const& TransportationType)
{
}

void UGRILL_RTIambassador::QueryAttributeTransportationType(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute)
{
}

void UGRILL_RTIambassador::RequestInteractionTransportationTypeChange(InteractionClassHandle const& InteractionClass, TransportationTypeHandle const& TransportationType)
{
}

void UGRILL_RTIambassador::QueryInteractionTransportationType(FederateHandle const& Federate, InteractionClassHandle const& InteractionClass)
{
}

void UGRILL_RTIambassador::UnconditionalAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::NegotiatedAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::ConfirmDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& confirmedAttributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::AttributeOwnershipAcquisition(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& desiredAttributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::AttributeOwnershipAcquisitionIfAvailable(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& desiredAttributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::AttributeOwnershipReleaseDenied(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag)
{
}

void UGRILL_RTIambassador::AttributeOwnershipDivestitureIfWanted(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag, AttributeHandleSet& divestedAttributes)
{
}

void UGRILL_RTIambassador::CancelNegotiatedAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes)
{
}

void UGRILL_RTIambassador::CancelAttributeOwnershipAcquisition(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes)
{
}

void UGRILL_RTIambassador::QueryAttributeOwnership(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes)
{
}

bool UGRILL_RTIambassador::IsAttributeOwnedByFederate(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute)
{
	return false;
}

void UGRILL_RTIambassador::EnableTimeRegulation(LogicalTimeInterval const& Lookahead)
{
}

void UGRILL_RTIambassador::DisableTimeRegulation()
{
}

void UGRILL_RTIambassador::EnableTimeConstrained()
{
}

void UGRILL_RTIambassador::DisableTimeConstrained()
{
}

void UGRILL_RTIambassador::TimeAdvanceRequest(LogicalTime const& Time)
{
	if (rtiAmbassador && rtiConnected)
	{
		return rtiAmbassador->timeAdvanceRequest(Time);
	}
	else
	{
		//RtiAmbassador did not get created
		UE_LOG(LogRtiAmbassador, Error, TEXT("HLA RtiAmbassador did not get properly created. Time advance request failed!"));
	}
}

void UGRILL_RTIambassador::TimeAdvanceRequestAvailable(LogicalTime const& Time)
{
}

void UGRILL_RTIambassador::NextMessageRequest(LogicalTime const& Time)
{
}

void UGRILL_RTIambassador::NextMessageRequestAvailable(LogicalTime const& Time)
{
}

void UGRILL_RTIambassador::FlushQueueRequest(LogicalTime const& Time)
{
}

void UGRILL_RTIambassador::EnableAsynchronousDelivery()
{
}

void UGRILL_RTIambassador::DisableAsynchronousDelivery()
{
}

bool UGRILL_RTIambassador::QueryGALT(LogicalTime& Time)
{
	return false;
}

void UGRILL_RTIambassador::QueryLogicalTime(LogicalTime& Time)
{
}

bool UGRILL_RTIambassador::QueryLITS(LogicalTime& Time)
{
	return false;
}

void UGRILL_RTIambassador::ModifyLookahead(LogicalTimeInterval const& Lookahead)
{
}

void UGRILL_RTIambassador::QueryLookahead(LogicalTimeInterval& interval)
{
}

void UGRILL_RTIambassador::Retract(MessageRetractionHandle const& retraction)
{
}

void UGRILL_RTIambassador::ChangeAttributeOrderType(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, EOrderType OrderType)
{
}

void UGRILL_RTIambassador::ChangeDefaultAttributeOrderType(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, EOrderType OrderType)
{
}

void UGRILL_RTIambassador::ChangeInteractionOrderType(InteractionClassHandle const& InteractionClass, EOrderType OrderType)
{
}

RegionHandle UGRILL_RTIambassador::CreateRegion(DimensionHandleSet const& Dimensions)
{
	return RegionHandle();
}

void UGRILL_RTIambassador::CommitRegionModifications(RegionHandleSet const& Regions)
{
}

void UGRILL_RTIambassador::DeleteRegion(RegionHandle const& Region)
{
}

ObjectInstanceHandle UGRILL_RTIambassador::RegisterObjectInstanceWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
	return ObjectInstanceHandle();
}

ObjectInstanceHandle UGRILL_RTIambassador::RegisterObjectInstanceWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, FString ObjectInstanceName)
{
	return ObjectInstanceHandle();
}

void UGRILL_RTIambassador::AssociateRegionsForUpdates(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
}

void UGRILL_RTIambassador::UnassociateRegionsForUpdates(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
}

void UGRILL_RTIambassador::SubscribeObjectClassAttributesWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, bool Active, FString UpdateRateDesignator)
{
}

void UGRILL_RTIambassador::UnsubscribeObjectClassAttributesWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions)
{
}

void UGRILL_RTIambassador::SubscribeInteractionClassWithRegions(InteractionClassHandle const& InteractionClass, RegionHandleSet const& Regions, bool Active)
{
}

void UGRILL_RTIambassador::UnsubscribeInteractionClassWithRegions(InteractionClassHandle const& InteractionClass, RegionHandleSet const& Regions)
{
}

void UGRILL_RTIambassador::sendInteractionWithRegions(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, RegionHandleSet const& Regions, VariableLengthData const& UserSuppliedTag)
{
}

MessageRetractionHandle UGRILL_RTIambassador::SendInteractionWithRegions(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, RegionHandleSet const& Regions,
	VariableLengthData const& UserSuppliedTag, LogicalTime const& Time)
{
	return MessageRetractionHandle();
}

void UGRILL_RTIambassador::RequestAttributeValueUpdateWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, VariableLengthData const& UserSuppliedTag)
{
}

FederateHandle UGRILL_RTIambassador::GetFederateHandle(FString FederateName)
{
	return FederateHandle();
}

FString UGRILL_RTIambassador::GetFederateName(FederateHandle const& Federate)
{
	return FString();
}

ObjectClassHandle UGRILL_RTIambassador::GetObjectClassHandle(FString ObjectClassName)
{
	return ObjectClassHandle();
}

FString UGRILL_RTIambassador::GetObjectClassName(ObjectClassHandle const& ObjectClass)
{
	return FString();
}

ObjectClassHandle UGRILL_RTIambassador::GetKnownObjectClassHandle(ObjectInstanceHandle const& ObjectInstance)
{
	return ObjectClassHandle();
}

ObjectInstanceHandle UGRILL_RTIambassador::GetObjectInstanceHandle(FString ObjectInstanceName)
{
	return ObjectInstanceHandle();
}

FString UGRILL_RTIambassador::GetObjectInstanceName(ObjectInstanceHandle const& ObjectInstance)
{
	return FString();
}

AttributeHandle UGRILL_RTIambassador::GetAttributeHandle(ObjectClassHandle const& ObjectClass, FString AttributeName)
{
	return AttributeHandle();
}

FString UGRILL_RTIambassador::GetAttributeName(ObjectClassHandle const& ObjectClass, AttributeHandle const& Attribute)
{
	return FString();
}

double UGRILL_RTIambassador::GetUpdateRateValue(FString UpdateRateDesignator)
{
	return 0.0;
}

double UGRILL_RTIambassador::GetUpdateRateValueForAttribute(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute)
{
	return 0.0;
}

InteractionClassHandle UGRILL_RTIambassador::GetInteractionClassHandle(FString InteractionClassName)
{
	return InteractionClassHandle();
}

FString UGRILL_RTIambassador::GetInteractionClassName(InteractionClassHandle const& InteractionClass)
{
	return FString();
}

ParameterHandle UGRILL_RTIambassador::GetParameterHandle(InteractionClassHandle const& InteractionClass, FString ParameterName)
{
	return ParameterHandle();
}

FString UGRILL_RTIambassador::GetParameterName(InteractionClassHandle const& InteractionClass, ParameterHandle const& Parameter)
{
	return FString();
}

EOrderType UGRILL_RTIambassador::GetOrderType(FString OrderTypeName)
{
	return EOrderType();
}

FString UGRILL_RTIambassador::GetOrderName(EOrderType OrderType)
{
	return FString();
}

TransportationTypeHandle UGRILL_RTIambassador::GetTransportationTypeHandle(FString TransportationTypeName)
{
	return TransportationTypeHandle();
}

FString UGRILL_RTIambassador::GetTransportationTypeName(TransportationTypeHandle const& TransportationType)
{
	return FString();
}

DimensionHandleSet UGRILL_RTIambassador::GetAvailableDimensionsForObjectClass(ObjectClassHandle const& ObjectClass)
{
	return DimensionHandleSet();
}

DimensionHandleSet UGRILL_RTIambassador::GetAvailableDimensionsForInteractionClass(InteractionClassHandle const& InteractionClass)
{
	return DimensionHandleSet();
}

DimensionHandle UGRILL_RTIambassador::GetDimensionHandle(FString DimensionName)
{
	return DimensionHandle();
}

FString UGRILL_RTIambassador::GetDimensionName(DimensionHandle const& Dimension)
{
	return FString();
}

unsigned long UGRILL_RTIambassador::GetDimensionUpperBound(DimensionHandle const& Dimension)
{
	return 0;
}

DimensionHandleSet UGRILL_RTIambassador::GetDimensionHandleSet(RegionHandle const& Region)
{
	return DimensionHandleSet();
}

RangeBounds UGRILL_RTIambassador::GetRangeBounds(RegionHandle const& Region, DimensionHandle const& Dimension)
{
	return RangeBounds();
}

void UGRILL_RTIambassador::SetRangeBounds(RegionHandle const& Region, DimensionHandle const& Dimension, RangeBounds const& RangeBounds)
{
}

unsigned long UGRILL_RTIambassador::NormalizeServiceGroup(EServiceGroup ServiceGroup)
{
	return 0;
}

unsigned long UGRILL_RTIambassador::NormalizeFederateHandle(FederateHandle const& Federate)
{
	return 0;
}

unsigned long UGRILL_RTIambassador::NormalizeObjectClassHandle(ObjectClassHandle const& ObjectClass)
{
	return 0;
}

unsigned long UGRILL_RTIambassador::NormalizeInteractionClassHandle(InteractionClassHandle const& InteractionClass)
{
	return 0;
}

unsigned long UGRILL_RTIambassador::NormalizeObjectInstanceHandle(ObjectInstanceHandle const& ObjectInstance)
{
	return 0;
}

bool UGRILL_RTIambassador::GetObjectClassRelevanceAdvisorySwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetObjectClassRelevanceAdvisorySwitch(bool SwitchValue)
{
}

bool UGRILL_RTIambassador::GetAttributeRelevanceAdvisorySwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetAttributeRelevanceAdvisorySwitch(bool SwitchValue)
{
}

bool UGRILL_RTIambassador::GetAttributeScopeAdvisorySwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetAttributeScopeAdvisorySwitch(bool SwitchValue)
{
}

bool UGRILL_RTIambassador::GetInteractionRelevanceAdvisorySwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetInteractionRelevanceAdvisorySwitch(bool SwitchValue)
{
}

bool UGRILL_RTIambassador::GetConveyRegionDesignatorSetsSwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetConveyRegionDesignatorSetsSwitch(bool SwitchValue)
{
}

EResignAction UGRILL_RTIambassador::GetAutomaticResignDirective()
{
	return EResignAction();
}

void UGRILL_RTIambassador::SetAutomaticResignDirective(EResignAction ResignAction)
{
}

bool UGRILL_RTIambassador::GetServiceReportingSwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetServiceReportingSwitch(bool SwitchValue)
{
}

bool UGRILL_RTIambassador::GetExceptionReportingSwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetExceptionReportingSwitch(bool SwitchValue)
{
}

bool UGRILL_RTIambassador::GetSendServiceReportsToFileSwitch()
{
	return false;
}

void UGRILL_RTIambassador::SetSendServiceReportsToFileSwitch(bool SwitchValue)
{
}

bool UGRILL_RTIambassador::GetAutoProvideSwitch()
{
	return false;
}

bool UGRILL_RTIambassador::GetDelaySubscriptionEvaluationSwitch()
{
	return false;
}

bool UGRILL_RTIambassador::GetAdvisoriesUseKnownClassSwitch()
{
	return false;
}

bool UGRILL_RTIambassador::GetAllowRelaxedDDMSwitch()
{
	return false;
}

bool UGRILL_RTIambassador::GetNonRegulatedGrantSwitch()
{
	return false;
}

bool UGRILL_RTIambassador::EvokeCallback(double ApproximateMinimumTimeInSeconds)
{
	return false;
}

bool UGRILL_RTIambassador::EvokeMultipleCallbacks(double ApproximateMinimumTimeInSeconds, double ApproximateMaximumTimeInSeconds)
{
	return false;
}

void UGRILL_RTIambassador::EnableCallbacks()
{
}

void UGRILL_RTIambassador::DisableCallbacks()
{
}

std::unique_ptr<LogicalTimeFactory> UGRILL_RTIambassador::GetTimeFactory()
{
	return std::unique_ptr<LogicalTimeFactory>();
}

FederateHandle UGRILL_RTIambassador::DecodeFederateHandle(VariableLengthData const& EncodedValue)
{
	return FederateHandle();
}

ObjectClassHandle UGRILL_RTIambassador::DecodeObjectClassHandle(VariableLengthData const& EncodedValue)
{
	return ObjectClassHandle();
}

InteractionClassHandle UGRILL_RTIambassador::DecodeInteractionClassHandle(VariableLengthData const& EncodedValue)
{
	return InteractionClassHandle();
}

ObjectInstanceHandle UGRILL_RTIambassador::DecodeObjectInstanceHandle(VariableLengthData const& EncodedValue)
{
	return ObjectInstanceHandle();
}

AttributeHandle UGRILL_RTIambassador::DecodeAttributeHandle(VariableLengthData const& EncodedValue)
{
	return AttributeHandle();
}

ParameterHandle UGRILL_RTIambassador::DecodeParameterHandle(VariableLengthData const& EncodedValue)
{
	return ParameterHandle();
}

DimensionHandle UGRILL_RTIambassador::DecodeDimensionHandle(VariableLengthData const& EncodedValue)
{
	return DimensionHandle();
}

MessageRetractionHandle UGRILL_RTIambassador::DecodeMessageRetractionHandle(VariableLengthData const& EncodedValue)
{
	return MessageRetractionHandle();
}

RegionHandle UGRILL_RTIambassador::DecodeRegionHandle(VariableLengthData const& EncodedValue)
{
	return RegionHandle();
}
