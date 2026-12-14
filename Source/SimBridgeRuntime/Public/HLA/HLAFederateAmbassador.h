// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLA/HLAFederateSubsystem.h"

//Unreal Engine headers
#include "CoreMinimal.h"

//Third party headers
#include <RTI/NullFederateAmbassador.h>

//Forward declarations
class UHLAFederateSubsystem;

DECLARE_LOG_CATEGORY_EXTERN(LogFederateAmbassador, Log, All);

/**
 * Implementation of the Federate Ambassador intertface to receive callbacks from the RTI.
 */
class SIMBRIDGERUNTIME_API HLAFederateAmbassador : public rti1516_2025::NullFederateAmbassador
{
public:
	HLAFederateAmbassador();

	void Bind(UHLAFederateSubsystem* Sub, TSharedRef<FHLAGameThreadQueue> InQueue)
	{
		FScopeLock Lock(&Mutex);
		WeakSubsystem = Sub;
		Queue = InQueue;
	}
	void Unbind()
	{
		FScopeLock Lock(&Mutex);
		WeakSubsystem = nullptr;
		Queue.Reset();
	}

	void UpdateFederateSubsystem(UHLAFederateSubsystem* FedSubsystem);

	void connectionLost(const std::wstring& faultDescription) override;

	void federateResigned(const std::wstring& reasonForResignDescription) override;

	//Federation Execution
	void reportFederationExecutions(const rti1516_2025::FederationExecutionInformationVector& report) override;
	void reportFederationExecutionMembers(const std::wstring& federationName, const rti1516_2025::FederationExecutionMemberInformationVector& report) override;
	void reportFederationExecutionDoesNotExist(const std::wstring& federationName) override;

	//Synchronization
	void synchronizationPointRegistrationSucceeded(const std::wstring& synchronizationPointLabel) override;
	void synchronizationPointRegistrationFailed(const std::wstring& synchronizationPointLabel, rti1516_2025::SynchronizationPointFailureReason reason) override;
	void announceSynchronizationPoint(const std::wstring& synchronizationPointLabel, const rti1516_2025::VariableLengthData& userSuppliedTag) override;
	void federationSynchronized(const std::wstring& synchronizationPointLabel, const rti1516_2025::FederateHandleSet& failedToSyncSet) override;

	//Save
	void initiateFederateSave(const std::wstring& label) override;
	void initiateFederateSave(const std::wstring& label, const rti1516_2025::LogicalTime& time) override;
	void federationSaved() override;
	void federationNotSaved(rti1516_2025::SaveFailureReason reason) override;
	void federationSaveStatusResponse(const rti1516_2025::FederateHandleSaveStatusPairVector& response) override;

	//Federation Restoration
	void requestFederationRestoreSucceeded(const std::wstring& label) override;
	void requestFederationRestoreFailed(const std::wstring& label) override;
	void federationRestoreBegun() override;
	void initiateFederateRestore(const std::wstring& label, const std::wstring& federateName, const rti1516_2025::FederateHandle& postRestoreFederateHandle) override;
	void federationRestored() override;
	void federationNotRestored(rti1516_2025::RestoreFailureReason reason) override;
	void federationRestoreStatusResponse(const rti1516_2025::FederateRestoreStatusVector& response) override;

	/////////////////////////////////////
	// Declaration Management Services //
	/////////////////////////////////////

	//Object Registration
	void startRegistrationForObjectClass(const rti1516_2025::ObjectClassHandle& objectClass) override;
	void stopRegistrationForObjectClass(const rti1516_2025::ObjectClassHandle& objectClass) override;

	//Toggle Interactions
	void turnInteractionsOn(const rti1516_2025::InteractionClassHandle& interactionClass) override;
	void turnInteractionsOff(const rti1516_2025::InteractionClassHandle& interactionClass) override;

	////////////////////////////////
	// Object Management Services //
	////////////////////////////////

	//Object Instance Name Reservation
	void objectInstanceNameReservationSucceeded(const std::wstring& objectInstanceName) override;
	void objectInstanceNameReservationFailed(const std::wstring& objectInstanceName) override;
	void multipleObjectInstanceNameReservationSucceeded(const std::set<std::wstring>& objectInstanceNames) override;
	void multipleObjectInstanceNameReservationFailed(const std::set<std::wstring>& objectInstanceNames) override;

