#include "HLAResult.h"
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>

#include <RTI/Exception.h>
#include <RTI/RTI1516.h>
#include <RTI/encoding/EncodingConfig.h>

#define HLA_EXCEPTION_LIST(Ex) \
    Ex(AlreadyConnected) \
    Ex(AsynchronousDeliveryAlreadyDisabled) \
    Ex(AsynchronousDeliveryAlreadyEnabled) \
    Ex(AttributeAcquisitionWasNotRequested) \
    Ex(AttributeAlreadyBeingAcquired) \
    Ex(AttributeAlreadyBeingChanged) \
    Ex(AttributeAlreadyBeingDivested) \
    Ex(AttributeAlreadyOwned) \
    Ex(AttributeDivestitureWasNotRequested) \
    Ex(AttributeNotDefined) \
    Ex(AttributeNotOwned) \
    Ex(AttributeNotPublished) \
    Ex(AttributeRelevanceAdvisorySwitchIsOff) \
    Ex(AttributeRelevanceAdvisorySwitchIsOn) \
    Ex(AttributeScopeAdvisorySwitchIsOff) \
    Ex(AttributeScopeAdvisorySwitchIsOn) \
    Ex(CallNotAllowedFromWithinCallback) \
    Ex(ConnectionFailed) \
    Ex(CouldNotCreateLogicalTimeFactory) \
    Ex(CouldNotDecode) \
    Ex(CouldNotEncode) \
    Ex(CouldNotOpenFOM) \
    Ex(CouldNotOpenMIM) \
    Ex(DeletePrivilegeNotHeld) \
    Ex(DesignatorIsHLAstandardMIM) \
    Ex(RequestForTimeConstrainedPending) \
    Ex(RequestForTimeRegulationPending) \
    Ex(ErrorReadingFOM) \
    Ex(ErrorReadingMIM) \
    Ex(FederateAlreadyExecutionMember) \
    Ex(FederateHandleNotKnown) \
    Ex(FederateHasNotBegunSave) \
    Ex(FederateInternalError) \
    Ex(FederateIsExecutionMember) \
    Ex(FederateNameAlreadyInUse) \
    Ex(FederateNotExecutionMember) \
    Ex(FederateOwnsAttributes) \
    Ex(FederateServiceInvocationsAreBeingReportedViaMOM) \
    Ex(FederateUnableToUseTime) \
    Ex(FederatesCurrentlyJoined) \
    Ex(FederationExecutionAlreadyExists) \
    Ex(FederationExecutionDoesNotExist) \
    Ex(IllegalName) \
    Ex(IllegalTimeArithmetic) \
    Ex(InconsistentFOM) \
    Ex(InteractionClassAlreadyBeingChanged) \
    Ex(InteractionClassNotDefined) \
    Ex(InteractionClassNotPublished) \
    Ex(InteractionParameterNotDefined) \
    Ex(InteractionRelevanceAdvisorySwitchIsOff) \
    Ex(InteractionRelevanceAdvisorySwitchIsOn) \
    Ex(InTimeAdvancingState) \
    Ex(InvalidAttributeHandle) \
    Ex(InvalidCredentials) \
    Ex(InvalidDimensionHandle) \
    Ex(InvalidFederateHandle) \
    Ex(InvalidFOM) \
    Ex(InvalidInteractionClassHandle) \
    Ex(InvalidLogicalTime) \
    Ex(InvalidLogicalTimeInterval) \
    Ex(InvalidLookahead) \
    Ex(InvalidMIM) \
    Ex(InvalidObjectClassHandle) \
    Ex(InvalidObjectInstanceHandle) \
    Ex(InvalidOrderName) \
    Ex(InvalidOrderType) \
    Ex(InvalidParameterHandle) \
    Ex(InvalidRangeBound) \
    Ex(InvalidRegion) \
    Ex(InvalidResignAction) \
    Ex(InvalidRegionContext) \
    Ex(InvalidMessageRetractionHandle) \
    Ex(InvalidServiceGroup) \
    Ex(InvalidTransportationName) \
    Ex(InvalidTransportationTypeHandle) \
    Ex(InvalidUpdateRateDesignator) \
    Ex(LogicalTimeAlreadyPassed) \
    Ex(MessageCanNoLongerBeRetracted) \
    Ex(NameNotFound) \
    Ex(NameSetWasEmpty) \
    Ex(NoAcquisitionPending) \
    Ex(NotConnected) \
    Ex(ObjectClassNotDefined) \
    Ex(ObjectClassNotPublished) \
    Ex(ObjectClassRelevanceAdvisorySwitchIsOff) \
    Ex(ObjectClassRelevanceAdvisorySwitchIsOn) \
    Ex(ObjectInstanceNameInUse) \
    Ex(ObjectInstanceNameNotReserved) \
    Ex(ObjectInstanceNotKnown) \
    Ex(OwnershipAcquisitionPending) \
    Ex(RTIinternalError) \
    Ex(RegionDoesNotContainSpecifiedDimension) \
    Ex(RegionInUseForUpdateOrSubscription) \
    Ex(RegionNotCreatedByThisFederate) \
    Ex(ReportServiceInvocationsAreSubscribed) \
    Ex(RestoreInProgress) \
    Ex(RestoreNotInProgress) \
    Ex(RestoreNotRequested) \
    Ex(SaveInProgress) \
    Ex(SaveNotInProgress) \
    Ex(SaveNotInitiated) \
    Ex(SynchronizationPointLabelNotAnnounced) \
    Ex(TimeConstrainedAlreadyEnabled) \
    Ex(TimeConstrainedIsNotEnabled) \
    Ex(TimeRegulationAlreadyEnabled) \
    Ex(TimeRegulationIsNotEnabled) \
    Ex(Unauthorized) \
    Ex(UnsupportedCallbackModel) \
    Ex(InternalError)

