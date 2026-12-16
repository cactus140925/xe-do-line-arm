#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace Robot {
constexpr uint8_t VERSION=6;
enum : uint8_t { CALIBRATE=1,RUN_COMMAND=2,STOP=3,RESUME=4 }; // v6.12: RESUME motor->sensor = di tiep sau khi nhat rac
enum : uint8_t { PENDING=1,ACCEPTED=2,NEED_CAL=3,BUSY=4,NO_SENSOR=5,MOTOR_FAULT=6,TIMED_OUT=7,CANCELLED=8 };
enum : uint8_t { CAL_NONE=0,CAL_RUNNING=1,CAL_OK=2,CAL_FAILED=3 };
enum : uint8_t { DRIVE=1,CONTROL=2,MOTOR_STATE=3,ARM=4,ARM_STATE=5,TOF=6 }; // v6.11: TOF motor->sensor (2 VL53L0X hong, mm) // v6.10: ARM motor->sensor (nut canh tay), ARM_STATE sensor->motor
enum : uint8_t { CAL_VALID=1,RUN=2,FOUND=4,PICK_WAIT=8 }; // v6.12: PICK_WAIT = xe dang dung cho nhat rac
enum : uint8_t { PWM_OK=1,ALLOW_RUN=2 };
inline uint16_t crc16(const uint8_t* b,size_t n){uint16_t c=0xFFFF;while(n--){c^=(uint16_t)*b++<<8;for(uint8_t i=0;i<8;i++)c=(c&0x8000)?(uint16_t)((c<<1)^0x1021):(uint16_t)(c<<1);}return c;}
inline bool newer(uint32_t a,uint32_t b){return (int32_t)(a-b)>0;}
struct __attribute__((packed)) Frame {
  uint16_t sync;uint8_t version,type;uint32_t boot,id;
  int16_t left,right;uint16_t age;
  uint8_t flags,state,calibration,result;
  uint32_t commandBoot,commandId;uint16_t crc;
};
static_assert(sizeof(Frame)==32,"UART frame size");
inline Frame frame(uint8_t type,uint32_t boot,uint32_t id){Frame f={};f.sync=0x5AA5;f.version=VERSION;f.type=type;f.boot=boot;f.id=id;return f;}
inline void seal(Frame& f){f.crc=crc16((const uint8_t*)&f,sizeof(f)-2);}
class Parser {
  uint8_t bytes[sizeof(Frame)]={},used=0;
  void shift(){--used;memmove(bytes,bytes+1,used);}
public:
  bool feed(uint8_t b,Frame& f){
    bytes[used++]=b;
    while(used>=2&&(bytes[0]!=0xA5||bytes[1]!=0x5A))shift();
    if(used<sizeof(Frame))return false;
    memcpy(&f,bytes,sizeof(f));
    if(f.version==VERSION&&f.crc==crc16(bytes,sizeof(f)-2)){used=0;return true;}
    shift();return false;
  }
};
}
