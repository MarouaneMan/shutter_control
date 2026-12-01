package main

import (
	"bytes"
	"encoding/csv"
	"errors"
	"fmt"
	"io"
	"os"
	"strconv"
)

// The remotes speak V2's protocol. One press sends the same frame several
// times, about 100 ms apart. Each frame is:
//
//	sync     a high of 2400-2900 us, then a short or long low
//	bits     72 (Proteo remotes) or 64 (older DUO remotes): highs of ~450 us (0)
//	         or ~900 us (1), lows of the same two lengths
//	gap      a low of ~15.5 ms, longer after the last frame
//
// Bits are least significant first. Byte 0 counts frames, bytes 1-4 identify
// the remote, byte 5 is the button, and the rest changes from press to press.
// DUO remotes sit slightly off 434.15 MHz, so the firmware listens wide.
const (
	syncMin, syncMax   = 2400, 2900
	pulseMin, pulseMax = 250, 1150
	longPulse          = 650
	maxFrameBits       = 72
	frameBytes         = maxFrameBits / 8
	minFrameGap        = 5000
	minPressFrames     = 3
	maxPressFrames     = 9         // about one second, like the office waveforms
	maxRMTDuration     = 1<<15 - 1 // longest high or low one RMT symbol can hold
)

// frameLengths are the bit counts a frame may have: Proteo, then DUO.
var frameLengths = []int{72, 64}

var buttonCodes = map[byte]string{0x01: "up", 0x02: "stop", 0x04: "down"}

// A symbol is one high followed by one low, in microseconds, as the ESP32 RMT
// peripheral plays it. start is when the high began in the capture.
type symbol struct {
	start, high, low int64
}

// A press is the clean frames of one button press, ready to replay.
type press struct {
	symbols []symbol
	frames  int
	bits    int              // bits per frame, 72 or 64
	data    [frameBytes]byte // the first frame, decoded
}

func (p press) remote() string {
	return fmt.Sprintf("%02X %02X %02X %02X", p.data[1], p.data[2], p.data[3], p.data[4])
}

func (p press) buttonCode() byte { return p.data[5] }

// readSymbols loads a capture CSV written by "shutterctl capture".
func readSymbols(path string) ([]symbol, error) {
	file, err := os.Open(path)
	if err != nil {
		return nil, err
	}
	defer file.Close()
	rows := csv.NewReader(file)
	if _, err := rows.Read(); err != nil { // header
		return nil, fmt.Errorf("%s: %w", path, err)
	}

	var symbols []symbol
	level := int64(-1)
	for {
		row, err := rows.Read()
		if errors.Is(err, io.EOF) {
			return symbols, nil
		}
		if err != nil {
			return nil, fmt.Errorf("%s: %w", path, err)
		}
		at, err1 := strconv.ParseInt(row[0], 10, 64)
		next, err2 := strconv.ParseInt(row[1], 10, 64)
		if err1 != nil || err2 != nil || (next != 0 && next != 1) {
			return nil, fmt.Errorf("%s: bad row %q", path, row)
		}
		if next == level {
			continue // a repeated level means an edge was missed; keep the first
		}
		level = next
		switch {
		case next == 1 && len(symbols) > 0:
			last := &symbols[len(symbols)-1]
			last.low = at - (last.start + last.high)
			fallthrough
		case next == 1:
			symbols = append(symbols, symbol{start: at})
		case len(symbols) > 0:
			last := &symbols[len(symbols)-1]
			last.high = at - last.start
		}
	}
}

// findPress returns the first button press with enough clean frames.
func findPress(symbols []symbol) (press, error) {
	for i := 0; i < len(symbols); i++ {
		for _, bits := range frameLengths {
			if p, ok, err := pressAt(symbols, i, bits); ok || err != nil {
				return p, err
			}
		}
	}
	return press{}, fmt.Errorf("no button press with %d clean frames", minPressFrames)
}

// pressAt reports whether at least minPressFrames clean frames of the given
// length, all from the same press, start at symbols[i], and returns them as a
// press. A damaged frame between two clean ones is left out: DUO remotes are
// received less cleanly than Proteo ones, and replaying a damaged frame
// would send wrong bits.
func pressAt(symbols []symbol, i, bits int) (press, bool, error) {
	if !isFrame(symbols, i, bits) {
		return press{}, false, nil
	}
	frameSymbols := 1 + bits // sync, then one symbol per bit
	first := decodeFrame(symbols[i:], bits)
	p := press{frames: 1, bits: bits, data: first}
	p.symbols = append(p.symbols, symbols[i:i+frameSymbols]...)

	// The next clean frame may be one or two frames later.
	next := i + frameSymbols
	for p.frames < maxPressFrames {
		found := -1
		for j := next; j < next+3*frameSymbols && j < len(symbols); j++ {
			if isFrame(symbols, j, bits) && samePress(first, decodeFrame(symbols[j:], bits), bits) {
				found = j
				break
			}
		}
		if found < 0 {
			break
		}
		p.symbols = append(p.symbols, symbols[found:found+frameSymbols]...)
		p.frames++
		next = found + frameSymbols
	}
	if p.frames < minPressFrames {
		return press{}, false, nil
	}

	p.symbols[len(p.symbols)-1].low = 1 // the trailing silence is not part of the signal
	for _, s := range p.symbols {
		if s.high > maxRMTDuration || s.low > maxRMTDuration {
			return press{}, false, errors.New("a pause inside the press is too long to replay")
		}
	}
	return p, true, nil
}

// decodeFrame reads the bits of the frame starting at frame[0], the sync.
func decodeFrame(frame []symbol, bits int) [frameBytes]byte {
	var data [frameBytes]byte
	for bit := 0; bit < bits; bit++ {
		if frame[1+bit].high >= longPulse {
			data[bit/8] |= 1 << (bit % 8)
		}
	}
	return data
}

// samePress reports whether two frames differ only in byte 0, the frame counter.
func samePress(a, b [frameBytes]byte, bits int) bool {
	return bytes.Equal(a[1:bits/8], b[1:bits/8])
}

// isFrame checks that a complete, undamaged frame starts at symbols[i].
// The gap check after the last bit keeps a 72-bit frame from passing as 64 bits.
func isFrame(symbols []symbol, i, bits int) bool {
	if i+1+bits > len(symbols) {
		return false
	}
	frame := symbols[i : i+1+bits]
	if frame[0].high < syncMin || frame[0].high > syncMax {
		return false
	}
	for k, s := range frame {
		if k > 0 && !isPulse(s.high) {
			return false
		}
		last := k == len(frame)-1
		if !last && !isPulse(s.low) {
			return false
		}
		// low is 0 when the capture stopped right after the frame
		if last && s.low != 0 && s.low < minFrameGap {
			return false
		}
	}
	return true
}

func isPulse(us int64) bool { return us >= pulseMin && us <= pulseMax }
