// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/NullFederateAmbassador.h>

#include "HLA/HLAEnumsAndStructs.h"
#include "CoreMinimal.h"

using namespace rti1516_2025;

//Forward declarations
class UHLAFederateSubsystem;

/**
 *
 */
class DISRUNTIME_API HLAFederateAmbassador : public NullFederateAmbassador
{
public:
    HLAFederateAmbassador(UHLAFederateSubsystem *FedSubsystem);

    void connectionLost(const std::wstring& faultDescription) override;

    void federateResigned(const std::wstring& reasonForResignDescription) override;

    //Federation Execution
    void reportFederationExecutions(const FederationExecutionInformationVector& report) override;
    void reportFederationExecutionMembers(const std::wstring& federationName, const FederationExecutionMemberInformationVector& report) override;
    void reportFederationExecutionDoesNotExist(const std::wstring& federationName) override;

	//Synchronization
    void synchronizationPointRegistrationSucceeded(const std::wstring& synchronizationPointLabel) override;
    void synchronizationPointRegistrationFailed(const std::wstring& synchronizationPointLabel, SynchronizationPointFailureReason reason) override;
    void announceSynchronizationPoint(const std::wstring& synchronizationPointLabel, const VariableLengthData& userSuppliedTag) override;
    void federationSynchronized(const std::wstring& synchronizationPointLabel, const FederateHandleSet& failedToSyncSet) override;

	//Save
    void initiateFederateSave(const std::wstring& label) override;
    void initiateFederateSave(const std::wstring& label, const LogicalTime& time) override;
    void federationSaved() override;
    void federationNotSaved(SaveFailureReason reason) override;
    void federationSaveStatusResponse(const FederateHandleSaveStatusPairVector& response) override;

	//Federation Restoration
    void requestFederationRestoreSucceeded(const std::wstring& label) override;
    void requestFederationRestoreFailed(const std::wstring& label) override;
    void federationRestoreBegun() override;
    void initiateFederateRestore(const std::wstring& label, const std::wstring& federateName, const FederateHandle& postRestoreFederateHandle) override;
    void federationRestored() override;
    void federationNotRestored(RestoreFailureReason reason) override;
    void federationRestoreStatusResponse(const FederateRestoreStatusVector& response) override;

	/////////////////////////////////////
	// Declaration Management Services //
	/////////////////////////////////////

	//Object Registration
    void startRegistrationForObjectClass(const ObjectClassHandle& objectClass) override;
    void stopRegistrationForObjectClass(const ObjectClassHandle& objectClass) override;

	//Toggle Interactions
    void turnInteractionsOn(const InteractionClassHandle& interactionClass) override;
    void turnInteractionsOff(const InteractionClassHandle& interactionClass) override;

	////////////////////////////////
	// Object Management Services //
	////////////////////////////////

	//Object Instance Name Reservation
    void objectInstanceNameReservationSucceeded(const std::wstring& objectInstanceName) override;
    void objectInstanceNameReservationFailed(const std::wstring& objectInstanceName) override;
    void multipleObjectInstanceNameReservationSucceeded(const std::set<std::wstring>& objectInstanceNames) override;
    void multipleObjectInstanceNameReservationFailed(const std::set<std::wstring>& objectInstanceNames) override;

	//Discover Object
    void discoverObjectInstance(const ObjectInstanceHandle& objectInstance, const ObjectClassHandle& objectClass, const std::wstring& objectInstanceName, const FederateHandle& producingFederate) override;

	//Reflect Attributes
    void provideAttributeValueUpdate(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const VariableLengthData& userSuppliedTag) override;
    void reflectAttributeValues(const ObjectInstanceHandle& objectInstance, const AttributeHandleValueMap& attributeValues, const VariableLengthData& userSuppliedTag, const TransportationTypeHandle& transportationType,
        const FederateHandle& producingFederate, const RegionHandleSet* optionalSentRegions) override;
    void reflectAttributeValues(const ObjectInstanceHandle& objectInstance, const AttributeHandleValueMap& attributeValues, const VariableLengthData& userSuppliedTag, const TransportationTypeHandle& transportationType,
        const FederateHandle& producingFederate, const RegionHandleSet* optionalSentRegions, const LogicalTime& time, OrderType sentOrderType, OrderType receivedOrderType, const MessageRetractionHandle* optionalRetraction) override
    {
        reflectAttributeValues(
            objectInstance, attributeValues, userSuppliedTag, transportationType, producingFederate,
            optionalSentRegions);
    };

