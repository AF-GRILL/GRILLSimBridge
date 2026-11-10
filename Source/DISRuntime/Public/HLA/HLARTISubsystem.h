// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

//Project headers
#include "HLAEnumsAndStructs.h"
#include "HLAMapHandleHashing.h"

//Unreal Engine headers
#include "Async/Future.h"
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SubclassOf.h"

//Third party headers
#include <RTI/RTIambassador.h>
#include <RTI/RangeBounds.h>
#include <RTI/time/LogicalTimeFactory.h>
#include <RTI/RtiConfiguration.h>

//Generated header
#include "HLARTISubsystem.generated.h"

//Forward declarations
class HLAFederateAmbassador;
class UHLAFederateSubsystem;

DECLARE_LOG_CATEGORY_EXTERN(LogRTISubsystem, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRtiConnectionStateUpdated, bool, IsConnected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFederationExecutionStateUpdated, bool, InFederationExecution, FString, FederateNameUsed);

/// <summary>
/// A GameInstanceSubsystem that ports the RTI Ambassador callbacks into Unreal Engine.
/// </summary>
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
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|RTI Subsystem|Events")
	FRtiConnectionStateUpdated OnRtiConnectionUpdated;
	/**
	 * Called when the federate joins or resigns from a federation execution.
	 * Passes a boolean containing whether or not a federation execution is currently joined.
	 */
	UPROPERTY(BlueprintAssignable, Category = "GRILL DIS|HLA|RTI Subsystem|Events")
	FFederationExecutionStateUpdated OnFederationExecutionUpdated;

	/// <summary>
	/// Gets whether or not an RTI is currently connected to.
	/// </summary>
	/// <returns>Whether or not an RTI is connected.</returns>
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool GetRTIConnected() const;
	/// <summary>
	/// Gets whether or not a federation is currently joined.
	/// </summary>
	/// <returns>Whether or not a federation is currently joined</returns>
	UFUNCTION(BlueprintPure, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool GetFederationJoined() const;

	bool IsRTIValidAndConnected();
	bool IsFederationExecutionValid();
	void NotifyFederateSubsystemReady(UHLAFederateSubsystem* FedSubsystem);
	void UnbindFederateSubsystem();

	TFuture<bool> ConnectRTI(rti1516_2025::RtiConfiguration Configuration);
	TFuture<bool> ConnectRtiAndJoinFederationExecution(FRtiConfiguration Configuration, FFederationExecution FedExecution);

	void HandleRtiConnectionLostCallback();
	void HandleFederateResignedCallback();

	/// <summary>
	/// Attempts to disconnect from the RTI if one is connected to.
	/// </summary>
	/// <returns>Whether or not the RTI was successfully disconnected from.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool DisconnectRTI();

	/// <summary>
	/// Creates a federation execution with the given configuration info.
	/// </summary>
	/// <param name="FederationName">The name of the federation execution.</param>
	/// <param name="FomModules">The file paths to the FOMs that the federation execution will use. File paths should be relative to the machine the RTI is running on.</param>
	/// <param name="LogicalTimeImplementationName">The name of the logical time implementation.</param>
	/// <returns>Whether or not the Federation Execution was created.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool CreateFederationExecution(FString FederationName, TArray<FString> FomModules, FString LogicalTimeImplementationName);
	/// <summary>
	/// Creates a federation execution with the given configuration info. Attempts to join it after creating it. Only one federation execution may be joined at a time.
	/// </summary>
	/// <param name="FedExecution">The configuration info for the federation execution to create and join.</param>
	/// <param name="LogicalTimeImplementationName">The name of the logical time implementation.</param>
	/// <returns>Whether or not the Federation Execution was created and joined.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool CreateAndJoinFederationExecution(FFederationExecution FedExecution, FString LogicalTimeImplementationName = "");
	/// <summary>
	/// Creates a federation execution with the given configuration info.
	/// </summary>
	/// <param name="FederationName">The name of the federation execution.</param>
	/// <param name="FomModules">The file paths to the FOMs that the federation execution will use. File paths should be relative to the machine the RTI is running on.</param>
	/// <param name="MimModule">Path to custom MOM Initialization Module XML.</param>
	/// <param name="LogicalTimeImplementationName">The name of the logical time implementation.</param>
	/// <returns>Whether or not the Federation Execution was created.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool CreateFederationExecutionWithMIM(FString FederationName, TArray<FString> FomModules, FString MimModule, FString LogicalTimeImplementationName = "");
	/// <summary>
	/// Creates a federation execution with the given configuration info. Attempts to join it after creating it. Only one federation execution may be joined at a time.
	/// </summary>
	/// <param name="FedExecution">The configuration info for the federation execution to create and join.</param>
	/// <param name="MimModule">Path to custom MOM Initialization Module XML.</param>
	/// <param name="LogicalTimeImplementationName">The name of the logical time implementation.</param>
	/// <returns>Whether or not the Federation Execution was created and joined.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool CreateAndJoinFederationExecutionWithMIM(FFederationExecution FedExecution, FString MimModule, FString LogicalTimeImplementationName = "");
	/// <summary>
	/// Destroys the federation execution with the given name.
	/// </summary>
	/// <param name="FederationName">The name of the federation execution to destroy.</param>
	/// <returns>Whether or not the Federation Execution was destroyed.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool DestroyFederationExecution(FString FederationName);
	void ListFederationExecutions();
	void ListFederationExecutionMembers(FString FederationName);
	/// <summary>
	/// Attempts to join a federation execution with the given configuration info. Only one federation execution may be joined at a time.
	/// </summary>
	/// <param name="FedExecution">The configuration info for the federation execution to create and join.</param>
	/// <returns>Whether or not the Federation Execution was joined.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool JoinFederationExecution(FFederationExecution FedExecution);
	/// <summary>
	/// Resigns from the currently joined federation execution.
	/// </summary>
	/// <returns>Whether or not the Federation Execution was resigned.</returns>
	UFUNCTION(BlueprintCallable, Category = "GRILL DIS|HLA|RTI Subsystem")
	bool ResignFederationExecution();
	bool ResignFederationExecution(rti1516_2025::ResignAction EResignAction);
	void RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void RegisterFederationSynchronizationPoint(FString SynchronizationPointLabel, const rti1516_2025::VariableLengthData& UserSuppliedTag, const rti1516_2025::FederateHandleSet& SynchronizationSet);
	void SynchronizationPointAchieved(FString SynchronizationPointLabel, bool Successfully);
	void RequestFederationSave(FString Label);
	void RequestFederationSave(FString Label, const rti1516_2025::LogicalTime& Time);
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

	void PublishObjectClassAttributes(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSet& Attributes);
	void UnpublishObjectClass(const rti1516_2025::ObjectClassHandle& ObjectClass);
	void UnpublishObjectClassAttributes(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSet& Attributes);
	void PublishInteractionClass(const rti1516_2025::InteractionClassHandle& InteractionClass);
	void UnpublishInteractionClass(const rti1516_2025::InteractionClassHandle& InteractionClass);
	void PublishObjectClassDirectedInteractions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::InteractionClassHandleSet& InteractionClasses);
	void UnpublishObjectClassDirectedInteractions(const rti1516_2025::ObjectClassHandle& ObjectClass);
	void UnpublishObjectClassDirectedInteractions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::InteractionClassHandleSet& InteractionClasses);
	void SubscribeObjectClassAttributes(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSet& Attributes, bool Active = true, FString UpdateRateDesignator = "");
	void UnsubscribeObjectClass(const rti1516_2025::ObjectClassHandle& ObjectClass);
	void UnsubscribeObjectClassAttributes(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSet& Attributes);
	void SubscribeInteractionClass(const rti1516_2025::InteractionClassHandle& InteractionClass, bool Active = true);
	void UnsubscribeInteractionClass(const rti1516_2025::InteractionClassHandle& InteractionClass);
	void SubscribeObjectClassDirectedInteractions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::InteractionClassHandleSet& InteractionClasses, bool Universally = false);
	void UnsubscribeObjectClassDirectedInteractions(const rti1516_2025::ObjectClassHandle& ObjectClass);
	void UnsubscribeObjectClassDirectedInteractions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::InteractionClassHandleSet& InteractionClasses);

	////////////////////////////////
	// Object Management Services //
	////////////////////////////////

	void ReserveObjectInstanceName(FString ObjectInstanceName);
	void ReleaseObjectInstanceName(FString ObjectInstanceName);
	void ReserveMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames);
	void ReleaseMultipleObjectInstanceNames(TArray<FString> ObjectInstanceNames);
	rti1516_2025::ObjectInstanceHandle RegisterObjectInstance(FString ObjectClassName);
	rti1516_2025::ObjectInstanceHandle RegisterObjectInstance(const rti1516_2025::ObjectClassHandle& ObjectClass);
	rti1516_2025::ObjectInstanceHandle RegisterObjectInstance(const rti1516_2025::ObjectClassHandle& ObjectClass, FString ObjectInstanceName);
	void UpdateAttributeValues(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleValueMap& AttributeValues, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	rti1516_2025::MessageRetractionHandle UpdateAttributeValues(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleValueMap& AttributeValues, const rti1516_2025::VariableLengthData& UserSuppliedTag, const rti1516_2025::LogicalTime& Time);
	void SendInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	rti1516_2025::MessageRetractionHandle SendInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues, const rti1516_2025::VariableLengthData& UserSuppliedTag, const rti1516_2025::LogicalTime& Time);
	void SendDirectedInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::ParameterHandleValueMap& ParameterValues, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	rti1516_2025::MessageRetractionHandle SendDirectedInteraction(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::ParameterHandleValueMap& ParameterValues,
		const rti1516_2025::VariableLengthData& UserSuppliedTag, const rti1516_2025::LogicalTime& Time);
	void DeleteObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	rti1516_2025::MessageRetractionHandle DeleteObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::VariableLengthData& UserSuppliedTag, const rti1516_2025::LogicalTime& Time);
	void LocalDeleteObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);
	void RequestAttributeValueUpdate(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void RequestAttributeValueUpdate(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void RequestAttributeTransportationTypeChange(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::TransportationTypeHandle& TransportationType);
	void ChangeDefaultAttributeTransportationType(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::TransportationTypeHandle& TransportationType);
	void QueryAttributeTransportationType(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandle& Attribute);
	void RequestInteractionTransportationTypeChange(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::TransportationTypeHandle& TransportationType);
	void QueryInteractionTransportationType(const rti1516_2025::FederateHandle& Federate, const rti1516_2025::InteractionClassHandle& InteractionClass);


	///////////////////////////////////
	// Ownership Management Services //
	///////////////////////////////////

	void UnconditionalAttributeOwnershipDivestiture(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void NegotiatedAttributeOwnershipDivestiture(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void ConfirmDivestiture(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& ConfirmedAttributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void AttributeOwnershipAcquisition(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& DesiredAttributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void AttributeOwnershipAcquisitionIfAvailable(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& DesiredAttributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void AttributeOwnershipReleaseDenied(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	void AttributeOwnershipDivestitureIfWanted(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes, const rti1516_2025::VariableLengthData& UserSuppliedTag, rti1516_2025::AttributeHandleSet& DivestedAttributes);
	void CancelNegotiatedAttributeOwnershipDivestiture(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	void CancelAttributeOwnershipAcquisition(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	void QueryAttributeOwnership(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes);
	bool IsAttributeOwnedByFederate(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandle& Attribute);

	//////////////////////////////
	// Time Management Services //
	//////////////////////////////

	void EnableTimeRegulation(const rti1516_2025::LogicalTimeInterval& Lookahead);
	void DisableTimeRegulation();
	void EnableTimeConstrained();
	void DisableTimeConstrained();
	void TimeAdvanceRequest(const rti1516_2025::LogicalTime& Time);
	void TimeAdvanceRequestAvailable(const rti1516_2025::LogicalTime& Time);
	void NextMessageRequest(const rti1516_2025::LogicalTime& Time);
	void NextMessageRequestAvailable(const rti1516_2025::LogicalTime& Time);
	void FlushQueueRequest(const rti1516_2025::LogicalTime& Time);
	void EnableAsynchronousDelivery();
	void DisableAsynchronousDelivery();
	bool QueryGALT(rti1516_2025::LogicalTime& Time);
	void QueryLogicalTime(rti1516_2025::LogicalTime& Time);
	bool QueryLITS(rti1516_2025::LogicalTime& Time);
	void ModifyLookahead(const rti1516_2025::LogicalTimeInterval& Lookahead);
	void QueryLookahead(rti1516_2025::LogicalTimeInterval& Interval);
	void Retract(const rti1516_2025::MessageRetractionHandle& Retraction);
	void ChangeAttributeOrderType(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSet& Attributes, rti1516_2025::OrderType Order);
	void ChangeDefaultAttributeOrderType(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSet& Attributes, rti1516_2025::OrderType Order);
	void ChangeInteractionOrderType(const rti1516_2025::InteractionClassHandle& InteractionClass, rti1516_2025::OrderType Order);

	//////////////////////////////////
	// Data Distribution Management //
	//////////////////////////////////

	rti1516_2025::RegionHandle CreateRegion(const rti1516_2025::DimensionHandleSet& Dimensions);
	void CommitRegionModifications(const rti1516_2025::RegionHandleSet& Regions);
	void DeleteRegion(const rti1516_2025::RegionHandle& Region);
	rti1516_2025::ObjectInstanceHandle RegisterObjectInstanceWithRegions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions);
	rti1516_2025::ObjectInstanceHandle RegisterObjectInstanceWithRegions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, FString ObjectInstanceName);
	void AssociateRegionsForUpdates(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions);
	void UnassociateRegionsForUpdates(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions);
	void SubscribeObjectClassAttributesWithRegions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, bool Active = true, FString UpdateRateDesignator = "");
	void UnsubscribeObjectClassAttributesWithRegions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions);
	void SubscribeInteractionClassWithRegions(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::RegionHandleSet& Regions, bool Active = true);
	void UnsubscribeInteractionClassWithRegions(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::RegionHandleSet& Regions);
	void SendInteractionWithRegions(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues, const rti1516_2025::RegionHandleSet& Regions, const rti1516_2025::VariableLengthData& UserSuppliedTag);
	rti1516_2025::MessageRetractionHandle SendInteractionWithRegions(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandleValueMap& ParameterValues, const rti1516_2025::RegionHandleSet& Regions,
		const rti1516_2025::VariableLengthData& UserSuppliedTag, const rti1516_2025::LogicalTime& Time);
	void RequestAttributeValueUpdateWithRegions(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandleSetRegionHandleSetPairVector& AttributesAndRegions, const rti1516_2025::VariableLengthData& UserSuppliedTag);

	//////////////////////////
	// RTI Support Services //
	//////////////////////////

	rti1516_2025::FederateHandle GetFederateHandle(FString FederateName);
	FString GetFederateName(const rti1516_2025::FederateHandle& Federate);
	rti1516_2025::ObjectClassHandle GetObjectClassHandle(FString ObjectClassName);
	FString GetObjectClassName(const rti1516_2025::ObjectClassHandle& ObjectClass);
	rti1516_2025::ObjectClassHandle GetKnownObjectClassHandle(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);
	rti1516_2025::ObjectInstanceHandle GetObjectInstanceHandle(FString ObjectInstanceName);
	FString GetObjectInstanceName(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);
	rti1516_2025::AttributeHandle GetAttributeHandle(const rti1516_2025::ObjectClassHandle& ObjectClass, FString AttributeName);
	FString GetAttributeName(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandle& Attribute);
	double GetUpdateRateValue(FString UpdateRateDesignator);
	double GetUpdateRateValueForAttribute(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::AttributeHandle& Attribute);
	rti1516_2025::InteractionClassHandle GetInteractionClassHandle(FString InteractionClassName);
	FString GetInteractionClassName(const rti1516_2025::InteractionClassHandle& InteractionClass);
	rti1516_2025::ParameterHandle GetParameterHandle(const rti1516_2025::InteractionClassHandle& InteractionClass, FString ParameterName);
	FString GetParameterName(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandle& Parameter);
	rti1516_2025::OrderType GetOrderType(FString OrderTypeName);
	FString GetOrderName(rti1516_2025::OrderType Order);
	rti1516_2025::TransportationTypeHandle GetTransportationTypeHandle(FString TransportationTypeName);
	FString GetTransportationTypeName(const rti1516_2025::TransportationTypeHandle& TransportationType);
	rti1516_2025::DimensionHandleSet GetAvailableDimensionsForObjectClass(const rti1516_2025::ObjectClassHandle& ObjectClass);
	rti1516_2025::DimensionHandleSet GetAvailableDimensionsForInteractionClass(const rti1516_2025::InteractionClassHandle& InteractionClass);
	rti1516_2025::DimensionHandle GetDimensionHandle(FString DimensionName);
	FString GetDimensionName(const rti1516_2025::DimensionHandle& Dimension);
	unsigned long GetDimensionUpperBound(const rti1516_2025::DimensionHandle& Dimension);
	rti1516_2025::DimensionHandleSet GetDimensionHandleSet(const rti1516_2025::RegionHandle& Region);
	rti1516_2025::RangeBounds GetRangeBounds(const rti1516_2025::RegionHandle& Region, const rti1516_2025::DimensionHandle& Dimension);
	void SetRangeBounds(const rti1516_2025::RegionHandle& Region, const rti1516_2025::DimensionHandle& Dimension, const rti1516_2025::RangeBounds& Range);
	unsigned long NormalizeServiceGroup(const rti1516_2025::ServiceGroup ServiceGroup);
	unsigned long NormalizeFederateHandle(const rti1516_2025::FederateHandle& Federate);
	unsigned long NormalizeObjectClassHandle(const rti1516_2025::ObjectClassHandle& ObjectClass);
	unsigned long NormalizeInteractionClassHandle(const rti1516_2025::InteractionClassHandle& InteractionClass);
	unsigned long NormalizeObjectInstanceHandle(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);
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
	rti1516_2025::ResignAction GetAutomaticResignDirective();
	void SetAutomaticResignDirective(rti1516_2025::ResignAction ResignAction);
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
	rti1516_2025::FederateHandle DecodeFederateHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::ObjectClassHandle DecodeObjectClassHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::InteractionClassHandle DecodeInteractionClassHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::ObjectInstanceHandle DecodeObjectInstanceHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::AttributeHandle DecodeAttributeHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::ParameterHandle DecodeParameterHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::DimensionHandle DecodeDimensionHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::MessageRetractionHandle DecodeMessageRetractionHandle(const rti1516_2025::VariableLengthData& EncodedValue);
	rti1516_2025::RegionHandle DecodeRegionHandle(const rti1516_2025::VariableLengthData& EncodedValue);

	///////////////////
	// TMap Services //
	///////////////////

	TSharedPtr<HLAFederateAmbassador> FedAmbassador;

	rti1516_2025::ObjectClassHandle FindObjectClassHandleByName(FString ObjectClassName);
	FString FindObjectClassNameByHandle(const rti1516_2025::ObjectClassHandle& ObjectClass);
	bool RemoveFromObjectClassMaps(FString ObjectClassNameToRemove);
	bool RemoveFromObjectClassMaps(const rti1516_2025::ObjectClassHandle& ObjectClassHandleToRemove);

	rti1516_2025::ObjectInstanceHandle FindObjectInstanceHandleByName(FString ObjectInstanceName);
	FString FindObjectInstanceNameByHandle(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);

	rti1516_2025::ObjectClassHandle FindObjectClassHandleByObjectInstance(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);
	bool RemoveFromAllObjectInstanceMaps(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);
	bool RemoveFromAllObjectInstanceMaps(FString ObjectInstanceName);
	void AddToAllObjectInstanceMaps(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, FString ObjectInstanceName);
	void AddToAllObjectInstanceMaps(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::ObjectClassHandle& ObjectClass);
	void AddToAllObjectInstanceMaps(const rti1516_2025::ObjectInstanceHandle& ObjectInstance, const rti1516_2025::ObjectClassHandle& ObjectClass, FString ObjectInstanceName);

	rti1516_2025::AttributeHandle FindAttributeHandleByName(const rti1516_2025::ObjectClassHandle& ObjectClass, FString AttributeName);
	FString FindAttributeNameByHandle(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandle& Attribute);
	bool RemoveFromAttributeMaps(const rti1516_2025::ObjectClassHandle& ObjectClass, FString AttributeName);
	bool RemoveFromAttributeMaps(const rti1516_2025::ObjectClassHandle& ObjectClass, const rti1516_2025::AttributeHandle& Attribute);

	rti1516_2025::InteractionClassHandle FindInteractionClassHandleByName(FString InteractionClassName);
	FString FindInteractionClassNameByHandle(const rti1516_2025::InteractionClassHandle& InteractionClass);
	bool RemoveFromInteractionClassMaps(FString InteractionClassName);
	bool RemoveFromInteractionClassMaps(const rti1516_2025::InteractionClassHandle& InteractionClass);

	rti1516_2025::ParameterHandle FindParameterHandleByName(const rti1516_2025::InteractionClassHandle& InteractionClass, FString ParameterName);
	FString FindParameterNameByHandle(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandle& Parameter);
	bool RemoveFromParameterMaps(const rti1516_2025::InteractionClassHandle& InteractionClass, FString ParameterName);
	bool RemoveFromParameterMaps(const rti1516_2025::InteractionClassHandle& InteractionClass, const rti1516_2025::ParameterHandle& Parameter);

	rti1516_2025::OrderType FindOrderTypeByName(FString OrderTypeName);
	FString FindOrderTypeNameByHandle(rti1516_2025::OrderType OrderTypeHandle);

	rti1516_2025::TransportationTypeHandle FindTransportationTypeHandleByName(FString TransportationTypeName);
	FString FindTransportationTypeNameByHandle(const rti1516_2025::TransportationTypeHandle& TransportationType);

	rti1516_2025::DimensionHandleSet FindDimensionHandlesByObjectClass(const rti1516_2025::ObjectClassHandle& ObjectClass);
	rti1516_2025::DimensionHandleSet FindDimensionHandlesByInteractionClass(const rti1516_2025::InteractionClassHandle& InteractionClass);

	unsigned long FindDimensionUpperBoundByHandle(const rti1516_2025::DimensionHandle& Dimension);
	rti1516_2025::DimensionHandle FindDimensionHandleByName(FString DimensionName);
	FString FindDimensionNameByHandle(const rti1516_2025::DimensionHandle& Dimension);

private:
	void ClearAllMaps();

	bool RemoveFromObjectClassHandleByInstanceMap(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);
	bool RemoveFromObjectInstanceMaps(const rti1516_2025::ObjectInstanceHandle& ObjectInstance);

	TSharedPtr<rti1516_2025::RTIambassador> RtiAmbassador;

	TMap<FString, rti1516_2025::ObjectClassHandle> ObjectClassHandlesMap;
	TMap<rti1516_2025::ObjectClassHandle, FString> ObjectClassNamesMap;

	TMap<FString, rti1516_2025::ObjectInstanceHandle> ObjectInstanceHandlesMap;
	TMap<rti1516_2025::ObjectInstanceHandle, FString> ObjectInstanceNamesMap;

	TMap<rti1516_2025::ObjectInstanceHandle, rti1516_2025::ObjectClassHandle> ObjectClassHandleByInstanceMap;

	TMap<TPair<rti1516_2025::ObjectClassHandle, FString>, rti1516_2025::AttributeHandle> AttributeHandlesMap;
	TMap<TPair<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandle>, FString> AttributeNamesMap;

	TMap<FString, rti1516_2025::InteractionClassHandle> InteractionClassHandlesMap;
	TMap<rti1516_2025::InteractionClassHandle, FString> InteractionClassNamesMap;

	TMap<TPair<rti1516_2025::InteractionClassHandle, FString>, rti1516_2025::ParameterHandle> ParameterHandlesMap;
	TMap<TPair<rti1516_2025::InteractionClassHandle, rti1516_2025::ParameterHandle>, FString> ParameterNamesMap;

	TMap<FString, rti1516_2025::OrderType> OrderTypeHandlesMap;
	TMap<rti1516_2025::OrderType, FString> OrderTypeNamesMap;

	TMap<FString, rti1516_2025::TransportationTypeHandle> TransportationTypeHandlesMap;
	TMap<rti1516_2025::TransportationTypeHandle, FString> TransportationTypeNamesMap;

	TMap<rti1516_2025::ObjectClassHandle, rti1516_2025::DimensionHandleSet> ObjectDimensionHandlesMap;
	TMap<rti1516_2025::InteractionClassHandle, rti1516_2025::DimensionHandleSet> InteractionDimensionHandlesMap;

	TMap<rti1516_2025::DimensionHandle, unsigned long> DimensionUpperBoundMap;
	TMap<FString, rti1516_2025::DimensionHandle> DimensionHandlesMap;
	TMap<rti1516_2025::DimensionHandle, FString> DimensionNamesMap;

	TMap<rti1516_2025::ObjectClassHandle, rti1516_2025::AttributeHandleSet> PublishedObjectClassAttributesMap;
	TSet<rti1516_2025::InteractionClassHandle> PublishedInteractionsSet;
	TMap<rti1516_2025::ObjectClassHandle, rti1516_2025::InteractionClassHandleSet> PublishedDirectedInteractionsSet;

	bool ConnectingToRTI = false;
	bool RtiConnected = false;
	bool JoinedExecution = false;
};
