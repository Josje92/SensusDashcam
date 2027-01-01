/* SPDX-License-Identifier: GPL-3.0-or-later
 * Small ISO BMFF writer for independent HEVC random-access pictures.
 * No decoding, dynamic allocation, or arbitrary file access.
 * Playback is a 2 fps preview, not a reconstruction of the original timeline.
 */
#pragma once
#include "media_protocol.h"
namespace hc {
using mp::U;using mp::B;
struct Clip {
 static constexpr U capacity=2*1024*1024, maxSamples=12, maxConfig=4096, reserve=16384;
 B data[capacity],cfg[3][maxConfig];U cfgN[3],pos,mdat,firstSample,count,sizes[maxSamples];
 bool bad,done;mp::HevcInfo info;
 void put(U v,U n);
 void raw(const B*p,U n);
 void zeros(U n);
 void tag(const char*s);
 void patch(U off,U v);
 U box(const char*s);
 void end(U at);
 void full(U flags=0);
 void matrix();
 void reset();
 bool config(U i,const B*p,U n);
 bool add(const B*p,U n);
 bool finish();
};
}
