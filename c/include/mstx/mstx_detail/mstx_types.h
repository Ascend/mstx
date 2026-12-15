/* -------------------------------------------------------------------------
 * This file is part of the MindStudio project.
 * Copyright (c) 2025 Huawei Technologies Co.,Ltd.
 *
 * MindStudio is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 * ------------------------------------------------------------------------- */

#ifndef MSTX_TYPES_H
#define MSTX_TYPES_H
#ifndef MSTX_IMPL_GUARD
#error Do not include this file directly, please include msToolsExt.h instead.
#endif

typedef void (*mstxMarkAFunc)(const char *message, aclrtStream stream);
typedef mstxRangeId (*mstxRangeStartAFunc)(const char *message, aclrtStream stream);
typedef void (*mstxRangeEndFunc)(mstxRangeId id);
typedef void (*mstxGetToolIdFunc)(uint64_t *id);
typedef mstxMemHeapHandle_t (*mstxMemHeapRegisterFunc)(mstxDomainHandle_t domain, mstxMemHeapDesc_t const *desc);
typedef void (*mstxMemHeapUnregisterFunc)(mstxDomainHandle_t domain, mstxMemHeapHandle_t heap);
typedef void (*mstxMemRegionsRegisterFunc)(mstxDomainHandle_t domain, mstxMemRegionsRegisterBatch_t const *desc);
typedef void (*mstxMemRegionsUnregisterFunc)(mstxDomainHandle_t domain, mstxMemRegionsUnregisterBatch_t const *desc);
typedef void (*mstxMemPermissionsAssignFunc)(mstxDomainHandle_t domain, mstxMemPermissionsAssignBatch_t const *desc);
typedef mstxDomainHandle_t (*mstxDomainCreateAFunc)(const char *name);
typedef void (*mstxDomainDestroyFunc)(mstxDomainHandle_t domain);
typedef void (*mstxDomainMarkAFunc)(mstxDomainHandle_t domain, const char *message, aclrtStream stream);
typedef mstxRangeId (*mstxDomainRangeStartAFunc)(mstxDomainHandle_t domain, const char *message, aclrtStream stream);
typedef void (*mstxDomainRangeEndFunc)(mstxDomainHandle_t domain, mstxRangeId id);

/* Internal naming ABI, shared with injected tools. Preserve existing values. */
typedef enum mstxResourceType {
    MSTX_RESOURCE_TYPE_INVALID = 0,
    MSTX_RESOURCE_TYPE_OS_THREAD = 1,
    MSTX_RESOURCE_TYPE_DEVICE = 2,
    MSTX_RESOURCE_TYPE_STREAM = 3,
    MSTX_RESOURCE_TYPE_EVENT = 4,
    MSTX_RESOURCE_TYPE_CATEGORY = 5,
    /* Value 6 is already used by existing tools; context is a new type. */
    MSTX_RESOURCE_TYPE_CONTEXT = 7,
    MSTX_RESOURCE_TYPE_FORCE_INT = 0x7fffffff
} mstxResourceType;

typedef uint64_t mstxResourceHandle_t;
typedef union mstxResourceIdentifier {
    uint64_t idValue;
    const void *ptrValue;
} mstxResourceIdentifier;

typedef struct mstxResourceAttributes_t {
    uint32_t version;
    uint32_t size;
    mstxResourceType resourceType;
    mstxResourceIdentifier identifier;
    const char *name;
    uint32_t category;
} mstxResourceAttributes_t;

typedef void (*mstxNameOsThreadAFunc)(uint32_t threadId, const char *name);
typedef void (*mstxNameRtDeviceAFunc)(int32_t device, const char *name);
typedef void (*mstxNameRtStreamAFunc)(aclrtStream stream, const char *name);
typedef void (*mstxNameRtEventAFunc)(aclrtEvent event, const char *name);
typedef void (*mstxNameCategoryAFunc)(uint32_t category, const char *name);
typedef mstxResourceHandle_t (*mstxNameResourceFunc)(mstxDomainHandle_t domain, const mstxResourceAttributes_t *attr);

typedef enum mstxFuncModule {
    MSTX_API_MODULE_INVALID = 0,
    MSTX_API_MODULE_CORE = 1,
    MSTX_API_MODULE_CORE_DOMAIN = 2,
    MSTX_API_MODULE_CORE_MEM = 3,
    MSTX_API_MODULE_CORE_NAME = 4,
    MSTX_API_MODULE_SIZE, // end of the enum, new enum items must be added before this
    MSTX_API_MODULE_FORCE_INT = 0x7fffffff
} mstxFuncModule;

typedef enum mstxImplCoreMemFuncId {
    MSTX_API_CORE_MEM_INVALID = 0,
    MSTX_API_CORE_MEMHEAP_REGISTER = 1,
    MSTX_API_CORE_MEMHEAP_UNREGISTER = 2,
    MSTX_API_CORE_MEM_REGIONS_REGISTER = 3,
    MSTX_API_CORE_MEM_REGIONS_UNREGISTER = 4,
    MSTX_API_CORE_MEM_PERMISSIONS_ASSIGN = 5,
    MSTX_API_CORE_MEM_SIZE, // end of the enum, new enum items must be added before this
    MSTX_API_CORE_MEM_FORCE_INT = 0x7fffffff
} mstxImplCoreMemFuncId;

typedef enum mstxImplCoreNameFuncId {
    MSTX_API_CORE_NAME_INVALID = 0,
    MSTX_API_CORE_NAME_OS_THREAD = 1,
    MSTX_API_CORE_NAME_DEVICE = 2,
    MSTX_API_CORE_NAME_STREAM = 3,
    MSTX_API_CORE_NAME_EVENT = 4,
    MSTX_API_CORE_NAME_CATEGORY = 5,
    MSTX_API_CORE_RESOURCE_CREATE = 6,
    MSTX_API_CORE_NAME_SIZE,
    MSTX_API_CORE_NAME_FORCE_INT = 0x7fffffff
} mstxImplCoreNameFuncId;

typedef enum mstxImplCoreFuncId {
    MSTX_API_CORE_INVALID = 0,
    MSTX_API_CORE_MARK_A = 1,
    MSTX_API_CORE_RANGE_START_A = 2,
    MSTX_API_CORE_RANGE_END = 3,
    MSTX_API_CORE_GET_TOOL_ID = 4,
    MSTX_API_CORE_SIZE, // end of the enum, new enum items must be added before this
    MSTX_API_CORE_FORCE_INT = 0x7fffffff
} mstxImplCoreFuncId;

typedef enum mstxImplCoreDomainFuncId {
    MSTX_API_CORE2_INVALID = 0,
    MSTX_API_CORE2_DOMAIN_CREATE_A = 1,
    MSTX_API_CORE2_DOMAIN_DESTROY = 2,
    MSTX_API_CORE2_DOMAIN_MARK_A = 3,
    MSTX_API_CORE2_DOMAIN_RANGE_START_A = 4,
    MSTX_API_CORE2_DOMAIN_RANGE_END = 5,
    MSTX_API_CORE2_SIZE, // end of the enum, new enum items must be added before this
    MSTX_API_CORE2_FORCE_INT = 0x7fffffff
} mstxImplCoreDomainFuncId;

typedef void (*mstxFuncPointer)(void);
typedef mstxFuncPointer **mstxFuncTable;

typedef int (*mstxGetModuleFuncTableFunc)(mstxFuncModule module, mstxFuncTable *outTable, unsigned int *outSize);
typedef int (*mstxInitInjectionFunc)(mstxGetModuleFuncTableFunc getFuncTable);

#endif // MSTX_TYPES_H
