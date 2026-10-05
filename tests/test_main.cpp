#include "test_framework.hpp"

// runs every registered test and returns non zero if any check failed
int main() {
    for (const TestCase& test : testRegistry()) {
        int failed_before = failedChecks();

        // an unexpected exception counts as a failure but does not stop the other tests
        try {
            test.body();
        }
        catch (const std::exception& e) {
            std::cerr << "  FAILED unexpected exception: " << e.what() << "\n";
            ++failedChecks();
        }

        std::cout << (failedChecks() == failed_before ? "[ OK ] " : "[FAIL] ") << test.name << "\n";
    }

    std::cout << testRegistry().size() << " tests, " << failedChecks() << " failed checks\n";
    return failedChecks() == 0 ? 0 : 1;
}
