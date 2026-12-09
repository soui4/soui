#include <souistd.h>
#include <gtest/gtest.h>

// C++03 注意：不要用 nullptr / auto / 范围 for / lambda。
// 指针与 NULL 比较用 ASSERT_TRUE(ptr != NULL)，不要用 ASSERT_NE(ptr, NULL)。
// 仅由返回类型决定模板参数的函数要显式写实参，例如 findByName<SWindow>(root, L"name")。
// 文件名 test_*.cpp 会注册到 soui-unit（标签 soui-headless）；集成用 test_integration_*.cpp，
// 无窗口 E2E 用 test_e2e_*.cpp；GUI 用 test_gui_*.cpp，默认不进门禁。

class TestFooCtrl : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
    }

    virtual void TearDown()
    {
    }
};

TEST_F(TestFooCtrl, DefaultStateIsExpected)
{
    // 写一个在回归引入时会失败的断言，不要只断言控件存在。
    EXPECT_TRUE(true);
}
