#pragma once
// Bounded general configuration candidate. Host-tested core only: integration
// must define reader synchronization, reboot handoff and recovery policy.
#include "persistence-owner.h"
#include "fanctl-config-fields.h"
#include "fanctl-nvs-write.h"
#include <memory>
#include <new>
#include <stddef.h>

namespace fanctl_tx {
enum class BeginResult { Ready, Busy, NoMemory, SnapshotFailed, AlreadyStarted, OwnershipLost };
enum class CommitMode { Live, Reboot };
enum class CommitResult { Applied, DeferredReboot, NoCandidate, InvalidMode, PersistenceRejected, PersistenceUncertain, PublishFailed, OwnershipLost };

class Candidate {
    nt_persist::Gate& gate_;
    nt_persist::Gate::Lease lease_;
    std::unique_ptr<AppConfig> candidate_;
    void wipe(){
        if(candidate_){
            volatile uint8_t* p=reinterpret_cast<volatile uint8_t*>(candidate_.get());
            for(size_t i=0;i<sizeof(AppConfig);++i)p[i]=0;
            candidate_.reset();
        }
    }
    bool finish(nt_persist::Finish to){
        const bool ok=gate_.finish(lease_,to);
        lease_={};
        wipe();
        return ok;
    }
    static bool safeRejection(fanctl_nvs::SaveResult r){
        using R=fanctl_nvs::SaveResult;
        // No configuration fields have been written in these cases.
        return r==R::InvalidInput||r==R::NoMemory||r==R::OpenWrite;
    }
public:
    explicit Candidate(nt_persist::Gate& gate):gate_(gate){}
    Candidate(const Candidate&)=delete;
    Candidate& operator=(const Candidate&)=delete;
    ~Candidate(){cancel();}
    // snapshot must copy a consistent active configuration; it may briefly
    // take the control mutex. No I/O under that mutex. All callbacks must
    // return normally, must not throw, and must not reenter this object.
    template<class Snapshot> BeginResult begin(Snapshot snapshot){
        if(lease_)return BeginResult::AlreadyStarted;
        lease_=gate_.tryAcquire(nt_persist::Kind::General);
        if(!lease_)return BeginResult::Busy;
        candidate_.reset(new(std::nothrow) AppConfig{});
        if(!candidate_){
            return finish(nt_persist::Finish::Idle)?BeginResult::NoMemory:BeginResult::OwnershipLost;
        }
        if(!snapshot(*candidate_)){
            return finish(nt_persist::Finish::Idle)?BeginResult::SnapshotFailed:BeginResult::OwnershipLost;
        }
        return BeginResult::Ready;
    }
    AppConfig* edit(){return gate_.current(lease_)?candidate_.get():nullptr;}
    void cancel(){
        // Cancellation is valid only before synchronous commit begins.
        if(lease_)finish(nt_persist::Finish::Idle);
        else wipe();
    }
    template<class Persist,class Publish>
    CommitResult commit(CommitMode mode,Persist persist,Publish publish){
        if(!lease_||!candidate_)return CommitResult::NoCandidate;
        if(!gate_.current(lease_)){lease_={};wipe();return CommitResult::OwnershipLost;}
        if(mode!=CommitMode::Live&&mode!=CommitMode::Reboot)return CommitResult::InvalidMode;
        const auto result=persist(static_cast<const AppConfig&>(*candidate_));
        if(result!=fanctl_nvs::SaveResult::Ok){
            const bool rejected=safeRejection(result);
            const auto disposition=rejected?nt_persist::Finish::Idle:nt_persist::Finish::RecoveryRequired;
            if(!finish(disposition))return CommitResult::OwnershipLost;
            return rejected?CommitResult::PersistenceRejected:CommitResult::PersistenceUncertain;
        }
        // A verified restart-only configuration must NOT mutate active
        // network pointers or TLS buffers while the device is running.
        if(mode==CommitMode::Reboot){
            return finish(nt_persist::Finish::RebootPending)?CommitResult::DeferredReboot:CommitResult::OwnershipLost;
        }
        // Publish must be all-or-nothing for the chosen live domain, under
        // its reader lock; false means it did not publish. No flash I/O here.
        if(!publish(static_cast<const AppConfig&>(*candidate_))){
            return finish(nt_persist::Finish::RecoveryRequired)?CommitResult::PublishFailed:CommitResult::OwnershipLost;
        }
        return finish(nt_persist::Finish::Idle)?CommitResult::Applied:CommitResult::OwnershipLost;
    }
};
}
