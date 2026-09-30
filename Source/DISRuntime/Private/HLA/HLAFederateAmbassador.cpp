// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAFederateSubsystem.h"

DEFINE_LOG_CATEGORY(LogFederateAmbassador);

using namespace rti1516_2025;
using namespace std;

HLAFederateAmbassador::HLAFederateAmbassador()
{}

void HLAFederateAmbassador::UpdateFederateSubsystem(UHLAFederateSubsystem* FedSubsystem)
{
	FederateSubsystem = FedSubsystem;
}

void HLAFederateAmbassador::connectionLost(const std::wstring& faultDescription)
{
	//TODO: Handle this appropriately
	UE_LOG(LogFederateAmbassador, Warning, TEXT("Connection Lost: %s"), *FString(faultDescription.c_str()));
}

void HLAFederateAmbassador::federateResigned(const std::wstring& reasonForResignDescription)
{
	//TODO: Handle this appropriately
	UE_LOG(LogFederateAmbassador, Warning, TEXT("Federate Resigned: %s"), *FString(reasonForResignDescription.c_str()));
}

void HLAFederateAmbassador::reportFederationExecutions(const FederationExecutionInformationVector& report)
{}

void HLAFederateAmbassador::reportFederationExecutionMembers(const std::wstring& federationName, const FederationExecutionMemberInformationVector& report)
{}

void HLAFederateAmbassador::reportFederationExecutionDoesNotExist(const std::wstring& federationName)
{}

void HLAFederateAmbassador::synchronizationPointRegistrationSucceeded(const std::wstring& synchronizationPointLabel)
{}

void HLAFederateAmbassador::synchronizationPointRegistrationFailed(const std::wstring& synchronizationPointLabel, SynchronizationPointFailureReason reason)
{}

void HLAFederateAmbassador::announceSynchronizationPoint(const std::wstring& synchronizationPointLabel, const VariableLengthData& userSuppliedTag)
{}

void HLAFederateAmbassador::federationSynchronized(const std::wstring& synchronizationPointLabel, const FederateHandleSet& failedToSyncSet)
{}

void HLAFederateAmbassador::initiateFederateSave(const std::wstring& label)
{}

void HLAFederateAmbassador::initiateFederateSave(const std::wstring& label, const LogicalTime& time)
{}

void HLAFederateAmbassador::federationSaved()
{}

void HLAFederateAmbassador::federationNotSaved(SaveFailureReason reason)
{}

void HLAFederateAmbassador::federationSaveStatusResponse(const FederateHandleSaveStatusPairVector& response)
{}

void HLAFederateAmbassador::requestFederationRestoreSucceeded(const std::wstring& label)
{}

void HLAFederateAmbassador::requestFederationRestoreFailed(const std::wstring& label)
{}

void HLAFederateAmbassador::federationRestoreBegun()
{}

void HLAFederateAmbassador::initiateFederateRestore(const std::wstring& label, const std::wstring& federateName, const FederateHandle& postRestoreFederateHandle)
{}

void HLAFederateAmbassador::federationRestored()
{}

void HLAFederateAmbassador::federationNotRestored(RestoreFailureReason reason)
{}

void HLAFederateAmbassador::federationRestoreStatusResponse(const FederateRestoreStatusVector& response)
{}

void HLAFederateAmbassador::startRegistrationForObjectClass(const ObjectClassHandle& objectClass)
{}

void HLAFederateAmbassador::stopRegistrationForObjectClass(const ObjectClassHandle& objectClass)
{}

void HLAFederateAmbassador::turnInteractionsOn(const InteractionClassHandle& interactionClass)
{}

void HLAFederateAmbassador::turnInteractionsOff(const InteractionClassHandle& interactionClass)
{}

void HLAFederateAmbassador::objectInstanceNameReservationSucceeded(const std::wstring& objectInstanceName)
{}

void HLAFederateAmbassador::objectInstanceNameReservationFailed(const std::wstring& objectInstanceName)
{}

void HLAFederateAmbassador::multipleObjectInstanceNameReservationSucceeded(const std::set<std::wstring>& objectInstanceNames)
{}

void HLAFederateAmbassador::multipleObjectInstanceNameReservationFailed(const std::set<std::wstring>& objectInstanceNames)
{}

void HLAFederateAmbassador::discoverObjectInstance(const ObjectInstanceHandle& objectInstance, const ObjectClassHandle& objectClass, const std::wstring& objectInstanceName, const FederateHandle& producingFederate)
{
	if (FederateSubsystem)
	{
		FederateSubsystem->EnqueueGameThreadWork([FederateSubsystem = TWeakObjectPtr<UHLAFederateSubsystem>(FederateSubsystem), objectInstance, objectClass, objectInstanceName]()
			{
				if (UHLAFederateSubsystem* Subsystem = FederateSubsystem.Get())
				{
					Subsystem->SpawnNewHLAEntity(objectInstance, objectClass, objectInstanceName);
				}
			});
	}
}

void HLAFederateAmbassador::provideAttributeValueUpdate(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const VariableLengthData& userSuppliedTag)
{
	if (FederateSubsystem)
	{
		FederateSubsystem->EnqueueGameThreadWork([FederateSubsystem = TWeakObjectPtr<UHLAFederateSubsystem>(FederateSubsystem), objectInstance, attributes]()
			{
				if (UHLAFederateSubsystem* Subsystem = FederateSubsystem.Get())
				{
					Subsystem->ProvideAttributeValueUpdate(objectInstance, attributes);
				}
			});
	}
}

