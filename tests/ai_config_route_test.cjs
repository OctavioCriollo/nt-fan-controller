// Source-coupled route registration regression; models first matching handler,
// not a substitute for integration against ESPAsyncWebServer on the target.
function testRouteSource(source){
 const check=(cond,msg)=>{if(!cond)throw Error(msg);};
 const block=source.slice(source.indexOf("    void _installAiRoutes(){"),source.indexOf("\n    /*Temperature thresholds",source.indexOf("    void _installAiRoutes(){")));
 const entries=[...block.matchAll(/_server\.on\("([^"]+)",(HTTP_GET|HTTP_POST),([\s\S]*?)(?=\n        _server\.on|\n    \})/g)];
 check(entries.length===3,"expected three registrations");
 const routes=entries.map(m=>{
   const filter=m[3].match(/\}\)\.setFilter\(\[\]\(AsyncWebServerRequest\* req\)\{return req->url\(\)=="([^"]+)";\}\);\s*$/);
   check(filter&&filter[1]===m[1],"exact filter missing/mismatched: "+m[1]+" "+m[2]);
   return {path:m[1],method:m[2],filter:filter[1],name:m[2]+":"+m[1]};
 });
 const a="/api/ai/config", b=a+"/result", get="HTTP_GET",post="HTTP_POST";
 const select=(method,url,exact)=>{const path=url.split("?")[0];return routes.find(r=>r.method===method&&(!exact||r.filter===path)&&(path===r.path||path.startsWith(r.path+"/")))?.name??null;};
 const cases=[[get,a,get+":"+a],[get,b,get+":"+b],[get,b+"?id=1",get+":"+b],[get,b+"?id=4294967295",get+":"+b],[post,a,post+":"+a],[post,b,null],[get,a+"/",null],[get,a+"/unknown",null],[get,b+"/unknown",null],[post,a+"/unknown",null],[get,a+"Suffix",null],["HTTP_PUT",a,null]];
 for(const [method,url,expected] of cases)check(select(method,url,true)===expected,method+" "+url);
 check(select(get,b+"?id=1",false)===get+":"+a,"legacy route collision must be reproduced");
 return {exactCases:cases.length,legacyCollision:true};
}
const fs=require("node:fs");
const r=testRouteSource(fs.readFileSync(process.argv[2]||"include/web-NT.h","utf8"));
console.log("PASS "+r.exactCases+" exact route cases; legacy collision reproduced");
