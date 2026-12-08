const fs = require('node:fs');
const assert = require('node:assert/strict');
const web=fs.readFileSync('include/web-NT.h','utf8');
const src=fs.readFileSync('src/FAN esp32-wifi v5.0.cpp','utf8');
const ai=fs.readFileSync('src/ai-config-runtime.cpp','utf8');
const cfg=fs.readFileSync('include/config-NT.h','utf8');
const routes=[['/api/config','Reboot',1],['/api/security','Reboot',1],['/api/thresholds','Live',1],['/api/hysteresis','Live',1],['/api/cacert','Live',2],['/api/pwmcurve','Live',1],['/api/fanlogic','Live',1],['/api/relays','Live',1]];
for(const [path,mode,count] of routes){
 const start=web.indexOf('_server.on("'+path+'", HTTP_POST');
 assert(start>=0,path);const end=web.indexOf('\n        });',start);assert(end>start,path);
 const route=web.slice(start,end);
 assert(route.includes('fanctl_tx::Candidate tx(nt_persist::sharedGate());'),path);
 assert(route.includes('if(!_beginGeneral(req,tx))return;'),path);
 assert.equal(route.split('_commitGeneral(req,tx,fanctl_tx::CommitMode::'+mode+')').length-1,count,path);
 assert(!route.includes('_store->cfg')&&!route.includes('_store->save()'),path);
 assert(route.indexOf('if (!_auth(req))')<route.indexOf('_beginGeneral(req,tx)'),path);
}
assert(!web.includes('_store->save()')&&!cfg.includes('bool save(){'));
assert(web.includes('Update.begin(UPDATE_SIZE_UNKNOWN)')&&web.includes('if(Update.isRunning())Update.abort();'));
assert(web.includes('nt_persist::Kind::Ota')&&web.includes('nt_persist::Kind::Reboot'));
assert(src.includes('tryPhysicalReset()')&&src.includes('WIFIClient.setCACert(tlsCaSnapshot[0]?tlsCaSnapshot:CA_CERT)'));
assert(ai.includes('lease=nt_persist::sharedGate().tryAcquire(nt_persist::Kind::Ai)'));
console.log('PASS 8 general route bindings, shared owner references, network CA snapshot (static source checks only)');