	//Discover Object
	void discoverObjectInstance(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::ObjectClassHandle& objectClass, const std::wstring& objectInstanceName, const rti1516_2025::FederateHandle& producingFederate) override;

	//Reflect Attributes
	void provideAttributeValueUpdate(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes, const rti1516_2025::VariableLengthData& userSuppliedTag) override;
	void reflectAttributeValues(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleValueMap& attributeValues, const rti1516_2025::VariableLengthData& userSuppliedTag,
		const rti1516_2025::TransportationTypeHandle& transportationType, const rti1516_2025::FederateHandle& producingFederate, const rti1516_2025::RegionHandleSet* optionalSentRegions) override;
	void reflectAttributeValues(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleValueMap& attributeValues, const rti1516_2025::VariableLengthData& userSuppliedTag,
		const rti1516_2025::TransportationTypeHandle& transportationType, const rti1516_2025::FederateHandle& producingFederate, const rti1516_2025::RegionHandleSet* optionalSentRegions,
		const rti1516_2025::LogicalTime& time, rti1516_2025::OrderType sentOrderType, rti1516_2025::OrderType receivedOrderType, const rti1516_2025::MessageRetractionHandle* optionalRetraction) override
	{
		reflectAttributeValues(
			objectInstance, attributeValues, userSuppliedTag, transportationType, producingFederate,
			optionalSentRegions);
	};

	//Receive Interaction
	void receiveInteraction(const rti1516_2025::InteractionClassHandle& interactionClass, const rti1516_2025::ParameterHandleValueMap& parameterValues, const rti1516_2025::VariableLengthData& userSuppliedTag,
		const rti1516_2025::TransportationTypeHandle& transportationType, const rti1516_2025::FederateHandle& producingFederate, const rti1516_2025::RegionHandleSet* optionalSentRegions) override;
	void receiveInteraction(const rti1516_2025::InteractionClassHandle& interactionClass, const rti1516_2025::ParameterHandleValueMap& parameterValues, const rti1516_2025::VariableLengthData& userSuppliedTag,
		const rti1516_2025::TransportationTypeHandle& transportationType, const rti1516_2025::FederateHandle& producingFederate, const rti1516_2025::RegionHandleSet* optionalSentRegions,
		const rti1516_2025::LogicalTime& time, rti1516_2025::OrderType sentOrderType, rti1516_2025::OrderType receivedOrderType, const rti1516_2025::MessageRetractionHandle* optionalRetraction) override
	{
		receiveInteraction(interactionClass, parameterValues, userSuppliedTag, transportationType, producingFederate,
			optionalSentRegions);
	};
	void receiveDirectedInteraction(const rti1516_2025::InteractionClassHandle& interactionClass, const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::ParameterHandleValueMap& parameterValues,
		const rti1516_2025::VariableLengthData& userSuppliedTag, const rti1516_2025::TransportationTypeHandle& transportationType, const rti1516_2025::FederateHandle& producingFederate) override;
	void receiveDirectedInteraction(const rti1516_2025::InteractionClassHandle& interactionClass, const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::ParameterHandleValueMap& parameterValues,
		const rti1516_2025::VariableLengthData& userSuppliedTag, const rti1516_2025::TransportationTypeHandle& transportationType, const rti1516_2025::FederateHandle& producingFederate, const rti1516_2025::LogicalTime& time,
		rti1516_2025::OrderType sentOrderType, rti1516_2025::OrderType receivedOrderType, const rti1516_2025::MessageRetractionHandle* optionalRetraction) override
	{
		receiveDirectedInteraction(interactionClass, objectInstance, parameterValues, userSuppliedTag, transportationType,
			producingFederate);
	};

	//Remove Object
	void removeObjectInstance(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::VariableLengthData& userSuppliedTag, const rti1516_2025::FederateHandle& producingFederate) override;
	void removeObjectInstance(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::VariableLengthData& userSuppliedTag, const rti1516_2025::FederateHandle& producingFederate, const rti1516_2025::LogicalTime& time,
		rti1516_2025::OrderType sentOrderType, rti1516_2025::OrderType receivedOrderType, const rti1516_2025::MessageRetractionHandle* optionalRetraction) override
	{
		removeObjectInstance(objectInstance, userSuppliedTag, producingFederate);
	};

