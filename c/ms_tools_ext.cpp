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

#ifndef MSTX_TOOLS_EXT
#define MSTX_TOOLS_EXT

#define MSTX_DECLSPEC __attribute__((visibility("default")))

#include <cstdint>
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#define MSTX_SUCCESS 0
#define MSTX_FAIL 1

#define MSTX_TOOL_INVALID_ID 0x0
#define MSTX_TOOL_MSPROF_ID 0x1000
#define MSTX_TOOL_MSOPPROF_ID 0x1001
#define MSTX_TOOL_MSSANITIZER_ID 0x1002
#define MSTX_TOOL_MSLEAKS_ID 0x1003

typedef uint64_t mstxRangeId;
typedef void *aclrtStream;
typedef void *aclrtContext;
typedef void *aclrtEvent;

struct mstxDomainRegistration_st;
typedef struct mstxDomainRegistration_st mstxDomainRegistration_t;
typedef mstxDomainRegistration_t *mstxDomainHandle_t;

struct mstxMemHeap_st;
typedef struct mstxMemHeap_st mstxMemHeap_t;
typedef mstxMemHeap_t *mstxMemHeapHandle_t;

struct mstxMemRegion_st;
typedef struct mstxMemRegion_st mstxMemRegion_t;
typedef mstxMemRegion_t *mstxMemRegionHandle_t;

typedef struct mstxMemVirtualRangeDesc_t {
    uint32_t deviceId;
    void const *ptr;
    uint64_t size;
} mstxMemVirtualRangeDesc_t;

typedef enum mstxMemHeapUsageType {
    MSTX_MEM_HEAP_USAGE_TYPE_SUB_ALLOCATOR = 0,
} mstxMemHeapUsageType;

typedef enum mstxMemType {
    MSTX_MEM_TYPE_VIRTUAL_ADDRESS = 0,
} mstxMemType;

typedef struct mstxMemHeapDesc_t {
    mstxMemHeapUsageType usage;
    mstxMemType type;
    void const *typeSpecificDesc;
} mstxMemHeapDesc_t;

typedef struct mstxMemRegionsRegisterBatch_t {
    mstxMemHeapHandle_t heap;
    mstxMemType regionType;
    size_t regionCount;
    void const *regionDescArray;
    mstxMemRegionHandle_t *regionHandleArrayOut;
} mstxMemRegionsRegisterBatch_t;

typedef enum mstxMemRegionRefType {
    MSTX_MEM_REGION_REF_TYPE_POINTER = 0,
    MSTX_MEM_REGION_REF_TYPE_HANDLE
} mstxMemRegionRefType;

typedef struct mstxMemRegionRef_t {
    mstxMemRegionRefType refType;
    union {
        void const *pointer;
        mstxMemRegionHandle_t handle;
    };
} mstxMemRegionRef_t;

typedef struct mstxMemRegionsUnregisterBatch_t {
    size_t refCount;
    mstxMemRegionRef_t const *refArray;
} mstxMemRegionsUnregisterBatch_t;

#define MSTX_MEM_PERMISSIONS_REGION_FLAGS_NONE 0x00
#define MSTX_MEM_PERMISSIONS_REGION_FLAGS_READ 0x01
#define MSTX_MEM_PERMISSIONS_REGION_FLAGS_WRITE 0x02
#define MSTX_MEM_PERMISSIONS_REGION_FLAGS_SHARED 0x04

typedef struct mstxMemPermissionsAssignRegionsDesc_t {
    uint32_t flags;
    mstxMemRegionRef_t region;
} mstxMemPermissionsAssignRegionsDesc_t;

typedef struct mstxMemPermissionsAssignBatch_t {
    size_t regionCount;
    mstxMemPermissionsAssignRegionsDesc_t const *regionDescArray;
} mstxMemPermissionsAssignBatch_t;

/**
 * @ingroup MSTX
 * @brief mstx mark
 *
 * @param message [IN]    message for mark, cannot be null
 * @param stream  [IN]    stream used by mark, which can be set to null if not needed.
 */
MSTX_DECLSPEC void mstxMarkA(const char *message, aclrtStream stream);

/**
 * @ingroup MSTX
 * @brief mstx range start
 *
 * @param message [IN]    message to mark range, cannot be null
 * @param stream  [IN]    stream used by range, which can be set to null if not needed.
 * @retval mstxRangeId  the range id used for mstxRangeEnd
 * @retval return 0 if range start failed
 */
MSTX_DECLSPEC mstxRangeId mstxRangeStartA(const char *message, aclrtStream stream);

/**
 * @ingroup MSTX
 * @brief mstx range end
 *
 * @param id [IN]    the range id return by range start api
 */
MSTX_DECLSPEC void mstxRangeEnd(mstxRangeId id);

/**
 * @ingroup MSTX
 * @brief Register a memory heap as a memory pool
 *
 * @param domain [IN]    domain the memory pool belongs to
 * @param desc   [IN]    memory range description for memory pool
 * @retval mstxMemHeapHandle_t Return memory pool
 */
MSTX_DECLSPEC mstxMemHeapHandle_t mstxMemHeapRegister(mstxDomainHandle_t domain, mstxMemHeapDesc_t const *desc);

