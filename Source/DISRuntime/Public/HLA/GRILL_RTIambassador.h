// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/RTIambassador.h>
#include <RTI/RangeBounds.h>
#include <RTI/time/LogicalTimeFactory.h>

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HLA/GRILL_FederateAmbassador.h"
#include "HLA/HLAEnumsAndStructs.h"
#include "GRILL_RTIambassador.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogRtiAmbassador, Log, All);

using namespace rti1516_2025;

UCLASS(meta = (BlueprintSpawnableComponent))
class DISRUNTIME_API UGRILL_RTIambassador : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Begin USubsystem
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	// End USubsystem

    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    void ConnectRTI();

    //void ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel);
    //void ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel, RtiConfiguration const& Configuration);
    //void ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel, Credentials const& Credentials);
	//void ConnectRTI(UGRILL_FederateAmbassador FederateAmbassador, ECallbackModel CallbackModel, RtiConfiguration const& Configuration, Credentials const& Credentials);

    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void DisconnectRTI();

	//void CreateFederationExecution(FString FederationName, FString FomModule, FString LogicalTimeImplementationName);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void CreateOrJoinFederationExecution(FString FederationName, FString FederateType, FString FederateName, TArray<FString> AdditionalFomModules, FString LogicalTimeImplementationName);
	void CreateFederationExecutionWithMIM(FString FederationName, TArray<FString> FomModules, FString MimModule, FString LogicalTimeImplementationName = "");
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void DestroyFederationExecution(FString FederationName);
	void ListFederationExecutions();
	void ListFederationExecutionMembers(FString FederationName);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void JoinFederationExecution(FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules);
	//void JoinFederationExecution(FString FederateName, FString FederateType, FString FederationName, TArray<FString> AdditionalFomModules);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void ResignFederationExecution();
	//void ResignFederationExecution(EResignAction EResignAction);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    void RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, VariableLengthData const& UserSuppliedTag);
	void RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, VariableLengthData const& UserSuppliedTag, FederateHandleSet const& SynchronizationSet);
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
	void SynchronizationPointAchieved(FString SynchronizationPointLabel, bool Successfully);
    void RequestFederationSave(FString Label);
	void RequestFederationSave(FString Label, LogicalTime const& Time);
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

    void PublishObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes);
    void UnpublishObjectClass(ObjectClassHandle const& ObjectClass);
    void UnpublishObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes);
    void PublishInteractionClass(InteractionClassHandle const& InteractionClass);
    void UnpublishInteractionClass(InteractionClassHandle const& InteractionClass);
    void PublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses);
    void UnpublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass);
    void UnpublishObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses);
    void SubscribeObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, bool Active = true, FString UpdateRateDesignator = "");
    void UnsubscribeObjectClass(ObjectClassHandle const& ObjectClass);
    void UnsubscribeObjectClassAttributes(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes);
    void SubscribeInteractionClass(InteractionClassHandle const& InteractionClass, bool Active = true);
    void UnsubscribeInteractionClass(InteractionClassHandle const& InteractionClass);
    void SubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses, bool Universally = false);
    void UnsubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass);
    void UnsubscribeObjectClassDirectedInteractions(ObjectClassHandle const& ObjectClass, InteractionClassHandleSet const& InteractionClasses);

    ////////////////////////////////
    // Object Management Services //
    ////////////////////////////////

    void ReserveObjectInstanceName(FString ObjectInstanceName);
    void ReleaseObjectInstanceName(FString ObjectInstanceName);
    void ReserveMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames);
    void ReleaseMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames);

    
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    void RegisterObjectInstance(FString const& ObjectClassName);
    //ObjectInstanceHandle RegisterObjectInstance(ObjectClassHandle const& ObjectClass);
    //ObjectInstanceHandle RegisterObjectInstance(ObjectClassHandle const& ObjectClass, FString ObjectInstanceName);


    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    void UpdateAttributeValues();
    //void UpdateAttributeValues(ObjectInstanceHandle const& ObjectInstance, AttributeHandleValueMap const& AttributeValues, VariableLengthData const& UserSuppliedTag);
    //MessageRetractionHandle UpdateAttributeValues(ObjectInstanceHandle const& ObjectInstance, AttributeHandleValueMap const& AttributeValues, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time);
    
    
    
    void SendInteraction(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag);
    
    
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    MessageRetractionHandle SendInteraction(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time);



    void SendDirectedInteraction(InteractionClassHandle const& InteractionClass, ObjectInstanceHandle const& ObjectInstance, ParameterHandleValueMap const& ParameterValues, VariableLengthData const& UserSuppliedTag);
    
    
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    MessageRetractionHandle SendDirectedInteraction(InteractionClassHandle const& InteractionClass, ObjectInstanceHandle const& ObjectInstance, ParameterHandleValueMap const& ParameterValues,
        VariableLengthData const& UserSuppliedTag, LogicalTime const& Time);



    void DeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance, VariableLengthData const& UserSuppliedTag);
    
    
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    MessageRetractionHandle DeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance, VariableLengthData const& UserSuppliedTag, LogicalTime  const& Time);



    void LocalDeleteObjectInstance(ObjectInstanceHandle const& ObjectInstance);
    void RequestAttributeValueUpdate(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag);
    void RequestAttributeValueUpdate(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag);
    void RequestAttributeTransportationTypeChange(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, TransportationTypeHandle const& TransportationType);
    void ChangeDefaultAttributeTransportationType(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, TransportationTypeHandle const& TransportationType);
    void QueryAttributeTransportationType(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute);
    void RequestInteractionTransportationTypeChange(InteractionClassHandle const& InteractionClass, TransportationTypeHandle const& TransportationType);
    void QueryInteractionTransportationType(FederateHandle const& Federate, InteractionClassHandle const& InteractionClass);


    ///////////////////////////////////
    // Ownership Management Services //
    ///////////////////////////////////

    void UnconditionalAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag);
    void NegotiatedAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag);
    void ConfirmDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& confirmedAttributes, VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipAcquisition(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& desiredAttributes, VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipAcquisitionIfAvailable(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& desiredAttributes, VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipReleaseDenied(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag);
    void AttributeOwnershipDivestitureIfWanted(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, VariableLengthData const& UserSuppliedTag, AttributeHandleSet& divestedAttributes);
    void CancelNegotiatedAttributeOwnershipDivestiture(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes);
    void CancelAttributeOwnershipAcquisition(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes);
    void QueryAttributeOwnership(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes);
    bool IsAttributeOwnedByFederate(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute);

    //////////////////////////////
    // Time Management Services //
    //////////////////////////////

    void EnableTimeRegulation(LogicalTimeInterval const& Lookahead);
    void DisableTimeRegulation();
    void EnableTimeConstrained();
    void DisableTimeConstrained();
    UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Ambassador")
    void TimeAdvanceRequest(LogicalTime const& Time);
    void TimeAdvanceRequestAvailable(LogicalTime const& Time);
    void NextMessageRequest(LogicalTime const& Time);
    void NextMessageRequestAvailable(LogicalTime const& Time);
    void FlushQueueRequest(LogicalTime const& Time);
    void EnableAsynchronousDelivery();
    void DisableAsynchronousDelivery();
    bool QueryGALT(LogicalTime& Time);
    void QueryLogicalTime(LogicalTime& Time);
    bool QueryLITS(LogicalTime& Time);
    void ModifyLookahead(LogicalTimeInterval const& Lookahead);
    void QueryLookahead(LogicalTimeInterval& interval);
    void Retract(MessageRetractionHandle const& retraction);
    void ChangeAttributeOrderType(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSet const& Attributes, EOrderType OrderType);
    void ChangeDefaultAttributeOrderType(ObjectClassHandle const& ObjectClass, AttributeHandleSet const& Attributes, EOrderType OrderType);
    void ChangeInteractionOrderType(InteractionClassHandle const& InteractionClass, EOrderType OrderType);

    //////////////////////////////////
    // Data Distribution Management //
    //////////////////////////////////

    RegionHandle CreateRegion(DimensionHandleSet const& Dimensions);
    void CommitRegionModifications(RegionHandleSet const& Regions);
    void DeleteRegion(RegionHandle const& Region);
    ObjectInstanceHandle RegisterObjectInstanceWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    ObjectInstanceHandle RegisterObjectInstanceWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, FString ObjectInstanceName);
    void AssociateRegionsForUpdates(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    void UnassociateRegionsForUpdates(ObjectInstanceHandle const& ObjectInstance, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    void SubscribeObjectClassAttributesWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, bool Active = true, FString UpdateRateDesignator = "");
    void UnsubscribeObjectClassAttributesWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions);
    void SubscribeInteractionClassWithRegions(InteractionClassHandle const& InteractionClass, RegionHandleSet const& Regions, bool Active = true);
    void UnsubscribeInteractionClassWithRegions(InteractionClassHandle const& InteractionClass, RegionHandleSet const& Regions);
    void sendInteractionWithRegions(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, RegionHandleSet const& Regions, VariableLengthData const& UserSuppliedTag);
    MessageRetractionHandle SendInteractionWithRegions(InteractionClassHandle const& InteractionClass, ParameterHandleValueMap const& ParameterValues, RegionHandleSet const& Regions, VariableLengthData const& UserSuppliedTag, LogicalTime const& Time);
    void RequestAttributeValueUpdateWithRegions(ObjectClassHandle const& ObjectClass, AttributeHandleSetRegionHandleSetPairVector const& AttributesAndRegions, VariableLengthData const& UserSuppliedTag);

    //////////////////////////
    // RTI Support Services //
    //////////////////////////

    FederateHandle GetFederateHandle(FString FederateName);
    FString GetFederateName(FederateHandle const& Federate);
    ObjectClassHandle GetObjectClassHandle(FString ObjectClassName);
    FString GetObjectClassName(ObjectClassHandle const& ObjectClass);
    ObjectClassHandle GetKnownObjectClassHandle(ObjectInstanceHandle const& ObjectInstance);
    ObjectInstanceHandle GetObjectInstanceHandle(FString ObjectInstanceName);
    FString GetObjectInstanceName(ObjectInstanceHandle const& ObjectInstance);
    AttributeHandle GetAttributeHandle(ObjectClassHandle const& ObjectClass, FString AttributeName);
    FString GetAttributeName(ObjectClassHandle const& ObjectClass, AttributeHandle const& Attribute);
    double GetUpdateRateValue(FString UpdateRateDesignator);
    double GetUpdateRateValueForAttribute(ObjectInstanceHandle const& ObjectInstance, AttributeHandle const& Attribute);
    InteractionClassHandle GetInteractionClassHandle(FString InteractionClassName);
    FString GetInteractionClassName(InteractionClassHandle const& InteractionClass);
    ParameterHandle GetParameterHandle(InteractionClassHandle const& InteractionClass, FString ParameterName);
    FString GetParameterName(InteractionClassHandle const& InteractionClass, ParameterHandle const& Parameter);
    EOrderType GetOrderType(FString OrderTypeName);
    FString GetOrderName(EOrderType OrderType);
    TransportationTypeHandle GetTransportationTypeHandle(FString TransportationTypeName);
    FString GetTransportationTypeName(TransportationTypeHandle const& TransportationType);
    DimensionHandleSet GetAvailableDimensionsForObjectClass(ObjectClassHandle const& ObjectClass);
    DimensionHandleSet GetAvailableDimensionsForInteractionClass(InteractionClassHandle const& InteractionClass);
    DimensionHandle GetDimensionHandle(FString DimensionName);
    FString GetDimensionName(DimensionHandle const& Dimension);
    unsigned long GetDimensionUpperBound(DimensionHandle const& Dimension);
    DimensionHandleSet GetDimensionHandleSet(RegionHandle const& Region);
    RangeBounds GetRangeBounds(RegionHandle const& Region, DimensionHandle const& Dimension);
    void SetRangeBounds(RegionHandle const& Region, DimensionHandle const& Dimension, RangeBounds const& RangeBounds);
    unsigned long NormalizeServiceGroup(EServiceGroup ServiceGroup);
    unsigned long NormalizeFederateHandle(FederateHandle const& Federate);
    unsigned long NormalizeObjectClassHandle(ObjectClassHandle const& ObjectClass);
    unsigned long NormalizeInteractionClassHandle(InteractionClassHandle const& InteractionClass);
    unsigned long NormalizeObjectInstanceHandle(ObjectInstanceHandle const& ObjectInstance);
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
    // API-specific services //
    ///////////////////////////

    std::unique_ptr<LogicalTimeFactory> GetTimeFactory();
    FederateHandle DecodeFederateHandle(VariableLengthData const& EncodedValue);
    ObjectClassHandle DecodeObjectClassHandle(VariableLengthData const& EncodedValue);
    InteractionClassHandle DecodeInteractionClassHandle(VariableLengthData const& EncodedValue);
    ObjectInstanceHandle DecodeObjectInstanceHandle(VariableLengthData const& EncodedValue);
    AttributeHandle DecodeAttributeHandle(VariableLengthData const& EncodedValue);
    ParameterHandle DecodeParameterHandle(VariableLengthData const& EncodedValue);
    DimensionHandle DecodeDimensionHandle(VariableLengthData const& EncodedValue);
    MessageRetractionHandle DecodeMessageRetractionHandle(VariableLengthData const& EncodedValue);
    RegionHandle DecodeRegionHandle(VariableLengthData const& EncodedValue);

public:
	std::unique_ptr<RTIambassador> rtiAmbassador;
    bool rtiConnected = false;
};