	//Receive Interaction
    void receiveInteraction(const InteractionClassHandle& interactionClass, const ParameterHandleValueMap& parameterValues, const VariableLengthData& userSuppliedTag, const TransportationTypeHandle& transportationType,
        const FederateHandle& producingFederate, const RegionHandleSet* optionalSentRegions) override;
    void receiveInteraction(const InteractionClassHandle& interactionClass, const ParameterHandleValueMap& parameterValues, const VariableLengthData& userSuppliedTag, const TransportationTypeHandle& transportationType,
        const FederateHandle& producingFederate, const RegionHandleSet* optionalSentRegions, const LogicalTime& time, OrderType sentOrderType, OrderType receivedOrderType, const MessageRetractionHandle* optionalRetraction) override
    {
        receiveInteraction(interactionClass, parameterValues, userSuppliedTag, transportationType, producingFederate,
            optionalSentRegions);
    };
    void receiveDirectedInteraction(const InteractionClassHandle& interactionClass, const ObjectInstanceHandle& objectInstance, const ParameterHandleValueMap& parameterValues, const VariableLengthData& userSuppliedTag,
        const TransportationTypeHandle& transportationType, const FederateHandle& producingFederate) override;
    void receiveDirectedInteraction(const InteractionClassHandle& interactionClass, const ObjectInstanceHandle& objectInstance, const ParameterHandleValueMap& parameterValues, const VariableLengthData& userSuppliedTag,
        const TransportationTypeHandle& transportationType, const FederateHandle& producingFederate, const LogicalTime& time, OrderType sentOrderType, OrderType receivedOrderType, const MessageRetractionHandle* optionalRetraction) override
    {
        receiveDirectedInteraction(interactionClass, objectInstance, parameterValues, userSuppliedTag, transportationType,
            producingFederate);
    };

	//Remove Object
    void removeObjectInstance(const ObjectInstanceHandle& objectInstance, const VariableLengthData& userSuppliedTag, const FederateHandle& producingFederate) override;
    void removeObjectInstance(const ObjectInstanceHandle& objectInstance, const VariableLengthData& userSuppliedTag, const FederateHandle& producingFederate, const LogicalTime& time,
        OrderType sentOrderType, OrderType receivedOrderType, const MessageRetractionHandle* optionalRetraction) override
    {
        removeObjectInstance(objectInstance, userSuppliedTag, producingFederate);
    };

	//Attribute Scope
    void attributesInScope(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes) override;
    void attributesOutOfScope(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes) override;

	//Toggle Object Updates
    void turnUpdatesOnForObjectInstance(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes) override;
    void turnUpdatesOnForObjectInstance(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const std::wstring& updateRateDesignator) override;
    void turnUpdatesOffForObjectInstance(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes) override;

	//Transportation Type
    void confirmAttributeTransportationTypeChange(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const TransportationTypeHandle& transportationType) override;
    void reportAttributeTransportationType(const ObjectInstanceHandle& objectInstance, const AttributeHandle& attribute, const TransportationTypeHandle& transportationType) override;
    void confirmInteractionTransportationTypeChange(const InteractionClassHandle& interactionClass, const TransportationTypeHandle& transportationType) override;
    void reportInteractionTransportationType(const FederateHandle& federate, const InteractionClassHandle& interactionClass, const TransportationTypeHandle& transportationType) override;

	///////////////////////////////////
	// Ownership Management Services //
	///////////////////////////////////

	//Attribute Ownership
    void requestAttributeOwnershipAssumption(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& offeredAttributes, const VariableLengthData& userSuppliedTag) override;
    void requestDivestitureConfirmation(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& releasedAttributes, const VariableLengthData& userSuppliedTag) override;
    void attributeOwnershipAcquisitionNotification(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& securedAttributes, const VariableLengthData& userSuppliedTag) override;
    void attributeOwnershipUnavailable(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const VariableLengthData& userSuppliedTag) override;
    void requestAttributeOwnershipRelease(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& candidateAttributes, const VariableLengthData& userSuppliedTag) override;
    void confirmAttributeOwnershipAcquisitionCancellation(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes) override;
    void informAttributeOwnership(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes, const FederateHandle& owner) override;
    void attributeIsNotOwned(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes) override;
    void attributeIsOwnedByRTI(const ObjectInstanceHandle& objectInstance, const AttributeHandleSet& attributes) override;

	//////////////////////////////
	// Time Management Services //
	//////////////////////////////

	//Time
    void timeRegulationEnabled(const LogicalTime& time) override;
    void timeConstrainedEnabled(const LogicalTime& time) override;
    void flushQueueGrant(const LogicalTime& time, const LogicalTime& optimisticTime) override;
    void timeAdvanceGrant(const LogicalTime& time) override;
    void requestRetraction(const MessageRetractionHandle& retraction) override;

	double federateTime = 0.0;
	double federateLookahead = 1.0;

	bool isRegulating = false;
	bool isConstrained = false;
	bool isAdvancing = false;
	bool isAnnounced = false;
	bool isReadyToRun = false;

private:
    UHLAFederateSubsystem* FederateSubsystem;
};
