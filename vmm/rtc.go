// The clock (-rtc): the least part of an MC146818 at the ports 0x70 and 0x71, 128 bytes of CMOS. Its time stands still at 2026-12-06 12:00:00 UTC, so
// that two boots print the same line. No alarm and no interrupt (line 8): a bit of the register B that would enable one is held and does nothing.
// An update never seems to be in progress. The other bytes begin as 0, and hold what is written.
package main

type rtc struct {
	index byte
	cmos  [128]byte
}

func newRTC() *rtc {
	c := &rtc{}
	for i, v := range map[byte]byte{0: 0x00, 2: 0x00, 4: 0x12, 6: 1, 7: 0x06, 8: 0x12, 9: 0x26, 0x32: 0x20, // BCD: second, minute, hour, Sunday, day, month, year, century
		0x0a: 0x26, 0x0b: 0x02, 0x0d: 0x80} { // the usual rate; 24 hours; the battery is good
		c.cmos[i] = v
	}
	return c
}

func (c *rtc) read(port uint16) byte {
	if port == 0x70 { // written only
		return 0xff
	}
	return c.cmos[c.index]
}

func (c *rtc) write(port uint16, v byte) {
	switch {
	case port == 0x70:
		c.index = v & 0x7f // bit 7 masks the NMI
	case c.index == 0x0a:
		c.cmos[0x0a] = v & 0x7f // update in progress is the clock's own
	case c.index != 0x0c && c.index != 0x0d: // read only
		c.cmos[c.index] = v
	}
}