void HLAFederateAmbassador::reflectAttributeValues(const ObjectInstanceHandle& objectInstance, const AttributeHandleValueMap& attributeValues, const VariableLengthData& userSuppliedTag,
	const TransportationTypeHandle& transportationType, const FederateHandle& producingFederate, const RegionHandleSet* optionalSentRegions)
{
	if (FederateSubsystem)
	{
		FederateSubsystem->EnqueueGameThreadWork([FederateSubsystem = TWeakObjectPtr<UHLAFederateSubsystem>(FederateSubsystem), objectInstance, attributeValues]()
			{
				if (UHLAFederateSubsystem* Subsystem = FederateSubsystem.Get())
				{
					Subsystem->HandleAttributeUpdates(objectInstance, attributeValues);
				}
			});
	}
}

void HLAFederateAmbassador::receiveInteraction(const InteractionClassHandle& interactionClass, const ParameterHandleValueMap& parameterValues, const VariableLengthData& userSuppliedTag,
	const TransportationTypeHandle& transportationType, const FederateHandle& producingFederate, const RegionHandleSet* optionalSentRegions)
{
	if (FederateSubsystem)
	{
		FederateSubsystem->EnqueueGameThreadWork([FederateSubsystem = TWeakObjectPtr<UHLAFederateSubsystem>(FederateSubsystem), interactionClass, parameterValues]()
			{
				if (UHLAFederateSubsystem* Subsystem = FederateSubsystem.Get())
				{
					Subsystem->ReceiveInteraction(interactionClass, parameterValues);
				}
			});
	}
}

void HLAFederateAmbassador::receiveDirectedInteraction(const InteractionClassHandle& interactionClass, const ObjectInstanceHandle& objectInstance, const ParameterHandleValueMap& parameterValues,
	const VariableLengthData& userSuppliedTag, const TransportationTypeHandle& transportationType, const FederateHandle& producingFederate)
{
	if (FederateSubsystem)
	{
		FederateSubsystem->EnqueueGameThreadWork([FederateSubsystem = TWeakObjectPtr<UHLAFederateSubsystem>(FederateSubsystem), interactionClass, objectInstance, parameterValues]()
			{
				if (UHLAFederateSubsystem* Subsystem = FederateSubsystem.Get())
				{
					Subsystem->ReceiveDirectedInteraction(interactionClass, objectInstance, parameterValues);
				}
			});
	}
}

void HLAFederateAmbassador::removeObjectInstance(const ObjectInstanceHandle& objectInstance, const VariableLengthData& userSuppliedTag, const FederateHandle& producingFederate)
{
	if (FederateSubsystem)
	{
		FederateSubsystem->EnqueueGameThreadWork([FederateSubsystem = TWeakObjectPtr<UHLAFederateSubsystem>(FederateSubsystem), objectInstance]()
			{
				if (UHLAFederateSubsystem* Subsystem = FederateSubsystem.Get())
				{
					Subsystem->RemoveObjectInstance(objectInstance);
				}
			});
	}
}

void HLAFederateAmbassador::attributesInScope(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes)
{}

void HLAFederateAmbassador::attributesOutOfScope(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes)
{}

void HLAFederateAmbassador::turnUpdatesOnForObjectInstance(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes)
{}

void HLAFederateAmbassador::turnUpdatesOnForObjectInstance(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const std::wstring& updateRateDesignator)
{}

void HLAFederateAmbassador::turnUpdatesOffForObjectInstance(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes)
{}

void HLAFederateAmbassador::confirmAttributeTransportationTypeChange(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const TransportationTypeHandle& transportationType)
{}

void HLAFederateAmbassador::reportAttributeTransportationType(const ObjectInstanceHandle& objectInstance, const AttributeHandle& attribute, const TransportationTypeHandle& transportationType)
{}

void HLAFederateAmbassador::confirmInteractionTransportationTypeChange(const InteractionClassHandle& interactionClass, const TransportationTypeHandle& transportationType)
{}

void HLAFederateAmbassador::reportInteractionTransportationType(const FederateHandle& federate, const InteractionClassHandle& interactionClass, const TransportationTypeHandle& transportationType)
{}

void HLAFederateAmbassador::requestAttributeOwnershipAssumption(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& offeredAttributes, const VariableLengthData& userSuppliedTag)
{}

void HLAFederateAmbassador::requestDivestitureConfirmation(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& releasedAttributes, const VariableLengthData& userSuppliedTag)
{}

void HLAFederateAmbassador::attributeOwnershipAcquisitionNotification(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& securedAttributes, const VariableLengthData& userSuppliedTag)
{}

void HLAFederateAmbassador::attributeOwnershipUnavailable(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const VariableLengthData& userSuppliedTag)
{}

void HLAFederateAmbassador::requestAttributeOwnershipRelease(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& candidateAttributes, const VariableLengthData& userSuppliedTag)
{}

void HLAFederateAmbassador::confirmAttributeOwnershipAcquisitionCancellation(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes)
{}

void HLAFederateAmbassador::informAttributeOwnership(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const FederateHandle& owner)
{}

void HLAFederateAmbassador::attributeIsNotOwned(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes)
{}

void HLAFederateAmbassador::attributeIsOwnedByRTI(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes)
{}

void HLAFederateAmbassador::timeRegulationEnabled(const LogicalTime& time)
{}

void HLAFederateAmbassador::timeConstrainedEnabled(const LogicalTime& time)
{}

void HLAFederateAmbassador::flushQueueGrant(const LogicalTime& time, const LogicalTime& optimisticTime)
{}

void HLAFederateAmbassador::timeAdvanceGrant(const LogicalTime& time)
{}

void HLAFederateAmbassador::requestRetraction(const MessageRetractionHandle& retraction)
{}