/**
 * @ingroup MSTX
 * @brief Unregister a memory pool
 *
 * @param domain [IN]    domain the memory pool belongs to
 * @param heap   [IN]    memory pool to unregister
 */
MSTX_DECLSPEC void mstxMemHeapUnregister(mstxDomainHandle_t domain, mstxMemHeapHandle_t heap);

/**
 * @ingroup MSTX
 * @brief Register suballocations within a pool
 *
 * @param domain - domain the memory pool belongs to
 * @param desc - description of a batch of memory regions
 */
MSTX_DECLSPEC void mstxMemRegionsRegister(mstxDomainHandle_t domain, mstxMemRegionsRegisterBatch_t const *desc);

/**
 * @ingroup MSTX
 * @brief Unregister suballocations within a pool
 * @param domain - domain the suballocations belongs to
 * @param desc - description of a batch of region references
 */
MSTX_DECLSPEC void mstxMemRegionsUnregister(mstxDomainHandle_t domain, mstxMemRegionsUnregisterBatch_t const *desc);

/**
 * @ingroup MSTX
 * @brief Change the permissions of a region of process virtual memory
 * @param domain - domain the suballocations belongs to
 * @param desc - description of a batch of permission descriptions assigned to region references
 */
MSTX_DECLSPEC void mstxMemPermissionsAssign(mstxDomainHandle_t domain, mstxMemPermissionsAssignBatch_t const *desc);

/**
 * @brief mstx create a domain
 *
 * @param name [IN]    a unique string representing the domain.
 * @retval mstxDomainHandle_t  a handle representing the domain.
*/
MSTX_DECLSPEC mstxDomainHandle_t mstxDomainCreateA(const char *name);

/**
 * @ingroup MSTX
 * @brief mstx destroy a domain
 *
 * @param mstxDomainHandle_t [IN]    the domain handle to be destroyed.
*/
MSTX_DECLSPEC void mstxDomainDestroy(mstxDomainHandle_t domain);

/**
 * @ingroup MSTX
 * @brief mstx mark for specific domain
 *
 * @param domain  [IN]    the domain of scoping the category
 * @param message [IN]    message for mark, cannot be null
 * @param stream  [IN]    stream used by mark, which can be set to null if not needed.
 */
MSTX_DECLSPEC void mstxDomainMarkA(mstxDomainHandle_t domain, const char *message, aclrtStream stream);

/**
 * @ingroup MSTX
 * @brief mstx range start for specific domain
 *
 * @param domain  [IN]    the domain of scoping the category
 * @param message [IN]    message to mark range, cannot be null
 * @param stream  [IN]    stream used by range, which can be set to null if not needed.
 * @retval mstxRangeId  the range id used for mstxRangeEnd
 * @retval return 0 if range start failed or input invalid domain handle
 */
MSTX_DECLSPEC mstxRangeId mstxDomainRangeStartA(mstxDomainHandle_t domain, const char *message, aclrtStream stream);

/**
 * @ingroup MSTX
 * @brief mstx range end for specific domain
 *
 * @param domain  [IN]    the domain of scoping the category
 * @param id [IN]    the range id return by range start api
 */
MSTX_DECLSPEC void mstxDomainRangeEnd(mstxDomainHandle_t domain, mstxRangeId id);

/**
 * @ingroup MSTX
 * @brief get id of the registered tool
 * @param id [OUT] Tool registration identifier. If the tool is not registered
 *                 or this function is not registered by tool, `id` will be set to MSTX_TOOL_INVALID_ID.
 */
MSTX_DECLSPEC void mstxGetToolId(uint64_t *id);

/**
 * Name a resource for an injected tool. Names and opaque handles are passed
 * synchronously; the tool must copy names it retains after the call returns.
 * Calls have no effect when no naming callback is registered.
 */
MSTX_DECLSPEC void mstxNameOsThreadA(uint32_t threadId, const char *name);
MSTX_DECLSPEC void mstxNameRtDeviceA(int32_t device, const char *name);
MSTX_DECLSPEC void mstxNameRtStreamA(aclrtStream stream, const char *name);
MSTX_DECLSPEC void mstxNameRtEventA(aclrtEvent event, const char *name);
/* Names a category in the default domain through the category callback. */
MSTX_DECLSPEC void mstxNameCategoryA(uint32_t category, const char *name);
MSTX_DECLSPEC void mstxNameRtContextA(aclrtContext context, const char *name);
/* Uses the resource callback even when a null domain selects the default domain. */
MSTX_DECLSPEC void mstxDomainNameCategoryA(mstxDomainHandle_t domain, uint32_t category, const char *name);

#ifdef __cplusplus
} // extern "C"
#endif // __cplusplus

#define MSTX_IMPL_GUARD // Ensure other headers cannot include directly

#include "mstx/mstx_detail/mstx_types.h"

#ifndef MSTX_NO_IMPL
#include "mstx/mstx_detail/mstx_impl.h"
#endif // MSTX_NO_IMPL

#undef MSTX_IMPL_GUARD
#endif // MSTX_TOOLS_EXT
