// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAFederateSubsystem.h"

using namespace std;

UHLAFederateAmbassador::UHLAFederateAmbassador(UHLAFederateSubsystem *FedSubsystem)
{
	FederateSubsystem = FedSubsystem;
}

void UHLAFederateAmbassador::connectionLost(std::wstring const& faultDescription)
{
}

void UHLAFederateAmbassador::federateResigned(std::wstring const& reasonForResignDescription)
{
}

void UHLAFederateAmbassador::reportFederationExecutions(FederationExecutionInformationVector const& report)
{
}

void UHLAFederateAmbassador::reportFederationExecutionMembers(std::wstring const& federationName, FederationExecutionMemberInformationVector const& report)
{
}

void UHLAFederateAmbassador::reportFederationExecutionDoesNotExist(std::wstring const& federationName)
{
}

void UHLAFederateAmbassador::synchronizationPointRegistrationSucceeded(std::wstring const& synchronizationPointLabel)
{
}

void UHLAFederateAmbassador::synchronizationPointRegistrationFailed(std::wstring const& synchronizationPointLabel, SynchronizationPointFailureReason reason)
{
}

void UHLAFederateAmbassador::announceSynchronizationPoint(std::wstring const& synchronizationPointLabel, VariableLengthData const& userSuppliedTag)
{
}

void UHLAFederateAmbassador::federationSynchronized(std::wstring const& synchronizationPointLabel, FederateHandleSet const& failedToSyncSet)
{
}

void UHLAFederateAmbassador::initiateFederateSave(std::wstring const& label)
{
}

void UHLAFederateAmbassador::initiateFederateSave(std::wstring const& label, LogicalTime const& time)
{
}

void UHLAFederateAmbassador::federationSaved()
{
}

void UHLAFederateAmbassador::federationNotSaved(SaveFailureReason reason)
{
}

void UHLAFederateAmbassador::federationSaveStatusResponse(FederateHandleSaveStatusPairVector const& response)
{
}

void UHLAFederateAmbassador::requestFederationRestoreSucceeded(std::wstring const& label)
{
}

void UHLAFederateAmbassador::requestFederationRestoreFailed(std::wstring const& label)
{
}

void UHLAFederateAmbassador::federationRestoreBegun()
{
}

void UHLAFederateAmbassador::initiateFederateRestore(std::wstring const& label, std::wstring const& federateName, FederateHandle const& postRestoreFederateHandle)
{
}

void UHLAFederateAmbassador::federationRestored()
{
}

void UHLAFederateAmbassador::federationNotRestored(RestoreFailureReason reason)
{
}

void UHLAFederateAmbassador::federationRestoreStatusResponse(FederateRestoreStatusVector const& response)
{
}

void UHLAFederateAmbassador::startRegistrationForObjectClass(ObjectClassHandle const& objectClass)
{
}

void UHLAFederateAmbassador::stopRegistrationForObjectClass(ObjectClassHandle const& objectClass)
{
}

void UHLAFederateAmbassador::turnInteractionsOn(InteractionClassHandle const& interactionClass)
{
}

void UHLAFederateAmbassador::turnInteractionsOff(InteractionClassHandle const& interactionClass)
{
}

void UHLAFederateAmbassador::objectInstanceNameReservationSucceeded(std::wstring const& objectInstanceName)
{
}

void UHLAFederateAmbassador::objectInstanceNameReservationFailed(std::wstring const& objectInstanceName)
{
}

void UHLAFederateAmbassador::multipleObjectInstanceNameReservationSucceeded(std::set<std::wstring> const& objectInstanceNames)
{
}

void UHLAFederateAmbassador::multipleObjectInstanceNameReservationFailed(std::set<std::wstring> const& objectInstanceNames)
{
}

void UHLAFederateAmbassador::discoverObjectInstance(ObjectInstanceHandle const& objectInstance, ObjectClassHandle const& objectClass, std::wstring const& objectInstanceName, FederateHandle const& producingFederate)
{
	FederateSubsystem->SpawnNewHLAEntity(objectInstance, objectClass, objectInstanceName);
}

void UHLAFederateAmbassador::provideAttributeValueUpdate(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag)
{
}

void UHLAFederateAmbassador::reflectAttributeValues(ObjectInstanceHandle const& objectInstance, AttributeHandleValueMap const& attributeValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate, RegionHandleSet const* optionalSentRegions)
{
	for (const auto& pair : attributeValues)
	{
		FederateSubsystem->HandleAttributeUpdate(objectInstance, pair.first, pair.second);
	}
}

void UHLAFederateAmbassador::receiveInteraction(InteractionClassHandle const& interactionClass, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate, const RegionHandleSet* optionalSentRegions)
{
}

void UHLAFederateAmbassador::receiveDirectedInteraction(InteractionClassHandle const& interactionClass, ObjectInstanceHandle const& objectInstance, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate)
{
}

void UHLAFederateAmbassador::removeObjectInstance(ObjectInstanceHandle const& objectInstance, VariableLengthData const& userSuppliedTag, FederateHandle const& producingFederate)
{
}

void UHLAFederateAmbassador::attributesInScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UHLAFederateAmbassador::attributesOutOfScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UHLAFederateAmbassador::turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UHLAFederateAmbassador::turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, std::wstring const& updateRateDesignator)
{
}

void UHLAFederateAmbassador::turnUpdatesOffForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UHLAFederateAmbassador::confirmAttributeTransportationTypeChange(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, TransportationTypeHandle const& transportationType)
{
}

void UHLAFederateAmbassador::reportAttributeTransportationType(ObjectInstanceHandle const& objectInstance, AttributeHandle const& attribute, TransportationTypeHandle const& transportationType)
{
}

void UHLAFederateAmbassador::confirmInteractionTransportationTypeChange(InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType)
{
}

void UHLAFederateAmbassador::reportInteractionTransportationType(FederateHandle const& federate, InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType)
{
}

void UHLAFederateAmbassador::requestAttributeOwnershipAssumption(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& offeredAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UHLAFederateAmbassador::requestDivestitureConfirmation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& releasedAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UHLAFederateAmbassador::attributeOwnershipAcquisitionNotification(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& securedAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UHLAFederateAmbassador::attributeOwnershipUnavailable(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag)
{
}

void UHLAFederateAmbassador::requestAttributeOwnershipRelease(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& candidateAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UHLAFederateAmbassador::confirmAttributeOwnershipAcquisitionCancellation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UHLAFederateAmbassador::informAttributeOwnership(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, FederateHandle const& owner)
{
}

void UHLAFederateAmbassador::attributeIsNotOwned(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UHLAFederateAmbassador::attributeIsOwnedByRTI(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UHLAFederateAmbassador::timeRegulationEnabled(LogicalTime const& time)
{
}

void UHLAFederateAmbassador::timeConstrainedEnabled(LogicalTime const& time)
{
}

void UHLAFederateAmbassador::flushQueueGrant(LogicalTime const& time, LogicalTime const& optimisticTime)
{
}

void UHLAFederateAmbassador::timeAdvanceGrant(LogicalTime const& time)
{
}

void UHLAFederateAmbassador::requestRetraction(MessageRetractionHandle const& retraction)
{
}
