#pragma once
#include <ArduinoJson.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "phase.h"

namespace history {
enum Result : uint8_t { None, Saved, Mount, Empty, Open, Encode, Write, Verify, Rename, Conflict };
inline const char* label(Result r) {
  const char* const values[]={"idle","saved","mount","empty","open","encode","write","verify","rename","conflict"};
  return values[r];
}
struct Sample {
  uint32_t ms;
  int16_t mbar, weight;
  uint8_t power;
  uint8_t puck, flow, goal; // tenths, 255 = unavailable, fits existing alignment
};
// Control-stop snapshot, independent of the three seconds of drip recording.
// The interrupt timestamp in zc can precede the next controller poll.
struct StopInfo {
  uint32_t ms = 0;
  float instant = NAN, average = NAN, grams = NAN;
  Phase::Trip zc;
  bool captured = false;
  uint32_t highMs = 0;
  float highRaw = NAN, highAverage = NAN;
  void observe(uint32_t elapsed, float raw, float avg) {
    if (captured || isfinite(highRaw) || !isfinite(raw) || !isfinite(avg)) return;
    if (raw < 14 && avg < 14) return;
    highMs = elapsed;
    highRaw = raw;
    highAverage = avg;
  }
  void capture(uint32_t elapsed, float raw, float avg, float g, const Phase::Trip& fault) {
    if (captured) return;
    ms = elapsed;
    instant = raw;
    average = avg;
    grams = g;
    zc = fault;
    captured = true;
  }
  void write(JsonDocument& doc) const {
    if (!captured) return;
    doc["stop_ms"] = ms;
    if (isfinite(instant)) doc["stop_raw_bar"] = instant;
    if (isfinite(average)) doc["stop_avg_bar"] = average;
    if (isfinite(grams)) doc["stop_weight_g"] = roundf(grams*10)/10.;
    if (isfinite(highRaw)) {
      doc["high_ms"] = highMs;
      doc["high_raw_bar"] = highRaw;
      doc["high_avg_bar"] = highAverage;
    }
    if (zc.filteredBursts) doc["zc_bursts"] = zc.filteredBursts;
    if (zc.label()) {
      JsonObject z = doc.createNestedObject("zc");
      z["reason"] = zc.label();
      z["elapsed_us"] = zc.elapsedUs;
      z["interval_us"] = zc.intervalUs;
      z["period_us"] = zc.periodUs;
      z["short_count"] = zc.shortCount;
      z["power"] = zc.power;
    }
  }
};
// Read the fixed leading fields only. Never parse thousands of samples just
// to show the list. Older files can begin with stop_ms or have neither field.
struct Summary {
  uint32_t started = 0, duration = 0;
  bool timed = false;
  explicit Summary(const char* prefix) {
    unsigned long epoch = 0, ms = 0;
    char delimiter = 0;
    if (sscanf(prefix, "{\"started_at\":%lu,\"stop_ms\":%lu%c", &epoch, &ms, &delimiter) == 3 &&
        delimiter == ',') {
      started = epoch;
      timed = true;
    } else {
      timed = sscanf(prefix, "{\"stop_ms\":%lu%c", &ms, &delimiter) == 2 && delimiter == ',';
    }
    if (timed) duration = ms;
  }
};
struct Archive {
  StopInfo stopped;
  Sample rows[2700];
  size_t used=0;
  char name[65]={},reason[20]={};
  float weight=NAN;
  // Snapshot the request before any samples. Later edits or a different
  // viewer's dose must not change the shot or any page of a RAM export.
  float dose=NAN, ratio=0, target=0, stopAt=0;
  uint32_t startedAt = 0;
  char grind[25] = {};
  float maxUpstreamTarget = NAN;
  void observeTarget(float bar) {
    if (!stopped.captured && isfinite(bar) && (!isfinite(maxUpstreamTarget) || bar > maxUpstreamTarget))
      maxUpstreamTarget = bar;
  }
  void setGoal(float input, float multiple, float grams, float correction,
               uint32_t epoch = 0, const char* setting = "") {
    startedAt = epoch;
    snprintf(grind, sizeof grind, "%s", setting);
    stopped=StopInfo{};
    maxUpstreamTarget=NAN;
    ratio=multiple;
    dose=multiple>0 ? input : NAN;
    target=grams;
    stopAt=grams>0 ? grams-correction : 0;
  }
  bool partial=false, calibration=false, corrected=false;
  uint32_t key=0;
  Result status=None;
  bool held() const { return status>=Mount && used>0; }
  void finish(float g,const char* why,bool incomplete,uint32_t nonce){
    weight=g;
    snprintf(reason,sizeof reason,"%s",why);
    partial=incomplete;
    key=nonce?nonce:1;
  }
  void release() {
    used=0;
    status=None;
    key=0;
  }
  // Return a valid JSON object for either the whole file or a RAM export page.
  template<class Sink>
  Result encode(Sink& sink,size_t from,size_t end,size_t& bytes) const {
    if(from>=end || end>used) return Empty;
    // Reuse the stack space for the sample buffer after writing the header.
    {
      StaticJsonDocument<JSON_OBJECT_SIZE(24)+JSON_OBJECT_SIZE(6)+128> doc;
      // Preserve this prefix order for Summary.
      if (startedAt) doc["started_at"] = startedAt;
      stopped.write(doc);
      if (grind[0]) doc["grind"] = grind;
      if (isfinite(maxUpstreamTarget)) doc["max_upstream_target_bar"] = roundf(maxUpstreamTarget*1000)/1000.;
      if (ratio>0) {
        doc["dose_g"]=roundf(dose*10)/10.;
        doc["ratio"]=roundf(ratio*100)/100.;
      }
      if (target>0) {
        doc["target_g"]=ratio>0 ? roundf(target*10)/10. : target;
        doc["stop_g"]=round(stopAt*10000.)/10000.;
      }
      if(calibration) doc["calibration"]=true;
      if(corrected) doc["estimates"]=true;
      doc["final_g"]=weight;
      doc["name"]=name;
      doc["stop"]=reason;
      doc["partial"]=partial;
      doc["count"]=used;
      char header[960];
      size_t n=serializeJson(doc,header,sizeof header);
      if(doc.overflowed() || n<2 || n+13>=sizeof header || header[n-1]!='}') return Encode;
      memcpy(header+n-1,",\"samples\":[",12);
      n+=11;
      if(sink.write((const uint8_t*)header,n)!=n) return Write;
      bytes=n;
    }
    uint8_t buf[768];
    size_t have=0;
    for(size_t i=from;i<end;i++){
      const auto& s=rows[i];
      char text[96], p[18]="null", g[18]="null";
      if(s.weight!=INT16_MIN) snprintf(g,sizeof g,"%.1f",s.weight*.1);
      if(s.mbar>=0) snprintf(p,sizeof p,"%.3f",s.mbar*.001);
      char tail[32]={};
      if(corrected){
        char v[3][8]={"null","null","null"};
        const uint8_t values[]={s.goal,s.puck,s.flow};
        for(int k=0;k<3;k++)
          if(values[k]!=255) snprintf(v[k],sizeof v[k],"%.1f",values[k]*.1);
        snprintf(tail,sizeof tail,",%s,%s,%s",v[0],v[1],v[2]);
      }
      int len=snprintf(text,sizeof text,"%s[%lu,%s,%u,%s%s]%s",i==from?"":",",
          (unsigned long)s.ms,p,(unsigned)s.power,g,tail,i+1==end?"]}":"");
      if(len<=0 || (size_t)len>=sizeof text) return Encode;
      if(have+len>sizeof buf){
        if(sink.write(buf,have)!=have) return Write;
        have=0;
      }
      memcpy(buf+have,text,len);
      have+=len;
      bytes+=len;
    }
    return sink.write(buf,have)==have?Saved:Write;
  }
  template<class FS>
  Result save(FS &fs,bool available,const char* tmp,const char* target){
    if(!available) return status=Mount;
    if(!used) return status=Empty;
    if(fs.exists(target)) return status=Conflict;
    auto f=fs.open(tmp,"w");
    if(!f) return status=Open;
    size_t bytes=0;
    Result r=encode(f,0,used,bytes);
    f.close();
    if(r!=Saved) return status=r;
    auto check=fs.open(tmp,"r");
    if(!check || check.size()!=bytes) return status=Verify;
    check.close();
    if(fs.exists(target)) return status=Conflict;
    return status=fs.rename(tmp,target)?Saved:Rename;
  }
};
}
