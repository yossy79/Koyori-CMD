#pragma once
#include <stdint.h>
namespace robot {
enum Intent : uint16_t {
    Unknown, Morning, Health, Name, Fortune, StartGame, Again, Thanks, Sleep,
    Rock, Scissors, Paper, Hello, Cancel
};
struct Alias {Intent id; const char* text;};
constexpr Alias aliases[] = {
    {Morning,"おはよお"},{Morning,"おはよう"},{Morning,"おはよおございます"},{Morning,"おはようございます"},
    {Health,"げんき"},{Health,"げんきですか"},{Health,"げんきにしてる"},{Health,"ちょおしわどお"},
    {Name,"なまえわ"},{Name,"おなまえわ"},{Name,"なまえをおしえて"},{Name,"きみのなまえわ"},
    {Fortune,"きょおのうんせいわ"},{Fortune,"きょおのうんせえわ"},{Fortune,"きょうのうんせいは"},
    {Fortune,"おみくじして"},{Fortune,"おみくじをひいて"},{Fortune,"おみくじおねがい"},
    {Fortune,"おみくじにして"},{Fortune,"おみくじひいてください"},{Fortune,"おみくじ"},{Fortune,"おみくじひいて"},{Fortune,"うらなって"},
    {StartGame,"じゃんけんしよお"},{StartGame,"じゃんけんしよう"},{StartGame,"じゃんけん"},{StartGame,"じゃんけんしませんか"},
    {Again,"もおいっかい"},{Again,"もういっかい"},{Again,"もおいちど"},{Again,"あといっかい"},
    {Thanks,"ありがとお"},{Thanks,"ありがとう"},{Thanks,"ありがとおございます"},{Thanks,"ありがとうございます"},{Thanks,"どおもありがとお"},
    {Sleep,"おやすみ"},{Sleep,"おやすみなさい"},{Sleep,"もおねるね"},
    {Rock,"わたしわぐう"},{Paper,"わたしわぱあ"},{Scissors,"わたしわちょき"},{Rock,"ぐう"},{Rock,"ぐうだよ"},{Scissors,"ちょき"},{Scissors,"ちょきだよ"},{Paper,"ぱあ"},{Paper,"ぱあだよ"},
    {Hello,"こんにちは"},{Hello,"こんにちわ"},{Hello,"こより"},{Hello,"こよりちゃん"},{Hello,"おきて"},
    {Cancel,"やめる"},{Cancel,"やめて"},{Cancel,"おしまい"}
};
struct Dialogue {
    bool enabled(Intent id) const {
        if(sleeping)return id==Morning || id==Hello;
        const bool handCommand=id>=Rock && id<=Paper;
        if(waiting)return handCommand || id==Cancel || id==Again || id==Sleep;
        return !handCommand;
    }
    bool sleeping=false, waiting=false;
    Intent last=Unknown;
    uint8_t hand=0;
    const char* reply(Intent in, uint32_t random){
        if(sleeping && in!=Morning && in!=Hello)return nullptr;
        sleeping=false;
        if(in==Again)in=last;
        if(in==Unknown)return waiting?"ぐー、ちょき、ぱー、どれかな？":"もういちど、おねがいします。";
        if(in>=Rock && in<=Paper){
            if(!waiting)return "じゃんけんしよう、っていってね。";
            const int result=(int(hand)-int(in-Rock)+3)%3;
            waiting=false;
            static constexpr const char* replies[3][3]={
                {"ぐー。あいこだね！","ぐー。あなたのかち！","ぐー。こよりのかち！"},
                {"ちょき。あいこだね！","ちょき。あなたのかち！","ちょき。こよりのかち！"},
                {"ぱー。あいこだね！","ぱー。あなたのかち！","ぱー。こよりのかち！"}};
            return replies[hand][result];
        }
        waiting=false;
        last=in;
        switch(in){
        case Morning:return "おはようございます！";
        case Health:return "げんきですよ！";
        case Name:return "こよりです！";
        case Fortune:{
            static constexpr const char* a[]={"だいきち！いいことありそう！","ちゅうきち。すてきないちにちを！",
                "しょうきち。のんびりいこうね。","きち！えがおでいこう！"};
            return a[random%4];}
        case StartGame:waiting=true;hand=random%3;return "さいしょはぐー、じゃんけん、ぽん！";
        case Thanks:{
            static constexpr const char* a[]={"どういたしまして！","こちらこそ、ありがとう！","うれしいです！"};
            return a[random%3];}
        case Sleep:sleeping=true;return "おやすみなさい。";
        case Hello:return "こんにちは！こよりです。";
        case Cancel:last=Unknown;return "わかりました。";
        default:return "もういちど、おねがいします。";
        }
    }
};
}
