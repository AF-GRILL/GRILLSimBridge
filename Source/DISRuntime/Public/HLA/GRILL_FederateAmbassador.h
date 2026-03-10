// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/NullFederateAmbassador.h>

#include "HLA/HLAEnumsAndStructs.h"
#include "CoreMinimal.h"
//#include "GRILL_FederateAmbassador.generated.h"

using namespace rti1516_2025;

/**
 *
 */
//UCLASS()
class DISRUNTIME_API UGRILL_FederateAmbassador : public NullFederateAmbassador
{
    //GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void connectionLost(std::wstring const& faultDescription) override;

    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void federateResigned(std::wstring const& reasonForResignDescription) override;

    //Federation Execution
    void reportFederationExecutions(FederationExecutionInformationVector const& report) override;
    void reportFederationExecutionMembers(std::wstring const& federationName, FederationExecutionMemberInformationVector const& report) override;
    void reportFederationExecutionDoesNotExist(std::wstring const& federationName) override;

	//Synchronization
    void synchronizationPointRegistrationSucceeded(std::wstring const& synchronizationPointLabel) override;
    void synchronizationPointRegistrationFailed(std::wstring const& synchronizationPointLabel, SynchronizationPointFailureReason reason) override;
    void announceSynchronizationPoint(std::wstring const& synchronizationPointLabel, VariableLengthData const& userSuppliedTag) override;
    void federationSynchronized(std::wstring const& synchronizationPointLabel, FederateHandleSet const& failedToSyncSet) override;

	//Save
    void initiateFederateSave(std::wstring const& label) override;
    void initiateFederateSave(std::wstring const& label, LogicalTime const& time) override;
    void federationSaved() override;
    void federationNotSaved(SaveFailureReason reason) override;
    void federationSaveStatusResponse(FederateHandleSaveStatusPairVector const& response) override;

	//Federation Restoration
    void requestFederationRestoreSucceeded(std::wstring const& label) override;
    void requestFederationRestoreFailed(std::wstring const& label) override;
    void federationRestoreBegun() override;
    void initiateFederateRestore(std::wstring const& label, std::wstring const& federateName, FederateHandle const& postRestoreFederateHandle) override;
    void federationRestored() override;
    void federationNotRestored(RestoreFailureReason reason) override;
    void federationRestoreStatusResponse(FederateRestoreStatusVector const& response) override;

	/////////////////////////////////////
	// Declaration Management Services //
	/////////////////////////////////////

	//Object Registration
    void startRegistrationForObjectClass(ObjectClassHandle const& objectClass) override;
    void stopRegistrationForObjectClass(ObjectClassHandle const& objectClass) override;

	//Toggle Interactions
    void turnInteractionsOn(InteractionClassHandle const& interactionClass) override;
    void turnInteractionsOff(InteractionClassHandle const& interactionClass) override;

	////////////////////////////////
	// Object Management Services //
	////////////////////////////////

	//Object Instance Name Reservation
    void objectInstanceNameReservationSucceeded(std::wstring const& objectInstanceName) override;
    void objectInstanceNameReservationFailed(std::wstring const& objectInstanceName) override;
    void multipleObjectInstanceNameReservationSucceeded(std::set<std::wstring> const& objectInstanceNames) override;
    void multipleObjectInstanceNameReservationFailed(std::set<std::wstring> const& objectInstanceNames) override;

	//Discover Object
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void discoverObjectInstance(ObjectInstanceHandle const& objectInstance, ObjectClassHandle const& objectClass, std::wstring const& objectInstanceName, FederateHandle const& producingFederate) override;

	//Reflect Attributes
    void provideAttributeValueUpdate(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag) override;
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void reflectAttributeValues(ObjectInstanceHandle const& objectInstance, AttributeHandleValueMap const& attributeValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType,
        FederateHandle const& producingFederate, RegionHandleSet const* optionalSentRegions) override;
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void reflectAttributeValues(ObjectInstanceHandle const& objectInstance, AttributeHandleValueMap const& attributeValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType,
        FederateHandle const& producingFederate, RegionHandleSet const* optionalSentRegions, LogicalTime const& time, OrderType sentOrderType, OrderType receivedOrderType, MessageRetractionHandle const* optionalRetraction) override
    {
        reflectAttributeValues(
            objectInstance, attributeValues, userSuppliedTag, transportationType, producingFederate,
            optionalSentRegions);
    };

