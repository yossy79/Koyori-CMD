#include <KoyoriCMD.h>
#include "../examples/OfflineRobot/Dialogue.h"
#include <cassert>
#include <string>
#include <cmath>
#include <cstdio>
static int events;
static void got(const koyoricmd::Result&r,void* p){
    assert(p==&events && r.kana && r.confidence>=0 && r.confidence<=1);
    ++events;
}
int main(){
    KoyoriCMD<3> e;
    assert(!e.add(1,nullptr)&&!e.add(1,"")&&!e.add(1,"今日")&&!e.add(1,"\xe3\x81"));
    assert(!e.add(1,"ー")&&!e.add(1,"abc"));
    assert(!e.feed(nullptr,1)&&!e.finish());
    assert(e.add(0,"コーヒー")&&!e.add(2,"こおひい"));
    assert(e.add(0,"を")&&!e.add(1,"お"));
    std::string s;
    for(int i=0;i<48;++i)s+="あ";
    assert(!e.add(1,(s+"あ").c_str()) && e.add(65535,s.c_str()));
    assert(!e.add(2,"や")&&e.count()==3);
    assert(!e.threshold(NAN)&&!e.threshold(-.01f)&&!e.threshold(1.1f)&&e.threshold(1));
    e.onResult(got,&events);
    int16_t silence[321]={};
    for(int i=0;i<100;++i)assert(e.feed(silence,321));
    assert(e.finish()&&!events&&e.count()==3);
    e.clear();assert(!e.count());
    KoyoriCMD<64> r;
    for(auto a:robot::aliases)assert(r.add(a.id,a.text));
    using namespace robot;
    Dialogue d;
    assert(d.reply(Sleep,0)&&!d.reply(Name,1)&&d.reply(Morning,0));
    assert(d.reply(StartGame,1)&&d.waiting);
    assert(std::string(d.reply(Rock,2)).find("あなたのかち")!=std::string::npos&&!d.waiting);
    assert(d.reply(Again,0)&&d.waiting);
    assert(d.reply(Cancel,0)&&!d.waiting);
    printf("PASS %zu aliases\n",r.count());
}
