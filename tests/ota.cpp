// Exercise the same stream parser and commit ordering as the device. The IDF
// and mbedTLS doubles capture the exact bytes supplied to flash and SHA-256.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
using Bytes = std::vector<uint8_t>;
using esp_ota_handle_t = uint32_t;
struct esp_partition_t { int type, subtype; size_t address, size; };
struct Description { char project_name[32]; };
struct mbedtls_sha256_context {};
enum { ESP_OK=0, ESP_PARTITION_TYPE_APP=0, ESP_PARTITION_SUBTYPE_APP_OTA_0=16,
       ESP_PARTITION_SUBTYPE_APP_OTA_1=17, OTA_WITH_SEQUENTIAL_WRITES=123 };
enum Error { None, Begin, Write, End, Select, Digest };
struct Device {
  Description app{"test"};
  esp_partition_t current{0,16,0x10000,0x330000}, next{0,17,0x340000,0x330000};
  bool bootElsewhere=false;
  int starts=0, ends=0, aborts=0, selections=0;
  Error error=None;
  Bytes written, hashed;
  uint8_t digest[32]{};
} dev;
const Description* esp_ota_get_app_description() { return &dev.app; }
const esp_partition_t* esp_ota_get_running_partition() { return &dev.current; }
const esp_partition_t* esp_ota_get_boot_partition() {
  return dev.bootElsewhere ? &dev.next : &dev.current;
}
const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t* from) {
  assert(from == &dev.current);
  return &dev.next;
}
int esp_ota_begin(const esp_partition_t* dest, size_t size, esp_ota_handle_t* handle) {
  assert(dest == &dev.next && size == OTA_WITH_SEQUENTIAL_WRITES);
  ++dev.starts;
  dev.written.clear();
  *handle=55;
  return dev.error==Begin;
}
int esp_ota_write(esp_ota_handle_t handle, const uint8_t* data, size_t size) {
  assert(handle==55 && size);
  dev.written.insert(dev.written.end(), data, data+size);
  return dev.error==Write;
}
int esp_ota_abort(esp_ota_handle_t handle) {
  assert(handle==55);
  ++dev.aborts;
  return ESP_OK;
}
int esp_ota_end(esp_ota_handle_t handle) {
  assert(handle==55);
  ++dev.ends;
  return dev.error==End;
}
int esp_ota_set_boot_partition(const esp_partition_t* dest) {
  assert(dev.ends && dest==&dev.next);
  ++dev.selections;
  return dev.error==Select;
}
void mbedtls_sha256_init(mbedtls_sha256_context*) { dev.hashed.clear(); }
void mbedtls_sha256_free(mbedtls_sha256_context*) {}
int mbedtls_sha256_starts_ret(mbedtls_sha256_context*, int mode) {
  assert(mode==0);
  return 0;
}
int mbedtls_sha256_update_ret(mbedtls_sha256_context*, const uint8_t* data, size_t len) {
  dev.hashed.insert(dev.hashed.end(),data,data+len);
  return 0;
}
int mbedtls_sha256_finish_ret(mbedtls_sha256_context*, uint8_t* out) {
  memcpy(out,dev.digest,32);
  return dev.error==Digest;
}
#include "../src/ota.h"

static Bytes sample() {
  Bytes b(52+512);
  memcpy(b.data(),"ECP3220J-DOT-OTA",16);
  b[17]=2;
  for(int i=0;i<32;++i)b[20+i]=i;
  auto* app=b.data()+52;
  app[0]=0xe9; app[1]=5; app[2]=2; app[3]=0x3f; app[12]=9; app[23]=1;
  app[29]=1;
  app[32]=0x32; app[33]=0x54; app[34]=0xcd; app[35]=0xab;
  memcpy(app+80,"test",4);
  app[511]=42;
  return b;
}

