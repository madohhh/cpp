#include <iostream>
#include <string>

#include "TestFramework.h"

int main(int argc, char* argv[]) {
    const std::string filter = argc >= 2 ? argv[1] : "";
    int executed = 0;
    int failedTests = 0;

    for (const train_test::TestCase& test : train_test::registry()) {
        if (!filter.empty() && test.name.find(filter) == std::string::npos) {
            continue;
        }

        const int before = train_test::failureCount();
        test.function();
        ++executed;
        if (train_test::failureCount() > before) {
            ++failedTests;
            std::cerr << "[FAILED] " << test.name << '\n';
        }
    }

    if (executed == 0) {
        std::cerr << "没有匹配的测试用例。\n";
        return 1;
    }
    if (train_test::failureCount() != 0) {
        std::cerr << failedTests << " 个测试用例失败，共 "
                  << train_test::failureCount() << " 处断言错误。\n";
        return 1;
    }

    std::cout << "所有测试通过：" << executed << " 个用例。\n";
    return 0;
}
