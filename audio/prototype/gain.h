#ifndef PSU_AUDIO_GAIN_H
#define PSU_AUDIO_GAIN_H
#include <stdint.h>
/* Candidate only. Linear amplitude mapped to hundredths of a dB. */
static const int16_t psu_gain_table[101] = {
    -10000, -4000, -3398, -3046, -2796, -2602, -2444, -2310, -2194, -2092, -2000, -1917, -1842, -1772, -1708,
    -1648,  -1592, -1539, -1489, -1442, -1398, -1356, -1315, -1277, -1240, -1204, -1170, -1137, -1106, -1075,
    -1046,  -1017, -990,  -963,  -937,  -912,  -887,  -864,  -840,  -818,  -796,  -774,  -754,  -733,  -713,
    -694,   -674,  -656,  -638,  -620,  -602,  -585,  -568,  -551,  -535,  -519,  -504,  -488,  -473,  -458,
    -444,   -429,  -415,  -401,  -388,  -374,  -361,  -348,  -335,  -322,  -310,  -297,  -285,  -273,  -262,
    -250,   -238,  -227,  -216,  -205,  -194,  -183,  -172,  -162,  -151,  -141,  -131,  -121,  -111,  -101,
    -92,    -82,   -72,   -63,   -54,   -45,   -35,   -26,   -18,   -9,    0};
static inline int32_t psu_audio_gain(int32_t native, unsigned percent)
{
    /* Preserve out-of-contract calls for native HRESULT handling. */
    if (native < -10000 || native > 0 || percent >= 100)
        return native;
    int32_t result = native + psu_gain_table[percent];
    return result < -10000 ? -10000 : result;
}
#endif