	//Attribute Scope
	void attributesInScope(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes) override;
	void attributesOutOfScope(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes) override;

	//Toggle Object Updates
	void turnUpdatesOnForObjectInstance(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes) override;
	void turnUpdatesOnForObjectInstance(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes, const std::wstring& updateRateDesignator) override;
	void turnUpdatesOffForObjectInstance(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes) override;

	//Transportation Type
	void confirmAttributeTransportationTypeChange(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes, const rti1516_2025::TransportationTypeHandle& transportationType) override;
	void reportAttributeTransportationType(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandle& attribute, const rti1516_2025::TransportationTypeHandle& transportationType) override;
	void confirmInteractionTransportationTypeChange(const rti1516_2025::InteractionClassHandle& interactionClass, const rti1516_2025::TransportationTypeHandle& transportationType) override;
	void reportInteractionTransportationType(const rti1516_2025::FederateHandle& federate, const rti1516_2025::InteractionClassHandle& interactionClass, const rti1516_2025::TransportationTypeHandle& transportationType) override;

	///////////////////////////////////
	// Ownership Management Services //
	///////////////////////////////////

	//Attribute Ownership
	void requestAttributeOwnershipAssumption(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& offeredAttributes, const rti1516_2025::VariableLengthData& userSuppliedTag) override;
	void requestDivestitureConfirmation(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& releasedAttributes, const rti1516_2025::VariableLengthData& userSuppliedTag) override;
	void attributeOwnershipAcquisitionNotification(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& securedAttributes, const rti1516_2025::VariableLengthData& userSuppliedTag) override;
	void attributeOwnershipUnavailable(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes, const rti1516_2025::VariableLengthData& userSuppliedTag) override;
	void requestAttributeOwnershipRelease(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& candidateAttributes, const rti1516_2025::VariableLengthData& userSuppliedTag) override;
	void confirmAttributeOwnershipAcquisitionCancellation(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes) override;
	void informAttributeOwnership(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes, const rti1516_2025::FederateHandle& owner) override;
	void attributeIsNotOwned(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes) override;
	void attributeIsOwnedByRTI(const rti1516_2025::ObjectInstanceHandle& objectInstance, const rti1516_2025::AttributeHandleSet& attributes) override;

	//////////////////////////////
	// Time Management Services //
	//////////////////////////////

	//Time
	void timeRegulationEnabled(const rti1516_2025::LogicalTime& time) override;
	void timeConstrainedEnabled(const rti1516_2025::LogicalTime& time) override;
	void flushQueueGrant(const rti1516_2025::LogicalTime& time, const rti1516_2025::LogicalTime& optimisticTime) override;
	void timeAdvanceGrant(const rti1516_2025::LogicalTime& time) override;
	void requestRetraction(const rti1516_2025::MessageRetractionHandle& retraction) override;

	double federateTime = 0.0;
	double federateLookahead = 1.0;

	bool isRegulating = false;
	bool isConstrained = false;
	bool isAdvancing = false;
	bool isAnnounced = false;
	bool isReadyToRun = false;

private:
	template<typename TFn>
	void Post(TFn&& Fn)
	{
		TWeakObjectPtr<UHLAFederateSubsystem> Weak;
		TSharedPtr<FHLAGameThreadQueue> Q;
		{
			FScopeLock Lock(&Mutex);
			Weak = WeakSubsystem;
			Q = Queue;
		}
		if (!Q.IsValid()) { return; }

		Q->Enqueue([Weak, Fn = Forward<TFn>(Fn)]() mutable
			{
				if (UHLAFederateSubsystem* Sub = Weak.Get()) // game thread
				{
					Fn(*Sub);
				}
			});
	}

	FCriticalSection Mutex;
	TWeakObjectPtr<UHLAFederateSubsystem> WeakSubsystem;
	TSharedPtr<FHLAGameThreadQueue> Queue;
};
