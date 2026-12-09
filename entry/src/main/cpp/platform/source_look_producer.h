/** delta来源的薄stream租约，政策/加工/尾量只在neutral owner。 */
#ifndef CMCL_SOURCE_LOOK_PRODUCER_H
#define CMCL_SOURCE_LOOK_PRODUCER_H
#include <stdint.h>
bool cmclSourceLookSubmit(int32_t source,double dx,double dy,int64_t sampleNs,bool gyro=false);
bool cmclSourceLookFlush(int32_t source,bool emit);
#endif