	//Receive Interaction
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void receiveInteraction(InteractionClassHandle const& interactionClass, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType,
        FederateHandle const& producingFederate, const RegionHandleSet* optionalSentRegions) override;
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void receiveInteraction(InteractionClassHandle const& interactionClass, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag, TransportationTypeHandle const& transportationType,
        FederateHandle const& producingFederate, RegionHandleSet const* optionalSentRegions, LogicalTime const& time, OrderType sentOrderType, OrderType receivedOrderType, MessageRetractionHandle const* optionalRetraction) override
    {
        receiveInteraction(interactionClass, parameterValues, userSuppliedTag, transportationType, producingFederate,
            optionalSentRegions);
    };
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void receiveDirectedInteraction(InteractionClassHandle const& interactionClass, ObjectInstanceHandle const& objectInstance, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag,
        TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate) override;
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void receiveDirectedInteraction(InteractionClassHandle const& interactionClass, ObjectInstanceHandle const& objectInstance, ParameterHandleValueMap const& parameterValues, VariableLengthData const& userSuppliedTag,
        TransportationTypeHandle const& transportationType, FederateHandle const& producingFederate, LogicalTime const& time, OrderType sentOrderType, OrderType receivedOrderType, MessageRetractionHandle const* optionalRetraction) override
    {
        receiveDirectedInteraction(interactionClass, objectInstance, parameterValues, userSuppliedTag, transportationType,
            producingFederate);
    };

	//Remove Object
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void removeObjectInstance(ObjectInstanceHandle const& objectInstance, VariableLengthData const& userSuppliedTag, FederateHandle const& producingFederate) override;
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void removeObjectInstance(ObjectInstanceHandle const& objectInstance, VariableLengthData const& userSuppliedTag, FederateHandle const& producingFederate, LogicalTime const& time,
        OrderType sentOrderType, OrderType receivedOrderType, MessageRetractionHandle const* optionalRetraction) override
    {
        removeObjectInstance(objectInstance, userSuppliedTag, producingFederate);
    };

	//Attribute Scope
    void attributesInScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes) override;
    void attributesOutOfScope(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes) override;

	//Toggle Object Updates
    void turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes) override;
    void turnUpdatesOnForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, std::wstring const& updateRateDesignator) override;
    void turnUpdatesOffForObjectInstance(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes) override;

	//Transportation Type
    void confirmAttributeTransportationTypeChange(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, TransportationTypeHandle const& transportationType) override;
    void reportAttributeTransportationType(ObjectInstanceHandle const& objectInstance, AttributeHandle const& attribute, TransportationTypeHandle const& transportationType) override;
    void confirmInteractionTransportationTypeChange(InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType) override;
    void reportInteractionTransportationType(FederateHandle const& federate, InteractionClassHandle const& interactionClass, TransportationTypeHandle const& transportationType) override;

	///////////////////////////////////
	// Ownership Management Services //
	///////////////////////////////////

	//Attribute Ownership
    void requestAttributeOwnershipAssumption(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& offeredAttributes, VariableLengthData const& userSuppliedTag) override;
    void requestDivestitureConfirmation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& releasedAttributes, VariableLengthData const& userSuppliedTag) override;
    void attributeOwnershipAcquisitionNotification(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& securedAttributes, VariableLengthData const& userSuppliedTag) override;
    void attributeOwnershipUnavailable(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, VariableLengthData const& userSuppliedTag) override;
    void requestAttributeOwnershipRelease(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& candidateAttributes, VariableLengthData const& userSuppliedTag) override;
    void confirmAttributeOwnershipAcquisitionCancellation(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes) override;
    void informAttributeOwnership(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes, FederateHandle const& owner) override;
    void attributeIsNotOwned(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes) override;
    void attributeIsOwnedByRTI(ObjectInstanceHandle const& objectInstance, AttributeHandleSet const& attributes) override;

	//////////////////////////////
	// Time Management Services //
	//////////////////////////////

	//Time
    void timeRegulationEnabled(LogicalTime const& time) override;
    void timeConstrainedEnabled(LogicalTime const& time) override;
    void flushQueueGrant(LogicalTime const& time, LogicalTime const& optimisticTime) override;
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|Federate Ambassador")
    void timeAdvanceGrant(LogicalTime const& time) override;
    void requestRetraction(MessageRetractionHandle const& retraction) override;

	double federateTime = 0.0;
	double federateLookahead = 1.0;

	bool isRegulating = false;
	bool isConstrained = false;
	bool isAdvancing = false;
	bool isAnnounced = false;
	bool isReadyToRun = false;

private:

};
