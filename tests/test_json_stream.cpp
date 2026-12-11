#include "../Lunny_Sad_v15_Green/json_stream.h"
#include <cassert>
#include <string>
#include <iostream>
static std::string result;
static size_t largest=0, calls=0;
static bool accept=true;
static bool sink(const char* p,size_t n){if(!accept)return false;result.append(p,n);if(n>largest)largest=n;calls++;return true;}
int main(){
 LunnyJsonWriter<64> w;
 w.begin(sink);assert(w.raw("{\"text\":",8));assert(w.jsonString("Лунный сад \"\\\n\x01"));
 assert(w.format(",\"n\":%u,\"float\":%.1f}",42U,12.5));assert(w.finish());
 assert(result=="{\"text\":\"Лунный сад \\\"\\\\\\u000a\\u0001\",\"n\":42,\"float\":12.5}");
 result.clear();largest=calls=0;
 w.begin(sink);std::string prefix(61,'x');assert(w.raw(prefix.data(),prefix.size()));assert(w.format("%s:%d","hello",123));assert(w.finish());
 assert(result==prefix+"hello:123");assert(calls==2&&largest<=64);
 result.clear();w.begin(sink);std::string huge(512,'a');assert(w.jsonString(huge.c_str()));assert(w.finish());assert(result=="\""+huge+"\"");
 result.clear();w.begin(sink);assert(!w.format("%s",huge.c_str()));assert(!w.finish());assert(result.empty());
 w.begin(sink);accept=false;assert(!w.raw(huge.data(),huge.size()));assert(!w.finish());accept=true;
 w.begin(sink);assert(w.jsonString(nullptr));assert(w.finish());assert(result=="\"\"");
 // A completely full batch must flush before a formatted field.
 result.clear();w.begin(sink);std::string full(64,'b');assert(w.raw(full.data(),full.size()));assert(w.format("%s","END"));assert(w.finish());assert(result==full+"END");
 std::cout<<"JSON streaming tests passed\n";
}
