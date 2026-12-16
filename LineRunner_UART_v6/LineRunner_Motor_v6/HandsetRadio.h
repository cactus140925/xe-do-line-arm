#pragma once
#include <Arduino.h>
#include <esp_arduino_version.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_random.h>
#include <esp_log.h>
#include "RobotProtocol.h"
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Chon ESP32S3 Dev Module"
#endif
namespace Robot {
constexpr uint8_t MOTOR_MAC[6]={0x48,0x27,0xE2,0xF1,0xAC,0x38};
constexpr uint8_t HANDSET_MAC[6]={0xD8,0x85,0xAC,0xCB,0x02,0x6C};
constexpr uint8_t CHANNEL=1;
enum Role : uint8_t { MOTOR=1,HANDSET=3 };
struct __attribute__((packed)) Header{uint32_t magic,boot,id;uint8_t version,kind;};
struct __attribute__((packed)) Command{Header h;uint8_t action,reserved;uint16_t crc;};
struct __attribute__((packed)) Reply{Header h;uint32_t requestBoot,requestId;uint8_t action,result,mode,fault;uint16_t crc;};
static_assert(sizeof(Command)==18&&sizeof(Reply)==28,"Radio layout");
inline Header header(uint8_t kind,uint32_t boot,uint32_t id){return Header{0x4C523630,boot,id,VERSION,kind};}
template<class T> inline void sealPacket(T& p){p.crc=crc16((const uint8_t*)&p,sizeof(p)-2);}
template<class T> inline bool validPacket(const T& p,uint8_t kind){return p.h.magic==0x4C523630&&p.h.version==VERSION&&p.h.kind==kind&&p.crc==crc16((const uint8_t*)&p,sizeof(p)-2);}
inline uint32_t nonce(){uint32_t n=esp_random();return n?n:1;}
struct Envelope{uint8_t bytes[64];uint8_t size;};
template<Role ROLE> class Radio {
  static Radio*& instance(){static Radio* p=nullptr;return p;}
  Envelope queue[8]={};uint8_t head=0,tail=0;portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
  void push(const uint8_t* source,const uint8_t* data,int len){
    const uint8_t* peer=ROLE==MOTOR?HANDSET_MAC:MOTOR_MAC;
    if(!source||!data||memcmp(source,peer,6)||len<8||len>64)return;   // v6.10: nhan ca goi canh tay 8 byte
    portENTER_CRITICAL(&mux);uint8_t next=(head+1)%8;if(next==tail)tail=(tail+1)%8;
    memcpy(queue[head].bytes,data,len);queue[head].size=len;head=next;portEXIT_CRITICAL(&mux);
  }
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  static void receive(const esp_now_recv_info_t* info,const uint8_t* data,int len){if(instance()&&info)instance()->push(info->src_addr,data,len);}
#else
  static void receive(const uint8_t* source,const uint8_t* data,int len){if(instance())instance()->push(source,data,len);}
#endif
public:
  bool ready=false;
  bool begin(){
    instance()=this;esp_log_level_set("*",ESP_LOG_NONE);WiFi.persistent(false);WiFi.setAutoReconnect(false);
    if(!WiFi.mode(WIFI_STA))return false;
    WiFi.disconnect(false,false);
    if(esp_wifi_stop()!=ESP_OK)return false;
    const uint8_t* own=ROLE==MOTOR?MOTOR_MAC:HANDSET_MAC;
    if(esp_wifi_set_mac(WIFI_IF_STA,own)!=ESP_OK){esp_wifi_start();return false;}
    if(esp_wifi_start()!=ESP_OK)return false;
    WiFi.setSleep(false);
    if(esp_wifi_set_channel(CHANNEL,WIFI_SECOND_CHAN_NONE)!=ESP_OK||esp_now_init()!=ESP_OK)return false;
    esp_now_peer_info_t p={};memcpy(p.peer_addr,ROLE==MOTOR?HANDSET_MAC:MOTOR_MAC,6);p.channel=CHANNEL;p.ifidx=WIFI_IF_STA;p.encrypt=false;
    if(esp_now_add_peer(&p)!=ESP_OK)return false;
    ready=esp_now_register_recv_cb(receive)==ESP_OK;return ready;
  }
  bool pop(Envelope& e){portENTER_CRITICAL(&mux);bool yes=head!=tail;if(yes){e=queue[tail];tail=(tail+1)%8;}portEXIT_CRITICAL(&mux);return yes;}
  bool sendRaw(const void* p,size_t n){return ready&&esp_now_send(ROLE==MOTOR?HANDSET_MAC:MOTOR_MAC,(const uint8_t*)p,n)==ESP_OK;}   // v6.10: ACK canh tay (khong CRC)
  template<class T> bool send(T p){sealPacket(p);return ready&&esp_now_send(ROLE==MOTOR?HANDSET_MAC:MOTOR_MAC,(const uint8_t*)&p,sizeof(p))==ESP_OK;}
};
}
