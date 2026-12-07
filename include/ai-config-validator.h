#pragma once
// Strict Stage 2.2 JSON contract parser for Stage 2.3 storage; no heap allocations.
// Fixed depth (root + known object), bounded raw input, duplicate/unknown keys rejected.
#include "ai-config-record.h"
namespace ai_cfg {
namespace detail {
class Parser {
    const uint8_t* p_;const uint8_t* end_;
    enum Group { Root, Engine, Profile, Knowledge, Memory, Analysis };
    void ws(){while(p_<end_&&(*p_==' '||*p_=='\t'||*p_=='\r'||*p_=='\n'))++p_;}
    bool take(char c){ws();if(p_==end_||*p_!=uint8_t(c))return false;++p_;return true;}
    bool lit(const char* s){ws();size_t n=strlen(s);if(size_t(end_-p_)<n||memcmp(p_,s,n))return false;p_+=n;return true;}
    bool hex4(uint32_t& u){
        u=0;for(int i=0;i<4;++i){if(p_==end_)return false;unsigned c=*p_++,v;
            if(c>='0'&&c<='9')v=c-'0';else if(c>='a'&&c<='f')v=c-'a'+10;else if(c>='A'&&c<='F')v=c-'A'+10;else return false;u=(u<<4)|v;}
        return true;
    }
    bool scalar(uint32_t& u){
        if(p_==end_)return false;
        uint8_t c=*p_++;
        if(c=='\\'){
            if(p_==end_)return false;
            switch(*p_++){
            case '"':u='"';return true;case '\\':u='\\';return true;case '/':u='/';return true;
            case 'b':u=8;return true;case 'f':u=12;return true;case 'n':u=10;return true;
            case 'r':u=13;return true;case 't':u=9;return true;
            case 'u':{
                if(!hex4(u))return false;
                if(u>=0xd800&&u<=0xdbff){
                    if(end_-p_<2||p_[0]!='\\'||p_[1]!='u')return false;
                    p_+=2;uint32_t low=0;if(!hex4(low)||low<0xdc00||low>0xdfff)return false;
                    u=0x10000+((u-0xd800)<<10)+(low-0xdc00);
                }else if(u>=0xdc00&&u<=0xdfff)return false;
                return true;
            }
            default:return false;
            }
        }
        if(c<0x80){u=c;return c>=32;}
        unsigned n;uint32_t min;
        if(c>=0xc2&&c<=0xdf){n=1;u=c&31;min=0x80;}
        else if(c>=0xe0&&c<=0xef){n=2;u=c&15;min=0x800;}
        else if(c>=0xf0&&c<=0xf4){n=3;u=c&7;min=0x10000;}
        else return false;
        for(unsigned i=0;i<n;++i){if(p_==end_||(*p_&0xc0)!=0x80)return false;u=(u<<6)|(*p_++&63);}
        return u>=min&&u<=0x10ffff&&!(u>=0xd800&&u<=0xdfff);
    }
    // dst used only for ASCII keys/enums; text counted by decoded UTF-8 bytes.
    bool string(size_t limit,bool multi=false,char* dst=nullptr,bool target=false){
        if(!take('"'))return false;
        size_t bytes=0;
        while(p_<end_&&*p_!='"'){
            uint32_t u;if(!scalar(u))return false;
            if((u<32&&!(multi&&(u==9||u==10||u==13)))||u==127)return false;
            if(target&&!((u>='A'&&u<='Z')||(u>='a'&&u<='z')||(u>='0'&&u<='9')||u=='_'||u=='-'))return false;
            const size_t n=u<0x80?1:u<0x800?2:u<0x10000?3:4;
            if(n>limit-bytes)return false;
            if(dst){if(n!=1)return false;dst[bytes]=char(u);}
            bytes+=n;
        }
        if(p_==end_)return false;
        ++p_;if(dst)dst[bytes]=0;return !target||bytes>0;
    }
    int choice(const char* const* a,size_t count){
        char s[32];if(!string(sizeof(s)-1,false,s))return -1;
        for(size_t i=0;i<count;++i)if(!strcmp(s,a[i]))return int(i);
        return -1;
    }
    bool number(unsigned& n){
        ws();if(p_==end_||*p_<'0'||*p_>'9')return false;
        const bool zero=*p_=='0';n=0;unsigned digits=0;
        do{if(++digits>2||(zero&&digits>1))return false;n=n*10+(*p_++-'0');}while(p_<end_&&*p_>='0'&&*p_<='9');
        return true;
    }
    int boolean(){if(lit("true"))return 1;if(lit("false"))return 0;return -1;}
    static int field(const char* k,const char* const* fields,unsigned count){
        for(unsigned i=0;i<count;++i)if(!strcmp(k,fields[i]))return int(i);
        return -1;
    }
    bool object(Group g){
        static const char* const root[]={"schemaVersion","engine","profile","knowledge","memory","analysis"};
        static const char* const engine[]={"provider","model","route"};
        static const char* const profile[]={"name","objectives","instructions","language"};
        static const char* const knowledge[]={"equipment","context"};
        static const char* const memory[]={"primary","maxInteractions","textKiB","transport","target","contextKiB","fallback"};
        static const char* const analysis[]={"enabled","policy"};
        static const char* const providers[]={"openai","anthropic","google","deepseek","compatible"};
        static const char* const routes[]={"direct","gateway"};
        static const char* const langs[]={"en","es","auto"};
        static const char* const modes[]={"device","cloud","lan"};
        static const char* const transports[]={"mqtt"};
        static const char* const policies[]={"manual-read-only"};
        const char* const* fields=nullptr;unsigned count=0;
        switch(g){case Root:fields=root;count=6;break;case Engine:fields=engine;count=3;break;case Profile:fields=profile;count=4;break;case Knowledge:fields=knowledge;count=2;break;case Memory:fields=memory;count=7;break;case Analysis:fields=analysis;count=2;break;}
        if(!take('{'))return false;
        unsigned seen=0;int mode=-1,fb=-1;
        do{
            char k[32];if(!string(sizeof(k)-1,false,k)||!take(':'))return false;
            int f=field(k,fields,count);if(f<0||(seen&(1u<<f)))return false;seen|=1u<<f;
            unsigned n=0;bool ok=false;
            switch(g){
            case Root:ok=f==0?(number(n)&&n==1):object(Group(f));break;
            case Engine:ok=f==0?choice(providers,5)>=0:f==1?string(120):choice(routes,2)>=0;break;
            case Profile:ok=f==0?string(64):f==1?string(1024,true):f==2?string(2048,true):choice(langs,3)>=0;break;
            case Knowledge:ok=string(f==0?1024:2048,true);break;
            case Memory:
                switch(f){
                case 0:mode=choice(modes,3);ok=mode>=0;break;
                case 1:ok=number(n)&&(n==3||n==5||n==10);break;
                case 2:ok=number(n)&&(n==4||n==8);break;
                case 3:ok=choice(transports,1)>=0;break;
                case 4:ok=string(64,false,nullptr,true);break;
                case 5:ok=number(n)&&n>=1&&n<=8;break;
                case 6:fb=boolean();ok=fb>=0;break;
                }
                break;
            case Analysis:ok=f==0?boolean()==0:choice(policies,1)>=0;break;
            }
            if(!ok)return false;
            if(take('}'))break;
            if(!take(','))return false;
        }while(true);
        if(g!=Memory)return seen==((1u<<count)-1);
        return mode==0?seen==7:mode>0&&fb>=0&&seen==(fb?127u:121u);
    }
public:
    Parser(const uint8_t* p,size_t n):p_(p),end_(p+n){}
    bool parse(){if(!object(Root))return false;ws();return p_==end_;}
};
}
inline bool validateConfigV1(const uint8_t* data,size_t size){
    return data&&size&&size<=kPayloadMax&&detail::Parser(data,size).parse();
}
}
