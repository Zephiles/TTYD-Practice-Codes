#ifndef GC_PPCARCH_H
#define GC_PPCARCH_H

#include <cstdint>

extern "C"
{
    // PPCMfmsr
    // PPCMtmsr
    // PPCMfhid0
    // PPCMthid0
    // PPCMfl2cr
    // PPCMtl2cr
    // PPCMtdec
    void PPCSync();
    // PPCHalt
    // PPCMtmmcr0
    // PPCMtmmcr1
    // PPCMtpmc1
    // PPCMtpmc2
    // PPCMtpmc3
    // PPCMtpmc4
    // PPCMffpscr
    // PPCMtfpscr
    // PPCMfhid2
    // PPCMthid2
    // PPCMfwpar
    // PPCMtwpar
    // PPCDisableSpeculation
    // PPCSetFpNonIEEEMode
}

#endif
