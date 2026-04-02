// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/RTIambassador.h>
#include <RTI/RangeBounds.h>
#include <RTI/time/LogicalTimeFactory.h>

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HLAEnumsAndStructs.h"
#include "HLARTISubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogRTISubsystem, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRtiConnectionStateUpdated, bool, IsConnected);

UCLASS(meta = (BlueprintSpawnableComponent))
class DISRUNTIME_API UHLARTISubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Begin USubsystem
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	// End USubsystem

    /**
     * Called when the connection to the RTI is updated.
     * Passes a boolean containing whether or not the RTI is currently connected.
     */
    FRtiConnectionStateUpdated OnRtiConnectionUpdated;

    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    void ConnectRTI();
    void ConnectRTI(ECallbackModel CallbackModel);
    void ConnectRTI(ECallbackModel CallbackModel, rti1516_2025::RtiConfiguration const& Configuration);
    void ConnectRTI(ECallbackModel CallbackModel, rti1516_2025::Credentials const& Credentials);
	void ConnectRTI(ECallbackModel CallbackModel, rti1516_2025::RtiConfiguration const& Configuration, rti1516_2025::Credentials const& Credentials);

    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void DisconnectRTI();

	void CreateFederationExecution(FString FederationName, FString FomModule, FString LogicalTimeImplementationName);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void CreateOrJoinFederationExecution(FString FederationName, FString FederateType, FString FederateName, TArray<FString> AdditionalFomModules, FString LogicalTimeImplementationName);
	void CreateFederationExecutionWithMIM(FString FederationName, TArray<FString> FomModules, FString MimModule, FString LogicalTimeImplementationName = "");
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void DestroyFederationExecution(FString FederationName);
	void ListFederationExecutions();
	void ListFederationExecutionMembers(FString FederationName);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void JoinFederationExecution(FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules);
	void JoinFederationExecution(FString FederateName, FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void ResignFederationExecution();
	void ResignFederationExecution(EResignAction EResignAction);
    void RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, rti1516_2025::VariableLengthData const& UserSuppliedTag);
	void RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, rti1516_2025::VariableLengthData const& UserSuppliedTag, rti1516_2025::FederateHandleSet const& SynchronizationSet);
	void SynchronizationPointAchieved(FString SynchronizationPointLabel, bool Successfully);
    void RequestFederationSave(FString Label);
	void RequestFederationSave(FString Label, rti1516_2025::LogicalTime const& Time);
	void FederateSaveBegun();
	void FederateSaveComplete();
	void FederateSaveNotComplete();
	void AbortFederationSave();
	void QueryFederationSaveStatus();
	void RequestFederationRestore(FString Label);
	void FederateRestoreComplete();
	void FederateRestoreNotComplete();
	void AbortFederationRestore();
	void QueryFederationRestoreStatus();

	/////////////////////////////////////
	// Declaration Management Services //
	/////////////////////////////////////

    void PublishObjectClassAttributes(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSet const& Attributes);
    void UnpublishObjectClass(rti1516_2025::ObjectClassHandle const& ObjectClass);
    void UnpublishObjectClassAttributes(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSet const& Attributes);
    void PublishInteractionClass(rti1516_2025::InteractionClassHandle const& InteractionClass);
    void UnpublishInteractionClass(rti1516_2025::InteractionClassHandle const& InteractionClass);
    void PublishObjectClassDirectedInteractions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::InteractionClassHandleSet const& InteractionClasses);
    void UnpublishObjectClassDirectedInteractions(rti1516_2025::ObjectClassHandle const& ObjectClass);
    void UnpublishObjectClassDirectedInteractions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::InteractionClassHandleSet const& InteractionClasses);
    void SubscribeObjectClassAttributes(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSet const& Attributes, bool Active = true, FString UpdateRateDesignator = "");
    void UnsubscribeObjectClass(rti1516_2025::ObjectClassHandle const& ObjectClass);
    void UnsubscribeObjectClassAttributes(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSet const& Attributes);
    void SubscribeInteractionClass(rti1516_2025::InteractionClassHandle const& InteractionClass, bool Active = true);
    void UnsubscribeInteractionClass(rti1516_2025::InteractionClassHandle const& InteractionClass);
    void SubscribeObjectClassDirectedInteractions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::InteractionClassHandleSet const& InteractionClasses, bool Universally = false);
    void UnsubscribeObjectClassDirectedInteractions(rti1516_2025::ObjectClassHandle const& ObjectClass);
    void UnsubscribeObjectClassDirectedInteractions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::InteractionClassHandleSet const& InteractionClasses);

    ////////////////////////////////
    // Object Management Services //
    ////////////////////////////////

    void ReserveObjectInstanceName(FString ObjectInstanceName);
    void ReleaseObjectInstanceName(FString ObjectInstanceName);
    void ReserveMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames);
    void ReleaseMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames);
    rti1516_2025::ObjectInstanceHandle RegisterObjectInstance(FString ObjectClassName);
    /*ObjectInstanceHandle RegisterObjectInstance(rti1516_2025::ObjectClassHandle const& ObjectClass);
    ObjectInstanceHandle RegisterObjectInstance(rti1516_2025::ObjectClassHandle const& ObjectClass, FString ObjectInstanceName);*/
    void UpdateAttributeValues(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleValueMap const& AttributeValues, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    rti1516_2025::MessageRetractionHandle UpdateAttributeValues(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleValueMap const& AttributeValues, rti1516_2025::VariableLengthData const& UserSuppliedTag, rti1516_2025::LogicalTime const& Time);
    void SendInteraction(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::ParameterHandleValueMap const& ParameterValues, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    rti1516_2025::MessageRetractionHandle SendInteraction(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::ParameterHandleValueMap const& ParameterValues, rti1516_2025::VariableLengthData const& UserSuppliedTag, rti1516_2025::LogicalTime const& Time);
    void SendDirectedInteraction(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::ParameterHandleValueMap const& ParameterValues, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    rti1516_2025::MessageRetractionHandle SendDirectedInteraction(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::ParameterHandleValueMap const& ParameterValues,
        rti1516_2025::VariableLengthData const& UserSuppliedTag, rti1516_2025::LogicalTime const& Time);
    void DeleteObjectInstance(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    rti1516_2025::MessageRetractionHandle DeleteObjectInstance(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::VariableLengthData const& UserSuppliedTag, rti1516_2025::LogicalTime  const& Time);
    void LocalDeleteObjectInstance(rti1516_2025::ObjectInstanceHandle const& ObjectInstance);
    void RequestAttributeValueUpdate(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void RequestAttributeValueUpdate(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void RequestAttributeTransportationTypeChange(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::TransportationTypeHandle const& TransportationType);
    void ChangeDefaultAttributeTransportationType(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::TransportationTypeHandle const& TransportationType);
    void QueryAttributeTransportationType(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandle const& Attribute);
    void RequestInteractionTransportationTypeChange(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::TransportationTypeHandle const& TransportationType);
    void QueryInteractionTransportationType(rti1516_2025::FederateHandle const& Federate, rti1516_2025::InteractionClassHandle const& InteractionClass);


    ///////////////////////////////////
    // Ownership Management Services //
    ///////////////////////////////////

    void UnconditionalAttributeOwnershipDivestiture(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void NegotiatedAttributeOwnershipDivestiture(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void ConfirmDivestiture(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& confirmedAttributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipAcquisition(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& desiredAttributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipAcquisitionIfAvailable(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& desiredAttributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipReleaseDenied(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipDivestitureIfWanted(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes, rti1516_2025::VariableLengthData const& UserSuppliedTag, rti1516_2025::AttributeHandleSet& divestedAttributes);
    void CancelNegotiatedAttributeOwnershipDivestiture(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes);
    void CancelAttributeOwnershipAcquisition(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes);
    void QueryAttributeOwnership(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes);
    bool IsAttributeOwnedByFederate(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandle const& Attribute);

    //////////////////////////////
    // Time Management Services //
    //////////////////////////////

    void EnableTimeRegulation(rti1516_2025::LogicalTimeInterval const& Lookahead);
    void DisableTimeRegulation();
    void EnableTimeConstrained();
    void DisableTimeConstrained();
    void TimeAdvanceRequest(rti1516_2025::LogicalTime const& Time);
    void TimeAdvanceRequestAvailable(rti1516_2025::LogicalTime const& Time);
    void NextMessageRequest(rti1516_2025::LogicalTime const& Time);
    void NextMessageRequestAvailable(rti1516_2025::LogicalTime const& Time);
    void FlushQueueRequest(rti1516_2025::LogicalTime const& Time);
    void EnableAsynchronousDelivery();
    void DisableAsynchronousDelivery();
    bool QueryGALT(rti1516_2025::LogicalTime& Time);
    void QueryLogicalTime(rti1516_2025::LogicalTime& Time);
    bool QueryLITS(rti1516_2025::LogicalTime& Time);
    void ModifyLookahead(rti1516_2025::LogicalTimeInterval const& Lookahead);
    void QueryLookahead(rti1516_2025::LogicalTimeInterval& interval);
    void Retract(rti1516_2025::MessageRetractionHandle const& retraction);
    void ChangeAttributeOrderType(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSet const& Attributes, EOrderType OrderType);
    void ChangeDefaultAttributeOrderType(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSet const& Attributes, EOrderType OrderType);
    void ChangeInteractionOrderType(rti1516_2025::InteractionClassHandle const& InteractionClass, EOrderType OrderType);

    //////////////////////////////////
    // Data Distribution Management //
    //////////////////////////////////

    rti1516_2025::RegionHandle CreateRegion(rti1516_2025::DimensionHandleSet const& Dimensions);
    void CommitRegionModifications(rti1516_2025::RegionHandleSet const& Regions);
    void DeleteRegion(rti1516_2025::RegionHandle const& Region);
    rti1516_2025::ObjectInstanceHandle RegisterObjectInstanceWithRegions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    rti1516_2025::ObjectInstanceHandle RegisterObjectInstanceWithRegions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, FString ObjectInstanceName);
    void AssociateRegionsForUpdates(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    void UnassociateRegionsForUpdates(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    void SubscribeObjectClassAttributesWithRegions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, bool Active = true, FString UpdateRateDesignator = "");
    void UnsubscribeObjectClassAttributesWithRegions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    void SubscribeInteractionClassWithRegions(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::RegionHandleSet const& Regions, bool Active = true);
    void UnsubscribeInteractionClassWithRegions(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::RegionHandleSet const& Regions);
    void SendInteractionWithRegions(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::ParameterHandleValueMap const& ParameterValues, rti1516_2025::RegionHandleSet const& Regions, rti1516_2025::VariableLengthData const& UserSuppliedTag);
    rti1516_2025::MessageRetractionHandle SendInteractionWithRegions(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::ParameterHandleValueMap const& ParameterValues, rti1516_2025::RegionHandleSet const& Regions, 
        rti1516_2025::VariableLengthData const& UserSuppliedTag, rti1516_2025::LogicalTime const& Time);
    void RequestAttributeValueUpdateWithRegions(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, rti1516_2025::VariableLengthData const& UserSuppliedTag);

    //////////////////////////
    // RTI Support Services //
    //////////////////////////

    rti1516_2025::FederateHandle GetFederateHandle(FString FederateName);
    FString GetFederateName(rti1516_2025::FederateHandle const& Federate);
    rti1516_2025::ObjectClassHandle GetObjectClassHandle(FString ObjectClassName);
    FString GetObjectClassName(rti1516_2025::ObjectClassHandle const& ObjectClass);
    rti1516_2025::ObjectClassHandle GetKnownObjectClassHandle(rti1516_2025::ObjectInstanceHandle const& ObjectInstance);
    rti1516_2025::ObjectInstanceHandle GetObjectInstanceHandle(FString ObjectInstanceName);
    FString GetObjectInstanceName(rti1516_2025::ObjectInstanceHandle const& ObjectInstance);
    rti1516_2025::AttributeHandle GetAttributeHandle(rti1516_2025::ObjectClassHandle const& ObjectClass, FString AttributeName);
    FString GetAttributeName(rti1516_2025::ObjectClassHandle const& ObjectClass, rti1516_2025::AttributeHandle const& Attribute);
    double GetUpdateRateValue(FString UpdateRateDesignator);
    double GetUpdateRateValueForAttribute(rti1516_2025::ObjectInstanceHandle const& ObjectInstance, rti1516_2025::AttributeHandle const& Attribute);
    rti1516_2025::InteractionClassHandle GetInteractionClassHandle(FString InteractionClassName);
    FString GetInteractionClassName(rti1516_2025::InteractionClassHandle const& InteractionClass);
    rti1516_2025::ParameterHandle GetParameterHandle(rti1516_2025::InteractionClassHandle const& InteractionClass, FString ParameterName);
    FString GetParameterName(rti1516_2025::InteractionClassHandle const& InteractionClass, rti1516_2025::ParameterHandle const& Parameter);
    EOrderType GetOrderType(FString OrderTypeName);
    FString GetOrderName(EOrderType OrderType);
    rti1516_2025::TransportationTypeHandle GetTransportationTypeHandle(FString TransportationTypeName);
    FString GetTransportationTypeName(rti1516_2025::TransportationTypeHandle const& TransportationType);
    rti1516_2025::DimensionHandleSet GetAvailableDimensionsForObjectClass(rti1516_2025::ObjectClassHandle const& ObjectClass);
    rti1516_2025::DimensionHandleSet GetAvailableDimensionsForInteractionClass(rti1516_2025::InteractionClassHandle const& InteractionClass);
    rti1516_2025::DimensionHandle GetDimensionHandle(FString DimensionName);
    FString GetDimensionName(rti1516_2025::DimensionHandle const& Dimension);
    unsigned long GetDimensionUpperBound(rti1516_2025::DimensionHandle const& Dimension);
    rti1516_2025::DimensionHandleSet GetDimensionHandleSet(rti1516_2025::RegionHandle const& Region);
    rti1516_2025::RangeBounds GetRangeBounds(rti1516_2025::RegionHandle const& Region, rti1516_2025::DimensionHandle const& Dimension);
    void SetRangeBounds(rti1516_2025::RegionHandle const& Region, rti1516_2025::DimensionHandle const& Dimension, rti1516_2025::RangeBounds const& RangeBounds);
    unsigned long NormalizeServiceGroup(EServiceGroup ServiceGroup);
    unsigned long NormalizeFederateHandle(rti1516_2025::FederateHandle const& Federate);
    unsigned long NormalizeObjectClassHandle(rti1516_2025::ObjectClassHandle const& ObjectClass);
    unsigned long NormalizeInteractionClassHandle(rti1516_2025::InteractionClassHandle const& InteractionClass);
    unsigned long NormalizeObjectInstanceHandle(rti1516_2025::ObjectInstanceHandle const& ObjectInstance);
    bool GetObjectClassRelevanceAdvisorySwitch();
    void SetObjectClassRelevanceAdvisorySwitch(bool SwitchValue);
    bool GetAttributeRelevanceAdvisorySwitch();
    void SetAttributeRelevanceAdvisorySwitch(bool SwitchValue);
    bool GetAttributeScopeAdvisorySwitch();
    void SetAttributeScopeAdvisorySwitch(bool SwitchValue);
    bool GetInteractionRelevanceAdvisorySwitch();
    void SetInteractionRelevanceAdvisorySwitch(bool SwitchValue);
    bool GetConveyRegionDesignatorSetsSwitch();
    void SetConveyRegionDesignatorSetsSwitch(bool SwitchValue);
    EResignAction GetAutomaticResignDirective();
    void SetAutomaticResignDirective(EResignAction ResignAction);
    bool GetServiceReportingSwitch();
    void SetServiceReportingSwitch(bool SwitchValue);
    bool GetExceptionReportingSwitch();
    void SetExceptionReportingSwitch(bool SwitchValue);
    bool GetSendServiceReportsToFileSwitch();
    void SetSendServiceReportsToFileSwitch(bool SwitchValue);
    bool GetAutoProvideSwitch();
    bool GetDelaySubscriptionEvaluationSwitch();
    bool GetAdvisoriesUseKnownClassSwitch();
    bool GetAllowRelaxedDDMSwitch();
    bool GetNonRegulatedGrantSwitch();
    bool EvokeCallback(double ApproximateMinimumTimeInSeconds);
    bool EvokeMultipleCallbacks(double ApproximateMinimumTimeInSeconds, double ApproximateMaximumTimeInSeconds);
    void EnableCallbacks();
    void DisableCallbacks();

    ///////////////////////////
    // API Specific Services //
    ///////////////////////////

    std::unique_ptr<rti1516_2025::LogicalTimeFactory> GetTimeFactory();
    rti1516_2025::FederateHandle DecodeFederateHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::ObjectClassHandle DecodeObjectClassHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::InteractionClassHandle DecodeInteractionClassHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::ObjectInstanceHandle DecodeObjectInstanceHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::AttributeHandle DecodeAttributeHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::ParameterHandle DecodeParameterHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::DimensionHandle DecodeDimensionHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::MessageRetractionHandle DecodeMessageRetractionHandle(rti1516_2025::VariableLengthData const& EncodedValue);
    rti1516_2025::RegionHandle DecodeRegionHandle(rti1516_2025::VariableLengthData const& EncodedValue);

    ///////////////////
    // TMap Services //
    ///////////////////

    rti1516_2025::ObjectClassHandle FindOrAddObjectClassHandle(FString ObjectClassName);
    FString FindOrAddObjectClassName(rti1516_2025::ObjectClassHandle ObjectClassHandle);

public:
	std::unique_ptr<rti1516_2025::RTIambassador> RtiAmbassador;
    TMap<FString, rti1516_2025::ObjectClassHandle> ObjectClassHandlesMap;
    TMap<rti1516_2025::ObjectClassHandle*, FString> ObjectClassNamesMap;
    bool RtiConnected = false;
};
