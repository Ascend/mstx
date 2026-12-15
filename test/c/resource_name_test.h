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

#ifndef MSTX_RESOURCE_NAME_TEST_H
#define MSTX_RESOURCE_NAME_TEST_H

#include <cstdlib>
#include <cstring>
#include <unistd.h>

struct ResourceNamingApi {
    decltype(&mstxNameOsThreadA) thread;
    decltype(&mstxNameRtDeviceA) device;
    decltype(&mstxNameRtStreamA) stream;
    decltype(&mstxNameRtEventA) event;
    decltype(&mstxNameCategoryA) category;
    decltype(&mstxNameRtContextA) context;
    decltype(&mstxDomainNameCategoryA) domainCategory;
};

class ResourceNameProbe {
public:
    ResourceNameProbe()
    {
        const char *path = std::getenv("MSTX_INJECTION_PATH");
        const char *preload = std::getenv("LD_PRELOAD");
        expectedInjection_ = (path != nullptr && access(path, F_OK) == 0) ||
                             (preload != nullptr && std::strstr(preload, "libinjection_test.so") != nullptr);
        handle_ = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        if (handle_ != nullptr) {
            count_ = reinterpret_cast<uint32_t (*)()>(dlsym(handle_, "GetResourceNameCount"));
            attr_ = reinterpret_cast<const mstxResourceAttributes_t *(*)()>(
                dlsym(handle_, "GetResourceNameAttributes"));
            domain_ = reinterpret_cast<mstxDomainHandle_t (*)()>(dlsym(handle_, "GetResourceNameDomain"));
            reset_ = reinterpret_cast<void (*)()>(dlsym(handle_, "ResetResourceNameRecord"));
        }
    }
    ResourceNameProbe(const ResourceNameProbe &) = delete;
    ResourceNameProbe &operator=(const ResourceNameProbe &) = delete;
    ResourceNameProbe(ResourceNameProbe &&) = delete;
    ResourceNameProbe &operator=(ResourceNameProbe &&) = delete;
    ~ResourceNameProbe()
    {
        if (handle_ != nullptr) {
            dlclose(handle_);
        }
    }
    void Reset(void (*resetApi)() = nullptr)
    {
        if (resetApi != nullptr) {
            resetApi();
        }
        if (reset_ != nullptr) {
            reset_();
        }
    }
    void Expect(mstxResourceType type, uint64_t id, const char *name, mstxDomainHandle_t domain = nullptr)
    {
        SCOPED_TRACE(::testing::Message() << "resource type " << type << ", id " << id << ", domain " << domain);
        if (expectedInjection_) {
            ASSERT_NE(handle_, nullptr);
            ASSERT_NE(count_, nullptr);
            ASSERT_NE(attr_, nullptr);
            ASSERT_NE(domain_, nullptr);
            ASSERT_NE(reset_, nullptr);
        }
        if (count_ == nullptr) {
            // No tool (or an invalid injection path): the call must safely return.
            return;
        }
        if (std::getenv("MSTX_TEST_SKIP_NAMING") != nullptr) {
            EXPECT_EQ(count_(), 0U);
            return;
        }
        ASSERT_NE(attr_, nullptr);
        ASSERT_NE(domain_, nullptr);
        ASSERT_EQ(count_(), 1U);
        EXPECT_EQ(attr_()->resourceType, type);
        const bool pointerType = type == MSTX_RESOURCE_TYPE_CONTEXT || type == MSTX_RESOURCE_TYPE_STREAM ||
                                 type == MSTX_RESOURCE_TYPE_EVENT;
        const uint64_t actualId = pointerType
            ? reinterpret_cast<uintptr_t>(attr_()->identifier.ptrValue) : attr_()->identifier.idValue;
        EXPECT_EQ(actualId, id);
        EXPECT_STREQ(attr_()->name, name);
        EXPECT_EQ(domain_(), domain);
        EXPECT_EQ(attr_()->version, 1U);
        EXPECT_EQ(attr_()->size, sizeof(mstxResourceAttributes_t));
        if (type == MSTX_RESOURCE_TYPE_CATEGORY) {
            EXPECT_EQ(attr_()->category, id);
        }
    }
private:
    bool expectedInjection_ = false;
    void *handle_ = nullptr;
    uint32_t (*count_)() = nullptr;
    const mstxResourceAttributes_t *(*attr_)() = nullptr;
    mstxDomainHandle_t (*domain_)() = nullptr;
    void (*reset_)() = nullptr;
};

inline void CheckResourceNaming(const ResourceNamingApi &api, void (*resetApi)() = nullptr)
{
    ResourceNameProbe probe;
    const char *name = "resource,\"名称\"\n";
    int resource = 0;
    const uint64_t pointerId = reinterpret_cast<uintptr_t>(&resource);
    int domainToken = 0;
    auto domain = reinterpret_cast<mstxDomainHandle_t>(&domainToken);

    // Exercise every entry point as the first call in header mode.
    probe.Reset(resetApi);
    api.thread(UINT32_MAX, name);
    probe.Expect(MSTX_RESOURCE_TYPE_OS_THREAD, UINT32_MAX, name);

    probe.Reset(resetApi);
    api.device(0, name);
    probe.Expect(MSTX_RESOURCE_TYPE_DEVICE, 0, name);

    probe.Reset(resetApi);
    api.stream(&resource, name);
    probe.Expect(MSTX_RESOURCE_TYPE_STREAM, pointerId, name);

    probe.Reset(resetApi);
    api.event(&resource, name);
    probe.Expect(MSTX_RESOURCE_TYPE_EVENT, pointerId, name);

    probe.Reset(resetApi);
    api.category(UINT32_MAX, name);
    probe.Expect(MSTX_RESOURCE_TYPE_CATEGORY, UINT32_MAX, name);

    probe.Reset(resetApi);
    api.context(&resource, name);
    probe.Expect(MSTX_RESOURCE_TYPE_CONTEXT, pointerId, name);

    const mstxDomainHandle_t domains[] = {domain, nullptr};
    for (auto target : domains) {
        probe.Reset(resetApi);
        api.domainCategory(target, UINT32_MAX, name);
        probe.Expect(MSTX_RESOURCE_TYPE_CATEGORY, UINT32_MAX, name, target);
    }

    probe.Reset();
    api.context(nullptr, name);
    probe.Expect(MSTX_RESOURCE_TYPE_CONTEXT, 0, name);
    const char *emptyNames[] = {nullptr, ""};
    for (const char *emptyName : emptyNames) {
        probe.Reset();
        api.context(&resource, emptyName);
        probe.Expect(MSTX_RESOURCE_TYPE_CONTEXT, pointerId, emptyName);
        probe.Reset();
        api.domainCategory(domain, 0, emptyName);
        probe.Expect(MSTX_RESOURCE_TYPE_CATEGORY, 0, emptyName, domain);
    }
}

#endif
