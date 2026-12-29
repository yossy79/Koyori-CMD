#pragma once
#include <KoyoriCMD.h>
#include <cstring>
// Feed in 10 ms steps. Only a main result can start a decision.
template<size_t N> class Dual {
    KoyoriCMD<N> main_,fast_;
    struct Saved {
        koyoricmd::Result r{};
        char kana[289]{};
        bool valid=false;
        void set(const koyoricmd::Result& x){
            r=x;std::strcpy(kana,x.kana);r.kana=kana;valid=true;
        }
    } primary,secondary;
    koyoricmd::Callback callback=nullptr;
    void *ctx=nullptr;
    uint64_t now=0;
    void deliver(bool rescue){
        auto out=rescue?secondary.r:primary.r;
        out.samples=now;

        primary.valid=false;
        secondary.valid=false;
        if(callback)callback(out,ctx);
    }
public:

    Dual(){
        fast_.fastMean(true);
        main_.onResult([](const koyoricmd::Result&r,void*p){static_cast<Dual*>(p)->primary.set(r);},this);
        fast_.onResult([](const koyoricmd::Result&r,void*p){static_cast<Dual*>(p)->secondary.set(r);},this);
    }
    bool add(uint16_t id,const char* s){return main_.add(id,s)&&fast_.add(id,s);}
    void quickExact(bool on){main_.quickExact(on);}
    bool endpointSteps(unsigned steps){return main_.endpointSteps(steps)&&fast_.endpointSteps(steps);}
    bool threshold(float v){return main_.threshold(v)&&fast_.threshold(v);}
    void onResult(koyoricmd::Callback f,void* c=nullptr){callback=f;ctx=c;}
    size_t count()const{return main_.count();}
    bool inSpeech()const{return main_.inSpeech()||primary.valid;}
    void reset(){main_.reset();fast_.reset();primary.valid=secondary.valid=false;now=0;}
    bool feed(const int16_t* p,size_t n){
        if(n&&!p)return false;
        while(n){
            size_t step=n<160?n:160;
            now+=step;
            if(!main_.feed(p,step)||!fast_.feed(p,step))return false;
            p+=step;n-=step;
            if(!primary.valid)continue;
            auto& a=primary.r;auto& b=secondary.r;
            if(a.accepted||a.truncated||a.confidence<.45f){deliver(false);continue;}
            if(secondary.valid && b.accepted && b.id==a.id &&
               b.samples+3200>=a.samples && a.samples+3200>=b.samples){
                deliver(true);
            }else if(now>=a.samples+3200)deliver(false);
        }
        return true;
    }
};
