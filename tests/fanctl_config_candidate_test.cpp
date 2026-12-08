#include "fanctl-config-candidate.h"
#include <cassert>
#include <atomic>
#include <thread>
#include <iostream>
using nt_persist::Gate;
using nt_persist::Kind;
using nt_persist::Finish;
using fanctl_tx::Candidate;
using fanctl_tx::BeginResult;
using fanctl_tx::CommitMode;
using fanctl_tx::CommitResult;
using fanctl_nvs::SaveResult;

static void gateTests(unsigned& count){
    const Kind kinds[]={Kind::General,Kind::Ai,Kind::Ota,Kind::Reset,Kind::Reboot};
    for(auto a:kinds)for(auto b:kinds){
        Gate g;auto x=g.tryAcquire(a);assert(x&&g.current(x));
        assert(!g.tryAcquire(b)&&g.owner()==a);
        assert(g.finish(x)&&!g.current(x));
        auto y=g.tryAcquire(b);assert(y&&!g.finish(x)&&g.current(y));
        assert(g.finish(y)&&g.owner()==Kind::Idle);++count;
    }
    for(auto k:kinds){
        Gate g;auto l=g.tryAcquire(k);assert(g.finish(l,Finish::RecoveryRequired));
        assert(g.owner()==Kind::RecoveryRequired);
        for(auto other:kinds)assert(!g.tryAcquire(other));
        assert(!g.finish(l));++count;
    }
    for(auto k:{Kind::General,Kind::Ota,Kind::Reset,Kind::Reboot}){
        Gate g;auto l=g.tryAcquire(k);assert(g.finish(l,Finish::RebootPending));
        for(auto other:kinds)assert(!g.tryAcquire(other));
        assert(g.owner()==Kind::RebootPending&&!g.finish(l));++count;
    }
    {Gate g;auto l=g.tryAcquire(Kind::Ai);assert(!g.finish(l,Finish::RebootPending)&&g.current(l));assert(g.finish(l));++count;}
    {Gate a,b;auto x=a.tryAcquire(Kind::General),y=b.tryAcquire(Kind::General);assert(!a.finish(y)&&!b.finish(x)&&a.current(x)&&b.current(y));assert(a.finish(x)&&b.finish(y));++count;}
    {Gate g;assert(!g.tryAcquire(Kind::Idle)&&!g.tryAcquire(Kind::RecoveryRequired)&&!g.tryAcquire(Kind::RebootPending));assert(!g.finish({}));++count;}
    {Gate g;auto l=g.tryAcquire(Kind::General);assert(!g.finish(l,static_cast<Finish>(99))&&g.current(l));assert(g.finish(l));++count;}
    {Gate g;auto l=g.tryAcquire(Kind::General);assert(!g.tryPhysicalReset());assert(g.finish(l,Finish::RecoveryRequired));
        auto r=g.tryPhysicalReset();assert(r&&r.operation()==Kind::Reset&&!g.finish(l));assert(g.finish(r,Finish::RebootPending));assert(!g.tryPhysicalReset());++count;}
    for(unsigned i=0;i<100;++i){
        Gate g;std::atomic<unsigned> ready{0},done{0},wins{0};std::atomic<bool> go{false};
        auto race=[&](Kind k){++ready;while(!go.load())std::this_thread::yield();auto l=g.tryAcquire(k);if(l)++wins;++done;while(done.load()!=2)std::this_thread::yield();if(l)assert(g.finish(l));};
        std::thread a(race,Kind::General),b(race,Kind::Ai);while(ready.load()!=2)std::this_thread::yield();go.store(true);a.join();b.join();assert(wins==1&&g.owner()==Kind::Idle);++count;
    }
}
struct Fixture {
    Gate g;AppConfig active{};unsigned snapshots=0,writes=0,publishes=0;
    bool snap(AppConfig& out){assert(g.owner()==Kind::General);++snapshots;out=active;return true;}
};

