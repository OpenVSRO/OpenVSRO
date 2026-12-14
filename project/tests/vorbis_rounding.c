#include "ThirdParty/libvorbis-1.2.0/lib/os.h"

int TestVorbisRounding(void)
{
    static const double values[] = { 0.5, 1.5, 2.5, -0.5, -1.5, -2.5, 12345.4, 12345.6, -12345.6 };
    static const int expected[] = { 0, 2, 2, 0, -2, -2, 12345, 12346, -12346 };
    unsigned int i;
    vorbis_fpu_control control = 0;
    vorbis_fpu_setround(&control);
    for (i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
    {
        if (vorbis_ftoi(values[i]) != expected[i])
        {
            vorbis_fpu_restore(control);
            return 0;
        }
    }
    vorbis_fpu_restore(control);
    return 1;
}
