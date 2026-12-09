#pragma once
#include <cstdint>

// Admission policy only. No key material, provider I/O or credential storage.
namespace nt_ai {
enum class CredentialState { Missing, Provisioned, Revoked, Error };
enum class Readiness {
    Ready, NotAuthorized, CredentialMissing, CredentialRevoked,
    CredentialError, StaleHandle, HandleExpired, ClockInvalid,
    TrustUnavailable, TemplateUnsupported, ResourceBudget, Busy
};

struct ReadinessInput {
    bool operationAuthorized;
    CredentialState credential;
    std::uint32_t handleGeneration;
    std::uint32_t currentGeneration;
    bool handleExpired; // Evaluated by the future local owner, not the network.
    bool clockValid;
    bool tlsPolicyReady; // Prerequisites only; the connection must still verify TLS.
    bool templateSupported;
    bool resourcesAvailable;
    bool busy;
};

inline Readiness assess(const ReadinessInput& in) {
    if (!in.operationAuthorized) return Readiness::NotAuthorized;
    switch (in.credential) {
        case CredentialState::Missing: return Readiness::CredentialMissing;
        case CredentialState::Revoked: return Readiness::CredentialRevoked;
        case CredentialState::Provisioned: break;
        default: return Readiness::CredentialError;
    }
    if (!in.handleGeneration || in.handleGeneration != in.currentGeneration)
        return Readiness::StaleHandle;
    if (in.handleExpired) return Readiness::HandleExpired;
    if (!in.clockValid) return Readiness::ClockInvalid;
    if (!in.tlsPolicyReady) return Readiness::TrustUnavailable;
    if (!in.templateSupported) return Readiness::TemplateUnsupported;
    if (!in.resourcesAvailable) return Readiness::ResourceBudget;
    if (in.busy) return Readiness::Busy;
    return Readiness::Ready;
}
}

