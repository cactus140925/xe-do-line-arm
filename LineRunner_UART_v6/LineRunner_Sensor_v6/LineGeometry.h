#ifndef LINE_RUNNER_GEOMETRY_H
#define LINE_RUNNER_GEOMETRY_H
#include <stdint.h>
namespace LineGeometry {
constexpr float PITCH_MM=12.5f,LINE_WIDTH_MM=30.0f,SPAN_MM=7*PITCH_MM;
inline float sensorMM(uint8_t logical){return ((int)logical-3.5f)*PITCH_MM;}
inline float positionMM(int position){return position*PITCH_MM/1000.0f;}
inline float normalizedPosition(int position){return positionMM(position)/PITCH_MM;}
inline float errorMM(float normalized){return normalized*PITCH_MM;}
}
#endif