static void complete(const Bytes& bytes, size_t chunk, bool reverse=false) {
  FirmwareUpdate ota;
  dev=Device{};
  assert(bytes.size()>=52+288);
  if(reverse)std::swap(dev.next,dev.current);
  memcpy(dev.digest,bytes.data()+20,32);
  memcpy(dev.app.project_name,bytes.data()+52+80,32);
  for(size_t pos=0;pos<bytes.size();){
    size_t n=std::min(chunk,bytes.size()-pos);
    assert(ota.feed(pos,bytes.data()+pos,n,bytes.size(),uint32_t(pos)));
    pos+=n;
    assert(ota.active() && !ota.pending() && !dev.selections);
  }
  assert(dev.written==Bytes(bytes.begin()+52,bytes.end()) && dev.hashed==dev.written);
  assert(ota.finish() && ota.pending() && !ota.active() && dev.selections==1);
  ota.abort();
  assert(ota.pending() && !ota.finish() && !ota.feed(0,bytes.data(),1,bytes.size(),0));
  assert(dev.starts==1 && dev.ends==1 && dev.aborts==0 && dev.selections==1);
}

int main(){
  const Bytes b=sample();
  for(size_t n:{1,51,52,53,163,164,165,564})complete(b,n,n==52);
  for(int pos:{0,15,16,19,52,53,54,55,64,65,75,81,84,132}){
    dev=Device{};
    FirmwareUpdate ota;
    Bytes bad=b;
    bad[pos]^=0x80;
    assert(!ota.feed(0,bad.data(),bad.size(),bad.size(),0));
    assert(!ota.active() && !dev.starts && !dev.selections);
  }
  for(int k=0;k<4;k++){
    dev=Device{};
    FirmwareUpdate ota;
    if(k==0)dev.next=dev.current;
    if(k==1)dev.next.size=0x320000;
    if(k==2)dev.bootElsewhere=true;
    if(k==3)dev.next.address=0x670000;
    assert(!ota.feed(0,b.data(),b.size(),b.size(),0) && !dev.starts);
  }
  for(Error err:{Begin, Write, Digest, End, Select, None}){
    FirmwareUpdate ota;
    dev=Device{}; dev.error=err;
    memcpy(dev.digest,b.data()+20,32);
    if(err==None)dev.digest[31]^=1; // mismatched SHA-256
    bool accepted=ota.feed(0,b.data(),b.size(),b.size(),0);
    assert(accepted==(err!=Begin && err!=Write));
    assert(!ota.finish() && !ota.pending() && !ota.active());
    assert(dev.ends==(err==End || err==Select));
    assert(dev.aborts==(err==Write || err==Digest || err==None));
    assert(dev.selections==(err==Select));
  }
  dev=Device{};
  FirmwareUpdate ota;
  assert(!ota.feed(0,b.data(),1,52+0x330001,0) && !ota.active());
  assert(!ota.feed(0,b.data(),1,100,0));
  assert(!ota.feed(0,b.data(),0,b.size(),0));
  assert(!ota.feed(0,b.data(),b.size()+1,b.size(),0));
  assert(!ota.feed(1,b.data(),1,b.size(),0));
  assert(ota.feed(0,b.data(),200,b.size(),0));
  assert(!ota.feed(199,b.data(),1,b.size(),1) && dev.aborts==1);
  assert(ota.feed(0,b.data(),200,b.size(),0));
  assert(!ota.feed(200,b.data(),1,b.size()+1,1) && dev.aborts==2);
  assert(ota.feed(0,b.data(),200,b.size(),0));
  assert(!ota.finish() && dev.aborts==3);
  assert(ota.feed(0,b.data(),200,b.size(),0));
  ota.abort(); ota.abort();
  assert(!ota.active() && dev.aborts==4);
  const uint32_t t=0xfffffe00u;
  assert(ota.feed(0,b.data(),200,b.size(),t));
  assert(!ota.expired(t+29999u) && ota.expired(t+30000u));
  assert(!ota.feed(200,b.data()+200,1,b.size(),t+30000u));
  assert(!ota.active() && dev.aborts==5 && !dev.selections);
  // On CI, also exercise the actual packaged image from PlatformIO.
  std::ifstream release("dist/ota.bin",std::ios::binary);
  if(release){
    const Bytes bytes(std::istreambuf_iterator<char>(release),{});
    complete(bytes,1436);
    puts("Packaged OTA image matches device header and streaming checks");
  }
  puts("OTA framing, validation, timeout, flash errors and activation passed");
}