static void transactionTests(unsigned& count){
    const SaveResult rejects[]={SaveResult::InvalidInput,SaveResult::NoMemory,SaveResult::OpenWrite};
    const SaveResult uncertain[]={SaveResult::WriteOrCommit,SaveResult::OpenRead,SaveResult::Verify};
    for(auto error:rejects){
        Fixture f;f.active.tempHysteresis=2;Candidate c(f.g);
        assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);
        c.edit()->tempHysteresis=2.5f;
        assert(c.commit(CommitMode::Live,[&](const AppConfig& a){++f.writes;assert(a.tempHysteresis==2.5f&&f.active.tempHysteresis==2);return error;},
            [&](const AppConfig&){++f.publishes;return true;})==CommitResult::PersistenceRejected);
        assert(f.active.tempHysteresis==2&&f.writes==1&&f.publishes==0&&f.g.owner()==Kind::Idle&&!c.edit());++count;
    }
    for(auto error:uncertain){
        Fixture f;f.active.tempHysteresis=2;Candidate c(f.g);
        assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);c.edit()->tempHysteresis=2.5f;
        assert(c.commit(CommitMode::Live,[&](const AppConfig&){++f.writes;return error;},
            [&](const AppConfig&){++f.publishes;return true;})==CommitResult::PersistenceUncertain);
        assert(f.active.tempHysteresis==2&&f.writes==1&&f.publishes==0&&f.g.owner()==Kind::RecoveryRequired&&!c.edit());
        assert(!f.g.tryAcquire(Kind::Ai)&&!f.g.tryAcquire(Kind::Reboot));++count;
    }
    {Fixture f;f.active.tempHysteresis=2;Candidate c(f.g);
        assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);c.edit()->tempHysteresis=2.5f;
        assert(c.commit(CommitMode::Live,[&](const AppConfig& a){++f.writes;assert(f.active.tempHysteresis==2&&a.tempHysteresis==2.5f);assert(!f.g.tryAcquire(Kind::Ota));return SaveResult::Ok;},
            [&](const AppConfig& a){++f.publishes;assert(f.writes==1&&f.g.owner()==Kind::General);f.active.tempHysteresis=a.tempHysteresis;return true;})==CommitResult::Applied);
        assert(f.active.tempHysteresis==2.5f&&f.publishes==1&&f.g.owner()==Kind::Idle&&!c.edit());++count;}
    {Fixture f;Candidate c(f.g);assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);
        strcpy(c.edit()->wifiSsid,"synthetic");
        assert(c.commit(CommitMode::Reboot,[&](const AppConfig& a){++f.writes;assert(!strcmp(a.wifiSsid,"synthetic"));return SaveResult::Ok;},
            [&](const AppConfig&){++f.publishes;return true;})==CommitResult::DeferredReboot);
        assert(f.active.wifiSsid[0]==0&&f.writes==1&&f.publishes==0&&f.g.owner()==Kind::RebootPending);++count;}
    {Fixture f;Candidate c(f.g);assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);
        assert(c.commit(CommitMode::Live,[&](const AppConfig&){++f.writes;return SaveResult::Ok;},
            [&](const AppConfig&){++f.publishes;return false;})==CommitResult::PublishFailed);
        assert(f.writes==1&&f.publishes==1&&f.g.owner()==Kind::RecoveryRequired);++count;}
    {Fixture f;Candidate c(f.g);auto l=f.g.tryAcquire(Kind::Ota);
        assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Busy&&f.snapshots==0&&!c.edit());
        assert(f.g.finish(l));++count;}
    {Fixture f;Candidate c(f.g);assert(c.begin([](AppConfig&){return false;})==BeginResult::SnapshotFailed&&f.g.owner()==Kind::Idle&&!c.edit());++count;}
    {Fixture f;Candidate c(f.g);assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);
        assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::AlreadyStarted&&f.snapshots==1);
        c.cancel();assert(f.g.owner()==Kind::Idle&&!c.edit()&&f.writes==0);++count;}
    {Fixture f;{Candidate c(f.g);assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);}
        assert(f.g.owner()==Kind::Idle&&f.writes==0);++count;}
    {Fixture f;Candidate c(f.g);assert(c.commit(CommitMode::Live,[&](const AppConfig&){++f.writes;return SaveResult::Ok;},[](const AppConfig&){return true;})==CommitResult::NoCandidate&&f.writes==0);++count;}
    {Fixture f;Candidate c(f.g);assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);
        assert(c.commit(static_cast<CommitMode>(99),[&](const AppConfig&){++f.writes;return SaveResult::Ok;},[](const AppConfig&){return true;})==CommitResult::InvalidMode);
        assert(c.edit()&&f.writes==0&&f.g.owner()==Kind::General);c.cancel();++count;}
    {Fixture f;Candidate c(f.g);assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready);c.cancel();
        assert(c.begin([&](AppConfig& a){return f.snap(a);})==BeginResult::Ready&&f.snapshots==2);c.cancel();++count;}
}
int main(){
    unsigned gate=0,tx=0;gateTests(gate);transactionTests(tx);
    std::cout<<"PASS "<<gate<<" persistence owner cases (including 100 host thread races)\n";
    std::cout<<"PASS "<<tx<<" general candidate cases (no live publication before verified storage)\n";
}
