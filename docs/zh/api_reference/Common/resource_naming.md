# 资源命名接口

这组接口将用户指定的资源名称传递给已注入的工具，用于标识 category、OS 线程、AscendCL context、stream、event 和 device。名称是否被采集及如何展示，由工具决定。

## 函数原型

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

接口无返回值。支持 C/C++ 头文件调用和共享库调用；命名接口可以作为应用程序的第一次 MSTX 调用。

## 参数和行为

| 参数 | 含义 |
| --- | --- |
| `category` | 用户指定的 category 编号；`mstxNameCategoryA` 使用默认域。 |
| `domain` | `mstxDomainCreateA` 返回的有效域句柄；`NULL` 表示默认域。 |
| `threadId` | 当前进程中目标 OS 线程的 TID，例如 Linux `gettid` 的返回值；不是 `pthread_t`。 |
| `context`、`stream`、`event` | 有效的 AscendCL 资源句柄；按不透明句柄传递，不转换为 profiler 的逻辑 ID。 |
| `device` | AscendCL 逻辑设备编号。 |
| `name` | 以 NUL 结尾的非空名称字符串，调用期间必须保持有效。 |

- 客户端同步调用注入函数，不保存或截断名称。需要保留名称的工具必须在回调返回前完成复制；工具自身可能有长度或字符限制。
- 未加载工具或工具未提供对应命名函数时，命名调用不执行操作。编译实现时定义 `MSTX_DISABLE` 也会禁用调用；共享库模式下需在构建库时定义此宏。
- 七个接口统一转发参数，不在客户端额外过滤空参数；调用方应提供符合上表要求的有效值，由注入工具执行其参数校验。
- 客户端不维护命名表，不重放工具初始化前的名称，也不定义重复命名、取消命名或资源销毁语义。

## 使用方式

头文件模式直接包含 `mstx/ms_tools_ext.h`，编译时链接 `dl`：

```bash
cc app.c -I"${INSTALL_DIR}/include" -ldl -o app
```

共享库模式在包含头文件前定义 `MSTX_NO_IMPL`，并链接 `libms_tools_ext.so`：

```bash
cc app.c -DMSTX_NO_IMPL -I"${INSTALL_DIR}/include" \
    -L"${INSTALL_DIR}/lib64" -lms_tools_ext -ldl -o app
```

运行共享库模式的程序时，应通过安装路径或 `LD_LIBRARY_PATH` 确保加载到对应版本的 `libms_tools_ext.so`。

以下代码假设设备、context、stream、event 和 domain 已创建并保持有效：

```c
mstxNameRtDeviceA(device, "inference-device");
mstxNameRtContextA(context, "inference-context");
mstxNameRtStreamA(stream, "input-stream");
mstxNameRtEventA(event, "input-ready");
mstxNameOsThreadA(threadId, "input-worker");
mstxNameCategoryA(1, "input");
mstxDomainNameCategoryA(domain, 1, "domain-input");
```

工具必须支持对应命名模块才能接收到这些调用；仅调用上述接口不代表名称已经写入 profiling 文件。
