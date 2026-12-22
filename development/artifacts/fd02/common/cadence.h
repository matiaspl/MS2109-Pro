/* ROM 2053 chooses a divider and totals from the integer rate class.
 * Keep its divider, tune both totals before ROM consumes the timing record.
 * Columns are H and V (big endian), rows are 24, 24000/1001, 30000/1001
 * per frame index, followed by 60000/1001 for 720p only. */
__sbit __at (0x12) streaming;
volatile __data __at (0x35) uint8_t stream_format;
#define PAIR(h,v) ((h)>>8), ((h)&255), ((v)>>8), ((v)&255)
static const __code uint8_t totals[] = {
    PAIR(2193,1140), PAIR(2178,1149), PAIR(2356,1133),
    PAIR(1665,1001), PAIR(1670,999),  PAIR(1600,1001),
    PAIR(1634,765),  PAIR(1625,770),  PAIR(1600,770), PAIR(1587,841)
};
#undef PAIR
static void tune_rate(void)
{
    uint8_t offset;
    uint16_t rate;
    if (!streaming) {
        XDATA8(0xc69c) = 0;
        return;
    }
    if (stream_format != 1) return;
    if (mode_selector == 1) offset = 0;
    else if (mode_selector == 5) offset = 12;
    else if (mode_selector == 6) offset = 24;
    else return;
    switch (XDATA8(0xc00a)) {
    case 0x9b: rate = 2400; break;
    case 0x3b: rate = 2398; offset += 4; break;
    case 0x63: rate = 2997; offset += 8; break;
    case 0xb1:
        if (offset != 24) return;
        rate = 5994; offset += 12; break;
    default: return;
    }
    XDATA8(0xc6ca) = rate >> 8;
    XDATA8(0xc6cb) = rate;
    for (uint8_t i=0; i!=4; ++i)
        XDATA8(0xc6c0+i) = totals[offset+i];
}
