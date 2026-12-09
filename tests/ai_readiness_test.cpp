#include "ai-readiness.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace nt_ai;
    const ReadinessInput valid{true, CredentialState::Provisioned, 7, 7,
                               false, true, true, true, true, false};
    assert(assess(valid) == Readiness::Ready);
    auto wrong = valid;
    wrong.operationAuthorized = false;
    wrong.credential = CredentialState::Revoked;
    assert(assess(wrong) == Readiness::NotAuthorized);
    wrong.operationAuthorized = true;
    assert(assess(wrong) == Readiness::CredentialRevoked);
    wrong.credential = CredentialState::Missing;
    assert(assess(wrong) == Readiness::CredentialMissing);
    wrong.credential = CredentialState::Error;
    assert(assess(wrong) == Readiness::CredentialError);
    wrong.credential = static_cast<CredentialState>(99);
    assert(assess(wrong) == Readiness::CredentialError);
    wrong = valid;
    ++wrong.currentGeneration;
    assert(assess(wrong) == Readiness::StaleHandle);
    wrong.handleGeneration = wrong.currentGeneration = 0;
    assert(assess(wrong) == Readiness::StaleHandle);
    wrong = valid; wrong.handleExpired = true;
    assert(assess(wrong) == Readiness::HandleExpired);
    wrong = valid; wrong.clockValid = false;
    assert(assess(wrong) == Readiness::ClockInvalid);
    wrong = valid; wrong.tlsPolicyReady = false;
    assert(assess(wrong) == Readiness::TrustUnavailable);
    wrong = valid; wrong.templateSupported = false;
    assert(assess(wrong) == Readiness::TemplateUnsupported);
    wrong = valid; wrong.resourcesAvailable = false;
    assert(assess(wrong) == Readiness::ResourceBudget);
    wrong = valid; wrong.busy = true;
    assert(assess(wrong) == Readiness::Busy);
    std::puts("PASS: fail-closed AI admission and synthetic credential readiness");
}

