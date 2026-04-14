// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/HLAFederateAmbassador.h"
#include "HLA/HLAFederateSubsystem.h"

using namespace std;

HLAFederateAmbassador::HLAFederateAmbassador(UHLAFederateSubsystem *FedSubsystem)
{
	FederateSubsystem = FedSubsystem;
}

void HLAFederateAmbassador::connectionLost(std::wstring const& faultDescription)
{
}

void HLAFederateAmbassador::federateResigned(std::wstring const& reasonForResignDescription)
{
}

void HLAFederateAmbassador::reportFederationExecutions(FederationExecutionInformationVector const& report)
{
}

void HLAFederateAmbassador::reportFederationExecutionMembers(std::wstring const& federationName, FederationExecutionMemberInformationVector const& report)
{
}

void HLAFederateAmbassador::reportFederationExecutionDoesNotExist(std::wstring const& federationName)
{
}

void HLAFederateAmbassador::synchronizationPointRegistrationSucceeded(std::wstring const& synchronizationPointLabel)
{
}

void HLAFederateAmbassador::synchronizationPointRegistrationFailed(std::wstring const& synchronizationPointLabel, SynchronizationPointFailureReason reason)
{
}

void HLAFederateAmbassador::announceSynchronizationPoint(std::wstring const& synchronizationPointLabel, VariableLengthData const& userSuppliedTag)
{
}

void HLAFederateAmbassador::federationSynchronized(std::wstring const& synchronizationPointLabel, FederateHandleSet const& failedToSyncSet)
{
}

void HLAFederateAmbassador::initiateFederateSave(std::wstring const& label)
{
}

void HLAFederateAmbassador::initiateFederateSave(std::wstring const& label, LogicalTime const& time)
{
}

void HLAFederateAmbassador::federationSaved()
{
}

void HLAFederateAmbassador::federationNotSaved(SaveFailureReason reason)
{
}

void HLAFederateAmbassador::federationSaveStatusResponse(FederateHandleSaveStatusPairVector const& response)
{
}

void HLAFederateAmbassador::requestFederationRestoreSucceeded(std::wstring const& label)
{
}

void HLAFederateAmbassador::requestFederationRestoreFailed(std::wstring const& label)
{
}

void HLAFederateAmbassador::federationRestoreBegun()
{
}

void HLAFederateAmbassador::initiateFederateRestore(std::wstring const& label, std::wstring const& federateName, FederateHandle const& postRestoreFederateHandle)
{
}

void HLAFederateAmbassador::federationRestored()
{
}

void HLAFederateAmbassador::federationNotRestored(RestoreFailureReason reason)
{
}

void HLAFederateAmbassador::federationRestoreStatusResponse(FederateRestoreStatusVector const& response)
{
}

void HLAFederateAmbassador::startRegistrationForObjectClass(ObjectClassHandle const& objectClass)
{
}

void HLAFederateAmbassador::stopRegistrationForObjectClass(ObjectClassHandle const& objectClass)
{
}

void HLAFederateAmbassador::turnInteractionsOn(InteractionClassHandle const& interactionClass)
{
}

void HLAFederateAmbassador::turnInteractionsOff(InteractionClassHandle const& interactionClass)
{
}

void HLAFederateAmbassador::objectInstanceNameReservationSucceeded(std::wstring const& objectInstanceName)
{
}

void HLAFederateAmbassador::objectInstanceNameReservationFailed(std::wstring const& objectInstanceName)
{
}

void HLAFederateAmbassador::multipleObjectInstanceNameReservationSucceeded(std::set<std::wstring> const& objectInstanceNames)
{
}

void HLAFederateAmbassador::multipleObjectInstanceNameReservationFailed(std::set<std::wstring> const& objectInstanceNames)
{
}

void HLAFederateAmbassador::discoverObjectInstance(ObjectInstanceHandle const& objectInstance, ObjectClassHandle const& objectClass, std::wstring const& objectInstanceName, FederateHandle const& producingFederate)
{
	FederateSubsystem->SpawnNewHLAEntity(objectInstance, objectClass, objectInstanceName);
}

void HLAFederateAmbassador::provideAttributeValueUpdate(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag)
{
}

void HLAFederateAmbassador::reflectAttributeValues(ObjectInstanceHandle const& objectInstance, AttributeHandleValueMap const& attributeValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate, RegionHandleSet const* optionalSentRegions)
{
	for (const auto& pair : attributeValues)
	{
		FederateSubsystem->HandleAttributeUpdate(objectInstance, pair.first, pair.second);
	}
}

void HLAFederateAmbassador::receiveInteraction(InteractionClassHandle const& interactionClass, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate, const RegionHandleSet* optionalSentRegions)
{
}

void HLAFederateAmbassador::receiveDirectedInteraction(InteractionClassHandle const& interactionClass, ObjectInstanceHandle const& objectInstance, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate)
{
}

void HLAFederateAmbassador::removeObjectInstance(ObjectInstanceHandle const& objectInstance, VariableLengthData const& userSuppliedTag, FederateHandle const& producingFederate)
{
}

void HLAFederateAmbassador::attributesInScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void HLAFederateAmbassador::attributesOutOfScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void HLAFederateAmbassador::turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void HLAFederateAmbassador::turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, std::wstring const& updateRateDesignator)
{
}

void HLAFederateAmbassador::turnUpdatesOffForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void HLAFederateAmbassador::confirmAttributeTransportationTypeChange(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, TransportationTypeHandle const& transportationType)
{
}

void HLAFederateAmbassador::reportAttributeTransportationType(ObjectInstanceHandle const& objectInstance, AttributeHandle const& attribute, TransportationTypeHandle const& transportationType)
{
}

void HLAFederateAmbassador::confirmInteractionTransportationTypeChange(InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType)
{
}

void HLAFederateAmbassador::reportInteractionTransportationType(FederateHandle const& federate, InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType)
{
}

void HLAFederateAmbassador::requestAttributeOwnershipAssumption(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& offeredAttributes, VariableLengthData const& userSuppliedTag)
{
}

void HLAFederateAmbassador::requestDivestitureConfirmation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& releasedAttributes, VariableLengthData const& userSuppliedTag)
{
}

void HLAFederateAmbassador::attributeOwnershipAcquisitionNotification(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& securedAttributes, VariableLengthData const& userSuppliedTag)
{
}

void HLAFederateAmbassador::attributeOwnershipUnavailable(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag)
{
}

void HLAFederateAmbassador::requestAttributeOwnershipRelease(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& candidateAttributes, VariableLengthData const& userSuppliedTag)
{
}

void HLAFederateAmbassador::confirmAttributeOwnershipAcquisitionCancellation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void HLAFederateAmbassador::informAttributeOwnership(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, FederateHandle const& owner)
{
}

void HLAFederateAmbassador::attributeIsNotOwned(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void HLAFederateAmbassador::attributeIsOwnedByRTI(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void HLAFederateAmbassador::timeRegulationEnabled(LogicalTime const& time)
{
}

void HLAFederateAmbassador::timeConstrainedEnabled(LogicalTime const& time)
{
}

void HLAFederateAmbassador::flushQueueGrant(LogicalTime const& time, LogicalTime const& optimisticTime)
{
}

void HLAFederateAmbassador::timeAdvanceGrant(LogicalTime const& time)
{
}

void HLAFederateAmbassador::requestRetraction(MessageRetractionHandle const& retraction)
{
}
