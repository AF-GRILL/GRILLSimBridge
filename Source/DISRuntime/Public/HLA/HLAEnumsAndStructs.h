// Copyright 2022 Gaming Research Integration for Learning Lab. All Rights Reserved.

#pragma once

#include <RTI/auth/AuthorizationResult.h>
#include <RTI/time/LogicalTime.h>
#include <RTI/time/LogicalTimeInterval.h>

//#include "Kismet/KismetStringLibrary.h"
#include "CoreMinimal.h"
#include "HLAEnumsAndStructs.generated.h"

UENUM(BlueprintType)
enum class EAdditionalSettingsResultCode : uint8
{
    SETTINGS_IGNORED,
    SETTINGS_FAILED_TO_PARSE,
    SETTINGS_APPLIED
};

UENUM(BlueprintType)
enum class ECallbackModel : uint8
{
    HLA_IMMEDIATE,
    HLA_EVOKED
};

UENUM(BlueprintType)
enum class EOrderType : uint8
{
    RECEIVE,
    TIMESTAMP
};

UENUM(BlueprintType)
enum class EResignAction : uint8
{
    UNCONDITIONALLY_DIVEST_ATTRIBUTES,
    DELETE_OBJECTS,
    CANCEL_PENDING_OWNERSHIP_ACQUISITIONS,
    DELETE_OBJECTS_THEN_DIVEST,
    CANCEL_THEN_DELETE_THEN_DIVEST,
    NO_ACTION
};

UENUM(BlueprintType)
enum class ERestoreFailureReason : uint8
{
    RTI_UNABLE_TO_RESTORE,
    FEDERATE_REPORTED_FAILURE_DURING_RESTORE,
    FEDERATE_RESIGNED_DURING_RESTORE,
    RTI_DETECTED_FAILURE_DURING_RESTORE,
    RESTORE_ABORTED
};

UENUM(BlueprintType)
enum class ERestoreStatus : uint8
{
    NO_RESTORE_IN_PROGRESS,
    FEDERATE_RESTORE_REQUEST_PENDING,
    FEDERATE_WAITING_FOR_RESTORE_TO_BEGIN,
    FEDERATE_PREPARED_TO_RESTORE,
    FEDERATE_RESTORING,
    FEDERATE_WAITING_FOR_FEDERATION_TO_RESTORE
};

UENUM(BlueprintType)
enum class ESaveFailureReason : uint8
{
    RTI_UNABLE_TO_SAVE,
    FEDERATE_REPORTED_FAILURE_DURING_SAVE,
    FEDERATE_RESIGNED_DURING_SAVE,
    RTI_DETECTED_FAILURE_DURING_SAVE,
    SAVE_TIME_CANNOT_BE_HONORED,
    SAVE_ABORTED
};

UENUM(BlueprintType)
enum class ESaveStatus : uint8
{
    NO_SAVE_IN_PROGRESS,
    FEDERATE_INSTRUCTED_TO_SAVE,
    FEDERATE_SAVING,
    FEDERATE_WAITING_FOR_FEDERATION_TO_SAVE
};

UENUM(BlueprintType)
enum class EServiceGroup : uint8
{
    FEDERATION_MANAGEMENT,
    DECLARATION_MANAGEMENT,
    OBJECT_MANAGEMENT,
    OWNERSHIP_MANAGEMENT,
    TIME_MANAGEMENT,
    DATA_DISTRIBUTION_MANAGEMENT,
    SUPPORT_SERVICES
};

UENUM(BlueprintType)
enum class ESynchronizationPointFailureReason : uint8
{
    SYNCHRONIZATION_POINT_LABEL_NOT_UNIQUE,
    SYNCHRONIZATION_SET_MEMBER_NOT_JOINED
};

UENUM(BlueprintType)
enum class ECode : uint8
{
    AUTHORIZED,
    UNAUTHORIZED,
    INVALID_CREDENTIALS,
    AUTHORIZATION_ERROR
};