#define GENERATE_CATCH(name) \
catch (const rti1516_2025::name& e) { \
    result.success = false; \
    result.exceptionType = HLAExceptionType::name; \
    const std::wstring w = e.what(); \
    wcsncpy_s(result.errorMessage, 512, w.c_str(), _TRUNCATE); \
}

extern "C" {

__declspec(dllexport)
HLAResult HLA_SafeInvoke(void(*callback)(void*), void* userData)
{
    HLAResult result{};
    result.success       = true;
    result.exceptionType = HLAExceptionType::None;

    try {
        callback(userData);
    }
	HLA_EXCEPTION_LIST(GENERATE_CATCH)
    catch (...) {
        result.success       = false;
        result.exceptionType = HLAExceptionType::Unknown;
        wcsncpy_s(result.errorMessage, 512, L"Unknown exception", _TRUNCATE);
    }

    return result;
}

__declspec(dllexport) 
void HLA_SafeVectorAppend(std::vector<rti1516_2025::Octet>* TargetVector, const rti1516_2025::Octet* Data, size_t DataSize)
{
    if (TargetVector && Data && DataSize > 0)
    {
        TargetVector->insert(TargetVector->end(), Data, Data + DataSize);
    }
}

// Destroy RTI-allocated objects in the DLL that allocated them
__declspec(dllexport) void HLA_DestroyWString(std::wstring* P) { std::destroy_at(P); }
__declspec(dllexport) void HLA_DestroyDimensionHandleSet(rti1516_2025::DimensionHandleSet* P) { std::destroy_at(P); }
__declspec(dllexport) void HLA_DestroyConfigurationResult(rti1516_2025::ConfigurationResult* P) { std::destroy_at(P); }

// Out-parameter containers: allocate and free entirely inside the shim
__declspec(dllexport) rti1516_2025::AttributeHandleSet* HLA_NewAttributeHandleSet() { return new rti1516_2025::AttributeHandleSet(); }
__declspec(dllexport) void HLA_DeleteAttributeHandleSet(rti1516_2025::AttributeHandleSet* P) { delete P; }

} // extern "C"