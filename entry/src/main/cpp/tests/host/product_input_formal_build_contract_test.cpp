#include "../../platform/product_input_policy.h"
#include "host_test_check.h"

#include <cstdlib>
#include <iostream>

using cmcl::input::ConfigureProductInputPolicy;
using cmcl::input::InputProductKind;
using cmcl::input::ProductInputConfigureResult;
using cmcl::input::ProductInputPolicyMatchesCompiledProduct;
using cmcl::input::ResetProductInputPolicyForTest;

int main() {
    CHECK(ProductInputPolicyMatchesCompiledProduct(
        InputProductKind::kDesktop, 26u));
    CHECK(ProductInputPolicyMatchesCompiledProduct(
        InputProductKind::kDesktop, 27u));
    CHECK(!ProductInputPolicyMatchesCompiledProduct(
        InputProductKind::kDesktop, 21u));
    CHECK(!ProductInputPolicyMatchesCompiledProduct(
        InputProductKind::kMobile, 26u));
    CHECK(!ProductInputPolicyMatchesCompiledProduct(
        InputProductKind::kDesktopTouch, 26u));

    ResetProductInputPolicyForTest();
    CHECK(ConfigureProductInputPolicy(InputProductKind::kMobile, 26u) ==
           ProductInputConfigureResult::kBuildMismatch);
    CHECK(ConfigureProductInputPolicy(InputProductKind::kDesktop, 21u) ==
           ProductInputConfigureResult::kBuildMismatch);
    CHECK(ConfigureProductInputPolicy(InputProductKind::kDesktop, 26u) ==
           ProductInputConfigureResult::kApplied);

    std::cout << "product_input_formal_build_contract_test: PASS\n";
    return 0;
}
