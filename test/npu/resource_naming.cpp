/* -------------------------------------------------------------------------
 * This file is part of the MindStudio project.
 * Copyright (c) 2026 Huawei Technologies Co.,Ltd.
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

#include <acl/acl.h>
#include <mstx/ms_tools_ext.h>
#include <dlfcn.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void Check(bool condition, const char *message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void CheckAcl(aclError result, const char *operation)
{
    if (result != ACL_SUCCESS) {
        throw std::runtime_error(std::string(operation) + " failed: " + std::to_string(result));
    }
}

struct Resources {
    bool initialized = false;
    bool deviceSet = false;
    int32_t device = 0;
    aclrtContext context = nullptr;
    aclrtStream stream = nullptr;
    aclrtEvent event = nullptr;
    void *memory = nullptr;

    ~Resources()
    {
        if (memory != nullptr) { aclrtFree(memory); }
        if (event != nullptr) { aclrtDestroyEvent(event); }
        if (stream != nullptr) { aclrtDestroyStream(stream); }
        if (context != nullptr) { aclrtDestroyContext(context); }
        if (deviceSet) { aclrtResetDevice(device); }
        if (initialized) { aclFinalize(); }
    }
};

class Capture {
public:
    Capture()
    {
        const char *path = std::getenv("MSTX_INJECTION_PATH");
        Check(path != nullptr, "MSTX_INJECTION_PATH is required");
        handle_ = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        Check(handle_ != nullptr, "cannot load naming injection probe");
        attributes_ = reinterpret_cast<AttributesFunc>(dlsym(handle_, "GetResourceNameAttributes"));
        domain_ = reinterpret_cast<DomainFunc>(dlsym(handle_, "GetResourceNameDomain"));
        count_ = reinterpret_cast<CountFunc>(dlsym(handle_, "GetResourceNameCount"));
        Check(attributes_ != nullptr && domain_ != nullptr && count_ != nullptr, "missing capture functions");
    }

    ~Capture() { dlclose(handle_); }

    void Expect(uint32_t type, uint64_t id, const char *name, mstxDomainHandle_t domain = nullptr)
    {
        const mstxResourceAttributes_t *attr = attributes_();
        Check(count_() == ++expectedCount_, "expected exactly one callback per naming call");
        Check(attr != nullptr && attr->version == 1 && attr->size == sizeof(*attr), "invalid attributes");
        Check(static_cast<uint32_t>(attr->resourceType) == type, "wrong resource type");
        const bool pointer = type == MSTX_RESOURCE_TYPE_STREAM || type == MSTX_RESOURCE_TYPE_EVENT ||
                             type == MSTX_RESOURCE_TYPE_CONTEXT;
        uint64_t actual = pointer ? reinterpret_cast<uintptr_t>(attr->identifier.ptrValue) : attr->identifier.idValue;
        Check(actual == id, "resource identifier was changed");
        Check(attr->name != nullptr && std::strcmp(attr->name, name) == 0, "resource name was changed");
        Check(domain_() == domain, "wrong naming domain");
        if (type == MSTX_RESOURCE_TYPE_CATEGORY) {
            Check(attr->category == id, "wrong category attribute");
        }
    }

private:
    using AttributesFunc = const mstxResourceAttributes_t *(*)();
    using DomainFunc = mstxDomainHandle_t (*)();
    using CountFunc = uint32_t (*)();
    void *handle_ = nullptr;
    AttributesFunc attributes_ = nullptr;
    DomainFunc domain_ = nullptr;
    CountFunc count_ = nullptr;
    uint32_t expectedCount_ = 0;
};
} // namespace

int main(int argc, char **argv)
{
    try {
        Check(argc == 2, "usage: resource_naming <logical-device-id>");
        Resources resource;
        resource.device = std::stoi(argv[1]);
        CheckAcl(aclInit(nullptr), "aclInit");
        resource.initialized = true;
        CheckAcl(aclrtSetDevice(resource.device), "aclrtSetDevice");
        resource.deviceSet = true;
        CheckAcl(aclrtCreateContext(&resource.context, resource.device), "aclrtCreateContext");
        CheckAcl(aclrtCreateStream(&resource.stream), "aclrtCreateStream");
        CheckAcl(aclrtCreateEvent(&resource.event), "aclrtCreateEvent");

        Capture capture;
        // A naming call is the first MSTX API call in this process.
        mstxNameRtStreamA(resource.stream, "npu-stream");
        capture.Expect(MSTX_RESOURCE_TYPE_STREAM, reinterpret_cast<uintptr_t>(resource.stream), "npu-stream");
        mstxNameRtContextA(resource.context, "npu-context");
        capture.Expect(MSTX_RESOURCE_TYPE_CONTEXT, reinterpret_cast<uintptr_t>(resource.context), "npu-context");
        mstxNameRtEventA(resource.event, "npu-event");
        capture.Expect(MSTX_RESOURCE_TYPE_EVENT, reinterpret_cast<uintptr_t>(resource.event), "npu-event");
        mstxNameRtDeviceA(resource.device, "npu-device");
        capture.Expect(MSTX_RESOURCE_TYPE_DEVICE, resource.device, "npu-device");
        uint32_t tid = static_cast<uint32_t>(syscall(SYS_gettid));
        mstxNameOsThreadA(tid, "npu-host-thread");
        capture.Expect(MSTX_RESOURCE_TYPE_OS_THREAD, tid, "npu-host-thread");
        mstxNameCategoryA(42, "npu-category");
        capture.Expect(MSTX_RESOURCE_TYPE_CATEGORY, 42, "npu-category");
        mstxDomainHandle_t domain = mstxDomainCreateA("npu-domain");
        Check(domain != nullptr, "domain creation failed");
        mstxDomainNameCategoryA(domain, 42, "npu-domain-category");
        capture.Expect(MSTX_RESOURCE_TYPE_CATEGORY, 42, "npu-domain-category", domain);
        mstxDomainDestroy(domain);

        const uint32_t input = 0x12345678;
        uint32_t output = 0;
        CheckAcl(aclrtMalloc(&resource.memory, sizeof(input), ACL_MEM_MALLOC_NORMAL_ONLY), "aclrtMalloc");
        CheckAcl(aclrtMemcpy(resource.memory, sizeof(input), &input, sizeof(input), ACL_MEMCPY_HOST_TO_DEVICE),
                 "host-to-device copy");
        CheckAcl(aclrtRecordEvent(resource.event, resource.stream), "aclrtRecordEvent");
        CheckAcl(aclrtSynchronizeEvent(resource.event), "aclrtSynchronizeEvent");
        CheckAcl(aclrtMemcpy(&output, sizeof(output), resource.memory, sizeof(output), ACL_MEMCPY_DEVICE_TO_HOST),
                 "device-to-host copy");
        Check(output == input, "NPU memory round trip failed");
#ifdef MSTX_NO_IMPL
        std::cout << "shared-library";
#else
        std::cout << "header-only";
#endif
        std::cout << ": PASS; device=" << resource.device
                  << "; seven naming callbacks match real resources; NPU copy/event passed" << std::endl;
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }
}
