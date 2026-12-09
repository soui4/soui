# C++03 / VS2008 兼容参考

主仓库代码按 C++03 编写，必须保持 VS2008（MSVC 9.0，`_MSC_VER=1500`）能编译 `demos/fun_test` 等目标。swinx 自身用 C++11（`swinx/CMakeLists.txt` 的 `CMAKE_CXX_STANDARD 11`），但**不得**把 range-for、`auto`、lambda、初始化列表带回 `SOUI/`、`components/`、`controls.extend/`。

## 禁用清单与替代写法

| 禁用 | 替代 |
|---|---|
| `nullptr` | `NULL` |
| `auto` 类型推导 | 写出完整类型 |
| 范围 for | 传统索引循环 |
| lambda | 函数对象，或 `FreeFunctionSlot` / `MemberFunctionSlot` |
| 类内成员初始化（NSDMI） | 构造函数初始化列表 |
| 委托构造 | 显式初始化逻辑或私有 `init()` |
| `std::unique_ptr` / `std::shared_ptr` | `SAutoRefPtr` |
| `std::function` / `std::bind` | 上述 Slot 机制 |
| `std::atomic` / `std::thread` / `std::chrono` | 平台抽象或既有封装 |

C++11 特性只允许出现在既有能力宏（如 `ENABLE_STDFUNCTOR`、`SWINX_TEST_HAS_CPP11`、`_MSC_VER` 判断）保护之下，并保证未启用该宏的配置（含 VS2008）不参与编译。新增版本或平台分支要在 VS2008 配置下实测。

## gtest 在 C++03 下的坑

- `ASSERT_NE(ptr, NULL)` / `EXPECT_NE(ptr, NULL)` 会把 `NULL` 推导成 `int`，指针与整数比较触发 C2446。改用 `ASSERT_TRUE(ptr != NULL)` / `EXPECT_TRUE(ptr == NULL)`。
- 仅由返回类型决定模板参数的函数（如 `SouiTest::findByName`）必须显式写实参：`findByName<SWindow>(root, L"name")`。
- 面向 WKE 的 swinx API 用例（`test_swinx_wke_*.cpp`）同样不得用 C++11，要能在 VS2008 编译：用 `memset` + 逐字段赋值代替聚合初始化，不用 range-for / `auto` / lambda。
- `gtest_add_tests` 扫源码文本而非预处理结果：被 `#ifdef` 排除的分支仍会注册成条目，`--gtest_filter` 匹配 0 条时返回 0、CTest 报 Passed。这类用例的通过证据只能来自真正编译到它的平台。
- `#ifdef` 各分支的用例名不得重复，尤其避免 `DISABLED_foo` 与 `foo` 并存——CTest 会剥掉 `DISABLED_` 前缀，配置期报重名。注释掉的 `//TEST(...)` 同样被注册成空跑条目，彻底删除用例要整行删。

## SOUI 代码风格锚点

扩展控件沿用宏驱动写法，骨架如下（见 `controls.extend/SCheckBox2.h`）：

```cpp
#ifndef __SCHECKBOX2_H__
#define __SCHECKBOX2_H__
SNSBEGIN
class SCheckBox2 : public SWindow
{
    DEF_SOBJECT(SWindow, L"check2")
public:
    SCheckBox2(void);
    ~SCheckBox2(void);
protected:
    HRESULT OnAttrCheck(const SStringW& strValue, BOOL bLoading);
    SOUI_ATTRS_BEGIN()
        ATTR_CUSTOM(L"checked", OnAttrCheck)
    SOUI_ATTRS_END()
protected:
    void OnLButtonUp(UINT nFlags, CPoint point);
    SOUI_MSG_MAP_BEGIN()
        MSG_WM_LBUTTONDBLCLK(OnLButtonDown)
        MSG_WM_LBUTTONUP(OnLButtonUp)
    SOUI_MSG_MAP_END()
};
SNSEND
#endif//__SCHECKBOX2_H__
```

- `DEF_SOBJECT` 声明 XML 标签名，`SOUI_ATTRS_BEGIN/END` 声明属性映射，`SOUI_MSG_MAP_BEGIN/END` 声明消息映射；三者是控件与 XML 资源之间的契约。
- `SNSBEGIN` / `SNSEND` 是命名空间宏，不要手写 `namespace SOUI {}`。
- `STDMETHOD_` / `SCONST` / `THIS` / `OVERRIDE` 等宏保持原文；不要改成 C++11 的 `override` / `constexpr`。
- 格式以仓库根目录 `.clang-format` 为准，格式化仅限所改文件，避免无关大 diff。

## 编码口径（源码侧）

- 主仓库 `*.cpp` / `*.h` / `*.inl` 等源文件：**UTF-8 + BOM**，改写保留原有 BOM。
- swinx 新文件：**UTF-8 无 BOM + LF**；既有文件按现状，不做批量重排（详见 `swinx/AGENTS.md` §10）。
- 批量改文件后用 `scripts/check_bom.py` 检查首字节 `EF BB BF` 是否符合预期。

## 自检清单

- [ ] 新增代码无 C++11 语法，或仅在既有能力宏保护下。
- [ ] 指针与 `NULL` 比较改用 `ASSERT_TRUE` / `EXPECT_TRUE`。
- [ ] 模板实参在返回类型无法推导处已显式写出。
- [ ] 新文件名字符与 `gtest_add_tests` 注册规则一致，无 `DISABLED_` 重名。
- [ ] 源文件 BOM 符合所在模块的编码口径。
- [ ] 用 VS2008 配置或等价条件编译路径实测过新增分支。
