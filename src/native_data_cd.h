#ifndef AD_NATIVE_DATA_CD_H
#define AD_NATIVE_DATA_CD_H
#include "psx.h"
sint32 ad_data_cd_install(void);
sint32 ad_data_cd_mount(void);
sint32 ad_data_cd_prepare(uint32 command, uint32 argument);
sint32 ad_data_cd_stream_command(uint32 command, uint32 argument, uint32 result);
#endif
