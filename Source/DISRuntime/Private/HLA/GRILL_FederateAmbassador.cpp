// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#include "HLA/GRILL_FederateAmbassador.h"

using namespace std;

void UGRILL_FederateAmbassador::connectionLost(std::wstring const& faultDescription)
{
}

void UGRILL_FederateAmbassador::federateResigned(std::wstring const& reasonForResignDescription)
{
}

void UGRILL_FederateAmbassador::reportFederationExecutions(FederationExecutionInformationVector const& report)
{
}

void UGRILL_FederateAmbassador::reportFederationExecutionMembers(std::wstring const& federationName, FederationExecutionMemberInformationVector const& report)
{
}

void UGRILL_FederateAmbassador::reportFederationExecutionDoesNotExist(std::wstring const& federationName)
{
}

void UGRILL_FederateAmbassador::synchronizationPointRegistrationSucceeded(std::wstring const& synchronizationPointLabel)
{
}

void UGRILL_FederateAmbassador::synchronizationPointRegistrationFailed(std::wstring const& synchronizationPointLabel, SynchronizationPointFailureReason reason)
{
}

void UGRILL_FederateAmbassador::announceSynchronizationPoint(std::wstring const& synchronizationPointLabel, VariableLengthData const& userSuppliedTag)
{
}

void UGRILL_FederateAmbassador::federationSynchronized(std::wstring const& synchronizationPointLabel, FederateHandleSet const& failedToSyncSet)
{
}

void UGRILL_FederateAmbassador::initiateFederateSave(std::wstring const& label)
{
}

void UGRILL_FederateAmbassador::initiateFederateSave(std::wstring const& label, LogicalTime const& time)
{
}

void UGRILL_FederateAmbassador::federationSaved()
{
}

void UGRILL_FederateAmbassador::federationNotSaved(SaveFailureReason reason)
{
}

void UGRILL_FederateAmbassador::federationSaveStatusResponse(FederateHandleSaveStatusPairVector const& response)
{
}

void UGRILL_FederateAmbassador::requestFederationRestoreSucceeded(std::wstring const& label)
{
}

void UGRILL_FederateAmbassador::requestFederationRestoreFailed(std::wstring const& label)
{
}

void UGRILL_FederateAmbassador::federationRestoreBegun()
{
}

void UGRILL_FederateAmbassador::initiateFederateRestore(std::wstring const& label, std::wstring const& federateName, FederateHandle const& postRestoreFederateHandle)
{
}

void UGRILL_FederateAmbassador::federationRestored()
{
}

void UGRILL_FederateAmbassador::federationNotRestored(RestoreFailureReason reason)
{
}

void UGRILL_FederateAmbassador::federationRestoreStatusResponse(FederateRestoreStatusVector const& response)
{
}

void UGRILL_FederateAmbassador::startRegistrationForObjectClass(ObjectClassHandle const& objectClass)
{
}

void UGRILL_FederateAmbassador::stopRegistrationForObjectClass(ObjectClassHandle const& objectClass)
{
}

void UGRILL_FederateAmbassador::turnInteractionsOn(InteractionClassHandle const& interactionClass)
{
}

void UGRILL_FederateAmbassador::turnInteractionsOff(InteractionClassHandle const& interactionClass)
{
}

void UGRILL_FederateAmbassador::objectInstanceNameReservationSucceeded(std::wstring const& objectInstanceName)
{
}

void UGRILL_FederateAmbassador::objectInstanceNameReservationFailed(std::wstring const& objectInstanceName)
{
}

void UGRILL_FederateAmbassador::multipleObjectInstanceNameReservationSucceeded(std::set<std::wstring> const& objectInstanceNames)
{
}

void UGRILL_FederateAmbassador::multipleObjectInstanceNameReservationFailed(std::set<std::wstring> const& objectInstanceNames)
{
}

void UGRILL_FederateAmbassador::discoverObjectInstance(ObjectInstanceHandle const& objectInstance, ObjectClassHandle const& objectClass, std::wstring const& objectInstanceName, FederateHandle const& producingFederate)
{
}

void UGRILL_FederateAmbassador::provideAttributeValueUpdate(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag)
{
}

void UGRILL_FederateAmbassador::reflectAttributeValues(ObjectInstanceHandle const& objectInstance, AttributeHandleValueMap const& attributeValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate, RegionHandleSet const* optionalSentRegions)
{
}

void UGRILL_FederateAmbassador::receiveInteraction(InteractionClassHandle const& interactionClass, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate, const RegionHandleSet* optionalSentRegions)
{
}

void UGRILL_FederateAmbassador::receiveDirectedInteraction(InteractionClassHandle const& interactionClass, ObjectInstanceHandle const& objectInstance, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate)
{
}

void UGRILL_FederateAmbassador::removeObjectInstance(ObjectInstanceHandle const& objectInstance, VariableLengthData const& userSuppliedTag, FederateHandle const& producingFederate)
{
}

void UGRILL_FederateAmbassador::attributesInScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UGRILL_FederateAmbassador::attributesOutOfScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UGRILL_FederateAmbassador::turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UGRILL_FederateAmbassador::turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, std::wstring const& updateRateDesignator)
{
}

void UGRILL_FederateAmbassador::turnUpdatesOffForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UGRILL_FederateAmbassador::confirmAttributeTransportationTypeChange(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, TransportationTypeHandle const& transportationType)
{
}

void UGRILL_FederateAmbassador::reportAttributeTransportationType(ObjectInstanceHandle const& objectInstance, AttributeHandle const& attribute, TransportationTypeHandle const& transportationType)
{
}

void UGRILL_FederateAmbassador::confirmInteractionTransportationTypeChange(InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType)
{
}

void UGRILL_FederateAmbassador::reportInteractionTransportationType(FederateHandle const& federate, InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType)
{
}

void UGRILL_FederateAmbassador::requestAttributeOwnershipAssumption(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& offeredAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UGRILL_FederateAmbassador::requestDivestitureConfirmation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& releasedAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UGRILL_FederateAmbassador::attributeOwnershipAcquisitionNotification(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& securedAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UGRILL_FederateAmbassador::attributeOwnershipUnavailable(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag)
{
}

void UGRILL_FederateAmbassador::requestAttributeOwnershipRelease(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& candidateAttributes, VariableLengthData const& userSuppliedTag)
{
}

void UGRILL_FederateAmbassador::confirmAttributeOwnershipAcquisitionCancellation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UGRILL_FederateAmbassador::informAttributeOwnership(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, FederateHandle const& owner)
{
}

void UGRILL_FederateAmbassador::attributeIsNotOwned(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UGRILL_FederateAmbassador::attributeIsOwnedByRTI(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes)
{
}

void UGRILL_FederateAmbassador::timeRegulationEnabled(LogicalTime const& time)
{
}

void UGRILL_FederateAmbassador::timeConstrainedEnabled(LogicalTime const& time)
{
}

void UGRILL_FederateAmbassador::flushQueueGrant(LogicalTime const& time, LogicalTime const& optimisticTime)
{
}

void UGRILL_FederateAmbassador::timeAdvanceGrant(LogicalTime const& time)
{
}

void UGRILL_FederateAmbassador::requestRetraction(MessageRetractionHandle const& retraction)
{
}
