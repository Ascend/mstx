# Resource naming APIs

These APIs forward user-defined names for categories, OS threads, and AscendCL contexts, streams, events, and devices to an injected tool. The tool determines whether to collect the names and how to display them.

## Prototypes

```c
#include <mstx/ms_tools_ext.h>

void mstxNameCategoryA(uint32_t category, const char *name);
void mstxDomainNameCategoryA(mstxDomainHandle_t domain, uint32_t category, const char *name);
void mstxNameOsThreadA(uint32_t threadId, const char *name);
void mstxNameRtContextA(aclrtContext context, const char *name);
void mstxNameRtStreamA(aclrtStream stream, const char *name);
void mstxNameRtEventA(aclrtEvent event, const char *name);
void mstxNameRtDeviceA(int32_t device, const char *name);
```

These APIs return no value. They support C/C++ header-only and shared-library use. A naming API can be the application's first MSTX call.

## Parameters and behavior

| Parameter | Meaning |
| --- | --- |
| `category` | A user-defined category ID. `mstxNameCategoryA` uses the default domain. |
| `domain` | A valid handle returned by `mstxDomainCreateA`; `NULL` selects the default domain. |
| `threadId` | The target OS thread's TID within the current process, such as the Linux `gettid` result; not a `pthread_t`. |
| `context`, `stream`, `event` | Valid AscendCL resource handles. They remain opaque handles and are not converted to profiler logical IDs. |
| `device` | An AscendCL logical device ID. |
| `name` | A non-empty NUL-terminated string that remains valid throughout the call. |

- The client calls the injected function synchronously and does not retain or truncate the name. A tool that retains the name must copy it before its callback returns. The tool may impose its own length or character restrictions.
- Calls do nothing when no tool is loaded or the tool does not provide the corresponding naming function. Defining `MSTX_DISABLE` when compiling the implementation also disables calls; for shared-library use, this macro must be defined when building the library.
- All seven APIs forward arguments without additional client-side null-argument filtering. Callers should supply valid values as specified above; the injected tool performs its own argument validation.
- The client does not maintain a naming registry or replay names recorded before tool initialization. It does not define renaming, name removal, or resource destruction semantics.

## Usage

For header-only use, include `mstx/ms_tools_ext.h` and link against `dl`:

```bash
cc app.c -I"${INSTALL_DIR}/include" -ldl -o app
```

For shared-library use, define `MSTX_NO_IMPL` before including the header and link against `libms_tools_ext.so`:

```bash
cc app.c -DMSTX_NO_IMPL -I"${INSTALL_DIR}/include" \
    -L"${INSTALL_DIR}/lib64" -lms_tools_ext -ldl -o app
```

At runtime, use the installation path or `LD_LIBRARY_PATH` to load the corresponding version of `libms_tools_ext.so`.

The following example assumes the device, context, stream, event, and domain have already been created and remain valid:

```c
mstxNameRtDeviceA(device, "inference-device");
mstxNameRtContextA(context, "inference-context");
mstxNameRtStreamA(stream, "input-stream");
mstxNameRtEventA(event, "input-ready");
mstxNameOsThreadA(threadId, "input-worker");
mstxNameCategoryA(1, "input");
mstxDomainNameCategoryA(domain, 1, "domain-input");
```

The injected tool must support the naming module to receive these calls. Calling these APIs alone does not establish that names have been written to a profiling file.
